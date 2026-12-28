/*--------------------------------------------------------------------------*/
/*-------------------------- File StaticGraph.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of StaticGraph [see StaticGraph.h], with their contracts.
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

#include <climits>
#include <limits>

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------------ CONSTRUCTION ------------------------------*/
/*--------------------------------------------------------------------------*/

template< class W , ArcLayout L , class Policy , class Offset >
template< class Edges , class Get >
void StaticGraph< W , L , Policy , Offset >::build( int n , const Edges & E ,
						 Get && get )
{
 ADS_PRE( n >= 0 );
 const std::size_t na = ( f_directed ? 1 : 2 ) * E.size();
 checkLimit( na , std::uint64_t( std::numeric_limits< Offset >::max() ) - 1 ,
	     std::is_same_v< Offset , int >
	       ? "StaticGraph: INT_MAX arcs or more"
	       : "StaticGraph: the largest offset or more arcs" );
 const bool directed = f_directed;
 // the arcs of E in the order of E, both ways if unoriented, to f
 const auto arcs = [ & ]( auto && f ) {
  for( const auto & e : E ) {
   const auto & [ u , v , w ] = get( e );
   ADS_PRE( ( u >= 0 ) && ( u < n ) && ( v >= 0 ) && ( v < n ) && ( u != v ) );
   f( u , v , w );
   if( ! directed )
    f( v , u , w );
   }
  };
 f_off.resize( std::size_t( n ) + 1 );
 if constexpr( interleaved )
  f_arc.resize( na );
 else
  f_head.resize( na );
 if constexpr( weighted && ( ! interleaved ) )
  f_w.resize( na );
 // one counting sort by tail, each arc written once in its row, then each
 // row sorted by head, stably: the rows of the two passes of counting sort
 // by head and then by tail, with half the writes
 scatterRows( std::size_t( n ) , f_off.data() , arcs ,
	      [ & ]( Offset p , int v , const auto & w ) {
	       const std::size_t k = std::size_t( p );
	       if constexpr( interleaved )
		f_arc[ k ] = WeightedArc< W >{ v , W( w ) };
	       else {
		f_head[ k ] = v;
		if constexpr( weighted )
		 f_w[ k ] = W( w );
	        }
	       } );
 if constexpr( interleaved )
  sortRows(
    std::size_t( n ) , f_off.data() ,
    []( const WeightedArc< W > & a ) { return( a.to ); } , f_arc.data() );
 else if constexpr( weighted )
  sortRows(
    std::size_t( n ) , f_off.data() , []( int h ) { return( h ); } ,
    f_head.data() , f_w.data() );
 else
  sortRows(
    std::size_t( n ) , f_off.data() , []( int h ) { return( h ); } ,
    f_head.data() );
 f_m = Offset( E.size() );
 ADS_INVARIANT( consistent() );
 }

template< class W , ArcLayout L , class Policy , class Offset >
StaticGraph< W , L , Policy , Offset >::StaticGraph(
  int n , const std::vector< std::tuple< int , int , W > > & E ,
  bool directed )
    : f_directed( directed )
{
 build( n , E , []( const auto & e ) -> const auto & { return( e ); } );
 }

template< class W , ArcLayout L , class Policy , class Offset >
StaticGraph< W , L , Policy , Offset >::StaticGraph(
  int n , const std::vector< std::pair< int , int > > & E , bool directed )
 requires( ! weighted )
    : f_directed( directed )
{
 build( n , E , []( const auto & e ) {
  return( std::tuple< int , int , W >( e.first , e.second , W() ) );
  } );
 }

template< class W , ArcLayout L , class Policy , class Offset >
template< class... O >
 requires( sizeof...( O ) > 0 )
StaticGraph< W , L , Policy , Offset >::StaticGraph(
  int n , const std::vector< std::tuple< int , int , W > > & E ,
  bool directed ,
  O &... o )
    : f_directed( directed ) , f_sub( o... )
{
 build( n , E , []( const auto & e ) -> const auto & { return( e ); } );
 }

template< class W , ArcLayout L , class Policy , class Offset >
template< Graph G >
StaticGraph< W , L , Policy , Offset >::StaticGraph( const G & g )
    : f_directed( g.directed() )
{
 std::vector< std::tuple< int , int , W > > E;
 for( int u : g.V() ) {
  if constexpr( weighted )
   g.forEachEdge( u , [ & ]( int v , const auto & w ) {
    if( g.directed() || ( u < v ) )
     E.emplace_back( u , v , W( w ) );
    } );
  else
   g.forEachAdj( u , [ & ]( int v ) {
    if( g.directed() || ( u < v ) )
     E.emplace_back( u , v , W() );
    } );
  }
 build( g.bound() , E ,
	[]( const auto & e ) -> const auto & { return( e ); } );
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- THE OPERATIONS -----------------------------*/
/*--------------------------------------------------------------------------*/

template< class W , ArcLayout L , class Policy , class Offset >
Offset StaticGraph< W , L , Policy , Offset >::degree( int u ) const
{
 ADS_PRE( hasNode( u ) );
 return( f_off[ u + 1 ] - f_off[ u ] );
 }

template< class W , ArcLayout L , class Policy , class Offset >
std::vector< int > StaticGraph< W , L , Policy , Offset >::V( void ) const
{
 std::vector< int > out( n() );
 for( int u = 0 ; u < n() ; ++u )
  out[ u ] = u;
 return( out );
 }

template< class W , ArcLayout L , class Policy , class Offset >
std::vector< int > StaticGraph< W , L , Policy , Offset >::adj( int u ) const
{
 ADS_PRE( hasNode( u ) );
 std::vector< int > out;
 out.reserve( degree( u ) );
 const HeadArray h = arcHeads();
 for( Offset k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k )
  out.push_back( h[ k ] );
 return( out );
 }

template< class W , ArcLayout L , class Policy , class Offset >
template< class F >
ADS_ALWAYS_INLINE void
StaticGraph< W , L , Policy , Offset >::forEachAdj( int u , F && f ) const
{
 ADS_PRE( hasNode( u ) );
 // the row read once: f may write anywhere, and the compiler could not
 // keep the end and the arcs in registers across its calls
 if constexpr( interleaved ) {
  const WeightedArc< W > * a = f_arc.data() + f_off[ u ];
  const WeightedArc< W > * const end = f_arc.data() + f_off[ u + 1 ];
  for( ; a != end ; ++a )
   f( a->to );
  }
 else {
  const int * a = f_head.data() + f_off[ u ];
  const int * const end = f_head.data() + f_off[ u + 1 ];
  for( ; a != end ; ++a )
   f( *a );
  }
 }

template< class W , ArcLayout L , class Policy , class Offset >
template< class F >
ADS_ALWAYS_INLINE void
StaticGraph< W , L , Policy , Offset >::forEachEdge( int u , F && f ) const
 requires( weighted )
{
 ADS_PRE( hasNode( u ) );
 if constexpr( interleaved ) {
  const WeightedArc< W > * a = f_arc.data() + f_off[ u ];
  const WeightedArc< W > * const end = f_arc.data() + f_off[ u + 1 ];
  for( ; a != end ; ++a )
   f( a->to , a->w );
  }
 else {
  const int * a = f_head.data() + f_off[ u ];
  const int * const end = f_head.data() + f_off[ u + 1 ];
  const W * w = f_w.data() + f_off[ u ];
  for( ; a != end ; ++a , ++w )
   f( *a , *w );
  }
 }

template< class W , ArcLayout L , class Policy , class Offset >
Offset StaticGraph< W , L , Policy , Offset >::find( int u , int v ) const
{
 if( ! hasNode( u ) )
  return( -1 );
 if constexpr( interleaved ) {
  const WeightedArc< W > * const a = f_arc.data() + f_off[ u ];
  const WeightedArc< W > * const end = f_arc.data() + f_off[ u + 1 ];
  const WeightedArc< W > * k =
    std::ranges::lower_bound( a , end , v , {} , &WeightedArc< W >::to );
  return( ( k != end ) && ( k->to == v ) ? Offset( k - f_arc.data() )
					  : Offset( -1 ) );
  }
 else {
  const int * const a = f_head.data() + f_off[ u ];
  const int * const end = f_head.data() + f_off[ u + 1 ];
  const int * k = std::lower_bound( a , end , v );
  return( ( k != end ) && ( *k == v ) ? Offset( k - f_head.data() )
				       : Offset( -1 ) );
  }
 }

template< class W , ArcLayout L , class Policy , class Offset >
std::optional< W > StaticGraph< W , L , Policy , Offset >::weight( int u ,
								int v ) const
 requires( weighted )
{
 const Offset k = find( u , v );
 if( k < 0 )
  return( std::nullopt );
 return( arcWeights()[ k ] );
 }

template< class W , ArcLayout L , class Policy , class Offset >
bool StaticGraph< W , L , Policy , Offset >::assign( int u , int v ,
						     const W & w )
 requires( weighted )
{
 ADS_PRE( hasNode( u ) && hasNode( v ) );
 const Offset k = find( u , v );
 if( k < 0 )
  return( false );
 weightAt( k ) = w;
 if( ! f_directed ) {
  const Offset h = find( v , u );
  if( h >= 0 )
   weightAt( h ) = w;
  }
 return( true );
 }

template< class W , ArcLayout L , class Policy , class Offset >
bool StaticGraph< W , L , Policy , Offset >::setWeightCold( int u , int v ,
							 const W & w )
 requires( weighted )
{
 const std::optional< W > old = weight( u , v );
 if( ! assign( u , v , w ) )
  return( false );
 f_sub.tell(
   WeightChanged< W >{ detail::arcOf( f_directed , u , v ) , *old , w } );
 return( true );
 }

template< class W , ArcLayout L , class Policy , class Offset >
typename StaticGraph< W , L , Policy , Offset >::ArcRange
StaticGraph< W , L , Policy , Offset >::out( int u ) const
{
 ADS_PRE( hasNode( u ) );
 const ArcCursor a = arcData();
 return( ArcRange( a + f_off[ u ] , a + f_off[ u + 1 ] ) );
 }

template< class W , ArcLayout L , class Policy , class Offset >
StaticGraph< W , L , Policy , Offset >
StaticGraph< W , L , Policy , Offset >::transpose( void ) const
{
 if( ! f_directed )
  return( *this );
 std::vector< std::tuple< int , int , W > > E;
 E.reserve( std::size_t( arcs() ) );
 const HeadArray h = arcHeads();
 for( int u = 0 ; u < n() ; ++u )
  for( Offset k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k ) {
   if constexpr( weighted )
    E.emplace_back( h[ k ] , u , arcWeights()[ k ] );
   else
    E.emplace_back( h[ k ] , u , W() );
   }
 return( StaticGraph( n() , E , true ) );
 }

template< class W , ArcLayout L , class Policy , class Offset >
StaticGraph< W , L , Policy , Offset >
StaticGraph< W , L , Policy , Offset >::relabel(
  const std::vector< int > & p ) const
{
 ADS_PRE( int( p.size() ) == n() );
 ADS_AUDIT( [ & ]( void ) {
  std::vector< bool > seen( n() , false );
  for( int x : p )
   if( ( x < 0 ) || ( x >= n() ) || seen[ x ] )
    return( false );
   else
    seen[ x ] = true;
  return( true );
  }() );
 std::vector< std::tuple< int , int , W > > E;
 E.reserve( std::size_t( f_m ) );
 const HeadArray h = arcHeads();
 for( int u = 0 ; u < n() ; ++u )
  for( Offset k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k ) {
   const int v = h[ k ];
   if( ! f_directed && ( v < u ) )
    continue;  // each unoriented edge once
   if constexpr( weighted )
    E.emplace_back( p[ u ] , p[ v ] , arcWeights()[ k ] );
   else
    E.emplace_back( p[ u ] , p[ v ] , W() );
   }
 return( StaticGraph( n() , E , f_directed ) );
 }

template< class W , ArcLayout L , class Policy , class Offset >
bool StaticGraph< W , L , Policy , Offset >::consistent( void ) const
{
 const std::size_t a = std::size_t( arcs() );
 if( f_off.empty() || ( f_off[ 0 ] != 0 ) ||
     ( std::size_t( f_off.back() ) != a ) ||
     ( a != ( f_directed ? 1u : 2u ) * std::size_t( f_m ) ) ||
     ( f_w.size() != ( weighted && ! interleaved ? a : 0u ) ) ||
     ( interleaved ? ! f_head.empty() : ! f_arc.empty() ) )
  return( false );
 for( int u = 0 ; u < n() ; ++u )  // all the offsets, before any head
  if( f_off[ u ] > f_off[ u + 1 ] )
   return( false );
 const HeadArray h = arcHeads();
 for( int u = 0 ; u < n() ; ++u ) {
  for( Offset k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k ) {
   const int v = h[ k ];
   if( ! hasNode( v ) || ( ( k > f_off[ u ] ) && ( h[ k - 1 ] > v ) ) )
    return( false );
   }
  }
 return( true );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- FUNCTIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

template< class W , ArcLayout L , class P , class O >
std::vector< int > bfsOrder( const StaticGraph< W , L , P , O > & g , int r )
{
 const int n = g.n();
 ADS_PRE( ( n == 0 ) || g.hasNode( r ) );
 std::vector< int > p( n , -1 ) , Q( n );
 int head = 0 , tail = 0 , next = 0;
 const O * off = g.offsets();
 const auto hd = g.arcHeads();
 for( int k = -1 ; k < n ; ++k ) {
  const int x = k < 0 ? r : k;  // r, then the least not reached
  if( ( n == 0 ) || ( p[ x ] >= 0 ) )
   continue;
  p[ x ] = next++;
  Q[ tail++ ] = x;
  while( head < tail ) {
   const int u = Q[ head++ ];
   for( O a = off[ u ] ; a < off[ u + 1 ] ; ++a ) {
    const int v = hd[ a ];
    if( p[ v ] < 0 ) {
     p[ v ] = next++;
     Q[ tail++ ] = v;
     }
    }
   }
  }
 return( p );
 }

/*--------------------------------------------------------------------------*/

template< class W , ArcLayout L , class Policy , class Offset >
template< class A >
void StaticGraph< W , L , Policy , Offset >::persistRows( A & a ,
						       std::size_t na ) const
{
 a.require(
   ( ! f_off.empty() ) && ( f_off.size() <= std::size_t( INT_MAX ) ) &&
     ( na <= std::size_t( std::numeric_limits< Offset >::max() ) - 1 ) &&
     ( f_m >= 0 ) ,
   "the sizes of a StaticGraph" );
 a.requireSize( na ,
		persistCount( std::uint64_t( f_m ) , f_directed ? 1 : 2 ) ,
		"the arcs of a StaticGraph" );
 a.require( ( ! f_off.empty() ) && ( f_off.front() == 0 ) &&
	      ( std::cmp_equal( f_off.back() , na ) ) ,
	    "the rows of a StaticGraph" );
 }

/*--------------------------------------------------------------------------*/

template< class W , ArcLayout L , class Policy , class Offset >
bool StaticGraph< W , L , Policy , Offset >::persistAudit( void ) const
{
 return( consistent() );
 }

/*--------------------------------------------------------------------------*/

template< class W , ArcLayout L , class Policy , class Offset >
template< class A >
inline void StaticGraph< W , L , Policy , Offset >::persist( A & a )
{
 if constexpr( interleaved ) {
  // the file of the separate layout, the pairs split into the two arrays
  // on writing and joined again on reading
  std::vector< int , MappableAllocator< int > > h;
  std::vector< W , MappableAllocator< W > > w;
  if constexpr( ! A::loading ) {
   h.reserve( f_arc.size() );
   w.reserve( f_arc.size() );
   for( const WeightedArc< W > & x : f_arc ) {
    h.push_back( x.to );
    w.push_back( x.w );
    }
   }
  a( f_directed , f_off , h , w , f_m );
  persistRows( a , h.size() );
  a.requireSize( w.size() , persistCount( h.size() ) ,
		 "the weights of a StaticGraph" );
  if constexpr( A::loading ) {
   f_arc.resize( h.size() );
   for( std::size_t k = 0 ; k < h.size() ; ++k )
    f_arc[ k ] = WeightedArc< W >{ h[ k ] , w[ k ] };
   }
  }
 else {
  a( f_directed , f_off , f_head );
  if constexpr( weighted )
   a( f_w );
  a( f_m );
  persistRows( a , f_head.size() );
  a.requireSize( f_w.size() , persistCount( weighted ? f_head.size() : 0 ) ,
		 "the weights of a StaticGraph" );
  }
 if constexpr( A::loading && Subject::template listened< mod::Rebuilt > )
  if( f_sub.template wants< mod::Rebuilt >() )
   f_sub.tell( mod::Rebuilt{} );  // the content read anew
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File StaticGraph.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
