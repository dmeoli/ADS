/*--------------------------------------------------------------------------*/
/*------------------------ File Reoptimization.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The observers of Reoptimization.h: the tests of the certificates, the
 * repairs and the computations from scratch.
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

#include "ADS/mfset/UnionFind.h"

#include <algorithm>
#include <functional>

namespace ADS
{

namespace detail
{

/// the change of the edge of an event: its ends, the weight before and
/// after (nothing if absent); false for an event on a node
template< class W >
bool edgeChange( const GraphEvent< W > & e , int & u , int & v ,
		 std::optional< W > & before , std::optional< W > & after )
{
 before.reset();
 after.reset();
 if( const auto * x = std::get_if< EdgeInserted< W > >( &e ) ) {
  u = x->h.u;
  v = x->h.v;
  after = x->key;
  return( true );
  }
 if( const auto * x = std::get_if< EdgeDeleted< W > >( &e ) ) {
  u = x->h.u;
  v = x->h.v;
  before = x->key;
  return( true );
  }
 if( const auto * x = std::get_if< WeightChanged< W > >( &e ) ) {
  u = x->h.u;
  v = x->h.v;
  before = x->from;
  after = x->to;
  return( true );
  }
 return( false );
 }

/// the number of edges of g
template< class G >
long long edgesOf( const G & g )
{
 if constexpr( requires { g.m(); } )
  return( g.m() );
 else {
  long long m = 0;
  for( int u : g.V() )
   g.forEachAdj( u , [ & ]( int ) { ++m; } );
  return( g.directed() ? m : m / 2 );
  }
 }

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS ShortestPathsObserver -----------------------*/
/*--------------------------------------------------------------------------*/

template< Graph G , ReoptPolicy P >
ShortestPathsObserver< G , P >::ShortestPathsObserver( const G & g , int r ,
						      Frontier how )
    : f_g( g ) , f_r( r ) , f_how( how )
{
 ADS_PRE( g.hasNode( r ) );
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::scratch( Frontier how )
{
 f_R = shortestPaths( f_g , f_r , how );
 f_ready = true;
 f_inOk = false;  // the events not applied to it
 f_heap.clear();  // a repair given up, or stopped
 f_queue.clear();
 f_popped.clear();
 f_again = 0;
 f_partial = f_kept = false;
 buildTree();
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::buildTree( void )
{
 const int n = int( f_R.T.size() );
 f_child.assign( n , NIL );
 f_next.assign( n , NIL );
 f_prev.assign( n , NIL );
 f_pops.assign( n , 0 );
 f_inA.assign( n , 0 );
 for( int v = 0 ; v < n ; ++v )
  if( f_R.T[ v ] != NIL )
   link( v , f_R.T[ v ] );
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::grow( void )
{
 const std::size_t n = std::size_t( f_g.bound() );
 if( f_R.d.size() >= n )
  return;
 f_R.d.resize( n , infinity< Weight >() );
 f_R.T.resize( n , NIL );
 f_child.resize( n , NIL );
 f_next.resize( n , NIL );
 f_prev.resize( n , NIL );
 f_pops.resize( n , 0 );
 f_inA.resize( n , 0 );
 if( f_inOk )
  f_in.resize( n );
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::link( int x , int p )
{
 f_prev[ x ] = NIL;
 f_next[ x ] = f_child[ p ];
 if( f_child[ p ] != NIL )
  f_prev[ f_child[ p ] ] = x;
 f_child[ p ] = x;
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::unlink( int x )
{
 const int p = f_R.T[ x ];
 if( p == NIL )
  return;
 if( f_prev[ x ] != NIL )
  f_next[ f_prev[ x ] ] = f_next[ x ];
 else
  f_child[ p ] = f_next[ x ];
 if( f_next[ x ] != NIL )
  f_prev[ f_next[ x ] ] = f_prev[ x ];
 f_prev[ x ] = f_next[ x ] = NIL;
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::buildIn( void )
{
 f_in.assign( std::size_t( f_g.bound() ) , {} );
 for( int u : f_g.V() )
  f_g.forEachEdge(
    u ,
    [ & ]( int v , const Weight & w ) { f_in[ v ].emplace_back( u , w ); } );
 f_inOk = true;
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::applyIn( std::span< const Event > C )
{
 for( const auto & e : C ) {
  int u , v;
  std::optional< Weight > w0 , w1;
  if( ! detail::edgeChange( e , u , v , w0 , w1 ) )
   continue;
  auto & L = f_in[ v ];
  auto it = std::find_if(
    L.begin() , L.end() ,
    [ & ]( const auto & x ) { return( x.first == u ); } );
  if( ! w1 ) {  // deleted
   if( it != L.end() ) {
    *it = L.back();
    L.pop_back();
    }
   }
  else if( it != L.end() )
   it->second = *w1;
  else
   L.emplace_back( u , *w1 );
  }
 }

template< Graph G , ReoptPolicy P >
template< class F >
void ShortestPathsObserver< G , P >::forEachIn( int x , F && f ) const
{
 if( f_g.directed() ) {
  for( const auto & [ u , w ] : f_in[ x ] )
   f( u , w );
  }
 else if( f_g.hasNode( x ) )  // the edges are symmetric
  f_g.forEachEdge( x , [ & ]( int u , const Weight & w ) { f( u , w ); } );
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::setParent( int v , int u )
{
 unlink( v );
 f_R.T[ v ] = u;
 if( u != NIL )
  link( v , u );
 }

template< Graph G , ReoptPolicy P >
bool ShortestPathsObserver< G , P >::monotone( void )
{
 if( f_neg < 0 ) {
  long long k = 0;
  for( int u = 0 ; u < f_g.bound() ; ++u )  // no list of the nodes made
   if( f_g.hasNode( u ) )
    f_g.forEachEdge( u , [ & ]( int , const Weight & w ) {
     if( w < Weight() )
      ++k;
     } );
  f_neg = k;
  }
 return( f_neg == 0 );
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::countNegative(
  std::span< const Event > C )
{
 if( f_neg < 0 )
  return;
 const long long k = f_g.directed() ? 1 : 2;  // each edge seen twice
 for( const auto & e : C ) {
  int u , v;
  std::optional< Weight > w0 , w1;
  if( detail::edgeChange( e , u , v , w0 , w1 ) ) {
   if( w0 && ( *w0 < Weight() ) )
    f_neg -= k;
   if( w1 && ( *w1 < Weight() ) )
    f_neg += k;
   }
  }
 if( f_neg < 0 )  // a loop of an unoriented graph, seen once: counted
  f_neg = -1;     // again at the next call
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::seed( const std::vector< int > & S )
{
 f_mono = f_partialOn && monotone();
 f_popped.clear();
 f_again = 0;
 const Weight INF = infinity< Weight >();
 if( ! f_kept )  // else the queue of a repair stopped, which it joins
  f_queue.clear();
 f_kept = false;
 for( int u : S )
  if( f_R.d[ u ] != INF )
   f_queue.push( { f_R.d[ u ] , u } );
 }

template< Graph G , ReoptPolicy P >
int ShortestPathsObserver< G , P >::repairAll( std::vector< int > & seeds ,
					      ReoptStats & s )
{
 using D = Weight;
 const D INF = infinity< D >();
 const int n = f_g.bound();
 auto & H = f_heap;  // the least pair on top
 H.clear();
 for( int u : seeds )
  if( f_R.d[ u ] != INF )
   H.push( { f_R.d[ u ] , u } );
 std::vector< int > & popped = seeds;  // the nodes whose count to reset
 popped.clear();
 int r = REPAIRED;
 s.running = true;
 std::size_t again = 0;  // the extractions beyond the first
 while( ! H.empty() ) {
  const auto [ du , u ] = H.pop();
  if( du != f_R.d[ u ] )
   continue;  // a stale entry
  // the work so far, one unit per node lost or extracted: a metered
  // policy polled at each extraction with it, any other at the
  // reinsertions with the work at the start
  if( f_pops[ u ]++ != 0 ) [[unlikely]] {  // extracted again
   if( f_pops[ u ] > n ) {
    r = CYCLE;
    break;
    }
   ++again;
   s.reinsertions = std::size_t( f_pops[ u ] - 1 );
   if constexpr( ! detail::metered< P > )
    if( this->f_policy.abandon( s , s.work ) ) {
     r = ABANDONED;
     break;
     }
   }
  else {
   popped.push_back( u );
   if constexpr( detail::metered< P > )
    s.reinsertions = 0;
   }
  if constexpr( detail::metered< P > )
   if( this->f_policy.abandon( s ,
			       s.work + double( popped.size() + again ) ) ) {
    r = ABANDONED;
    break;
    }
  // not u, which clang 18 does not capture in the regions of OpenMP that
  // forEachEdge() may open
  const int x = u;
  f_g.forEachEdge( x , [ & ]( int v , const D & w ) {
   if( f_R.d[ x ] + w < f_R.d[ v ] ) {
    f_R.d[ v ] = f_R.d[ x ] + w;
    setParent( v , x );
    H.push( { f_R.d[ v ] , v } );
    }
   } );
  }
 s.running = false;
 s.work += double( popped.size() + again );
 for( int u : popped )
  f_pops[ u ] = 0;
 return( r );
 }

template< Graph G , ReoptPolicy P >
int ShortestPathsObserver< G , P >::repair( int t , ReoptStats & s )
{
 using D = Weight;
 auto & h = f_queue;  // the least pair on top
 const int n = f_g.bound();
 // the distance of t is final once the least key is not below it, on
 // weights none negative
 const bool stop = f_mono && ( t >= 0 ) && ( t < int( f_R.d.size() ) );
 const std::size_t p0 = f_popped.size();  // the work before this run
 const std::size_t a0 = f_again;
 int r = REPAIRED;
 s.running = true;
 while( ! h.empty() ) {
  if( stop && ! ( h.top().first < f_R.d[ t ] ) ) {
   r = STOPPED;
   break;
   }
  const auto [ du , u ] = h.pop();
  if( du != f_R.d[ u ] )
   continue;  // a stale entry
  if( f_mono && ( f_pops[ u ] != 0 ) )
   continue;  // a seed given again: final, on weights none negative
  // the work so far, one unit per node lost or extracted: a metered
  // policy polled at each extraction with it, any other at the
  // reinsertions with the work at the start
  if( f_pops[ u ]++ != 0 ) [[unlikely]] {  // extracted again
   if( f_pops[ u ] > n ) {
    r = CYCLE;
    break;
    }
   ++f_again;
   s.reinsertions = std::size_t( f_pops[ u ] - 1 );
   if constexpr( ! detail::metered< P > )
    if( this->f_policy.abandon( s , s.work ) ) {
     r = ABANDONED;
     break;
     }
   }
  else {
   f_popped.push_back( u );
   if constexpr( detail::metered< P > )
    s.reinsertions = 0;
   }
  if constexpr( detail::metered< P > )
   if( this->f_policy.abandon(
	 s , s.work + double( f_popped.size() - p0 + f_again - a0 ) ) ) {
    r = ABANDONED;
    break;
    }
  // not u, which clang 18 does not capture in the regions of OpenMP that
  // forEachEdge() may open
  const int x = u;
  f_g.forEachEdge( x , [ & ]( int v , const D & w ) {
   if( f_R.d[ x ] + w < f_R.d[ v ] ) {
    f_R.d[ v ] = f_R.d[ x ] + w;
    setParent( v , x );
    h.push( { f_R.d[ v ] , v } );
    }
   } );
  }
 s.running = false;
 s.work += double( f_popped.size() - p0 + f_again - a0 );
 if( r != STOPPED )
  endRepair();
 return( r );
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::endRepair( void )
{
 for( int u : f_popped )
  f_pops[ u ] = 0;
 f_popped.clear();
 f_again = 0;
 f_partial = false;
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::keep( void )
{
 f_kept = true;
 endRepair();
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::resume( int t )
{
 const double w0 = f_st.work;
 const int r = repair( t , f_st );
 this->f_work += f_st.work - w0;  // the rest of the same query
 this->f_totalWork += f_st.work - w0;
 if( r == STOPPED )
  return;
 if( r != REPAIRED ) {  // given up (no cycle on weights none negative)
  scratch( f_how );
  this->done( Reopt::SCRATCH_BY_ABORT , f_st.work + f_st.lastScratch );
  }
 ADS_AUDIT( f_R.negativeCycle || isShortestPathTree( f_g , f_r , f_R ) );
 }

template< Graph G , ReoptPolicy P >
ReoptStats ShortestPathsObserver< G , P >::reoptStats( std::size_t k ) const
{
 return( B::stats( k + this->pending() , detail::edgesOf( f_g ) ) );
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::solve( void )
{
 this->guarded( [ this ]( void ) { answer( NIL ); } );
 }

template< Graph G , ReoptPolicy P >
std::size_t
ShortestPathsObserver< G , P >::keepTight( std::vector< int > & K )
{
 for( const int x : K ) {  // hung from their tight arcs
  const int u = f_R.T[ x ];
  f_R.T[ x ] = NIL;
  setParent( x , u );
  }
 for( std::size_t i = 0 ; i < K.size() ; ++i ) {
  const int y = K[ i ];
  f_g.forEachEdge( y , [ & ]( int v , const Weight & w ) {
   if( f_inA[ v ] == 1 ) {
    const Weight dv = f_R.d[ y ] + w;
    if( ! ( f_cd[ v ] < dv ) ) {  // tight: v kept
     f_inA[ v ] = 2;
     f_R.d[ v ] = f_cd[ v ];
     setParent( v , y );
     K.push_back( v );
     }
    else if( dv < f_R.d[ v ] ) {
     f_R.d[ v ] = dv;
     setParent( v , y );
     }
    }
   } );
  }
 return( K.size() );
 }

template< Graph G , ReoptPolicy P >
void ShortestPathsObserver< G , P >::answer( int t )
{
 ADS_PRE( f_g.hasNode( f_r ) );
 if( this->fresh( f_ready ) ) {  // no tree yet, or Rebuilt
  f_neg = -1;                    // the events not seen
  scratch( f_how );
  this->done( this->freshCause() , double( f_g.n() ) );
  return;
  }
 if( this->pending() == 0 ) {
  if( f_partial )
   resume( t );
  return;  // nothing else to do
  }
 const auto C = this->take();
 if( f_neg >= 0 )  // a count kept
  countNegative( C );
 // the queue of a repair stopped, which the seeds of this one join
 if( f_partial )
  keep();
 const long long m = detail::edgesOf( f_g );
 const bool many = this->tooMany( C.size() , m , true );
 if( many || f_R.negativeCycle ) {
  scratch( f_R.negativeCycle ? Frontier::QUEUE : f_how );
  this->done( many ? Reopt::SCRATCH_BY_SIZE : Reopt::SCRATCH_BY_EVENT ,
	      double( f_g.n() ) );
  return;
  }
 grow();
 if( f_inOk )
  applyIn( C );

 // the tests on the tree before P: the heads of the arcs of T raised or
 // deleted root the subtrees whose distances may grow; the tails of the
 // arcs that got lighter are the seeds of the decreases
 const Weight INF = infinity< Weight >();
 std::vector< int > roots;
 struct Arc
 {
  int a , b;
  Weight w;
  };
 std::vector< Arc > lighter;
 auto arc = [ & ]( int a , int b , const std::optional< Weight > & w0 ,
		   const std::optional< Weight > & w1 ) {
  if( ( f_R.d[ b ] != INF ) && ( f_R.T[ b ] == a ) &&
      ( ! w1 || ( *w0 < *w1 ) ) )
   roots.push_back( b );  // d may grow under b
  else if( w1 && ( ! w0 || ( *w1 < *w0 ) ) )
   lighter.push_back( { a , b , *w1 } );
  };
 for( const auto & e : C ) {
  int u , v;
  std::optional< Weight > w0 , w1;
  if( detail::edgeChange( e , u , v , w0 , w1 ) ) {
   arc( u , v , w0 , w1 );
   if( ! f_g.directed() )
    arc( v , u , w0 , w1 );
   }
  }

 // the subtrees under the roots, A, taken out of T; a metered policy
 // polled at each node, the work so far, against the n nodes that a
 // computation from scratch settles at most
 ReoptStats st = B::stats( C.size() , m );
 st.lastScratch = double( f_g.n() );
 std::vector< int > A;
 bool lost = false;  // abandoned while A grows
 for( int b : roots ) {
  if( f_inA[ b ] )
   continue;
  unlink( b );
  f_inA[ b ] = 1;
  const std::size_t first = A.size();
  A.push_back( b );
  for( std::size_t i = first ; i < A.size() ; ++i ) {
   if constexpr( detail::metered< P > )
    if( this->f_policy.abandon( st , double( i + 1 ) ) ) {
     lost = true;
     break;
     }
   for( int c = f_child[ A[ i ] ] ; c != NIL ; c = f_next[ c ] )
    if( ! f_inA[ c ] ) {
     f_inA[ c ] = 1;
     A.push_back( c );
     }
   }
  if( lost )
   break;
  }
 if( lost ) {
  for( int x : A )
   f_inA[ x ] = 0;
  scratch( f_how );
  this->done( Reopt::SCRATCH_BY_ABORT , double( A.size() ) + st.lastScratch );
  return;
  }

 // K, the nodes of A that keep their distance (Ramalingam and Reps): those
 // reached from out of A by the arcs ( u , x ) with d[ u ] + w <= d[ x ],
 // each hung from its u, by a visit from those that such an arc from out
 // of A enters; d[ u ] is the cost of a path after P for every u out of A
 // and, by induction along the visit, in K. The others, A*, get the least
 // d[ u ] + w over the arcs from the nodes before them in A or out of A
 // (the cost of a path), their distances before in f_cd until K is known;
 // with K empty, as on costs with few ties, this is the pass of each node
 // of A over its entering arcs alone
 if( ! A.empty() && ( f_cd.size() < f_R.d.size() ) )
  f_cd.resize( f_R.d.size() );
 for( int x : A ) {
  f_cd[ x ] = f_R.d[ x ];
  f_R.d[ x ] = INF;
  f_R.T[ x ] = NIL;
  f_child[ x ] = f_next[ x ] = f_prev[ x ] = NIL;
  }
 if( ! A.empty() && f_g.directed() && ! f_inOk )
  buildIn();
 std::vector< int > K;  // the nodes tight from out of A, T[ x ] the tail
 for( int x : A ) {
  int best = NIL , tight = NIL;
  forEachIn( x , [ & ]( int u , const Weight & w ) {
   if( f_R.d[ u ] != INF ) {
    const Weight c = f_R.d[ u ] + w;
    if( c < f_R.d[ x ] ) {
     f_R.d[ x ] = c;
     best = u;
     }
    if( ( tight == NIL ) && ! ( f_cd[ x ] < c ) && ( f_inA[ u ] != 1 ) )
     tight = u;  // tight, or lighter, from a node not lost
    }
   } );
  if( tight != NIL ) [[unlikely]] {
   f_inA[ x ] = 2;
   f_R.d[ x ] = f_cd[ x ];
   f_R.T[ x ] = tight;
   K.push_back( x );
   }
  else if( best != NIL )
   setParent( x , best );
  }
 const std::size_t lostNodes = A.size() - ( K.empty() ? 0 : keepTight( K ) );
 // the damage, the nodes whose distance is lost, when there is some
 st.work = double( lostNodes );
 if( ( lostNodes > 0 ) && ! detail::metered< P > &&
     this->f_policy.abandon( st , st.work ) ) {
  for( int x : A )  // most of the tree is lost
   f_inA[ x ] = 0;
  scratch( f_how );
  this->done( Reopt::SCRATCH_BY_ABORT , st.work + st.lastScratch );
  return;
  }

 // the nodes of A* reached, from their best entering arc out of A*, are
 // the seeds, then the tails of the lighter arcs
 std::vector< int > seeds;
 for( int x : A ) {
  if( ( f_inA[ x ] == 1 ) && ( f_R.d[ x ] != INF ) )
   seeds.push_back( x );
  f_inA[ x ] = 0;
  }
 // the tails of the lighter arcs, each once: a seed given twice would be
 // extracted again, and counted as a reinsertion by the policy
 for( const int x : seeds )
  f_inA[ x ] = 1;
 for( const auto & c : lighter )
  if( ! f_inA[ c.a ] && ( f_R.d[ c.a ] != INF ) &&
      ( f_R.d[ c.a ] + c.w < f_R.d[ c.b ] ) ) {
   f_inA[ c.a ] = 1;
   seeds.push_back( c.a );
   }
 for( const int x : seeds )
  f_inA[ x ] = 0;
 for( const auto & e : C )  // the nodes gone, unreached
  if( const auto * x = std::get_if< NodeDeleted >( &e ) ) {
   setParent( x->h , NIL );
   f_R.d[ x->h ] = INF;
   }

 if( A.empty() && seeds.empty() && ! f_kept )
  this->done( Reopt::CERTIFIED , double( C.size() ) );
 else {
  f_R.order.clear();
  int r;
  if( f_partialOn || f_kept ) {  // a queue kept is the start of the next
   seed( seeds );
   r = repair( t , st );
   }
  else
   r = repairAll( seeds , st );
  if( r == STOPPED ) {  // the rest at the next query
   f_partial = true;
   f_st = st;
   this->done( Reopt::PARTIAL , st.work );
   return;
   }
  if( r == REPAIRED )
   this->done( Reopt::WARM , st.work );
  else {  // a negative cycle, or given up
   scratch( r == CYCLE ? Frontier::QUEUE : f_how );
   // a node extracted more than n times with no negative cycle (the
   // example of Johnson, on a heap with negative weights) is a repair
   // given up, not an event that the scratch confirms
   this->done( ( r == CYCLE ) && f_R.negativeCycle ? Reopt::SCRATCH_BY_EVENT
						   : Reopt::SCRATCH_BY_ABORT ,
	       st.work + st.lastScratch );
   }
  }
 ADS_AUDIT( f_R.negativeCycle || isShortestPathTree( f_g , f_r , f_R ) );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS SpanningForestObserver ----------------------*/
/*--------------------------------------------------------------------------*/

template< Graph G , ReoptPolicy P >
SpanningForestObserver< G , P >::SpanningForestObserver( const G & g )
    : f_g( g )
{
 ADS_PRE( ! g.directed() );
 if constexpr( std::is_same_v< P , RatioPolicy > ||
	       std::is_same_v< P , EffectsPolicy< RatioPolicy > > )
  this->f_policy.alpha = 1;  // the join against the cuts
 }

template< Graph G , ReoptPolicy P >
ReoptStats SpanningForestObserver< G , P >::reoptStats( std::size_t k ) const
{
 return( B::stats( k + this->pending() , detail::edgesOf( f_g ) ) );
 }

template< Graph G , ReoptPolicy P >
bool SpanningForestObserver< G , P >::compensated( void ) const
{
 if constexpr( requires { bool( this->f_policy.compensated ); } )
  return( bool( this->f_policy.compensated ) );
 else
  return( false );
 }

template< Graph G , ReoptPolicy P >
void SpanningForestObserver< G , P >::refreshTotal( std::size_t changes )
{
 if constexpr( SUBTRACT && std::is_floating_point_v< Weight > ) {
  f_changes += changes;
  f_total.compensate( compensated() );
  if constexpr( requires { this->f_policy.refresh( changes , changes ); } )
   if( this->f_policy.refresh( f_changes , f_F.size() ) ) {
    NeumaierSum< Weight > t( compensated() );
    for( const std::uint64_t k : f_F )
     t.add( rec( k ).w );
    f_total = t;
    f_changes = 0;
    }
  }
 }

template< Graph G , ReoptPolicy P >
bool SpanningForestObserver< G , P >::totalHolds( void ) const
{
 if constexpr( ! SUBTRACT )
  return( true );
 else {
  Weight t = Weight() , a = Weight();
  for( const std::uint64_t k : f_F ) {
   const Weight & w = rec( k ).w;
   t = t + w;
   a = a + ( w < Weight() ? Weight() - w : w );
   }
  if constexpr( std::is_floating_point_v< Weight > ) {
   const Weight d = f_total.value() - t;
   return( ( d < Weight() ? -d : d ) <=
	    Weight( 1e-9 ) * ( a > Weight( 1 ) ? a : Weight( 1 ) ) );
   }
  else if constexpr( std::equality_comparable< Weight > )
   return( f_total.value() == t );
  else
   return( true );
  }
 }

template< Graph G , ReoptPolicy P >
typename SpanningForestObserver< G , P >::Inc &
SpanningForestObserver< G , P >::inc( int a , int b )
{
 auto & L = f_inc[ a ];
 return( *std::find_if( L.begin() , L.end() ,
			 [ b ]( const Inc & c ) { return( c.y == b ); } ) );
 }

template< Graph G , ReoptPolicy P >
void SpanningForestObserver< G , P >::grow( int n )
{
 if( n <= f_n )
  return;
 f_inc.resize( n );
 f_adjF.resize( n );
 f_mark.resize( n , 0 );
 for( int v = f_n ; v < n ; ++v )
  f_vid.push_back( f_lct.addNode( Heavy() ) );
 f_n = n;
 }

template< Graph G , ReoptPolicy P >
void SpanningForestObserver< G , P >::addTree( std::uint64_t k )
{
 Rec & r = rec( k );
 const auto [ u , v ] = ends( k );
 int x;
 if( f_free.empty() ) {
  x = f_lct.addNode( Heavy() );
  f_edgeOf.resize( std::size_t( f_lct.n() ) , 0 );
  }
 else {
  x = f_free.back();
  f_free.pop_back();
  }
 f_edgeOf[ x ] = k;
 f_off.erase( std::pair< Weight , std::uint64_t >( r.w , k ) );
 if constexpr( SUBTRACT )
  f_total.add( r.w );
 f_lct.setValue( x , Heavy{ true , r.w , x } );
 f_lct.link( x , f_vid[ u ] );
 f_lct.link( f_vid[ v ] , x );
 r.node = x;
 r.at = int( f_F.size() );
 f_F.push_back( k );
 f_adjF[ u ].push_back( v );
 f_adjF[ v ].push_back( u );
 }

template< Graph G , ReoptPolicy P >
void SpanningForestObserver< G , P >::removeTree( std::uint64_t k )
{
 Rec & r = rec( k );
 const auto [ u , v ] = ends( k );
 f_lct.cut( r.node , f_vid[ u ] );
 f_lct.cut( r.node , f_vid[ v ] );
 f_lct.setValue( r.node , Heavy() );
 f_free.push_back( r.node );
 f_off.emplace( r.w , k );
 if constexpr( SUBTRACT )
  f_total.sub( r.w );
 r.node = NIL;
 rec( f_F.back() ).at = r.at;  // the last one into its place
 f_F[ r.at ] = f_F.back();
 f_F.pop_back();
 r.at = -1;
 for( auto [ a , b ] :
      { std::pair< int , int >( u , v ) , std::pair< int , int >( v , u ) } ) {
  auto & L = f_adjF[ a ];
  *std::find( L.begin() , L.end() , b ) = L.back();
  L.pop_back();
  }
 }

template< Graph G , ReoptPolicy P >
void SpanningForestObserver< G , P >::scratch( bool fromGraph )
{
 std::vector< WeightedEdge< Weight > > A;
 if( fromGraph ) {
  f_E.clear();
  f_par.clear();
  f_inc.clear();
  f_adjF.clear();
  f_mark.clear();
  f_vid.clear();
  f_n = 0;
  grow( f_g.bound() );
  for( int u : f_g.V() )
   f_g.forEachEdge( u , [ & ]( int v , const Weight & w ) {
    if( u >= v )
     return;
    const std::uint64_t k = key( u , v );
    if constexpr( detail::multigraph< G > )
     if( Rec * const r = f_E.find( k ) ) {  // a parallel edge: the least
      auto & W = f_par[ k ];
      if( W.empty() )
       W.push_back( r->w );
      W.push_back( w );
      if( w < r->w )
       r->w = inc( u , v ).w = inc( v , u ).w = w;
      return;
      }
    f_E.insert( k , Rec{ w , NIL , -1 } );
    f_inc[ u ].push_back( Inc{ v , false , w } );
    f_inc[ v ].push_back( Inc{ u , false , w } );
    } );
  }
 A.reserve( f_E.size() );
 f_E.forEach( [ & ]( std::uint64_t k , Rec & r ) {
  const auto [ u , v ] = ends( k );
  A.push_back( { u , v , r.w } );
  r.node = NIL;
  r.at = -1;
  } );
 // the link-cut tree afresh: the nodes of the graph first, as in f_vid
 f_lct = LinkCutTree< Heavy , Heavier >( f_n , Heavy() );
 for( int v = 0 ; v < f_n ; ++v )
  f_vid[ v ] = v;
 f_edgeOf.assign( std::size_t( f_n ) , 0 );
 f_free.clear();
 f_F.clear();
 f_off.clear();
 f_total.reset();
 f_total.compensate( compensated() );
 f_changes = 0;
 f_E.forEach(
   [ & ]( std::uint64_t k , const Rec & r ) { f_off.emplace( r.w , k ); } );
 for( auto & L : f_adjF )
  L.clear();
 for( const auto & e : kruskal( f_n , std::move( A ) ) )
  addTree( key( e.u , e.v ) );
 f_ready = true;
 }

template< Graph G , ReoptPolicy P >
bool SpanningForestObserver< G , P >::fold( int u , int v ,
					   std::optional< Weight > & w0 ,
					   std::optional< Weight > & w1 )
{
 if constexpr( ! detail::multigraph< G > )
  return( true );  // no parallel edge
 const std::uint64_t k = key( u , v );
 auto p = f_par.find( k );
 if( p == f_par.end() ) {
  if( w0 || ! w1 )
   return( true );  // a pair of one edge
  const Rec * const r = f_E.find( k );
  if( r == nullptr )
   return( true );
  p = f_par.emplace( k , std::vector< Weight >{ r->w } ).first;  // a second
  }
 auto & W = p->second;
 const auto least = [ & ]( void ) {
  return( *std::min_element( W.begin() , W.end() ) );
  };
 const Weight before = least();
 if( w0 ) {  // one edge of the weight w0 deleted or changed
  const auto it = std::find_if( W.begin() , W.end() ,
				[ & ]( const Weight & x ) {
   return( ! ( x < *w0 ) && ! ( *w0 < x ) );
   } );
  ADS_PRE( it != W.end() );
  if( w1 )
   *it = *w1;
  else {
   *it = W.back();
   W.pop_back();
   }
  }
 else
  W.push_back( *w1 );  // one more edge
 const Weight after = least();
 if( W.size() < 2 )
  f_par.erase( p );  // a pair of one edge again
 if( ! ( before < after ) && ! ( after < before ) )
  return( false );  // the least weight of the pair is the same
 w0 = before;
 w1 = after;
 return( true );
 }

template< Graph G , ReoptPolicy P >
bool SpanningForestObserver< G , P >::replacement( int u , int v ,
						  std::uint64_t & best )
{
 // the marks 2 s and 2 s + 1 of the next stamp s fit an int: the test
 // before the increment, since an overflow is undefined
 if( f_stamp >= std::numeric_limits< int >::max() / 2 - 1 ) {
  std::fill( f_mark.begin() , f_mark.end() , 0 );
  f_stamp = 0;
  }
 ++f_stamp;
 const int su = 2 * f_stamp , sv = su + 1;
 // the visits of the two sides, one node of each in turn, in the vectors
 // that the observer keeps with their room from one call to the next
 auto & Q = f_side;
 Q[ 0 ].assign( 1 , u );
 Q[ 1 ].assign( 1 , v );
 f_mark[ u ] = su;
 f_mark[ v ] = sv;
 std::size_t head[ 2 ] = { 0 , 0 };
 int side = -1 , turn = 0;
 // then the edges out of the side that ended: the node, the edge of it
 std::size_t xi = 0 , yi = 0;
 bool found = false;
 Weight bw = Weight();
 // the edges off F by increasing weight, the first one across the cut
 auto scan = f_off.begin();
 const int ru = f_lct.findRoot( f_vid[ u ] );
 // the work, in the units of the visits, for the choice of solve()
 double steps = 0;
 auto done = [ & ]( bool r ) {
  f_replAvg = 0.875 * f_replAvg + 0.125 * steps;
  f_steps += steps;
  return( r );
  };
 for( ; ; steps += 16 ) {
  for( int units = 0 ; units < 8 ; ++units , ++steps ) {
   if( side < 0 ) {  // a step of the visits
    if( head[ turn ] == Q[ turn ].size() ) {
     side = turn;
     continue;
     }
    const int x = Q[ turn ][ head[ turn ]++ ];
    const int mk = turn ? sv : su;
    for( int y : f_adjF[ x ] )
     if( f_mark[ y ] != mk ) {
      f_mark[ y ] = mk;
      Q[ turn ].push_back( y );
      }
    units += int( f_adjF[ x ].size() );
    steps += double( f_adjF[ x ].size() );
    turn ^= 1;
    continue;
    }
   const int in = side ? sv : su;  // an edge out of the side
   if( xi == Q[ side ].size() )
    return( done( found ) );
   const int x = Q[ side ][ xi ];
   if( yi == f_inc[ x ].size() ) {
    ++xi;
    yi = 0;
    continue;
    }
   const Inc & c = f_inc[ x ][ yi++ ];
   const int y = c.y;
   if( f_mark[ y ] != in ) {
    const std::uint64_t k = key( x , y );
    const Weight & w = c.w;
    if( ! found || ( w < bw ) || ( ! ( bw < w ) && ( k < best ) ) ) {
     found = true;
     bw = w;
     best = k;
     }
    }
   }
  if( scan == f_off.end() )  // no edge across the cut
   return( done( false ) );
  const auto [ a , b ] = ends( scan->second );
  if( ( f_lct.findRoot( f_vid[ a ] ) == ru ) !=
      ( f_lct.findRoot( f_vid[ b ] ) == ru ) ) {
   best = scan->second;
   return( done( true ) );
   }
  ++scan;
  }
 }

template< Graph G , ReoptPolicy P >
void SpanningForestObserver< G , P >::join( void )
{
 // the trees of F, by a union-find on its edges, which are in a row
 UnionFind T( f_n );
 for( const std::uint64_t k : f_F ) {
  const auto [ u , v ] = ends( k );
  T.merge( u , v );
  }
 std::vector< int > tree( static_cast< std::size_t >( f_n ) );
 std::vector< int > size( static_cast< std::size_t >( f_n ) , 0 );
 for( int x = 0 ; x < f_n ; ++x )
  ++size[ tree[ x ] = T.find( x ) ];
 // the edges between two trees: each has an end out of the largest one,
 // whose nodes are not scanned
 const int big =
   int( std::max_element( size.begin() , size.end() ) - size.begin() );
 std::vector< std::pair< Weight , std::uint64_t > > X;
 for( int x = 0 ; x < f_n ; ++x )
  if( tree[ x ] != big )
   for( const Inc & c : f_inc[ x ] ) {
    const int y = c.y;
    if( ( tree[ x ] != tree[ y ] ) && ( ( tree[ y ] == big ) || ( x < y ) ) &&
	! c.held )  // a lowered one, after
     X.emplace_back( c.w , key( x , y ) );
    }
 // Kruskal on the trees by blocks of the lightest edges (filter-Kruskal):
 // a block sorted and scanned, then the edges left inside a tree dropped
 UnionFind U( f_n );
 std::size_t lo = 0 , block = 256;
 while( lo < X.size() ) {
  const std::size_t hi = std::min( X.size() , lo + block );
  std::nth_element( X.begin() + std::ptrdiff_t( lo ) ,
		    X.begin() + std::ptrdiff_t( hi - 1 ) , X.end() );
  std::sort( X.begin() + std::ptrdiff_t( lo ) ,
	     X.begin() + std::ptrdiff_t( hi ) );
  for( std::size_t i = lo ; i < hi ; ++i ) {
   const auto [ u , v ] = ends( X[ i ].second );
   if( U.merge( tree[ u ] , tree[ v ] ) )
    addTree( X[ i ].second );
   }
  std::size_t keep = hi;
  for( std::size_t i = hi ; i < X.size() ; ++i ) {
   const auto [ u , v ] = ends( X[ i ].second );
   if( ! U.same( tree[ u ] , tree[ v ] ) )
    X[ keep++ ] = X[ i ];
   }
  X.resize( keep );
  lo = hi;
  block *= 2;
  }
 }

template< Graph G , ReoptPolicy P >
void SpanningForestObserver< G , P >::solve( void )
{
 this->guarded( [ this ]( void ) { answer(); } );
 }

template< Graph G , ReoptPolicy P >
void SpanningForestObserver< G , P >::answer( void )
{
 if( this->fresh( f_ready ) ) {  // no forest yet, or Rebuilt
  scratch( true );
  this->done( this->freshCause() , double( f_E.size() ) );
  return;
  }
 if( this->pending() == 0 )
  return;  // nothing to do
 const auto C = this->take();
 const long long m = detail::edgesOf( f_g );
 const bool many = this->tooMany( C.size() , m );
 grow( f_g.bound() );

 // the changes of the edges, those of a pair with parallel edges as the
 // change of its least weight (none if it stays), in a vector kept from
 // one query to the next
 auto & X = f_edits;
 X.clear();
 for( const auto & e : C ) {
  Change c;
  if( detail::edgeChange( e , c.u , c.v , c.w0 , c.w1 ) &&
      fold( c.u , c.v , c.w0 , c.w1 ) )
   X.push_back( std::move( c ) );
  }

 // the edges of F raised or deleted, each a cut to join again: one at a
 // time by replacement(), or all together by a scan of the edges off F
 // when that costs less, as the work of the replacements so far tells
 std::size_t cuts = 0;
 if( ! many )
  for( const Change & c : X ) {
   const int u = c.u , v = c.v;
   const auto & w0 = c.w0;
   const auto & w1 = c.w1;
   const Rec * const r = f_E.find( key( u , v ) );
   if( r && ( r->node != NIL ) && ( ! w1 || ( *w0 < *w1 ) ) )
    ++cuts;
   }
 // the work of the replacements one at a time against that of join()
 ReoptStats st = B::stats( C.size() , m );
 st.lastScratch = double( f_n ) + double( f_off.size() );
 const bool batch =
   ( cuts > 1 ) && this->f_policy.abandon( st , double( cuts ) * f_replAvg );
 f_steps = 0;
 std::vector< std::uint64_t > lowered;  // those of a batch, off F

 // each event in turn: the copy, and the forest unless there are many
 bool changed = false;          // another edge entered F
 for( const Change & c : X ) {  // a node: grow() did it
  const int u = c.u , v = c.v;
  const auto & w0 = c.w0;
  const auto & w1 = c.w1;
  const std::uint64_t k = key( u , v );
  Rec * it = f_E.find( k );  // valid until the next insertion
  const bool tree = it && ( it->node != NIL );
  if( ! w1 ) {  // deleted
   if( ! it )
    continue;
   if( tree && ! many )
    removeTree( k );  // into f_off, and out again
   f_off.erase( std::pair< Weight , std::uint64_t >( it->w , k ) );
   for( auto [ a , b ] :
	{ std::pair< int , int >( u , v ) ,
	  std::pair< int , int >( v , u ) } ) {
    auto & L = f_inc[ a ];
    inc( a , b ) = L.back();
    L.pop_back();
    }
   f_E.remove( k );
   if( tree && ! many && ! batch ) {
    std::uint64_t f = 0;
    if( replacement( u , v , f ) ) {
     addTree( f );
     changed = true;
     }
    }
   continue;
   }
  if( ! it ) {  // inserted
   it = f_E.try_emplace( k , Rec{ *w1 , NIL , -1 } ).first;
   f_inc[ u ].push_back( Inc{ v , false , *w1 } );
   f_inc[ v ].push_back( Inc{ u , false , *w1 } );
   if( ! many )
    f_off.emplace( *w1 , k );
   }
  else {
   if constexpr( SUBTRACT )
    if( tree ) {  // the total follows the weight
     f_total.sub( it->w );
     f_total.add( *w1 );
     }
   if( ! tree && ! many ) {
    f_off.erase( std::pair< Weight , std::uint64_t >( it->w , k ) );
    f_off.emplace( *w1 , k );
    }
   it->w = *w1;
   inc( u , v ).w = inc( v , u ).w = *w1;
   }
  if( many )
   continue;
  if( tree ) {
   if( ! ( *w0 < *w1 ) ) {  // lowered: harmless
    f_lct.setValue( it->node , Heavy{ true , *w1 , it->node } );
    continue;
    }
   removeTree( k );  // raised: its cut decides,
   if( batch )
    continue;
   std::uint64_t f = k;  // k kept on a tie
   if( replacement( u , v , f ) && ! ( rec( f ).w < *w1 ) )
    f = k;
   addTree( f );
   changed = changed || ( f != k );
   continue;
   }
  if( w0 && ! ( *w1 < *w0 ) )
   continue;     // raised off F: harmless
  if( batch ) {  // out of f_off until joined,
   f_off.erase( std::pair< Weight , std::uint64_t >( *w1 , k ) );
   it->held = true;
   inc( u , v ).held = inc( v , u ).held = true;
   lowered.push_back( k );  // then one at a time
   continue;
   }
  if( ! f_lct.connected( f_vid[ u ] , f_vid[ v ] ) ) {
   addTree( k );
   changed = true;
   continue;
   }
  const Heavy h = f_lct.aggregate( f_vid[ u ] , f_vid[ v ] );
  if( h.has && ( *w1 < h.w ) ) {  // the heaviest of its cycle out
   removeTree( f_edgeOf[ h.node ] );
   addTree( k );
   changed = true;
   }
  }
 if( batch ) {
  join();                                   // the cuts joined again
  for( const std::uint64_t k : lowered ) {  // then the cycles of these
   Rec & r = rec( k );
   r.held = false;
   f_off.emplace( r.w , k );
   const auto [ u , v ] = ends( k );
   inc( u , v ).held = inc( v , u ).held = false;
   if( ! f_lct.connected( f_vid[ u ] , f_vid[ v ] ) ) {
    addTree( k );
    continue;
    }
   const Heavy h = f_lct.aggregate( f_vid[ u ] , f_vid[ v ] );
   if( h.has && ( r.w < h.w ) ) {
    removeTree( f_edgeOf[ h.node ] );
    addTree( k );
    }
   }
  changed = true;
  }
 if( many ) {
  scratch( false );  // Kruskal on the copy
  this->done( Reopt::SCRATCH_BY_SIZE , double( f_E.size() ) );
  }
 else {
  refreshTotal( C.size() );
  this->done( changed ? Reopt::WARM : Reopt::CERTIFIED ,
	      changed ? f_steps : double( C.size() ) );
  }
 ADS_AUDIT( ( [ & ]( void ) {
  std::vector< WeightedEdge< Weight > > A , F;
  f_E.forEach( [ & ]( std::uint64_t k , const Rec & r ) {
   const auto [ u , v ] = ends( k );
   A.push_back( { u , v , r.w } );
   if( r.node != NIL )
    F.push_back( { u , v , r.w } );
   } );
  return( ( A.size() > 2000 ) || isMinimumSpanningForest( f_n , A , F ) );
  }() ) );
 ADS_AUDIT( totalHolds() );
 }

template< Graph G , ReoptPolicy P >
std::vector< WeightedEdge< typename G::Weight > >
SpanningForestObserver< G , P >::forest( void )
{
 solve();
 std::vector< WeightedEdge< Weight > > F;
 F.reserve( f_F.size() );
 for( const std::uint64_t k : f_F ) {
  const auto [ u , v ] = ends( k );
  F.push_back( { u , v , rec( k ).w } );
  }
 return( F );
 }

template< Graph G , ReoptPolicy P >
typename G::Weight SpanningForestObserver< G , P >::weight( void )
{
 if constexpr( SUBTRACT ) {
  solve();
  return( f_total.value() );
  }
 Weight s = Weight();
 for( const auto & e : forest() )
  s = s + e.w;
 return( s );
 }

template< Graph G , ReoptPolicy P >
bool SpanningForestObserver< G , P >::inForest( int u , int v )
{
 solve();
 const Rec * const r = f_E.find( key( u , v ) );
 return( r && ( r->node != NIL ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS MaxFlowObserver --------------------------*/
/*--------------------------------------------------------------------------*/

template< Graph G , ReoptPolicy P , FlowEngine E >
 requires std::is_integral_v< typename G::Weight >
MaxFlowObserver< G , P , E >::MaxFlowObserver( const G & g , int s , int t ,
					     Augment how , Augment cold )
    : f_g( g ) , f_s( s ) , f_t( t ) , f_how( how ) , f_cold( cold )
{
 ADS_PRE( g.hasNode( s ) && g.hasNode( t ) && ( s != t ) );
 }

template< Graph G , ReoptPolicy P , FlowEngine E >
 requires std::is_integral_v< typename G::Weight >
void MaxFlowObserver< G , P , E >::scratch( void )
{
 f_net = FlowNetwork( f_g.bound() );
 f_arc.clear();
 // one arc of the network for each pair, of the capacity of all its
 // parallel arcs, the same maximum flow
 auto put = [ & ]( int a , int b , long long w ) {
  if( const int * const it = f_arc.find( key( a , b ) ) )
   f_net.setCapacity( *it , total( f_net.capacity( *it ) , w ) );
  else
   f_arc.insert( key( a , b ) , f_net.addEdge( a , b , w ) );
  };
 for( int u : f_g.V() )
  f_g.forEachEdge( u , [ & ]( int v , const Weight & w ) {
   if( f_g.directed() || ( u < v ) ) {
    const long long c = capacity( w );
    put( u , v , c );
    if( ! f_g.directed() )
     put( v , u , c );
    }
   } );
 f_value = f_engine.scratch( f_net , f_s , f_t , f_cold );
 f_S = f_net.minCut( f_s );
 f_ready = true;
 }

template< Graph G , ReoptPolicy P , FlowEngine E >
 requires std::is_integral_v< typename G::Weight >
ReoptStats MaxFlowObserver< G , P , E >::reoptStats( std::size_t k ) const
{
 return( B::stats( k + this->pending() , detail::edgesOf( f_g ) ) );
 }

template< Graph G , ReoptPolicy P , FlowEngine E >
 requires std::is_integral_v< typename G::Weight >
long long MaxFlowObserver< G , P , E >::cutCapacity( void ) const
{
 long long c = 0;
 for( int u : f_g.V() )
  if( ( u < int( f_S.size() ) ) && f_S[ u ] )
   f_g.forEachEdge( u , [ & ]( int v , const Weight & w ) {
    if( ( v >= int( f_S.size() ) ) || ! f_S[ v ] )
     c += w;
    } );
 return( c );
 }

template< Graph G , ReoptPolicy P , FlowEngine E >
 requires std::is_integral_v< typename G::Weight >
void MaxFlowObserver< G , P , E >::solve( void )
{
 this->guarded( [ this ]( void ) { answer(); } );
 }

template< Graph G , ReoptPolicy P , FlowEngine E >
 requires std::is_integral_v< typename G::Weight >
void MaxFlowObserver< G , P , E >::answer( void )
{
 ADS_PRE( f_g.hasNode( f_s ) && f_g.hasNode( f_t ) );
 if( this->fresh( f_ready ) ) {  // no flow yet, or Rebuilt
  scratch();
  this->done( this->freshCause() , double( f_arc.size() ) );
  return;
  }
 if( this->pending() == 0 )
  return;  // nothing to do
 const auto C = this->take();
 // too many events: the network kept, its capacities moved by the events
 // and its flow back to zero, and a solve from scratch on it instead of a
 // network built again
 const bool cold = this->tooMany( C.size() , detail::edgesOf( f_g ) );
 while( f_net.n() < f_g.bound() ) {
  f_net.addNode();
  f_S.push_back( false );
  }

 // each arc changed, in turn: the capacity of its pair moved by the
 // change of the arc (that of the arc itself with no parallel arc), and
 // the tests; a capacity below the flow of its arc leaves an excess and
 // a deficit to route
 std::size_t changed = 0;
 bool warm = false;
 auto test = [ & ]( int a , int b , long long c0 , long long c1 ) {
  const int * const it = f_arc.find( key( a , b ) );
  const long long p0 = it ? f_net.capacity( *it ) : 0;
  // c0 and c1 in [ 0 , LLONG_MAX ], p0 at least c0
  const long long p1 = c1 >= c0 ? total( p0 , c1 - c0 ) : p0 - ( c0 - c1 );
  if( ! cold ) {  // cold: no test, the flow is computed again
   if( p1 < ( it ? f_net.flow( *it ) : 0 ) )
    warm = true;  // f no longer feasible
   else if( f_S[ a ] && ! f_S[ b ] && ( p1 > p0 ) )
    warm = true;  // the cut grows
   }
  if( it )
   f_net.setCapacity( *it , p1 );
  else
   f_arc.insert( key( a , b ) , f_net.addEdge( a , b , p1 ) );
  ++changed;
  };
 for( const auto & e : C ) {
  int u , v;
  std::optional< Weight > w0 , w1;
  if( ! detail::edgeChange( e , u , v , w0 , w1 ) )
   continue;
  const long long c0 = w0 ? capacity( *w0 ) : 0 ,
    c1 = w1 ? capacity( *w1 ) : 0;
  test( u , v , c0 , c1 );
  if( ! f_g.directed() )
   test( v , u , c0 , c1 );
  }
 if( cold ) {  // the capacities set, a solve from scratch on them
  f_net.clearFlow();
  f_value = f_engine.scratch( f_net , f_s , f_t , f_cold );
  f_S = f_net.minCut( f_s );
  this->done( Reopt::SCRATCH_BY_SIZE , double( f_arc.size() ) );
  }
 else if( warm ) {  // from the flow there is
  f_value = f_engine.warm( f_net , f_s , f_t , f_how , f_value );
  f_S = f_net.minCut( f_s );
  this->done( Reopt::WARM , double( changed ) );
  }
 else
  this->done( Reopt::CERTIFIED , double( changed ) );
 ADS_AUDIT( cutCapacity() == f_value );
 }

/*--------------------------------------------------------------------------*/
/*------------------------ CLASS AssignmentObserver ------------------------*/
/*--------------------------------------------------------------------------*/

namespace detail
{

/// the costs of the \f$ k \f$ rows of \f$ g \f$ by rows, `infinity()` where
/// there is no edge
template< class G >
ADS_LEVEL_TAG std::vector< typename G::Weight > assignmentCosts( const G & g ,
								 int k )
{
 using W = typename G::Weight;
 ADS_PRE( ( k >= 0 ) && ( g.bound() == 2 * k ) );
 std::vector< W > C( std::size_t( k ) * std::size_t( k ) , infinity< W >() );
 for( int u : g.V() )
  g.forEachEdge( u , [ & ]( int v , const W & w ) {
   if( ( u < k ) && ( v >= k ) ) {  // the least of parallel arcs
    W & c = C[ std::size_t( u ) * std::size_t( k ) + std::size_t( v - k ) ];
    c = w < c ? w : c;
    }
   else
    ADS_PRE( ( u >= k ) && ( v < k ) && ! g.directed() );
   } );
 return( C );
 }

}  // end( namespace detail )

template< Graph G , ReoptPolicy P >
 requires std::is_arithmetic_v< typename G::Weight >
AssignmentObserver< G , P >::AssignmentObserver( const G & g , int k )
    : f_g( g ) , f_k( k ) , f_A( k , detail::assignmentCosts( g , k ) )
{ }

template< Graph G , ReoptPolicy P >
 requires std::is_arithmetic_v< typename G::Weight >
ReoptStats AssignmentObserver< G , P >::reoptStats( std::size_t k ) const
{
 return(
   B::stats( k + this->pending() , static_cast< long long >( f_k ) * f_k ) );
 }

template< Graph G , ReoptPolicy P >
 requires std::is_arithmetic_v< typename G::Weight >
void AssignmentObserver< G , P >::reload( void )
{
 static_cast< void >( this->fresh( false ) );  // the queue forgotten
 const auto C = detail::assignmentCosts( f_g , f_k );
 std::vector< Weight > R( static_cast< std::size_t >( f_k ) );
 for( int i = 0 ; i < f_k ; ++i ) {
  std::copy_n( C.begin() + std::ptrdiff_t( i ) * f_k , f_k , R.begin() );
  f_A.setRow( i , R );
  }
 }

template< Graph G , ReoptPolicy P >
 requires std::is_arithmetic_v< typename G::Weight >
void AssignmentObserver< G , P >::solve( void )
{
 this->guarded( [ this ]( void ) { answer(); } );
 }

template< Graph G , ReoptPolicy P >
 requires std::is_arithmetic_v< typename G::Weight >
void AssignmentObserver< G , P >::answer( void )
{
 bool rebuilt = this->f_stale;
 if( rebuilt )
  reload();
 const auto E = this->take();
 // the policy of the observer, which the Assignment follows; from scratch
 // when it says that the events are too many for the k^2 costs
 f_A.policy() = this->f_policy;
 const long long k2 = static_cast< long long >( f_k ) * f_k;
 const bool many = ! rebuilt && this->tooMany( E.size() , k2 , true );
 for( const auto & e : E ) {
  int u , v;
  std::optional< Weight > w0 , w1;
  const bool edge = detail::edgeChange( e , u , v , w0 , w1 );
  ADS_PRE( edge );  // no event on a node
  if( ! edge )
   continue;
  if( u > v )
   std::swap( u , v );
  ADS_PRE( ( u < f_k ) && ( v >= f_k ) && ( v < 2 * f_k ) );
  if( many )
   continue;
  if constexpr( detail::multigraph< G > )  // the least of parallel arcs
   f_A.setCost( u , v - f_k , detail::leastWeight( f_g , u , v ) );
  else
   f_A.setCost( u , v - f_k , w1 ? *w1 : infinity< Weight >() );
  }
 if( many ) {  // every row again, from the graph
  reload();
  rebuilt = true;
  }
 const long long before = f_A.count( 0 ) + f_A.count( 1 ) + f_A.count( 2 );
 f_A.solve();
 this->f_policy = f_A.policy();  // what the policy learned, its draws
 if( f_A.count( 0 ) + f_A.count( 1 ) + f_A.count( 2 ) > before )
  this->tally( many      ? Reopt::SCRATCH_BY_SIZE
	       : rebuilt ? this->freshCause()
			 : f_A.cause() );
 else if( ! E.empty() || rebuilt )
  this->tally( Reopt::CERTIFIED );
 }

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------- End File Reoptimization.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
