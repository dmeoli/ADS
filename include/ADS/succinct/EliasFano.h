/*--------------------------------------------------------------------------*/
/*---------------------------- File EliasFano.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The Elias-Fano representation of a non-decreasing sequence
 * \f$ x_0 \le \cdots \le x_{n-1} \f$ of integers in \f$ [ 0 , u ) \f$
 * (chapters 11, Integer Coding, and 15, Compressed Data Structures, of
 * Ferragina's book): each item is split into its
 * \f$ \ell = \lceil \log_2( u / n ) \rceil \f$ low bits, written one after
 * the other in \f$ L \f$, and its high bits, the bucket
 * \f$ x_i \gg \ell \f$, written in \f$ H \f$ as the unary counts of the
 * buckets (\f$ 1^c 0 \f$ for a bucket of \f$ c \f$ items), so that the
 * \f$ i \f$-th 1 of \f$ H \f$ is at the place \f$ ( x_i \gg \ell ) + i \f$.
 * \f$ H \f$ has \f$ n \f$ 1s and at most \f$ n \f$ 0s, since
 * \f$ 2^\ell \ge u / n \f$, and the sequence takes at most
 * \f$ 2 n + n \lceil \log_2( u / n ) \rceil \f$ bits whatever its
 * distribution, within 2 bits per item of the
 * \f$ \log_2 \binom{u}{n} \f$ bits needed to tell \f$ n \f$ items of
 * \f$ [ 0 , u ) \f$ apart.
 *
 * With rank and select on \f$ H \f$ [see `RankSelect.h`] the sequence is
 * not only decoded but searched in place:
 *
 * - `access( i )`, \f$ x_i \f$ in \f$ O( 1 ) \f$ time, as
 *   \f$ \mathrm{select}_1( i + 1 ) - i \f$ followed by the \f$ i \f$-th
 *   field of \f$ L \f$, as long as the group of the select is not sparse
 *   (otherwise the select takes \f$ O( \log( m / 256 ) ) \f$, \f$ m \f$
 *   the bits of \f$ H \f$ [see `RankSelect.h`]);
 * - `nextGEQ( x )`, the place of the first item \f$ \ge x \f$, which is the
 *   rank of \f$ x \f$ (the items \f$ < x \f$) and gives the predecessor and
 *   the successor: \f$ \mathrm{select}_0 \f$ of the bucket of \f$ x \f$
 *   gives the first item of that bucket, and the scan stops at its end;
 *   past 8 items (the clusters of a sequence fill some buckets) the end of
 *   the bucket is found by \f$ \mathrm{select}_0 \f$ too and its low bits,
 *   sorted, by a binary search, so that a bucket of \f$ c \f$ items costs
 *   \f$ O( 1 + \log c ) \f$ time beyond the selects (the \f$ n \f$ items
 *   fall in at most \f$ n \f$ buckets, at least one item per bucket on
 *   average);
 * - viewed as the places of the 1s of a vector of bits \f$ B \f$ of
 *   \f$ u \f$ bits with \f$ n \f$ 1s (as in chapter 15, Compressed Data
 *   Structures, of Ferragina's book), `access( i )` is
 *   \f$ \mathrm{select}_1( i + 1 ) \f$ of \f$ B \f$ and
 *   `nextGEQ( i )` is \f$ \mathrm{rank}_1( i ) \f$ of \f$ B \f$, in
 *   \f$ n ( 2 + \log( u / n ) ) + o( n ) \f$ bits rather than
 *   \f$ u + o( u ) \f$.
 *
 * Beyond the queries at random (since 0.2.0), `cursorGEQ( x )` gives the
 * place of `nextGEQ( x )` and its item by the same search, with no
 * \f$ \mathrm{select}_1 \f$; `Cursor::advance_to( x )` moves a cursor
 * forward to the first item \f$ \ge x \f$, looking for the 0s of the
 * buckets in the words near its place before any select, for a stream of
 * sorted probes; `Builder` codes a sorted stream one item at a time with no
 * copy of it; and the directory of \f$ H \f$ is a parameter, the
 * `BasicRankSelect` of the default or `SelectDirectory` [see
 * `SelectDirectory.h`], which answers the two selects with no rank in about
 * 0.44 bits per item fewer (`SelectEliasFano`).
 *
 * Ferragina's book computes the rank of \f$ B \f$ by a binary search on
 * the select, in \f$ O( \log n ) \f$ time; the bucket found by
 * \f$ \mathrm{select}_0 \f$ makes it \f$ O( 1 + \log c ) \f$ beyond the
 * selects, \f$ c \f$ the items of the bucket of \f$ x \f$, the design of
 * the quasi-succinct indices of Vigna and of the sdarray of
 * Okanohara and Sadakane. \f$ H \f$ is written with the 1s for the items
 * and the 0s for the buckets, as in its chapter 11 (its chapter 15 swaps
 * them, which only swaps \f$ \mathrm{select}_0 \f$ and
 * \f$ \mathrm{select}_1 \f$). The representation ignores the regularities
 * of the sequence: the partitioned Elias-Fano of Ottaviano and Venturini
 * [see `PartitionedEliasFano.h`] splits it into chunks, each one coded at
 * its own best, and comes within a few percent of the interpolative code
 * [see `IntegerCodes.h`] keeping the random access.
 *
 * The contracts [see `Contract.h`]: the sequence is non-decreasing (an
 * audit) and below \f$ u \f$, and `access()` needs \f$ i < n \f$; the audit
 * of the construction is that `access()` gives back each item, and the
 * postcondition of `nextGEQ()` is that the items before the place are
 * \f$ < x \f$ and the one at it is not. The functions are defined in
 * `EliasFano.tpp`.
 *
 * \see P. Ferragina, Pearls of Algorithm Engineering, Cambridge University
 *      Press, 2023, chapters 11, Integer Coding, and 15, Compressed Data
 *      Structures, doi:10.1017/9781009128933
 * \see P. Elias, Efficient storage and retrieval by content and address of
 *      static files, Journal of the ACM 21(2), 246-260, 1974,
 *      doi:10.1145/321812.321820
 * \see R. M. Fano, On the number of bits required to implement an
 *      associative memory, Memorandum 61, Computation Structures Group,
 *      MIT, 1971
 * \see D. Okanohara, K. Sadakane, Practical entropy-compressed rank/select
 *      dictionary, Proc. 9th ALENEX, 60-70, 2007,
 *      doi:10.1137/1.9781611972870.6
 * \see S. Vigna, Quasi-succinct indices, Proc. 6th WSDM, 83-92, 2013,
 *      doi:10.1145/2433396.2433409
 * \see G. Ottaviano, R. Venturini, Partitioned Elias-Fano indexes, Proc.
 *      37th SIGIR, 273-282, 2014, doi:10.1145/2600428.2609615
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

#ifndef __ADS_EliasFano
 #define __ADS_EliasFano
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Wide.h"
#include "ADS/combinatorial/Bitwise.h"
#include "ADS/external/Persistence.h"
#include "ADS/succinct/BitVector.h"
#include "ADS/succinct/RankSelect.h"
#include "ADS/succinct/SelectDirectory.h"

#include <algorithm>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS BasicEliasFano --------------------------*/
/*--------------------------------------------------------------------------*/

/// \cond
namespace detail
{

/// the arithmetic of the items `U` of an Elias-Fano sequence: the words of
/// 64 bits and those of 128 [see `Word128`]
template< class U >
struct EfItem;

}  // end( namespace detail )
/// \endcond

/// a non-decreasing sequence of integers in the Elias-Fano representation,
/// the inventories of select of \f$ H \f$ built in the constructor if not
/// `Lazy` and at the first select of each value if `Lazy` [see
/// `RankSelect.h`], the items of the type `U`: `std::uint64_t`, or
/// `Word128` for a universe above \f$ 2^{64} \f$; the directory of
/// \f$ H \f$ of the type `H`, `BasicRankSelect< Lazy >`, or
/// `SelectDirectory` [see `SelectDirectory.h`], with the selects and no
/// rank, in about 0.44 bits per item fewer (since 0.2.0)
template< bool Lazy , class U = std::uint64_t ,
	  class H = BasicRankSelect< Lazy > >
class BasicEliasFano
{

 using Item = detail::EfItem< U >;

/*--------------------------------------------------------------------------*/
 public:
 /// the empty sequence
 BasicEliasFano( void ) = default;

 /// the sequence \f$ x \f$ in the universe \f$ [ 0 , x_{n-1} + 1 ) \f$
 /// \pre \f$ x \f$ is non-decreasing (an audit)
 /// \throws malformed_input if its last item is the largest of `U`, whose
 ///         universe does not fit in `U` (since 0.2.0)
 explicit BasicEliasFano( const std::vector< U > & x );

 /// the sequence \f$ x \f$ in the universe \f$ [ 0 , u ) \f$
 /// \pre \f$ x \f$ is non-decreasing (an audit)
 /// \throws malformed_input if an item is not below \f$ u \f$ (since
 ///         0.2.0)
 BasicEliasFano( const std::vector< U > & x , U u );

 /// the sequence of the braced list \f$ x \f$ in the universe
 /// \f$ [ 0 , x_{n-1} + 1 ) \f$, which a braced list picks before the
 /// vector and the span, so that `EliasFano( { 0 , 0 } , 1 )` names one
 /// constructor
 /// \pre as for a vector
 BasicEliasFano( std::initializer_list< U > x )
     : BasicEliasFano( std::span< const U >( x.begin() , x.size() ) ) { }

 /// the sequence of the braced list \f$ x \f$ in the universe
 /// \f$ [ 0 , u ) \f$
 /// \pre as for a vector
 BasicEliasFano( std::initializer_list< U > x , U u )
     : BasicEliasFano( std::span< const U >( x.begin() , x.size() ) , u ) { }

 /// the sequence \f$ x \f$ in the universe \f$ [ 0 , x_{n-1} + 1 ) \f$
 /// \pre as for a vector
 explicit BasicEliasFano( std::span< const U > x );

 /// the sequence \f$ x \f$ in the universe \f$ [ 0 , u ) \f$
 ///
 /// In pseudocode (chapter 11, Integer Coding, of Ferragina's book, beyond
 /// the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{build}( x , u ) \cr
 /// 2 & \quad \ell \gets \lceil \log_2( u / n ) \rceil\ \text{(0 if }
 ///     u \le n \text{)} \cr
 /// 3 & \quad H \gets n + \lfloor ( u - 1 ) / 2^\ell \rfloor + 1 \text{ bits }
 ///     \text{equal to 0};\ L \gets \text{an empty vector of bits} \cr
 /// 4 & \quad \textbf{for}\ i \gets 0\ \textbf{to}\ n - 1\ \textbf{do} \cr
 /// 5 & \qquad \mathrm{append}( L , x_i \bmod 2^\ell , \ell ) \cr
 /// 6 & \qquad H[ \lfloor x_i / 2^\ell \rfloor + i ] \gets 1 \cr
 /// 7 & \quad \text{build the directory of rank and select of } H
 /// \end{array}}
 /// \f]
 /// \pre \f$ x \f$ is non-decreasing (an audit)
 /// \throws malformed_input if an item is not below \f$ u \f$ (since
 ///         0.2.0)
 BasicEliasFano( std::span< const U > x , U u );

 /// the sequence of the items of \f$ [ \mathit{first} , \mathit{last} )
 /// \f$ in the universe \f$ [ 0 , u ) \f$, read twice (to count them, then
 /// to code them), with no copy
 /// \pre as for a vector
 template< std::forward_iterator I , std::sentinel_for< I > S >
  requires std::convertible_to< std::iter_reference_t< I > , U >
 ADS_LEVEL_TAG BasicEliasFano( I first , S last , U u );

 /// the sequence \f$ x \f$ in the universe \f$ [ 0 , u ) \f$, built on the
 /// threads of `ex`: the items cut into chunks of a multiple of 64 items,
 /// so that the low bits of a chunk fill whole words of \f$ L \f$, and the
 /// bits of \f$ H \f$ of a chunk written by its thread but for its first
 /// and its last word, which it may share with the chunks next to it and
 /// which are merged after the loop; then the directory of \f$ H \f$ by
 /// the parallel constructor of `BasicRankSelect` (Proposition 22.3 of the
 /// manual); the same sequence as the constructor above
 ///
 /// In pseudocode (beyond the book), \f$ q_i = \lfloor x_i / 2^\ell
 /// \rfloor + i \f$ the place of the 1 of \f$ x_i \f$ in \f$ H \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{build}( \mathit{ex} , x , u ) \cr
 /// 2 & \quad \ell , H , L \text{ as in } \mathrm{build}( x , u ) \cr
 /// 3 & \quad \textbf{for}\ c \gets 0\ \textbf{to}\ \lceil n / C \rceil
 ///     - 1\ \textbf{do in parallel}\quad \triangleright\ C = 2^{14} \cr
 /// 4 & \qquad \textbf{for}\ i \in [ c C , \min\{ n , ( c + 1 ) C \} )
 ///     \ \textbf{do} \cr
 /// 5 & \qquad\quad L[ i \ell .. ( i + 1 ) \ell - 1 ] \gets x_i \bmod
 ///     2^\ell \cr
 /// 6 & \qquad\quad \textbf{if}\ \text{the word of } q_i \text{ is the }
 ///     \text{first or the last of the chunk}\ \textbf{then}\ \text{set }
 ///     \text{the bit in the mask of that word} \cr
 /// 7 & \qquad\quad \textbf{else}\ H[ q_i ] \gets 1 \cr
 /// 8 & \quad \textbf{foreach}\ \text{chunk}\ \textbf{do}\ \text{OR its two}
 ///     \text{ masks into their words of } H \cr
 /// 9 & \quad \text{build the directory of } H \text{ on the threads of }
 ///     \mathit{ex}
 /// \end{array}}
 /// \f]
 /// \pre as for a vector
 template< Executor E >
 ADS_LEVEL_TAG BasicEliasFano( E & ex , std::span< const U > x , U u );

 /// the sequence \f$ x \f$ in the universe \f$ [ 0 , x_{n-1} + 1 ) \f$,
 /// built on the threads of `ex`
 /// \pre as for a vector
 template< Executor E >
 BasicEliasFano( E & ex , std::span< const U > x );

 /// the number of items, \f$ n \f$
 [[nodiscard]] std::size_t size( void ) const;

 /// whether there is no item
 [[nodiscard]] bool empty( void ) const;

 /// the bound \f$ u \f$ of the items
 [[nodiscard]] U universe( void ) const;

 /// the item \f$ i \f$
 ///
 /// In pseudocode (chapter 11, Integer Coding, of Ferragina's book, beyond
 /// the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{access}( i ) \cr
 /// 2 & \quad h \gets \mathrm{select}_1( H , i + 1 ) - i\quad
 ///     \triangleright\ \text{the bucket of } x_i \cr
 /// 3 & \quad \textbf{return}\ h \cdot 2^\ell + L[ i \ell .. ( i + 1 ) \ell
 ///     - 1 ]
 /// \end{array}}
 /// \f]
 /// \pre \f$ i < \f$ `size()`
 ADS_LEVEL_TAG [[nodiscard]] U access( std::size_t i ) const;

 /// the item \f$ i \f$, as `access()`
 /// \pre \f$ i < \f$ `size()`
 [[nodiscard]] U operator[]( std::size_t i ) const;

 /// the place of the first item \f$ \ge x \f$, `size()` if there is none,
 /// i.e., the number of items \f$ < x \f$
 ///
 /// In pseudocode (Vigna and Okanohara and Sadakane, beyond the book),
 /// \f$ \mathit{low}( i ) \f$ the low bits of the item \f$ i \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{nextGEQ}( x ) \cr
 /// 2 & \quad \textbf{if}\ n = 0\ \textbf{or}\ x \ge u\ \textbf{then return}
 ///     \ n \cr
 /// 3 & \quad h \gets \lfloor x / 2^\ell \rfloor;\ \mathit{pos} \gets 0
 ///     \ \text{if } h = 0 \text{, else } \mathrm{select}_0( H , h ) + 1 \cr
 /// 4 & \quad p \gets \mathit{pos} - h\quad \triangleright\ \text{the first }
 ///     \text{item of the bucket } h \cr
 /// 5 & \quad c \gets \text{the 1s of } H \text{ from } \mathit{pos}
 ///     \text{, by the trailing 1s of its word}\quad \triangleright
 ///     \ \text{the items of the bucket } h \cr
 /// 6 & \quad \textbf{while}\ c > 0\ \textbf{and}\ \mathit{low}( p )
 ///     < x \bmod 2^\ell\ \textbf{do}\ p \gets p + 1;\ c \gets c - 1
 ///     \quad \triangleright\ \text{past 8 items, a binary search} \cr
 /// 7 & \quad \textbf{return}\ p
 /// \end{array}}
 /// \f]
 /// \post the items before it are \f$ < x \f$, the one at it is
 ///       \f$ \ge x \f$
 ADS_LEVEL_TAG [[nodiscard]] std::size_t nextGEQ( U x ) const;


 /// whether \f$ x \f$ is an item, by `cursorGEQ()`
 [[nodiscard]] bool contains( U x ) const;

 /// the number of low bits of each item, \f$ \ell \f$
 [[nodiscard]] int lowWidth( void ) const;

 /// the low bits, \f$ L \f$
 [[nodiscard]] const BitVector & low( void ) const;

 /// the high bits, \f$ H \f$, with their directory
 [[nodiscard]] const H & high( void ) const;

 /// the bits of \f$ L \f$ and \f$ H \f$, without the directory of \f$ H \f$
 [[nodiscard]] std::size_t codeBits( void ) const;

 /// all the bits, with the directory of H
 [[nodiscard]] std::size_t sizeInBits( void ) const;

 /// the items, decoded in \f$ O( n ) \f$ time
 [[nodiscard]] std::vector< U > decode( void ) const;

/*------------------------------- THE CURSOR -------------------------------*/

 /// a cursor that reads the items forward from a place, one at a time: the
 /// next 1 of \f$ H \f$ found in the word that holds the current one, or in
 /// the words after it, so that \f$ n - i \f$ steps from the place
 /// \f$ i \f$ cost \f$ O( n - i + ( |H| - q_i ) / 64 ) \f$ time, with no
 /// select (Proposition 22.1 of the manual)
 class Cursor
 {
  public:
  /// a cursor of no sequence
  Cursor( void ) = default;

  /// whether it is on an item, i.e., not past the last one
  [[nodiscard]] bool valid( void ) const { return( f_i < f_e->f_n ); }

  /// the place of the item, `size()` past the last one
  [[nodiscard]] std::size_t index( void ) const { return( f_i ); }

  /// the item
  /// \pre `valid()`
  ADS_LEVEL_TAG [[nodiscard]] U value( void ) const {
   ADS_PRE( valid() );
   return( f_x );
   }

  /// on the next item
  ///
  /// In pseudocode (beyond the book), \f$ w \f$ the word of the 1 of the
  /// item \f$ i \f$ and \f$ b \f$ its bits after that 1:
  /// \f[
  /// \class{pseudocode}{\begin{array}{r@{\quad}l}
  /// 1 & \textbf{procedure}\ \mathrm{next}() \cr
  /// 2 & \quad i \gets i + 1;\ \textbf{if}\ i = n\ \textbf{then return}
  ///     \cr
  /// 3 & \quad \textbf{while}\ b = 0\ \textbf{do}\ w \gets w + 1;\ b \gets
  ///     H_w \cr
  /// 4 & \quad t \gets \text{the place of the lowest 1 of } b;\ b \gets b
  ///     \wedge ( b - 1 ) \cr
  /// 5 & \quad x \gets ( 64 w + t - i ) \cdot 2^\ell + L[ i \ell .. ( i + 1
  ///     ) \ell - 1 ]
  /// \end{array}}
  /// \f]
  /// \pre `valid()`
  ADS_LEVEL_TAG void next( void );

  /// the item, as `value()`
  /// \pre `valid()`
  [[nodiscard]] U operator*( void ) const { return( value() ); }

  /// on the next item, as `next()`
  /// \pre `valid()`
  Cursor & operator++( void ) {
   next();
   return( *this );
   }

  /// on the first item \f$ \ge x \f$ from the current one, past the last
  /// one if there is none, and nowhere else if the current one is
  /// \f$ \ge x \f$ or past the last one (since 0.2.0): the 0 that closes
  /// the bucket before that of \f$ x \f$ is looked for in the word of the
  /// current 1 and in the next one, and found by a select only farther,
  /// so that a stream of sorted probes costs no select per probe where
  /// they are dense
  ///
  /// In pseudocode (beyond the book), \f$ q \f$ the place of the current
  /// 1 in \f$ H \f$ and \f$ h_c = q - i \f$ its bucket:
  /// \f[
  /// \class{pseudocode}{\begin{array}{r@{\quad}l}
  /// 1 & \textbf{procedure}\ \mathrm{advance\_to}( x ) \cr
  /// 2 & \quad \textbf{if}\ i = n\ \textbf{or}\ x_i \ge x\ \textbf{then}
  ///     \ \textbf{return} \cr
  /// 3 & \quad h \gets \lfloor x / 2^\ell \rfloor \cr
  /// 4 & \quad \textbf{if}\ h = h_c\ \textbf{then}\ \mathit{pos} \gets
  ///     q + 1 \cr
  /// 5 & \quad \textbf{else}\ \mathit{pos} \gets 1 + \text{the }
  ///     ( h - h_c ) \text{-th 0 of } H \text{ after } q \text{, in two}
  ///     \text{ words, else } \mathrm{select}_0( H , h ) \cr
  /// 6 & \quad i \gets \mathit{pos} - h \text{, then as lines 5-6 of }
  ///     \mathrm{nextGEQ}
  /// \end{array}}
  /// \f]
  ADS_LEVEL_TAG void advance_to( U x );

  private:
  /// on the item \f$ i \f$ of \f$ e \f$, or past the last one
  Cursor( const BasicEliasFano * e , std::size_t i );

  /// on the item \f$ i < n \f$ of \f$ e \f$, whose 1 is at the place
  /// \f$ q \f$ of \f$ H \f$
  Cursor( const BasicEliasFano * e , std::size_t i , std::size_t q );

  /// on the item \f$ i < n \f$, whose 1 is at the place \f$ q \f$
  void place( std::size_t i , std::size_t q );

  const BasicEliasFano * f_e = nullptr;  ///< the sequence
  std::size_t f_i = 0;                   ///< the place
  std::size_t f_w = 0;                   ///< the word of its 1 in H
  Word f_b = 0;                          ///< the bits of it after the 1
  U f_x{};                               ///< the item

  friend class BasicEliasFano;
  };

 /// the cursor on the item \f$ i \f$ (past the last one if \f$ i = n \f$),
 /// placed by one select
 /// \pre \f$ i \le \f$ `size()`
 ADS_LEVEL_TAG [[nodiscard]] Cursor cursor( std::size_t i = 0 ) const;

 /// the cursor on the first item \f$ \ge x \f$, past the last one if there
 /// is none: the place of `nextGEQ()` and its item by the same search, with
 /// no select for the item (since 0.2.0)
 /// \post the items before it are \f$ < x \f$, the one at it is
 ///       \f$ \ge x \f$
 ADS_LEVEL_TAG [[nodiscard]] Cursor cursorGEQ( U x ) const;

/*------------------------------- THE BUILDER ------------------------------*/

 /// the builder of a sequence of \f$ n \f$ items in \f$ [ 0 , u ) \f$
 /// from a sorted stream, one item at a time with no copy of the stream,
 /// the same sequence as the constructor from the items (since 0.2.0)
 class Builder
 {
  public:
  /// the builder of \f$ n \f$ items below \f$ u \f$
  /// \throws malformed_input if \f$ n > 0 \f$ and \f$ u = 0 \f$
  Builder( std::size_t n , U u );

  /// the items pushed so far
  [[nodiscard]] std::size_t size( void ) const { return( f_i ); }

  /// the item \f$ x \f$ after those pushed
  /// \pre fewer than \f$ n \f$ items pushed, \f$ x \f$ not below the last
  ///      one
  /// \throws malformed_input if \f$ x \f$ is not below \f$ u \f$
  ADS_LEVEL_TAG void push( U x );

  /// the sequence, and the builder empty
  /// \pre \f$ n \f$ items pushed
  ADS_LEVEL_TAG [[nodiscard]] BasicEliasFano finish( void ) &&;

  private:
  std::size_t f_n = 0;  ///< the items
  U f_u{};              ///< the universe
  int f_l = 0;          ///< the low bits of an item
  BitVector f_L , f_H;   ///< the bits of L and of H
  std::size_t f_i = 0;  ///< the items pushed
  U f_last{};           ///< the last one
  };

/*----------------------------- THE PERSISTENCE ----------------------------*/

 /// the name of the structure in a file [see `Persistence.h`]
 static constexpr std::string_view persistName =
   std::is_same_v< H , SelectDirectory >
     ? "SelectEliasFano"
     : ( Lazy ? "LazyEliasFano" : "EliasFano" );

 /// the members written to, or read from, the archive \f$ a \f$ [see
 /// `Persistence.h`], for the items of 64 bits
 template< class A >
  requires std::same_as< U , std::uint64_t >
 void persist( A & a );

 /// whether the items meet the invariants that the queries need, the
 /// items sorted and below the universe, with the audit of \f$ H \f$, in
 /// \f$ O( n ) \f$ time, the audit of a file not trusted [see
 /// `persistAudit()` of `Persistence.h`]
 [[nodiscard]] bool persistAudit( void ) const;

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 /// the type of an item
 using value_type = U;
 /// the type of a size
 using size_type = std::size_t;
 /// the type of the distance of two places
 using difference_type = std::ptrdiff_t;
 /// an item, returned by value
 using reference = U;
 /// an item, returned by value
 using const_reference = U;
 /// the constant iterator, random access
 using const_iterator = SubscriptIterator< BasicEliasFano , U >;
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
 /// the bucket of x, x >> ell
 [[nodiscard]] std::uint64_t bucket( U x ) const;

 /// the low bits of the item i
 [[nodiscard]] U lowOf( std::size_t i ) const;

 /// the place of the first item >= x and that of its 1 in H (if Place),
 /// n if there is none
 struct Found
 {
  std::size_t i = 0;  ///< the place of the item
  std::size_t q = 0;  ///< the place of its 1 in H
  };

 /// from the item i, whose 1 is at the place q of H, the first one of
 /// the bucket h, or 0 if the bucket is empty, with low bits >= xl, and,
 /// if Place, the place of its 1 in H
 template< bool Place >
 [[nodiscard]] Found inBucket( std::size_t i , std::size_t q ,
			       std::uint64_t h ,
			       U xl ) const;

 /// the first item >= x, as nextGEQ()
 template< bool Place >
 [[nodiscard]] Found geq( U x ) const;

 /// n, u and ell set, and H of the right size, for n items below u
 [[nodiscard]] BitVector shape( std::size_t n , U u );

 std::size_t f_n = 0;
 U f_u{};
 int f_l = 0;      ///< the low bits of an item
 BitVector f_low;  ///< L
 H f_high;         ///< H

 };  // end( class BasicEliasFano )

/// Elias-Fano with the inventories of \f$ H \f$ built in the constructor,
/// the fastest `access()` and `nextGEQ()`
using EliasFano = BasicEliasFano< false >;

/// Elias-Fano with the inventories of \f$ H \f$ built at the first query
/// that needs them, the fastest construction
using LazyEliasFano = BasicEliasFano< true >;

/// Elias-Fano of the items of 128 bits [see `Word128`], for a universe
/// above \f$ 2^{64} \f$: \f$ H \f$ as for 64 bits, since its buckets are
/// fewer than \f$ n \f$, and the low bits of an item, \f$ \ell \le 128
/// \f$ of them, in one or two fields of \f$ L \f$
using WideEliasFano = BasicEliasFano< false , Word128 >;

/// Elias-Fano with the directory of \f$ H \f$ of `SelectDirectory`, the
/// selects and no rank, about 0.44 bits per item fewer than `EliasFano`
/// at about the same instructions per query (since 0.2.0)
using SelectEliasFano =
  BasicEliasFano< false , std::uint64_t , SelectDirectory >;

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/succinct/impl/EliasFano.tpp"

/*--------------------------------------------------------------------------*/

#endif /* EliasFano.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File EliasFano.h --------------------------*/
/*--------------------------------------------------------------------------*/
