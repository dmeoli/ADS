/*--------------------------------------------------------------------------*/
/*------------------------- File ShortestPaths.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The shortest paths of ShortestPaths.h [see ShortestPaths.h], with their
 * contracts.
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

/*--------------------------------------------------------------------------*/
/*------------------------------ PROTOTYPE ---------------------------------*/
/*--------------------------------------------------------------------------*/

template< Graph G , class S >
 requires PrototypeFrontier< S , typename G::Weight >
ShortestPathTree< typename G::Weight >
shortestPaths( const G & g , int r , S & frontier , FrontierCounts * c )
{
 if( c ) {
  *c = FrontierCounts();
  return( shortestPaths( g , r , frontier , *c ) );
  }
 NoCounts none;
 return( shortestPaths( g , r , frontier , none ) );
 }

template< Graph G , class S , FrontierCounters K >
 requires PrototypeFrontier< S , typename G::Weight >
ShortestPathTree< typename G::Weight >
shortestPaths( const G & g , int r , S & frontier , K & counts )
{
 constexpr bool fifo = requires { requires S::fifo; };
 ADS_PRE( g.hasNode( r ) && frontier.empty() );
 ADS_AUDIT( detail::orderedWeights( g ) );  // no NaN
 using D = typename G::Weight;
 const D INF = infinity< D >();
 const int n = g.bound();
 ShortestPathTree< D > R;
 R.d.assign( n , INF );
 R.T.assign( n , NIL );
 std::vector< bool > b( n , false );
 std::vector< int > count( fifo ? n : 0 , 0 );
 // with the other frontiers the edges of the walk that gave each distance:
 // n of them repeat a node x, whose distance fell along the walk from x
 // to x, a cycle of negative cost; without one every walk is a path
 std::vector< int > len( fifo ? 0 : n , 0 );
 bool cycle = false;
 K k = counts;  // in a local, not behind the closure

 R.d[ r ] = D( 0 );
 b[ r ] = true;
 frontier.add( r , D( 0 ) , true );  // (1)
 ++k.adds;
 while( ! frontier.empty() ) {
  const int u = frontier.extract();  // (2)
  ++k.extracts;
  b[ u ] = false;
  R.order.push_back( u );
  if constexpr( fifo )
   if( ++count[ u ] > n ) {
    // a node is extracted at most n times by a queue, unless there is a
    // negative cycle; the other frontiers have no such bound, and count
    // the edges of the walks instead
    R.negativeCycle = true;
    counts = k;
    return( R );
    }
  g.forEachEdge( u , [ & ]( int v , const D & w ) {
   ++k.edges;
   const D nd = R.d[ u ] + w;
   if( nd < R.d[ v ] ) {
    const bool first = ( R.d[ v ] == INF );
    R.d[ v ] = nd;
    R.T[ v ] = u;
    if constexpr( ! fifo )
     if( ( len[ v ] = len[ u ] + 1 ) >= n )
      cycle = true;
    if( ! b[ v ] ) {
     frontier.add( v , nd , first );  // (3)
     ++k.adds;
     b[ v ] = true;
     }
    else {
     frontier.update( v , nd );  // (4)
     ++k.decreases;
     }
    }
   } );
  if constexpr( ! fifo )
   if( cycle ) {
    R.negativeCycle = true;
    counts = k;
    return( R );
    }
  }
 counts = k;
 ADS_AUDIT( isShortestPathTree( g , r , R ) );
 return( R );
 }

template< Graph G >
ShortestPathTree< typename G::Weight > shortestPaths( const G & g , int r ,
						      Frontier how )
{
 ADS_PRE( g.hasNode( r ) );
 using D = typename G::Weight;
 const int n = g.bound();
 switch( how ) {
  case( Frontier::LIST ): {
   ListPriorityQueue< int , D , false > Q;
   PriorityFrontier S( Q , n );
   return( shortestPaths( g , r , S ) );
   }
  case( Frontier::HEAP ): {
   HeapPriorityQueue< int , D > Q( std::max( n , 1 ) );
   PriorityFrontier S( Q , n );
   return( shortestPaths( g , r , S ) );
   }
  case( Frontier::FIBONACCI ): {
   FibonacciHeapPriorityQueue< int , D > Q;
   PriorityFrontier S( Q , n );
   return( shortestPaths( g , r , S ) );
   }
  case( Frontier::QUEUE ): {
   ArrayQueue< int > Q( std::max( n , 1 ) );
   QueueFrontier S( Q );
   return( shortestPaths( g , r , S ) );
   }
  case( Frontier::STACK ): {
   ArrayStack< int > Q( std::max( n , 1 ) );
   StackFrontier S( Q );
   return( shortestPaths( g , r , S ) );
   }
  default: {
   Dequeue< int > Q;
   DequeFrontier S( Q );
   return( shortestPaths( g , r , S ) );
   }
  }
 }

namespace detail
{

/// Dijkstra's algorithm from r into R, the order of the extractions kept if
/// `order`: with `radix`, for an unsigned D, on the radix heap of the keys,
/// each node pushed again when its distance falls and its stale copies
/// skipped by their keys, and otherwise on `IndexedDaryHeap< D , 4 >`, whose
/// positions tell whether a node is in S, with the same operations as the
/// prototype on it; false, R left incomplete, at the first negative weight
template< Graph G >
bool dijkstraRun( const G & g , int r , bool order ,
		  [[maybe_unused]] bool radix ,
		  ShortestPathTree< typename G::Weight > & R )
{
 using D = typename G::Weight;
 const int n = g.bound();
 R.d.assign( n , infinity< D >() );
 R.T.assign( n , NIL );
 R.d[ r ] = D( 0 );
 D * const d = R.d.data();
 int * const T = R.T.data();
 if constexpr( std::unsigned_integral< D > && ! std::same_as< D , bool > )
  if( radix ) {
   RadixHeap< int , D > Q;
   Q.push( r , D( 0 ) );
   while( ! Q.empty() ) {
    const D du = Q.topKey();
    const int u = Q.pop();
    if( du != d[ u ] )
     continue;  // a stale copy: u left S with a smaller key
    if( order )
     R.order.push_back( u );
    g.forEachEdge( u , [ & ]( int v , const D & w ) {
     const D nd = du + w;
     if( nd < d[ v ] ) {
      d[ v ] = nd;
      T[ v ] = u;
      Q.push( v , nd );
      }
     } );
    }
   return( true );
   }
 {
  // no weight below 0 for a type that has none
  constexpr bool sign = ! std::numeric_limits< D >::is_specialized ||
			std::numeric_limits< D >::is_signed;
  IndexedDaryHeap< D , 4 > Q( std::max( n , 1 ) );
  Q.push( r , D( 0 ) );
  bool negative = false;
  while( ! Q.empty() ) {
   const auto e = Q.pop();
   const int u = e.id;
   const D du = e.key;
   if( order )
    R.order.push_back( u );
   g.forEachEdge( u , [ & ]( int v , const D & w ) {
    if constexpr( sign )
     negative |= ( w < D( 0 ) );
    const D nd = du + w;
    if( nd < d[ v ] ) {
     d[ v ] = nd;
     T[ v ] = u;
     if( Q.contains( v ) )  // its key is d[ v ], above nd
      Q.decrease( v , nd );
     else
      Q.push( v , nd );
     }
    } );
   if constexpr( sign )
    if( negative ) [[unlikely]]
     return( false );
   }
  return( true );
  }
 }

}  // end( namespace detail )

template< Graph G >
auto dijkstra( const G & g , int r )
{
 return( dijkstra( g , r , true ) );
 }

template< Graph G >
auto dijkstra( const G & g , int r , bool order )
{
 return( dijkstra( g , r , DijkstraHeap::DARY , order ) );
 }

template< Graph G >
auto dijkstra( const G & g , int r , DijkstraHeap h , bool order )
{
 using D = typename G::Weight;
 ADS_PRE( g.hasNode( r ) );
 ADS_PRE( ( h == DijkstraHeap::DARY ) ||
	  ( std::unsigned_integral< D > && ! std::same_as< D , bool > ));
 ADS_AUDIT( detail::orderedWeights( g ) );  // no NaN
 ShortestPathTree< D > R;
 if( detail::dijkstraRun( g , r , order , h == DijkstraHeap::RADIX , R ) ) {
  ADS_AUDIT( isShortestPathTree( g , r , R ) );
  return( R );
  }
 // a negative weight: the prototype on the same heap, which finds the
 // negative cycles and extracts a node again when its distance falls
 const int n = g.bound();
 IndexedDaryHeap< typename G::Weight , 4 > Q( std::max( n , 1 ) );
 PriorityFrontier S( Q , n );
 R = shortestPaths( g , r , S );
 if( ! order )
  R.order = std::vector< int >();
 return( R );
 }

template< Graph G >
auto dijkstraList( const G & g , int r )
{
 return( shortestPaths( g , r , Frontier::LIST ) );
 }

template< Graph G >
auto johnson( const G & g , int r )
{
 return( shortestPaths( g , r , Frontier::HEAP ) );
 }

template< Graph G >
auto fredmanTarjan( const G & g , int r )
{
 return( shortestPaths( g , r , Frontier::FIBONACCI ) );
 }

template< Graph G >
auto bellmanFordMoore( const G & g , int r )
{
 return( shortestPaths( g , r , Frontier::QUEUE ) );
 }

template< Graph G >
auto papeDEsopo( const G & g , int r )
{
 return( shortestPaths( g , r , Frontier::DEQUE ) );
 }

template< Graph G >
ShortestPathTree< typename G::Weight > dagShortestPaths( const G & g , int r )
{
 ADS_PRE( g.hasNode( r ) );
 ADS_AUDIT( ! hasCycle( g ) );
 using D = typename G::Weight;
 const D INF = infinity< D >();
 ShortestPathTree< D > R;
 R.d.assign( g.bound() , INF );
 R.T.assign( g.bound() , NIL );
 R.d[ r ] = D( 0 );
 for( int u : topsort( g ) ) {
  if( R.d[ u ] == INF )
   continue;
  R.order.push_back( u );
  g.forEachEdge( u , [ & ]( int v , const D & w ) {
   if( R.d[ u ] + w < R.d[ v ] ) {
    R.d[ v ] = R.d[ u ] + w;
    R.T[ v ] = u;
    }
   } );
  }
 ADS_AUDIT( isShortestPathTree( g , r , R ) );
 return( R );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- CHECKS -----------------------------------*/
/*--------------------------------------------------------------------------*/

template< Graph G >
bool isShortestPathTree( const G & g , int r ,
			 const ShortestPathTree< typename G::Weight > & R )
{
 using D = typename G::Weight;
 const D INF = infinity< D >();
 if( ( int( R.d.size() ) != g.bound() ) ||
     ( int( R.T.size() ) != g.bound() ) || ( R.d[ r ] != D( 0 ) ) ||
     ( R.T[ r ] != NIL ) )
  return( false );
 // one pass over the arcs: no arc violates the condition, and each node
 // v reached but r has an arc ( T[ v ] , v ) that is tight, which marks it
 std::vector< char > tight( std::size_t( g.bound() ) , 0 );
 bool ok = true;
 for( int u : g.V() )
  if( R.d[ u ] != INF )
   g.forEachEdge( u , [ & ]( int v , const D & w ) {
    ok = ok && ! ( R.d[ u ] + w < R.d[ v ] );
    if( ( R.T[ v ] == u ) && ( R.d[ u ] + w == R.d[ v ] ) )
     tight[ v ] = 1;
    } );
 for( int v : g.V() ) {
  if( v == r )
   continue;
  if( R.d[ v ] == INF )
   ok = ok && ( R.T[ v ] == NIL );
  else {
   const int u = R.T[ v ];
   ok = ok && ( u >= 0 ) && ( u < g.bound() ) && g.hasNode( u ) &&
	( R.d[ u ] != INF ) && tight[ v ];
   }
  }
 return( ok );
 }

template< Graph G >
bool reachesNegativeCycle( const G & g , int r )
{
 using D = typename G::Weight;
 const D INF = infinity< D >();
 std::vector< D > d( g.bound() , INF );
 d[ r ] = D( 0 );
 auto relax = [ & ]( void ) {
  bool changed = false;
  for( int u : g.V() )
   if( d[ u ] != INF )
    g.forEachEdge( u , [ & ]( int v , const D & w ) {
     if( d[ u ] + w < d[ v ] ) {
      d[ v ] = d[ u ] + w;
      changed = true;
      }
     } );
  return( changed );
  };
 for( int k = 1 ; k < g.n() ; ++k )
  if( ! relax() )
   return( false );
 return( relax() );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File ShortestPaths.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
