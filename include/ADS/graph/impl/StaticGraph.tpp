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

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------------ CONSTRUCTION ------------------------------*/
/*--------------------------------------------------------------------------*/

template< class W , ArcLayout L , class Policy >
template< class Edges , class Get >
void StaticGraph< W , L , Policy >::build( int n , const Edges & E ,
					   Get && get )
{
 ADS_PRE( n >= 0 );
 const std::size_t na = ( f_directed ? 1 : 2 ) * E.size();
 checkLimit( na , std::uint64_t( INT_MAX ) - 1 ,
	     "StaticGraph: INT_MAX arcs or more" );
 // the arcs by head, then stably by tail: the rows come out sorted
 std::vector< int > cnt( std::size_t( n ) + 1 , 0 );
 for( const auto & e : E ) {
  const auto [ u , v , w ] = get( e );
  ADS_PRE( ( u >= 0 ) && ( u < n ) && ( v >= 0 ) && ( v < n ) && ( u != v ) );
  ++cnt[ v + 1 ];
  if( ! f_directed )
   ++cnt[ u + 1 ];
  }
 for( int v = 0 ; v < n ; ++v )
  cnt[ v + 1 ] += cnt[ v ];
 // the arcs by head, each with its weight
 struct Item
 {
  int u , v;                   // the tail and the head
  ADS_NO_UNIQUE_ADDRESS W w;  // the weight
  };
 std::vector< Item > byHead( na );
 for( const auto & e : E ) {
  const auto [ u , v , w ] = get( e );
  byHead[ cnt[ v ]++ ] = Item{ u , v , W( w ) };
  if( ! f_directed )
   byHead[ cnt[ u ]++ ] = Item{ v , u , W( w ) };
  }
 f_off.assign( std::size_t( n ) + 1 , 0 );
 for( const Item & a : byHead )
  ++f_off[ a.u + 1 ];
 for( int u = 0 ; u < n ; ++u )
  f_off[ u + 1 ] += f_off[ u ];
 if constexpr( interleaved )
  f_arc.resize( na );
 else
  f_head.resize( na );
 if constexpr( weighted && ( ! interleaved ) )
  f_w.resize( na );
 std::vector< int > next( f_off.begin() , f_off.end() - 1 );
 for( const Item & a : byHead ) {
  const int p = next[ a.u ]++;
  if constexpr( interleaved )
   f_arc[ p ] = WeightedArc< W >{ a.v , a.w };
  else {
   f_head[ p ] = a.v;
   if constexpr( weighted )
    f_w[ p ] = a.w;
   }
  }
 f_m = int( E.size() );
 ADS_INVARIANT( consistent() );
 }

template< class W , ArcLayout L , class Policy >
StaticGraph< W , L , Policy >::StaticGraph(
  int n , const std::vector< std::tuple< int , int , W > > & E ,
  bool directed )
    : f_directed( directed )
{
 build( n , E , []( const auto & e ) { return( e ); } );
 }

template< class W , ArcLayout L , class Policy >
StaticGraph< W , L , Policy >::StaticGraph(
  int n , const std::vector< std::pair< int , int > > & E , bool directed )
 requires( ! weighted )
    : f_directed( directed )
{
 build( n , E , []( const auto & e ) {
  return( std::tuple< int , int , W >( e.first , e.second , W() ) );
  } );
 }

template< class W , ArcLayout L , class Policy >
template< class... O >
 requires( sizeof...( O ) > 0 )
StaticGraph< W , L , Policy >::StaticGraph(
  int n , const std::vector< std::tuple< int , int , W > > & E ,
  bool directed ,
  O &... o )
    : f_directed( directed ) , f_sub( o... )
{
 build( n , E , []( const auto & e ) { return( e ); } );
 }

template< class W , ArcLayout L , class Policy >
template< Graph G >
StaticGraph< W , L , Policy >::StaticGraph( const G & g )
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
 build( g.bound() , E , []( const auto & e ) { return( e ); } );
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- THE OPERATIONS -----------------------------*/
/*--------------------------------------------------------------------------*/

template< class W , ArcLayout L , class Policy >
int StaticGraph< W , L , Policy >::degree( int u ) const
{
 ADS_PRE( hasNode( u ) );
 return( f_off[ u + 1 ] - f_off[ u ] );
 }

template< class W , ArcLayout L , class Policy >
std::vector< int > StaticGraph< W , L , Policy >::V( void ) const
{
 std::vector< int > out( n() );
 for( int u = 0 ; u < n() ; ++u )
  out[ u ] = u;
 return( out );
 }

template< class W , ArcLayout L , class Policy >
std::vector< int > StaticGraph< W , L , Policy >::adj( int u ) const
{
 ADS_PRE( hasNode( u ) );
 std::vector< int > out;
 out.reserve( degree( u ) );
 const HeadArray h = arcHeads();
 for( int k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k )
  out.push_back( h[ k ] );
 return( out );
 }

template< class W , ArcLayout L , class Policy >
template< class F >
ADS_ALWAYS_INLINE void
StaticGraph< W , L , Policy >::forEachAdj( int u , F && f ) const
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

template< class W , ArcLayout L , class Policy >
template< class F >
ADS_ALWAYS_INLINE void StaticGraph< W , L , Policy >::forEachEdge( int u ,
								 F && f ) const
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

template< class W , ArcLayout L , class Policy >
int StaticGraph< W , L , Policy >::find( int u , int v ) const
{
 if( ! hasNode( u ) )
  return( -1 );
 if constexpr( interleaved ) {
  const WeightedArc< W > * const a = f_arc.data() + f_off[ u ];
  const WeightedArc< W > * const end = f_arc.data() + f_off[ u + 1 ];
  const WeightedArc< W > * k =
    std::ranges::lower_bound( a , end , v , {} , &WeightedArc< W >::to );
  return( ( k != end ) && ( k->to == v ) ? int( k - f_arc.data() ) : -1 );
  }
 else {
  const int * const a = f_head.data() + f_off[ u ];
  const int * const end = f_head.data() + f_off[ u + 1 ];
  const int * k = std::lower_bound( a , end , v );
  return( ( k != end ) && ( *k == v ) ? int( k - f_head.data() ) : -1 );
  }
 }

template< class W , ArcLayout L , class Policy >
std::optional< W > StaticGraph< W , L , Policy >::weight( int u , int v ) const
 requires( weighted )
{
 const int k = find( u , v );
 if( k < 0 )
  return( std::nullopt );
 return( arcWeights()[ k ] );
 }

template< class W , ArcLayout L , class Policy >
bool StaticGraph< W , L , Policy >::assign( int u , int v , const W & w )
 requires( weighted )
{
 ADS_PRE( hasNode( u ) && hasNode( v ) );
 const int k = find( u , v );
 if( k < 0 )
  return( false );
 weightAt( k ) = w;
 if( ! f_directed ) {
  const int h = find( v , u );
  if( h >= 0 )
   weightAt( h ) = w;
  }
 return( true );
 }

template< class W , ArcLayout L , class Policy >
bool StaticGraph< W , L , Policy >::setWeightCold( int u , int v ,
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

template< class W , ArcLayout L , class Policy >
typename StaticGraph< W , L , Policy >::ArcRange
StaticGraph< W , L , Policy >::out( int u ) const
{
 ADS_PRE( hasNode( u ) );
 const ArcCursor a = arcData();
 return( ArcRange( a + f_off[ u ] , a + f_off[ u + 1 ] ) );
 }

template< class W , ArcLayout L , class Policy >
StaticGraph< W , L , Policy >
StaticGraph< W , L , Policy >::transpose( void ) const
{
 if( ! f_directed )
  return( *this );
 std::vector< std::tuple< int , int , W > > E;
 E.reserve( std::size_t( arcs() ) );
 const HeadArray h = arcHeads();
 for( int u = 0 ; u < n() ; ++u )
  for( int k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k ) {
   if constexpr( weighted )
    E.emplace_back( h[ k ] , u , arcWeights()[ k ] );
   else
    E.emplace_back( h[ k ] , u , W() );
   }
 return( StaticGraph( n() , E , true ) );
 }

template< class W , ArcLayout L , class Policy >
StaticGraph< W , L , Policy >
StaticGraph< W , L , Policy >::relabel( const std::vector< int > & p ) const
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
  for( int k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k ) {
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

template< class W , ArcLayout L , class Policy >
bool StaticGraph< W , L , Policy >::consistent( void ) const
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
  for( int k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k ) {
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

template< class W , ArcLayout L , class P >
std::vector< int > bfsOrder( const StaticGraph< W , L , P > & g , int r )
{
 const int n = g.n();
 ADS_PRE( ( n == 0 ) || g.hasNode( r ) );
 std::vector< int > p( n , -1 ) , Q( n );
 int head = 0 , tail = 0 , next = 0;
 const int * off = g.offsets();
 const auto hd = g.arcHeads();
 for( int k = -1 ; k < n ; ++k ) {
  const int x = k < 0 ? r : k;  // r, then the least not reached
  if( ( n == 0 ) || ( p[ x ] >= 0 ) )
   continue;
  p[ x ] = next++;
  Q[ tail++ ] = x;
  while( head < tail ) {
   const int u = Q[ head++ ];
   for( int a = off[ u ] ; a < off[ u + 1 ] ; ++a ) {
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

template< class W , ArcLayout L , class Policy >
template< class A >
void StaticGraph< W , L , Policy >::persistRows( A & a ,
						std::size_t na ) const
{
 a.require( ( ! f_off.empty() ) &&
	      ( f_off.size() <= std::size_t( INT_MAX ) ) &&
	      ( na <= std::size_t( INT_MAX ) - 1 ) && ( f_m >= 0 ) ,
	    "the sizes of a StaticGraph" );
 a.requireSize( na , persistCount( std::uint64_t( f_m ) ,
				   f_directed ? 1 : 2 ) ,
		"the arcs of a StaticGraph" );
 a.require( ( ! f_off.empty() ) && ( f_off.front() == 0 ) &&
	      ( std::cmp_equal( f_off.back() , na ) ) ,
	    "the rows of a StaticGraph" );
 }

/*--------------------------------------------------------------------------*/

template< class W , ArcLayout L , class Policy >
bool StaticGraph< W , L , Policy >::persistAudit( void ) const
{
 return( consistent() );
 }

/*--------------------------------------------------------------------------*/

template< class W , ArcLayout L , class Policy >
template< class A >
inline void StaticGraph< W , L , Policy >::persist( A & a )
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
