/*--------------------------------------------------------------------------*/
/*------------------------ File fastbcc_authors.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * FAST-BCC of ucrparlay/FAST-BCC behind the functions of
 * FastBccCompetitor.h, compiled alone with the headers of that repository
 * (src/ and parlaylib/include/, its submodule) and the flags of its
 * makefile (C++17, -O3 -mcx16 -march=native, -pthread). Its headers put
 * everything in the global namespace, with `using namespace std` and
 * `using namespace parlay`, and define functions that are not inline:
 * they are included inside the namespace fastbcc_authors::impl, after the
 * headers of the system and of ParlayLib that they include (which their
 * guards then leave out), and ParlayLib itself is renamed fastbcc_parlay,
 * so that neither its scheduler nor its templates are those of the
 * ParlayLib of the other cells of bench/parallel.cpp.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/

#include "FastBccCompetitor.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <queue>
#include <tuple>
#include <unordered_set>
#include <vector>

#define parlay fastbcc_parlay

#include "parlay/monoid.h"
#include "parlay/parallel.h"
#include "parlay/primitives.h"
#include "parlay/random.h"
#include "parlay/sequence.h"
#include "parlay/utilities.h"

namespace fastbcc_authors::impl
{

#include "BCC.h"

}  // end( namespace fastbcc_authors::impl )

#undef parlay

namespace fastbcc_authors
{

/// the graph, the solver of the last run and the labels it gave
struct Run
{
 impl::Graph G;
 std::optional< impl::BCC > s;
 fastbcc_parlay::sequence< impl::NodeId > label;
 };

void * make( int n , const int * off , const int * adj )
{
 auto * r = new Run;
 r->G.n = std::size_t( n );
 r->G.m = std::size_t( off[ n ] );
 r->G.symmetric = true;
 r->G.offset = fastbcc_parlay::sequence< impl::EdgeId >( r->G.n + 1 );
 for( std::size_t u = 0 ; u <= r->G.n ; ++u )
  r->G.offset[ u ] = impl::EdgeId( off[ u ] );
 r->G.E = fastbcc_parlay::sequence< impl::NodeId >( r->G.m );
 for( std::size_t k = 0 ; k < r->G.m ; ++k )
  r->G.E[ k ] = impl::NodeId( adj[ k ] );
 return( r );
 }

void destroy( void * g )
{
 delete static_cast< Run * >( g );
 }

void run( void * g )
{
 auto & r = *static_cast< Run * >( g );
 r.s.emplace( r.G );
 r.label = r.s->biconnectivity();
 }

void clear( void * g )
{
 auto & r = *static_cast< Run * >( g );
 r.label.clear();
 r.s.reset();
 }

std::size_t blocks( const void * g )
{
 const auto & r = *static_cast< const Run * >( g );
 if( ! r.s || ( r.label.size() != r.G.n ) )
  return( 0 );
 std::vector< impl::NodeId > L( r.label.begin() , r.label.end() );
 std::sort( L.begin() , L.end() );
 const std::size_t d =
   std::size_t( std::unique( L.begin() , L.end() ) - L.begin() );
 std::size_t roots = 0;
 for( std::size_t v = 0 ; v < r.G.n ; ++v )
  roots += r.s->parent[ v ] == impl::NodeId( v );
 return( d - roots );
 }

std::size_t cutNodes( const void * g )
{
 const auto & r = *static_cast< const Run * >( g );
 if( ! r.s || ( r.label.size() != r.G.n ) )
  return( 0 );
 const auto & P = r.s->parent;
 const auto & L = r.label;
 constexpr impl::NodeId none = std::numeric_limits< impl::NodeId >::max();
 std::vector< char > cut( r.G.n , 0 );
 std::vector< impl::NodeId > seen( r.G.n , none );  // a label of a root
 for( std::size_t v = 0 ; v < r.G.n ; ++v ) {
  const impl::NodeId p = P[ v ];
  if( ( p == impl::NodeId( v ) ) || ( L[ p ] == L[ v ] ) )
   continue;
  if( P[ p ] != p )
   cut[ p ] = 1;
  else if( seen[ p ] == none )
   seen[ p ] = L[ v ];
  else if( seen[ p ] != L[ v ] )
   cut[ p ] = 1;
  }
 return( std::size_t( std::count( cut.begin() , cut.end() , 1 ) ) );
 }

}  // end( namespace fastbcc_authors )

/*--------------------------------------------------------------------------*/
/*---------------------- End File fastbcc_authors.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
