/*--------------------------------------------------------------------------*/
/*---------------------------- File BitVector.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The vector of bits on which the succinct structures and the integer codes
 * of ADS are built: the bits are packed in words of 64 bits, the bit
 * \f$ i \f$ being the bit \f$ i \bmod 64 \f$ (from the least significant
 * one) of the word \f$ \lfloor i / 64 \rfloor \f$, so that a field of up to
 * 64 bits is read or written with two shifts at most. Besides the random
 * access to a bit, in \f$ O( 1 ) \f$ time, `BitVector` appends a bit or a
 * field of \f$ \mathit{len} \f$ bits, `push_back()` and `append()`, in
 * \f$ O( 1 ) \f$ amortized time, and reads a field of
 * \f$ \mathit{len} \f$ bits, `get()`, in \f$ O( 1 ) \f$ time; the space is
 * \f$ n + O( 512 ) \f$ bits for \f$ n \f$ bits, the vector of words
 * growing as `std::vector` does (its capacity, after appends, may reach
 * about \f$ 2 n \f$ bits, unless it is built of its size or reserved). The
 * words are whole lines of the cache of 64 bytes, with one word at least
 * past the last bit, and they start on a line (on a huge page from 2 MB on,
 * which spares the misses of the TLB of a random access); the bits past
 * the size are 0 (the invariant). Hence `count()` and the rank of a word
 * [see `RankSelect.h`] need no mask at the end, a field is read with no
 * test of the end, and a directory may read the words of a line of its
 * own. Unlike `std::vector< bool >`, whose
 * layout is left to the implementation, `BitVector` exposes its words,
 * which is what a rank directory or a code reading a word at a time needs.
 *
 * `selectInWord()` gives the place of the \f$ k \f$-th 1 of a word by the
 * broadword method of Vigna: the sideways sums of the bytes [see
 * `Bitwise.h`] are accumulated by one multiplication, the byte holding the
 * \f$ k \f$-th 1 is found by a comparison of the 8 bytes in parallel and
 * the trailing zeros, and the 1 inside it in a table of 2 KB indexed by
 * the byte and the rank, in \f$ O( 1 ) \f$ time, with no loop and no
 * instruction of a particular processor; with `ADS_WITH_HIGHWAY`, on the
 * targets whose compress of 64 bytes is one instruction (AVX-512 VBMI2),
 * the places of the 1s are the indices of the lanes compressed by the mask
 * of the word, and the \f$ k \f$-th is read by a permutation of the
 * bytes. The deposit of \f$ 2^k \f$ on the 1s of the word (PDEP of BMI2,
 * Pandey, Bender and Johnson) is not used, since Highway has no portable
 * operation for it, at the cost of about 96 instructions per `select1()` of
 * `RankSelect` instead of 56, measured on a Zen 4 with the target AVX2.
 * It is the last step of every select in ADS, in place of the
 * tables of the small blocks of the classical analysis (Jacobson, Clark).
 * The kernels that the directories of rank and select share are here too,
 * in `detail`: the 1s of a prefix of a line of 512 bits, one kernel with a
 * variant on the vectors of Highway and a scalar one;
 * the copy and the
 * count of the words of a chunk and the size of the chunks of a parallel
 * construction; and the checks of a select and of the ranks on the concept
 * `detail::RankSelectBits`.
 * `SubscriptIterator` is the random-access constant iterator of a structure
 * read by its `operator[]`, the bits of a `BitVector` or the items of a
 * compressed sequence [see `EliasFano.h`].
 *
 * The contracts [see `Contract.h`]: the places and the fields are in the
 * vector, a field has at most 64 bits and its value fits in them, and
 * `selectInWord()` needs \f$ k \f$ smaller than the 1s of the word; the
 * invariant is that the bits past the size are 0. The functions are
 * defined in `BitVector.tpp`.
 *
 * \see P. Ferragina, Pearls of Algorithm Engineering, Cambridge University
 *      Press, 2023, chapter 15, Compressed Data Structures,
 *      doi:10.1017/9781009128933
 * \see G. Jacobson, Space-efficient static trees and graphs, Proc. 30th
 *      FOCS, 549-554, 1989, doi:10.1109/SFCS.1989.63533
 * \see S. Vigna, Broadword implementation of rank/select queries, Proc.
 *      WEA 2008, LNCS 5038, 154-168, 2008,
 *      doi:10.1007/978-3-540-68552-4_12
 * \see S. Gog, M. Petri, Optimized succinct data structures for massive
 *      data, Software: Practice and Experience 44(11), 1287-1314, 2014,
 *      doi:10.1002/spe.2198
 * \see P. Pandey, M. A. Bender, R. Johnson, A fast x86 implementation of
 *      select, arXiv:1706.00990, 2017
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- DEFINITIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef __ADS_BitVector
 #define __ADS_BitVector
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/SimdInline.h"
#include "ADS/combinatorial/Bitwise.h"
#include "ADS/external/MappedFile.h"
#include "ADS/memory/HugePageAllocator.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{

/// the allocator of the words of a BitVector and of the directories built
/// on them: a block of 2 MB or more on huge pages [see
/// HugePageAllocator.h], a smaller one aligned to a line of the cache; or
/// the bytes of a mapped file, which a vector then views [see
/// `MappedFile.h` and `restoreMapped()`]
template< class T >
class LineAllocator
{
 public:
 /// the type of an item
 using value_type = T;
 /// a vector on it may be a view of a mapped file
 using adopts_mapping = void;
 /// the mapping goes with the memory
 using propagate_on_container_move_assignment = std::true_type;
 /// the mapping goes with the memory
 using propagate_on_container_swap = std::true_type;
 /// two allocators of different mappings differ
 using is_always_equal = std::false_type;
 static constexpr std::size_t LINE = 64;  ///< the bytes of a line

 LineAllocator( void ) = default;
 /// an allocator that takes the bytes that \f$ m \f$ offers
 explicit LineAllocator( MappedFile m ) noexcept : f_map( std::move( m ) ) { }
 template< class U >
 LineAllocator( const LineAllocator< U > & o ) noexcept : f_map( o.f_map ) { }

 /// the allocator of a copy, of new memory only
 [[nodiscard]] LineAllocator
 select_on_container_copy_construction( void ) const {
  return( LineAllocator() );
  }

 [[nodiscard]] T * allocate( std::size_t n ) {
  if( f_map )
   if( void * p = f_map.take( n * sizeof( T ) ) )
    return( static_cast< T * >( p ) );
  if( n * sizeof( T ) >= HugePageAllocator< T >::PAGE )
   return( HugePageAllocator< T >().allocate( n ) );
  return( static_cast< T * >(
    ::operator new( n * sizeof( T ) , std::align_val_t( LINE ) ) ) );
  }

 /// a value constructed with no argument is left uninitialized (the
 /// words that are about to be written), any other one as asked
 template< class U >
 void construct( U * p ) noexcept {
  ::new( static_cast< void * >( p ) ) U;
  }
 template< class U , class... A >
 void construct( U * p , A &&... a ) {
  ::new( static_cast< void * >( p ) ) U( std::forward< A >( a )... );
  }

 void deallocate( T * p , std::size_t n ) noexcept {
  if( f_map && f_map.holds( p ) )
   return;
  if( n * sizeof( T ) >= HugePageAllocator< T >::PAGE )
   HugePageAllocator< T >().deallocate( p , n );
  else
   ::operator delete( p , std::align_val_t( LINE ) );
  }

 /// whether the two hold the same mapping, or none
 template< class U >
 bool operator==( const LineAllocator< U > & o ) const noexcept {
  return( f_map == o.f_map );
  }

 private:
 template< class U >
 friend class LineAllocator;

 MappedFile f_map;  ///< the mapping, if any
 };

/// runs \f$ r = 0 , \ldots , R - 1 \f$ of the places
/// \f$ [ s_r , e_r ) \f$ of the words \f$ W \f$, zero at first, whose bits
/// one thread writes in order while other threads write the runs around
/// them: the bits of a run are gathered into a word, written when it is
/// full or at the end of the run, by a plain store if the run holds the
/// whole word and by an atomic or if it may share it with another run
class BitRuns
{
 public:
 /// \f$ R \f$ runs of the words \f$ W \f$, opened by `open()`
 BitRuns( Word * W , std::size_t R ) : f_W( W ) , f_run( R ) { }

 /// the run \f$ r \f$ of the places \f$ [ s , e ) \f$
 void open( std::size_t r , std::size_t s , std::size_t e ) {
  f_run[ r ] = Run{ s , 0 , s , e };
  }

 /// the bit \f$ b \f$ at the next place of the run \f$ r \f$
 void push( std::size_t r , bool b ) {
  Run & R = f_run[ r ];
  R.acc |= Word( b ) << ( R.p & 63 );
  if( ( ++R.p & 63 ) == 0 )
   flush( R , ( R.p >> 6 ) - 1 );
  }

 /// the last word of each run written, if not full
 void close( void ) {
  for( Run & R : f_run )
   if( R.p & 63 )
    flush( R , R.p >> 6 );
  }

 private:
 /// a run: its next place, the bits of its word, and its places
 struct Run
 {
  std::size_t p;  ///< the place of the next bit
  Word acc;       ///< the bits of the word of the place p
  std::size_t s ,  ///< the first place of the run
    e;            ///< the place past its last one
  };

 /// the word \f$ w \f$ of the run \f$ R \f$ written, if it has a 1, and
 /// its bits cleared
 void flush( Run & R , std::size_t w ) {
  if( const Word a = R.acc ) {
   if( ( 64 * w >= R.s ) && ( 64 * w + 64 <= R.e ) )
    f_W[ w ] = a;
   else
    std::atomic_ref< Word >( f_W[ w ] )
      .fetch_or( a , std::memory_order_relaxed );
   }
  R.acc = 0;
  }

 Word * f_W;                ///< the words
 std::vector< Run > f_run;  ///< the runs
 };

/// the \f$ \ell \f$ bits of the words \f$ S \f$ from the place \f$ s \f$
/// ored into the words \f$ D \f$ from the place \f$ d \f$, the word after
/// the last bit read of \f$ S \f$ readable
inline void copyBits( Word * D , std::size_t d , const Word * S ,
		      std::size_t s ,
		      std::size_t len )
{
 while( len > 0 ) {
  const std::size_t o = d & 63 ,
  take = std::min< std::size_t >( len , 64 - o );
  const std::size_t q = s >> 6 , r = s & 63;
  Word x = S[ q ] >> r;
  if( r + take > 64 )
   x |= S[ q + 1 ] << ( 64 - r );
  if( take < 64 )
   x &= ( Word( 1 ) << take ) - 1;
  D[ d >> 6 ] |= x << o;
  d += take;
  s += take;
  len -= take;
  }
 }

}  // end( namespace detail )

/// the words of a `BitVector`, on lines of the cache
using Words = std::vector< Word , detail::LineAllocator< Word > >;

/// the place of the \f$ k \f$-th 1 of the word \f$ x \f$, counting \f$ k \f$
/// from 0 and the places from the least significant bit
///
/// In pseudocode (the broadword select of Vigna, beyond the book), with
/// \f$ L_8 = \sum_{j < 8} 2^{8 j} \f$, \f$ H_8 = 2^7 L_8 \f$ and
/// \f$ \mathrm{ctz} \f$ the trailing zeros of a word:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{selectInWord}( x , k ) \cr
/// 2 & \quad s \gets \text{the sideways sums of the bytes of } x \cr
/// 3 & \quad s \gets s \cdot L_8\quad \triangleright\ \text{the byte } j
///     \text{ of } s \text{ counts the 1s of the bytes } 0 , \ldots , j \cr
/// 4 & \quad b \gets \lfloor \mathrm{ctz}( ( s + ( 127 - k ) L_8 ) \wedge H_8
///     ) / 8 \rfloor\quad \triangleright\ \text{the first byte past } k \cr
/// 5 & \quad r \gets k - \text{the byte } b - 1 \text{ of } s
///     \ \text{(0 if } b = 0 \text{)} \cr
/// 6 & \quad v \gets \text{the byte } b \text{ of } x \cr
/// 7 & \quad \textbf{return}\ 8 b + T[ 8 v + r ]\quad \triangleright
///     \ T \text{ the places of the 1s of each byte by rank}
/// \end{array}}
/// \f]
/// With `ADS_WITH_HIGHWAY`, on a target whose compress of 64 bytes is one
/// instruction (AVX-512 VBMI2), and out of a constant expression, the place
/// is instead the byte \f$ k \f$ of the bytes \f$ 0 , \ldots , 63 \f$
/// compressed by the bits of \f$ x \f$ [see `select()` of `FastBitwise.h`]
/// \pre \f$ k < \f$ `sidewaysSum( x )`
ADS_LEVEL_TAG [[nodiscard]] constexpr int selectInWord( Word x , int k );

namespace detail
{

/// the structures that answer rank and select on bits, read by the
/// kernels below: the bits, their 1s and their ranks
template< class R >
concept RankSelectBits = requires( const R & r , std::size_t i )
{
 { r.size() } -> std::convertible_to< std::size_t >;
 { r.ones() } -> std::convertible_to< std::size_t >;
 { r[ i ] } -> std::convertible_to< bool >;
 { r.rank1( i ) } -> std::convertible_to< std::size_t >;
 };

/// the 1s among the first \f$ p < 512 \, \mathit{Lines} \f$ bits of the
/// \f$ \mathit{Lines} \f$ lines of 8 words at \f$ w \f$, aligned to 32
/// bytes: one kernel, its variant chosen by the instruction set (`Scalar`
/// asks for the scalar one)
///
/// With `ADS_WITH_HIGHWAY`, the 8 words of a line are cut at \f$ p \f$ and
/// counted a vector at a time, the masks of the words made from the lanes
/// of \f$ \mathrm{clamp}( p - 64 i , 0 , 64 ) \f$ [see `SimdInline.h`];
/// else the words before the one of \f$ p \f$ are counted under a mask of
/// all 1s or all 0s and that one under the mask of its \f$ p \bmod 64 \f$
/// low bits, with no branch. With more lines, the line of \f$ p \f$ is cut
/// so and the lines before it are counted whole by `lineCount()` below,
/// each line past it being read again in place of the line of \f$ p \f$
/// and counted under a mask of 0s, so that no line past the one of
/// \f$ p \f$ is read and there is no branch. The words of a line may lie
/// past the size of the bits, which is why they are read whole [see
/// `BitVector`].
/// \pre \f$ p < 512 \, \mathit{Lines} \f$
template< bool Scalar = false , unsigned Lines = 1 >
ADS_LEVEL_TAG [[nodiscard]] std::size_t lineRank( const Word * w ,
						  unsigned p );

/// the 1s of the line of 8 words at \f$ w \f$, aligned to 32 bytes, by the
/// kernel of `lineRank()` above
template< bool Scalar = false >
[[nodiscard]] std::size_t lineCount( const Word * w );

/// the words \f$ [ w_0 , w_1 ) \f$ of the bits of a directory at \f$ P \f$,
/// copied first from \f$ w \f$ of \f$ n \f$ bits if \f$ w \f$ is not null
/// (the last word cut at \f$ n \f$, 0s past it), and their 1s: the pass
/// on a chunk of the words of a directory built in parallel
std::uint64_t copyCount( Word * P , const Word * w , std::size_t n ,
			 std::size_t w0 , std::size_t w1 );

/// the units (blocks or superblocks) of a chunk of a directory of
/// \f$ u \f$ units built in parallel, at least `chunk` and about
/// \f$ u / \mathit{chunks} \f$: a power of 2 below the units of a top
/// region, `top`, else a multiple of it, so that a top region either starts
/// a chunk or lies in one
[[nodiscard]] std::size_t chunkUnits( std::size_t u , std::size_t chunk ,
				      std::size_t chunks , std::size_t top );

/// \f$ p \f$, the place that `select1( k )` (if \f$ b \f$) or
/// `select0( k )` of \f$ r \f$ found, checked: the bit \f$ b \f$ of rank
/// \f$ k - 1 \f$
/// \post \f$ r[ p ] = b \f$ and its rank is \f$ k - 1 \f$
template< RankSelectBits R >
ADS_LEVEL_TAG std::size_t selected( const R & r , std::size_t k , bool b ,
				    std::size_t p );

/// the ranks of \f$ r \f$ agree with a scan of its bits
template< RankSelectBits R >
[[nodiscard]] bool rankConsistent( const R & r );

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*------------------------ CLASS SubscriptIterator -------------------------*/
/*--------------------------------------------------------------------------*/

/// the random-access constant iterator on the items `T` of the owner `O`,
/// read by `( *o )[ i ]`
template< class O , class T >
class SubscriptIterator
{
 public:
 /// the type of an item
 using value_type = T;
 /// an item, returned by value
 using reference = T;
 /// the type of the distance of two places
 using difference_type = std::ptrdiff_t;
 /// a random-access iterator, read in place
 using iterator_concept = std::random_access_iterator_tag;
 /// an input iterator for the algorithms of before C++20, since its items
 /// are returned by value
 using iterator_category = std::input_iterator_tag;

 /// an iterator on no owner
 SubscriptIterator( void ) = default;
 /// the iterator on the item \f$ i \f$ of `*o`
 SubscriptIterator( const O * o , std::size_t i )
     : f_o( o ) , f_i( difference_type( i ) ) { }

 /// the item
 reference operator*( void ) const { return( ( *this )[ 0 ] ); }
 /// the item \f$ k \f$ places ahead
 reference operator[]( difference_type k ) const {
  return( ( *f_o )[ std::size_t( f_i + k ) ] );
  }

 /// the next item
 SubscriptIterator & operator++( void ) {
  ++f_i;
  return( *this );
  }
 /// the previous item
 SubscriptIterator & operator--( void ) {
  --f_i;
  return( *this );
  }
 /// the next item, returning the iterator before it
 SubscriptIterator operator++( int ) {
  auto t = *this;
  ++f_i;
  return( t );
  }
 /// the previous item, returning the iterator before it
 SubscriptIterator operator--( int ) {
  auto t = *this;
  --f_i;
  return( t );
  }
 /// \f$ k \f$ places ahead
 SubscriptIterator & operator+=( difference_type k ) {
  f_i += k;
  return( *this );
  }
 /// \f$ k \f$ places back
 SubscriptIterator & operator-=( difference_type k ) {
  f_i -= k;
  return( *this );
  }

 /// the iterator \f$ k \f$ places after \f$ a \f$
 friend SubscriptIterator operator+( SubscriptIterator a ,
				     difference_type k ) {
  return( a += k );
  }
 /// the iterator \f$ k \f$ places after \f$ a \f$
 friend SubscriptIterator operator+( difference_type k ,
				     SubscriptIterator a ) {
  return( a += k );
  }
 /// the iterator \f$ k \f$ places before \f$ a \f$
 friend SubscriptIterator operator-( SubscriptIterator a ,
				     difference_type k ) {
  return( a -= k );
  }
 /// the places from \f$ b \f$ to \f$ a \f$
 friend difference_type operator-( const SubscriptIterator & a ,
				   const SubscriptIterator & b ) {
  return( a.f_i - b.f_i );
  }

 /// whether the two iterators are on the same place
 bool operator==( const SubscriptIterator & o ) const {
  return( f_i == o.f_i );
  }
 /// the order of the places of the two iterators
 std::strong_ordering operator<=>( const SubscriptIterator & o ) const {
  return( f_i <=> o.f_i );
  }

 /// the place of the item
 [[nodiscard]] std::size_t index( void ) const {
  return( std::size_t( f_i ) );
  }

 private:
 const O * f_o = nullptr;
 difference_type f_i = 0;

 };  // end( class SubscriptIterator )

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS BitVector -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a vector of bits packed in words of 64 bits
class BitVector
{

/*--------------------------------------------------------------------------*/
 public:
 /// the empty vector
 BitVector( void ) = default;

 /// \f$ n \f$ bits equal to \f$ b \f$
 ADS_LEVEL_TAG explicit BitVector( std::size_t n , bool b = false );

 /// the bits written in \f$ s \f$, the bit 0 first
 /// \pre \f$ s \f$ has only the characters `'0'` and `'1'`
 ADS_LEVEL_TAG explicit BitVector( std::string_view s );

 /// the \f$ n \f$ bits of the words \f$ w \f$, the bit \f$ i \f$ in the bit
 /// \f$ i \bmod 64 \f$ of the word \f$ \lfloor i / 64 \rfloor \f$, as in
 /// `words()`
 /// \pre \f$ w \f$ holds \f$ \lceil n / 64 \rceil \f$ words at least
 ADS_LEVEL_TAG BitVector( std::span< const Word > w , std::size_t n );

 /// the number of bits
 [[nodiscard]] std::size_t size( void ) const;

 /// whether there is no bit
 [[nodiscard]] bool empty( void ) const;

 /// the bit \f$ i \f$
 /// \pre \f$ i < \f$ `size()`
 ADS_LEVEL_TAG [[nodiscard]] bool operator[]( std::size_t i ) const;

 /// writes \f$ b \f$ in the bit \f$ i \f$
 /// \pre \f$ i < \f$ `size()`
 /// \post the bit \f$ i \f$ is \f$ b \f$
 ADS_LEVEL_TAG void set( std::size_t i , bool b = true );

 /// appends the bit \f$ b \f$
 /// \post the size grows by 1 and the last bit is \f$ b \f$
 ADS_LEVEL_TAG void push_back( bool b );

 /// appends the \f$ \mathit{len} \f$ bits of \f$ v \f$, its bit 0 first
 ///
 /// In pseudocode (beyond the book), \f$ n \f$ the size and \f$ W \f$ the
 /// words, which grow by a line when the last one is reached:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{append}( v , \mathit{len} ) \cr
 /// 2 & \quad w \gets \lfloor n / 64 \rfloor;\ o \gets n \bmod 64 \cr
 /// 3 & \quad W[ w ] \gets W[ w ] \vee ( v \ll o )\quad \triangleright
 ///     \ \text{the bits past } n \text{ are } 0 \cr
 /// 4 & \quad \textbf{if}\ o + \mathit{len} > 64\ \textbf{then}\ W[ w + 1 ]
 ///     \gets v \gg ( 64 - o ) \cr
 /// 5 & \quad n \gets n + \mathit{len}
 /// \end{array}}
 /// \f]
 /// \pre \f$ \mathit{len} \le 64 \f$ and \f$ v < 2^{\mathit{len}} \f$
 /// \post `get( size() - len , len )` is \f$ v \f$
 ADS_LEVEL_TAG void append( Word v , int len );

 /// the \f$ \mathit{len} \f$ bits from the place \f$ i \f$, the bit
 /// \f$ i \f$ in the bit 0 of the result
 ///
 /// In pseudocode (beyond the book), with no test of the end, since a word
 /// always follows the last bit:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{get}( i , \mathit{len} ) \cr
 /// 2 & \quad w \gets \lfloor i / 64 \rfloor;\ o \gets i \bmod 64 \cr
 /// 3 & \quad r \gets ( W[ w ] \gg o ) \vee ( ( W[ w + 1 ] \ll 1 ) \ll ( 63
 ///     - o ) ) \cr
 /// 4 & \quad \textbf{return}\ r \bmod 2^{\mathit{len}}
 /// \end{array}}
 /// \f]
 /// \pre \f$ \mathit{len} \le 64 \f$ and
 ///      \f$ i + \mathit{len} \le \f$ `size()`
 ADS_LEVEL_TAG [[nodiscard]] Word get( std::size_t i , int len ) const;

 /// the \f$ \mathit{len} \le 57 \f$ bits from the place \f$ i \f$, as
 /// `get()`, by one load of the 8 bytes from the byte of \f$ i \f$, which
 /// hold them since \f$ i \bmod 8 + \mathit{len} \le 64 \f$, and lie in
 /// the words since a word always follows the last bit (the words read as
 /// bytes of a little-endian processor, those of `get()` elsewhere) (since
 /// 0.2.0)
 /// \pre \f$ \mathit{len} \le 57 \f$ and
 ///      \f$ i + \mathit{len} \le \f$ `size()`
 ADS_LEVEL_TAG [[nodiscard]] Word getUnaligned( std::size_t i ,
						int len ) const;

 /// writes the \f$ \mathit{len} \f$ bits of \f$ v \f$ from the place
 /// \f$ i \f$, its bit 0 in the bit \f$ i \f$
 /// \pre \f$ \mathit{len} \le 64 \f$, \f$ v < 2^{\mathit{len}} \f$ and
 ///      \f$ i + \mathit{len} \le \f$ `size()`
 /// \post `get( i , len )` is \f$ v \f$
 ADS_LEVEL_TAG void put( std::size_t i , Word v , int len );

 /// the number of 1 bits, in \f$ O( n / 64 ) \f$ time
 [[nodiscard]] std::size_t count( void ) const;

 /// the words, the bits past the size being 0; they are at least
 /// \f$ \lfloor n / 64 \rfloor + 2 \f$, a multiple of 8, and start on a
 /// line of the cache
 [[nodiscard]] const Words & words( void ) const;

 /// the bits as a string of `'0'` and `'1'`, the bit 0 first
 [[nodiscard]] std::string toString( void ) const;

 /// room for \f$ n \f$ bits
 void reserve( std::size_t n );

 /// no bit
 void clear( void );

 /// whether the two vectors have the same bits
 friend bool operator==( const BitVector & a , const BitVector & b ) = default;

/*----------------------------- THE PERSISTENCE ----------------------------*/

 /// the name of the structure in a file [see `Persistence.h`]
 static constexpr std::string_view persistName = "BitVector";

 /// the members written to, or read from, the archive \f$ a \f$ [see
 /// `Persistence.h`]: the size and the words, a view of a mapped file if
 /// \f$ a \f$ reads one
 template< class A >
 void persist( A & a );

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 /// the type of an item
 using value_type = bool;
 /// the type of a size
 using size_type = std::size_t;
 /// the type of the distance of two places
 using difference_type = std::ptrdiff_t;
 /// an item, returned by value
 using reference = bool;
 /// an item, returned by value
 using const_reference = bool;
 /// the constant iterator, random access
 using const_iterator = SubscriptIterator< BitVector , bool >;
 /// the same as `const_iterator`
 using iterator = const_iterator;

 /// the iterator on the first item
 [[nodiscard]] const_iterator begin( void ) const {
  return( const_iterator( this , 0 ) );
  }
 /// the iterator past the last item
 [[nodiscard]] const_iterator end( void ) const {
  return( const_iterator( this , f_n ) );
  }
 /// the same as `begin()`
 [[nodiscard]] const_iterator cbegin( void ) const { return( begin() ); }
 /// the same as `end()`
 [[nodiscard]] const_iterator cend( void ) const { return( end() ); }

/*--------------------------------------------------------------------------*/
 private:
 template< bool >
 friend class BasicRankSelect;    // which copy the words
 friend class CompactRankSelect;  // as they count them
 friend class WaveletMatrix;      // which write the words
 template< class >
 friend class HuffmanWaveletTree;  // by their threads

 /// the words for n bits: n / 64 + 2, rounded up to a line of 8
 [[nodiscard]] static std::size_t wordsFor( std::size_t n ) {
  return( ( n / 64 + 9 ) & ~std::size_t( 7 ) );
  }

 /// the bits past the size are 0
 [[nodiscard]] bool clean( void ) const;

 Words f_w = Words( 8 , 0 );  ///< the words, the bit 0 in the first one
 std::size_t f_n = 0;        ///< the number of bits

 };  // end( class BitVector )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/succinct/impl/BitVector.tpp"

/*--------------------------------------------------------------------------*/

#endif /* BitVector.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File BitVector.h --------------------------*/
/*--------------------------------------------------------------------------*/
