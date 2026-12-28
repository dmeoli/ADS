/*--------------------------------------------------------------------------*/
/*------------------------- File CompactKeyTable.h -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A set of the keys of \f$ B \f$ bits, each with a satellite of \f$ S \f$
 * bits, in fewer bits a key than the keys themselves, beyond the book: the
 * quotienting of Cleary on a bijection \f$ \pi \f$ of the codes of
 * \f$ B \f$ bits. The table has \f$ 2^q \f$ blocks of 32 places, and the
 * key \f$ k \f$, of code \f$ x = \pi( k ) \f$, goes in the block of its top
 * \f$ q \f$ bits, \f$ b_1 = \lfloor x / 2^r \rfloor \f$ with
 * \f$ r = B - q \f$, or in the block \f$ b_2 = b_1 \oplus g( x \bmod 2^r )
 * \f$, whichever has more empty places (the two choices of the cuckoo
 * filter of Fan et al.), its place keeping only the remainder
 * \f$ x \bmod 2^r \f$, a bit that tells the choice and the satellite: the
 * block and the place give back \f$ x \f$, hence \f$ k = \pi^{-1}( x ) \f$,
 * so that the \f$ q \f$ bits of the block are not stored. The low 8 bits
 * of the remainder and of the choice are the tag of the place, in a byte
 * of its own, and the rest of them and the satellite are a field of a
 * packed array: a lookup compares the 32 tags of a block with that of its
 * key by operations on words of 8 tags, and reads the field only of the
 * places whose tag is the same, a false one in 8 blocks on the average. A
 * key costs \f$ ( B - q + 2 + S ) / \alpha \f$ bits at the load
 * \f$ \alpha \f$, the last bit being that of the word of the places in use
 * of its block: e.g., the states of 64 bits of the 15-puzzle take 50 bits
 * a place at \f$ 2^{21} \f$ places, about 7 bytes a state at
 * \f$ \alpha = 0.9 \f$, against the 16 bytes of a place of a table of
 * pointers [see `PointerTable.h`] and the object it points to.
 *
 * A key never leaves its block, so that the handle of a key, the number of
 * its place, stays valid until the table grows (the blocks of the vector
 * quotient filter and of the Iceberg table of Pandey et al.): an open list
 * can hold the handle of a state instead of the state, and read its key
 * and its satellite through the table. The table doubles its blocks only
 * when both blocks of a key are full, which the two choices of blocks of
 * 32 places push past a load of 9 / 10, and a growth gives each key a new
 * handle; `growths()` counts them. The bijection is the finalizer of
 * SplitMix64 restricted to \f$ B \f$ bits (a product by an odd constant,
 * invertible modulo \f$ 2^B \f$, between shifts by
 * \f$ \lceil B / 2 \rceil \f$, each of which is its own inverse), so that
 * keys whose codes are regular (ranks, packed states) still spread over
 * the blocks.
 *
 * The field of a place has \f$ B - q - 7 + S \f$ bits, at most 64, hence
 * \f$ q \ge B + S - 71 \f$, which sets the least number of blocks of a
 * table with a large satellite. The places come from the allocator `A`, on
 * huge pages by default [see `HugePageAllocator.h`]. A concurrent variant,
 * with locks by regions of blocks, is not given.
 *
 * The contracts [see `Contract.h`]: a key below \f$ 2^B \f$, a satellite
 * below \f$ 2^S \f$ and a handle of a key; the invariant is that every key
 * is found again from its own blocks, checked on the key of the operation.
 * The operations are defined in `CompactKeyTable.tpp`.
 *
 * \see J. G. Cleary, Compact hash tables using bidirectional linear
 *      probing, IEEE Transactions on Computers C-33(9), 828-834, 1984,
 *      doi:10.1109/TC.1984.1676499
 * \see B. Fan, D. G. Andersen, M. Kaminsky, M. D. Mitzenmacher, Cuckoo
 *      filter: practically better than Bloom, Proceedings of CoNEXT 2014,
 *      75-88, 2014, doi:10.1145/2674005.2674994
 * \see P. Pandey, A. Conway, J. Durie, M. A. Bender, M. Farach-Colton,
 *      R. Johnson, Vector quotient filters: overcoming the time/space
 *      trade-off in filter design, Proceedings of SIGMOD 2021, 1386-1399,
 *      2021, doi:10.1145/3448016.3452841
 * \see P. Pandey, M. A. Bender, A. Conway, M. Farach-Colton, W. Kuszmaul,
 *      G. Tagliavini, R. Johnson, IcebergHT: high performance hash tables
 *      through stability and low associativity, Proceedings of the ACM on
 *      Management of Data 1(2), 2023, doi:10.1145/3588727
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ DEFINITIONS -------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef __ADS_CompactKeyTable
 #define __ADS_CompactKeyTable
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*-------------------------------- INCLUDES --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/dictionary/RandomHashing.h"
#include "ADS/memory/HugePageAllocator.h"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- NAMESPACE --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS CompactKeyTable --------------------------*/
/*--------------------------------------------------------------------------*/

/// a set of keys of \f$ B \f$ bits with satellites of \f$ S \f$ bits, each
/// key in a place of its remainder by the quotienting of Cleary, its
/// handle stable until a growth (since 0.2.0)
template< unsigned B , unsigned S = 0 ,
	  class A = HugePageAllocator< std::uint64_t > >
class CompactKeyTable
{

 static_assert( ( B >= 1 ) && ( B <= 64 ) , "a key of 1 to 64 bits" );
 static_assert( S <= 62 , "a satellite of at most 62 bits" );

/*--------------------------------------------------------------------------*/
 public:
 using Handle = std::size_t;  ///< the place of a key

 /// the handle of no key
 static constexpr Handle npos = std::numeric_limits< Handle >::max();

 /// the places in a block
 static constexpr std::size_t WAYS = 32;

 /// the empty table, with room for \f$ n \f$ keys at the load
 /// \f$ 7 / 8 \f$ before it grows
 explicit CompactKeyTable( std::size_t n = 0 , const A & alloc = A() );

 /// the handle of \f$ k \f$ and false; if \f$ k \f$ is not there, \f$ k \f$
 /// with the satellite \f$ s \f$, its handle and true
 /// \pre \f$ k < 2^B \f$ and \f$ s < 2^S \f$
 /// \post `key( handle )` is \f$ k \f$
 ADS_LEVEL_TAG std::pair< Handle , bool > insert( std::uint64_t k ,
						 std::uint64_t s = 0 );

 /// the handle of \f$ k \f$, `npos` if \f$ k \f$ is not there
 /// \pre \f$ k < 2^B \f$
 ADS_LEVEL_TAG [[nodiscard]] Handle find( std::uint64_t k ) const;

 /// whether \f$ k \f$ is there
 /// \pre \f$ k < 2^B \f$
 [[nodiscard]] bool contains( std::uint64_t k ) const {
  return( find( k ) != npos );
  }

 /// the key of the handle \f$ h \f$, rebuilt from its block and its place
 /// \pre \f$ h \f$ is the handle of a key
 ADS_LEVEL_TAG [[nodiscard]] std::uint64_t key( Handle h ) const;

 /// the satellite of the key of the handle \f$ h \f$
 /// \pre \f$ h \f$ is the handle of a key
 ADS_LEVEL_TAG [[nodiscard]] std::uint64_t satellite( Handle h ) const;

 /// \f$ s \f$ the satellite of the key of the handle \f$ h \f$
 /// \pre \f$ h \f$ is the handle of a key, and \f$ s < 2^S \f$
 ADS_LEVEL_TAG void set_satellite( Handle h , std::uint64_t s );

 /// room for \f$ n \f$ keys at the load \f$ 7 / 8 \f$ with no growth;
 /// the handles change if the blocks do
 void reserve( std::size_t n );

 /// no key, the blocks kept
 void clear( void );

 /// the number of keys
 [[nodiscard]] std::size_t size( void ) const { return( f_size ); }

 /// whether there is no key
 [[nodiscard]] bool empty( void ) const { return( f_size == 0 ); }

 /// the number of places, \f$ 32 \cdot 2^q \f$
 [[nodiscard]] std::size_t capacity( void ) const { return( WAYS << f_q ); }

 /// the bits of a place, its tag and its field, \f$ B - q + 1 + S \f$
 [[nodiscard]] unsigned slotBits( void ) const { return( 8 + f_w ); }

 /// the memory of the places, of their tags and of their words of use,
 /// in bytes
 [[nodiscard]] std::size_t bytes( void ) const {
  return( f_W.size() * sizeof( std::uint64_t ) + f_T.size() +
	   f_O.size() * sizeof( std::uint32_t ) );
  }

 /// the number of growths, each of which changed the handles
 [[nodiscard]] std::size_t growths( void ) const { return( f_growths ); }

 /// `f( k , s )` on each key and its satellite, in the order of the places
 template< class F >
 void forEach( F && f ) const;

/*--------------------------------------------------------------------------*/
 private:
 /// the words of the places
 using Words = std::vector< std::uint64_t , A >;

 /// the tags of the places
 using Bytes =
   std::vector< std::uint8_t , typename std::allocator_traits<
				A >::template rebind_alloc< std::uint8_t > >;

 /// the places in use of the blocks, a bit each
 using Uses =
   std::vector< std::uint32_t , typename std::allocator_traits<
				 A >::template rebind_alloc< std::uint32_t > >;

 /// the codes of \f$ B \f$ bits
 static constexpr std::uint64_t kMask = ~std::uint64_t( 0 ) >> ( 64 - B );

 /// the shift of the bijection, \f$ \lceil B / 2 \rceil \f$
 static constexpr unsigned kShift = ( B + 1 ) / 2;

 /// the least \f$ q \f$: one bit, and a field of 64 bits at most
 static constexpr unsigned kLeastQ = B + S > 72 ? B + S - 71 : 1;

 /// \f$ \pi( k ) \f$, a bijection of the codes of \f$ B \f$ bits
 [[nodiscard]] static std::uint64_t mix( std::uint64_t k );

 /// \f$ \pi^{-1}( x ) \f$
 [[nodiscard]] static std::uint64_t unmix( std::uint64_t x );

 /// the inverse of an odd \f$ c \f$ modulo \f$ 2^{64} \f$
 [[nodiscard]] static constexpr std::uint64_t inverse( std::uint64_t c ) {
  std::uint64_t y = c;  // correct to 3 bits, doubled by each step
  for( int i = 0 ; i < 5 ; ++i )
   y *= 2 - c * y;
  return( y );
  }

 /// the second block of the first block \f$ b \f$ and the remainder
 /// \f$ \rho \f$, and the first of the second: \f$ b \oplus g( \rho ) \f$
 [[nodiscard]] std::size_t other( std::size_t b , std::uint64_t rho ) const {
  return( std::size_t( ( splitmix64( rho ) >> ( 64 - f_q ) ) ^ b ) );
  }

 /// the bits of the remainder and of the choice of the place \f$ i \f$,
 /// \f$ B - q + 1 \f$
 [[nodiscard]] std::uint64_t code( std::size_t i ) const;

 /// the remainder and the choice \f$ t \f$ and the satellite \f$ s \f$ in
 /// the place \f$ i \f$
 void write( std::size_t i , std::uint64_t t , std::uint64_t s );

 /// the handle of the place whose remainder and choice are \f$ t \f$ in
 /// the block \f$ b \f$, `npos` if there is none
 [[nodiscard]] Handle look( std::size_t b , std::uint64_t t ) const;

 /// the key placed in the code \f$ x \f$ with the satellite \f$ s \f$,
 /// which is not there; false if both its blocks are full
 bool place( std::uint64_t x , std::uint64_t s , Handle & h );

 /// \f$ 2^q \f$ empty blocks
 void reset( unsigned q );

 /// the keys again in \f$ 2^q \f$ blocks
 void rebuild( unsigned q );

 /// the least \f$ q \f$ of \f$ n \f$ keys at the load \f$ 7 / 8 \f$
 [[nodiscard]] static unsigned blocksFor( std::size_t n );

 /// the key of the handle \f$ h \f$ is found from its blocks
 [[nodiscard]] bool reached( Handle h ) const;

 Words f_W;                  ///< the fields, \f$ w \f$ bits each
 Bytes f_T;                  ///< the tags, a byte a place
 Uses f_O;                   ///< the places in use, a word a block
 unsigned f_q = 0;           ///< the bits of the blocks
 unsigned f_w = 0;           ///< the bits of a field
 std::size_t f_size = 0;     ///< the number of keys
 std::size_t f_growths = 0;  ///< the number of growths

 };  // end( class CompactKeyTable )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------------- IMPLEMENTATION -----------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/dictionary/impl/CompactKeyTable.tpp"

/*--------------------------------------------------------------------------*/

#endif /* CompactKeyTable.h included */

/*--------------------------------------------------------------------------*/
/*----------------------- End File CompactKeyTable.h -----------------------*/
/*--------------------------------------------------------------------------*/
