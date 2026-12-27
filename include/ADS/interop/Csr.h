/*--------------------------------------------------------------------------*/
/*------------------------------- File Csr.h -------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The compressed rows of a `StaticGraph` handed to a library that takes
 * them as plain arrays, and the partition that a partitioner of graphs
 * gives back, beyond the book: what the adapters of METIS, KaHIP and
 * GraphBLAS share, which includes no library.
 *
 * - `CsrInput< X , Y >` holds the offsets and the heads of a graph as
 *   arrays of the index type X, and its weights as an array of Y: a pointer
 *   into the graph itself when the types and the layout agree, i.e., X is
 *   `int` and the graph satisfies `CsrArrays` (a `StaticGraph` of the
 *   separate layout or an `ArrayGraph`), and Y is its type of the weights;
 *   a copy of \f$ n + 1 \f$ offsets, \f$ a \f$ heads or \f$ a \f$ weights
 *   otherwise, for \f$ a \f$ arcs, made in \f$ O( n + a ) \f$ time. Hence
 *   an unweighted graph of the separate layout reaches METIS (with
 *   `idx_t` of 32 bits) and KaHIP with no copy, a weighted one too if its
 *   weights are of the index type, and an interleaved graph, whose heads
 *   and weights alternate in one array, is copied. `copied()` tells which
 *   arrays were copied. A weight copied into an integral Y must be one of
 *   its values, an integer in its range, and is not truncated (since
 *   0.2.0). `merge()` makes one arc of the arcs of a row with the same
 *   head, of the sum of their weights (their number, if there are no
 *   weights), for the libraries that forbid parallel arcs (since 0.2.0).
 * - `Partition` is the part of each node and the weight of the edges cut;
 *   `order()` is the permutation that numbers the nodes part by part, which
 *   `StaticGraph::relabel()` applies, so that the nodes of each part become
 *   consecutive in the rows (an order of locality for the parallel
 *   algorithms, and the blocks of the processes of the distributed layer).
 *
 * The contracts [see `Contract.h`]: the graph outlives a `CsrInput` and is
 * not changed while it lives; the parts are in \f$ [ 0 , k ) \f$. The
 * functions are defined in this file.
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

#ifndef __ADS_interop_Csr
 #define __ADS_interop_Csr
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/graph/StaticGraph.h"

#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*----------------------------- CLASS CsrInput -----------------------------*/
/*--------------------------------------------------------------------------*/

/// \cond
namespace detail
{

/// whether the number \f$ w \f$ is a value of the integral Y, i.e., an
/// integer in its range; true for a Y that is not integral
template< class Y , class W >
[[nodiscard]] constexpr bool exactIn( W w )
{
 if constexpr( ! std::is_integral_v< Y > )
  return( true );
 else if constexpr( std::is_integral_v< W > )
  return( std::in_range< Y >( w ) );
 else {
  // the ends of the range of Y are powers of 2, exact in W
  constexpr W lo = W( std::numeric_limits< Y >::min() );
  constexpr W hi =
    W( 2 ) * W( std::numeric_limits< Y >::max() / 2 + 1 );  // max + 1
  return( ( w >= lo ) && ( w < hi ) && ( W( Y( w ) ) == w ) );
  }
 }

}  // end( namespace detail )
/// \endcond

/// the offsets and the heads of a graph as arrays of X, and its weights as
/// an array of Y, in place where the layouts agree and copied otherwise
template< class X , class Y = X >
class CsrInput
{
 public:
 /// which arrays were copied
 struct Copies
 {
  bool offsets = false;  ///< the offsets
  bool heads = false;    ///< the heads
  bool weights = false;  ///< the weights
  bool merged = false;   ///< whether `merge()` merged parallel arcs
  };

 /// the arrays of \f$ g \f$, with its weights if `weights` and if the
 /// graph is weighted; \f$ g \f$ must outlive the input and not change
 /// \pre a weight copied into an integral Y is one of its values
 template< class G >
 ADS_LEVEL_TAG explicit CsrInput( const G & g , bool weights = true )
     : f_n( std::size_t( g.n() ) ) {
  const std::size_t n = f_n , a = std::size_t( g.arcs() );
  if constexpr( std::is_same_v< X , int > )
   f_off = g.offsets();
  else {
   f_offCopy.assign( g.offsets() , g.offsets() + n + 1 );
   f_off = f_offCopy.data();
   f_copies.offsets = true;
   }
  if constexpr( std::is_same_v< X , int > && CsrArrays< G > )
   f_head = g.heads();
  else {
   const auto h = g.arcHeads();
   f_headCopy.resize( a );
   for( std::size_t k = 0 ; k < a ; ++k )
    f_headCopy[ k ] = X( h[ std::ptrdiff_t( k ) ] );
   f_head = f_headCopy.data();
   f_copies.heads = true;
   }
  if constexpr( G::weighted ) {
   if( ! weights )
    return;
   using W = typename G::Weight;
   if constexpr( std::is_same_v< Y , W > && CsrArrays< G > )
    f_w = g.weightData();
   else {
    const auto w = g.arcWeights();
    f_wCopy.resize( a );
    for( std::size_t k = 0 ; k < a ; ++k ) {
     const W x = w[ std::ptrdiff_t( k ) ];
     ADS_PRE( detail::exactIn< Y >( x ) );
     f_wCopy[ k ] = Y( x );
     }
    f_w = f_wCopy.data();
    f_copies.weights = true;
    }
   }
  }

 CsrInput( const CsrInput & ) = delete;
 CsrInput & operator=( const CsrInput & ) = delete;

 /// the \f$ n + 1 \f$ offsets of the rows
 [[nodiscard]] const X * offsets( void ) const { return( f_off ); }
 /// the heads of the arcs, row by row
 [[nodiscard]] const X * heads( void ) const { return( f_head ); }
 /// the weights of the arcs in the places of the heads, null if the graph
 /// is unweighted or they were not asked
 [[nodiscard]] const Y * weights( void ) const { return( f_w ); }
 /// which arrays were copied
 [[nodiscard]] const Copies & copied( void ) const { return( f_copies ); }

 /// whether a row has two arcs with the same head, parallel arcs (or two
 /// loops), in \f$ O( n + a ) \f$ time (since 0.2.0)
 [[nodiscard]] bool parallel( void ) const {
  std::vector< std::size_t > last( f_n , f_n );  // the row that saw it
  for( std::size_t u = 0 ; u < f_n ; ++u )
   for( auto k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k ) {
    std::size_t & r = last[ std::size_t( f_head[ k ] ) ];
    if( r == u )
     return( true );
    r = u;
    }
  return( false );
  }

 /// the arcs of each row with the same head made one arc, at the place of
 /// the first of them, whose weight is the sum of theirs, or their number if
 /// the input has no weights (which it then has), for the libraries that
 /// forbid parallel arcs (METIS, KaHIP); the three arrays are copied if
 /// some arcs are merged, in \f$ O( n + a ) \f$ time, and nothing changes
 /// otherwise; whether some were (since 0.2.0)
 /// \pre the sums of the weights are values of Y
 bool merge( void ) {
  if( ! parallel() )
   return( false );
  std::vector< X > off( f_n + 1 , X( 0 ) ) , head;
  std::vector< Y > w;
  const std::size_t a = std::size_t( f_off[ f_n ] );
  head.reserve( a );
  w.reserve( a );
  std::vector< std::size_t > at( f_n , a );     // the place of a head in u
  std::vector< std::size_t > row( f_n , f_n );  // the row of at[ v ]
  for( std::size_t u = 0 ; u < f_n ; ++u ) {
   for( auto k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k ) {
    const std::size_t v = std::size_t( f_head[ k ] );
    const Y x = f_w ? f_w[ k ] : Y( 1 );
    if( row[ v ] == u )
     w[ at[ v ] ] += x;
    else {
     row[ v ] = u;
     at[ v ] = head.size();
     head.push_back( f_head[ k ] );
     w.push_back( x );
     }
    }
   off[ u + 1 ] = X( head.size() );
   }
  f_offCopy = std::move( off );
  f_headCopy = std::move( head );
  f_wCopy = std::move( w );
  f_off = f_offCopy.data();
  f_head = f_headCopy.data();
  f_w = f_wCopy.data();
  f_copies = Copies{ true , true , true , true };
  return( true );
  }

 private:
 std::size_t f_n = 0;          ///< the nodes
 const X * f_off = nullptr;    ///< the offsets
 const X * f_head = nullptr;   ///< the heads
 const Y * f_w = nullptr;      ///< the weights
 std::vector< X > f_offCopy;   ///< the offsets, if copied
 std::vector< X > f_headCopy;  ///< the heads, if copied
 std::vector< Y > f_wCopy;     ///< the weights, if copied
 Copies f_copies;              ///< which were copied
 };  // end( class CsrInput )

/*--------------------------------------------------------------------------*/
/*---------------------------- STRUCT Partition ----------------------------*/
/*--------------------------------------------------------------------------*/

/// a partition of the nodes of a graph into \f$ k \f$ parts
struct Partition
{
 std::vector< int > part;  ///< the part of each node, in \f$ [ 0 , k ) \f$
 long long cut = 0;        ///< the weight of the edges between two parts
 int k = 0;                ///< the number of the parts

 /// the name of each node when the nodes are numbered part by part, in
 /// the order of their names within a part: a permutation for
 /// `StaticGraph::relabel()`, in \f$ O( n + k ) \f$ time
 ADS_LEVEL_TAG [[nodiscard]] std::vector< int > order( void ) const {
  std::vector< int > start( std::size_t( k ) + 1 , 0 );
  for( const int p : part ) {
   ADS_PRE( ( p >= 0 ) && ( p < k ) );
   ++start[ std::size_t( p ) + 1 ];
   }
  for( std::size_t q = 1 ; q < start.size() ; ++q )
   start[ q ] += start[ q - 1 ];
  std::vector< int > p( part.size() );
  for( std::size_t u = 0 ; u < part.size() ; ++u )
   p[ u ] = start[ std::size_t( part[ u ] ) ]++;
  return( p );
  }

 /// the number of the nodes of each part
 [[nodiscard]] std::vector< int > sizes( void ) const {
  std::vector< int > s( std::size_t( k ) , 0 );
  for( const int p : part )
   ++s[ std::size_t( p ) ];
  return( s );
  }
 };  // end( struct Partition )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* Csr.h included */

/*--------------------------------------------------------------------------*/
/*----------------------------- End File Csr.h -----------------------------*/
/*--------------------------------------------------------------------------*/
