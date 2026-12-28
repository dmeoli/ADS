/*--------------------------------------------------------------------------*/
/*-------------------------- File ArrayGraph.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of ArrayGraph [see ArrayGraph.h], with their contracts.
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
/*---------------------------- THE OPERATIONS ------------------------------*/
/*--------------------------------------------------------------------------*/

template< class W , class Policy >
ArrayGraph< W , Policy >::ArrayGraph(
  int n , const std::vector< std::tuple< int , int , W > > & E ,
  bool directed )
    : f_directed( directed )
{
 build( n , E );
 }

template< class W , class Policy >
void ArrayGraph< W , Policy >::build(
  int n , const std::vector< std::tuple< int , int , W > > & E )
{
 const bool directed = f_directed;
 ADS_PRE( n >= 0 );
 // the arcs, two for an unoriented edge, counted and placed by int
 if( E.size() > std::size_t( std::numeric_limits< int >::max() - 1 ) /
		  ( directed ? 1 : 2 ) )
  throw( std::length_error( "ArrayGraph: INT_MAX arcs or more" ) );
 // the arcs in the order of E, both ways if unoriented, by one counting
 // sort by tail [see CsrRows.h], each written once
 const auto arcs = [ & ]( auto && f ) {
  for( const auto & [ u , v , w ] : E ) {
   ADS_PRE( ( u >= 0 ) && ( u < n ) && ( v >= 0 ) && ( v < n ) && ( u != v ) );
   f( u , v , w );
   if( ! directed )
    f( v , u , w );
   }
  };
 const std::size_t na = ( directed ? 1 : 2 ) * E.size();
 f_off.resize( std::size_t( n ) + 1 );
 f_to.resize( na );
 f_w.resize( na );
 scatterRows( std::size_t( n ) , f_off.data() , arcs ,
	      [ & ]( int p , int v , const W & w ) {
	       f_to[ std::size_t( p ) ] = v;
	       f_w[ std::size_t( p ) ] = w;
	       } );
 f_m = int( E.size() );
 ADS_INVARIANT( consistent() );
 }

template< class W , class Policy >
template< Graph G >
ArrayGraph< W , Policy >::ArrayGraph( const G & g )
    : ArrayGraph( g.bound() , edges( g ) , g.directed() )
{ }

template< class W , class Policy >
bool ArrayGraph< W , Policy >::hasNode( int u ) const
{
 return( ( u >= 0 ) && ( u < n() ) );
 }

template< class W , class Policy >
std::vector< int > ArrayGraph< W , Policy >::V( void ) const
{
 std::vector< int > out( n() );
 for( int u = 0 ; u < n() ; ++u )
  out[ u ] = u;
 return( out );
 }

template< class W , class Policy >
std::vector< int > ArrayGraph< W , Policy >::adj( int u ) const
{
 ADS_PRE( hasNode( u ) );
 return( std::vector< int >( f_to.begin() + f_off[ u ] ,
			      f_to.begin() + f_off[ u + 1 ] ) );
 }

template< class W , class Policy >
template< class F >
ADS_ALWAYS_INLINE void ArrayGraph< W , Policy >::forEachAdj( int u ,
							    F && f ) const
{
 ADS_PRE( hasNode( u ) );
 for( int k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k )
  f( f_to[ k ] );
 }

template< class W , class Policy >
template< class F >
ADS_ALWAYS_INLINE void ArrayGraph< W , Policy >::forEachEdge( int u ,
							     F && f ) const
{
 ADS_PRE( hasNode( u ) );
 for( int k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k )
  f( f_to[ k ] , f_w[ k ] );
 }

template< class W , class Policy >
std::optional< W > ArrayGraph< W , Policy >::weight( int u , int v ) const
{
 if( ! hasNode( u ) )
  return( std::nullopt );
 for( int k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k )
  if( f_to[ k ] == v )
   return( f_w[ k ] );
 return( std::nullopt );
 }

template< class W , class Policy >
bool ArrayGraph< W , Policy >::assign( int u , int v , const W & w )
{
 ADS_PRE( hasNode( u ) && hasNode( v ) );
 // the first arc ( u , v ) of the row of u, and its twin if unoriented
 auto set = [ & ]( int a , int b ) {
  for( int k = f_off[ a ] ; k < f_off[ a + 1 ] ; ++k )
   if( f_to[ k ] == b ) {
    f_w[ k ] = w;
    return( true );
    }
  return( false );
  };
 if( ! set( u , v ) )
  return( false );
 if( ! f_directed )
  set( v , u );
 return( true );
 }

template< class W , class Policy >
bool ArrayGraph< W , Policy >::setWeightCold( int u , int v , const W & w )
{
 const std::optional< W > old = weight( u , v );
 if( ! assign( u , v , w ) )
  return( false );
 f_sub.tell(
   WeightChanged< W >{ detail::arcOf( f_directed , u , v ) , *old , w } );
 return( true );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE VECTORS -------------------------------*/
/*--------------------------------------------------------------------------*/

template< class W , class Policy >
template< class G >
std::vector< std::tuple< int , int , W > >
ArrayGraph< W , Policy >::edges( const G & g )
{
 std::vector< std::tuple< int , int , W > > E;
 for( int u : g.V() )
  if constexpr( requires { g.forEachEdge( u ,
					  []( int , const auto & ) { } ); } )
   g.forEachEdge( u , [ & ]( int v , const auto & w ) {
    if( g.directed() || ( u < v ) )
     E.emplace_back( u , v , W( w ) );
    } );
  else  // a graph with no weights, as PackedGraph and IncidenceGraph
   g.forEachAdj( u , [ & ]( int v ) {
    if( g.directed() || ( u < v ) )
     E.emplace_back( u , v , W() );
    } );
 return( E );
 }

template< class W , class Policy >
bool ArrayGraph< W , Policy >::consistent( void ) const
{
 if( f_off.empty() || ( f_off[ 0 ] != 0 ) ||
     ( std::size_t( f_off.back() ) != f_to.size() ) ||
     ( f_to.size() != f_w.size() ) )
  return( false );
 for( std::size_t u = 0 ; u + 1 < f_off.size() ; ++u )
  if( f_off[ u ] > f_off[ u + 1 ] )
   return( false );
 for( int v : f_to )
  if( ! hasNode( v ) )
   return( false );
 return( f_to.size() == ( f_directed ? 1u : 2u ) * std::size_t( f_m ) );
 }

/*--------------------------------------------------------------------------*/

template< class W , class Policy >
std::span< const int > ArrayGraph< W , Policy >::neighbors( int u ) const
{
 ADS_PRE( hasNode( u ) );
 const auto k = std::size_t( f_off[ u + 1 ] - f_off[ u ] );
 return( std::span< const int >( f_to.data() + f_off[ u ] , k ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File ArrayGraph.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
