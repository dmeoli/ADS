/*--------------------------------------------------------------------------*/
/*--------------------- File AllPairsShortestPaths.tpp ---------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The shortest paths between all the pairs of AllPairsShortestPaths.h
 * [see AllPairsShortestPaths.h], with their contracts.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{

/// no d[ u ][ k ] + d[ k ][ v ] is below d[ u ][ v ], on finite entries
template< class D >
bool triangleClosed( const AllPairs< D > & R )
{
 const D INF = infinity< D >();
 const int n = int( R.d.size() );
 for( int k = 0 ; k < n ; ++k )
  for( int u = 0 ; u < n ; ++u )
   if( R.d[ u ][ k ] != INF )
    for( int v = 0 ; v < n ; ++v )
     if( ( R.d[ k ][ v ] != INF ) &&
	 ( R.d[ u ][ k ] + R.d[ k ][ v ] < R.d[ u ][ v ] ) )
      return( false );
 return( true );
 }

/// the distances of floydWarshall() without negative cycles, checked on the
/// edges of g themselves and not on a matrix built from them: for each
/// source u, d[ u ][ u ] = 0, no edge ( x , v ) of any copy leaves
/// d[ u ][ x ] + w below d[ u ][ v ], and every finite d[ u ][ v ], v != u,
/// is d[ u ][ p ] + w( p , v ) for an edge from p = p[ u ][ v ] to v, the
/// predecessors leading back to u; these are the conditions of Bellman on
/// each row, which hold for the distances and for nothing else
template< Graph G >
bool allPairsOk( const G & g , const AllPairs< typename G::Weight > & R )
{
 using D = typename G::Weight;
 const D INF = infinity< D >();
 const int n = g.bound();
 std::vector< char > tight( n ) , state( n );
 for( int u : g.V() ) {
  const auto & d = R.d[ u ];
  const auto & p = R.p[ u ];
  if( ( d[ u ] != D( 0 ) ) || ( p[ u ] != NIL ) )
   return( false );
  std::fill( tight.begin() , tight.end() , 0 );
  bool ok = true;
  for( int x : g.V() )
   g.forEachEdge( x , [ & ]( int v , const D & w ) {
    if( d[ x ] == INF )
     return;
    if( d[ x ] + w < d[ v ] )
     ok = false;  // an edge left to relax
    else if( ( v != u ) && ( p[ v ] == x ) && ( d[ x ] + w == d[ v ] ) )
     tight[ v ] = 1;
    } );
  if( ! ok )
   return( false );
  // each finite node reached from u along its predecessors: state 1 on
  // the chain being followed, 2 once it is known to lead to u
  std::fill( state.begin() , state.end() , 0 );
  state[ u ] = 2;
  for( int v : g.V() ) {
   if( d[ v ] == INF ) {
    if( p[ v ] != NIL )
     return( false );
    continue;
    }
   if( ( v != u ) && ! tight[ v ] )
    return( false );
   int x = v;
   while( state[ x ] == 0 ) {
    state[ x ] = 1;
    x = p[ x ];
    if( ( x < 0 ) || ( x >= n ) )
     return( false );
    }
   if( state[ x ] == 1 )
    return( false );  // a cycle of predecessors
   for( x = v ; state[ x ] == 1 ; x = p[ x ] )
    state[ x ] = 2;
   }
  }
 return( true );
 }

}  // end( namespace detail )

template< Graph G >
AllPairs< typename G::Weight > floydWarshall( const G & g )
{
 using D = typename G::Weight;
 const D INF = infinity< D >();
 const int n = g.bound();
 AllPairs< D > R;
 R.d.assign( n , std::vector< D >( n , INF ) );
 R.p.assign( n , std::vector< int >( n , NIL ) );
 for( int u : g.V() ) {
  R.d[ u ][ u ] = D( 0 );
  g.forEachEdge( u , [ & ]( int v , const D & w ) {
   if( w < R.d[ u ][ v ] ) {  // the lightest of the parallel edges, and a
    R.d[ u ][ v ] = w;        // loop only if negative
    R.p[ u ][ v ] = u;
    }
   } );
  if( R.d[ u ][ u ] < D( 0 ) )
   R.negativeCycle = true;
  }
 // the rounds stop at the first that closes a negative cycle: before it
 // every entry is the cost of a path, and in it the sum of two, while
 // after it the entries can fall exponentially in n and overflow D
 for( int k = 0 ; ( k < n ) && ! R.negativeCycle ; ++k ) {
  const D * const dk = R.d[ k ].data();
  const int * const pk = R.p[ k ].data();
  for( int u = 0 ; u < n ; ++u ) {
   const D duk = R.d[ u ][ k ];
   if( duk == INF )
    continue;
   // the row of u written at every place, with no jump, so that the loop
   // vectorizes; the row of k does not change in the round, since
   // d[ k ][ k ] = 0 before the first negative cycle
   D * const du = R.d[ u ].data();
   int * const pu = R.p[ u ].data();
   for( int v = 0 ; v < n ; ++v ) {
    const D x = dk[ v ];
    const D nd = x != INF ? duk + x : INF;
    const bool take = nd < du[ v ];
    du[ v ] = take ? nd : du[ v ];
    pu[ v ] = take ? pk[ v ] : pu[ v ];
    }
   }
  for( int u = 0 ; u < n ; ++u )
   if( R.d[ u ][ u ] < D( 0 ) )
    R.negativeCycle = true;
  }
 ADS_AUDIT( R.negativeCycle || detail::allPairsOk( g , R ) );
 return( R );
 }

template< class D >
void addEdge( AllPairs< D > & R , int a , int b , const D & w )
{
 const D INF = infinity< D >();
 const int n = int( R.d.size() );
 ADS_PRE( ( a >= 0 ) && ( a < n ) && ( b >= 0 ) && ( b < n ) && ( a != b ) );
 ADS_PRE( ( R.d[ b ][ a ] == INF ) || ! ( w + R.d[ b ][ a ] < D( 0 ) ) );
 if( w >= R.d[ a ][ b ] )
  return;
 // in place, with no copy of the matrices: d[ u ][ a ] falls only by a
 // path through ( a , b ) back to a, and d[ b ][ v ] only by one from b
 // through ( a , b ), both a cycle of cost w + d[ b ][ a ] >= 0, so that
 // the row of b and the column of a, read below, do not change
 const D * const db = R.d[ b ].data();
 const int * const pb = R.p[ b ].data();
 for( int u = 0 ; u < n ; ++u ) {
  if( u == b )
   continue;  // d[ b ][ a ] + w + d[ b ][ v ] >= d[ b ][ v ]
  if( ( u != a ) && ( R.d[ u ][ a ] == INF ) )
   continue;
  const D du = u == a ? D( 0 ) : R.d[ u ][ a ];
  D * const ru = R.d[ u ].data();
  int * const qu = R.p[ u ].data();
  for( int v = 0 ; v < n ; ++v ) {
   if( ( v != b ) && ( db[ v ] == INF ) )
    continue;
   const D dv = v == b ? D( 0 ) : db[ v ];
   if( du + w + dv < ru[ v ] ) {
    ru[ v ] = du + w + dv;
    qu[ v ] = v == b ? a : pb[ v ];
    }
   }
  }
 ADS_POST( ! ( w < R.d[ a ][ b ] ) );
 ADS_AUDIT( detail::triangleClosed( R ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------- End File AllPairsShortestPaths.tpp -------------------*/
/*--------------------------------------------------------------------------*/
