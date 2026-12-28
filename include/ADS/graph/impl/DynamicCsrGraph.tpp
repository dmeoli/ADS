/*--------------------------------------------------------------------------*/
/*------------------------ File DynamicCsrGraph.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of DynamicCsrGraph [see DynamicCsrGraph.h], with their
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
/*------------------------------ CONSTRUCTION ------------------------------*/
/*--------------------------------------------------------------------------*/

template< class W , class Policy , class Offset >
void DynamicCsrGraph< W , Policy , Offset >::build(
  int n , const std::vector< std::tuple< int , int , W > > & E )
{
 ADS_PRE( n >= 0 );
 checkLimit( E.size() ,
	     std::uint64_t( std::numeric_limits< Offset >::max() ) - 1 ,
	     "DynamicCsrGraph: the largest offset or more arcs" );
 const auto arcs = [ & ]( auto && f ) {
  for( const auto & [ u , v , w ] : E ) {
   ADS_PRE( ( u >= 0 ) && ( u < n ) && ( v >= 0 ) && ( v < n ) && ( u != v ) );
   f( u , v , w );
   }
  };
 f_off.resize( std::size_t( n ) + 1 );
 f_head.resize( E.size() );
 if constexpr( weighted )
  f_w.resize( E.size() );
 scatterRows( std::size_t( n ) , f_off.data() , arcs ,
	      [ & ]( Offset p , int v , const W & w ) {
	       f_head[ std::size_t( p ) ] = v;
	       if constexpr( weighted )
		f_w[ std::size_t( p ) ] = w;
	       } );
 if constexpr( weighted )
  sortRows(
    std::size_t( n ) , f_off.data() , []( int h ) { return( h ); } ,
    f_head.data() , f_w.data() );
 else
  sortRows(
    std::size_t( n ) , f_off.data() , []( int h ) { return( h ); } ,
    f_head.data() );
 buildIn();
 ADS_INVARIANT( consistent() );
 }

template< class W , class Policy , class Offset >
void DynamicCsrGraph< W , Policy , Offset >::buildIn( void )
{
 const std::size_t n = f_off.size() - 1;
 // the arcs by head, in the order of their names, hence by tail
 const auto arcs = [ & ]( auto && f ) {
  for( std::size_t u = 0 ; u < n ; ++u )
   for( Offset k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k )
    f( f_head[ std::size_t( k ) ] , k , int( u ) );
  };
 f_ioff.resize( n + 1 );
 f_iarc.resize( f_head.size() );
 f_itail.resize( f_head.size() );
 scatterRows( n , f_ioff.data() , arcs , [ & ]( Offset p , Offset k , int u ) {
  f_iarc[ std::size_t( p ) ] = k;
  f_itail[ std::size_t( p ) ] = u;
  } );
 }

template< class W , class Policy , class Offset >
DynamicCsrGraph< W , Policy , Offset >::DynamicCsrGraph(
  int n , const std::vector< std::tuple< int , int , W > > & E )
{
 build( n , E );
 }

template< class W , class Policy , class Offset >
DynamicCsrGraph< W , Policy , Offset >::DynamicCsrGraph(
  int n , const std::vector< std::pair< int , int > > & E )
 requires( ! weighted )
{
 std::vector< std::tuple< int , int , W > > T;
 T.reserve( E.size() );
 for( const auto & [ u , v ] : E )
  T.emplace_back( u , v , W() );
 build( n , T );
 }

template< class W , class Policy , class Offset >
template< class... O >
 requires( sizeof...( O ) > 0 )
DynamicCsrGraph< W , Policy , Offset >::DynamicCsrGraph(
  int n , const std::vector< std::tuple< int , int , W > > & E , O &... o )
    : f_sub( o... )
{
 build( n , E );
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- THE OPERATIONS -----------------------------*/
/*--------------------------------------------------------------------------*/

template< class W , class Policy , class Offset >
Offset DynamicCsrGraph< W , Policy , Offset >::degree( int u ) const
{
 ADS_PRE( hasNode( u ) );
 Offset d = f_off[ std::size_t( u ) + 1 ] - f_off[ std::size_t( u ) ];
 if( ! f_xfirst.empty() )
  for( Offset k = f_xfirst[ std::size_t( u ) ] ; k >= 0 ;
       k = f_xnext[ std::size_t( k ) ] )
   ++d;
 return( d );
 }

template< class W , class Policy , class Offset >
Offset DynamicCsrGraph< W , Policy , Offset >::inDegree( int v ) const
{
 ADS_PRE( hasNode( v ) );
 Offset d = f_ioff[ std::size_t( v ) + 1 ] - f_ioff[ std::size_t( v ) ];
 if( ! f_xifirst.empty() )
  for( Offset k = f_xifirst[ std::size_t( v ) ] ; k >= 0 ;
       k = f_xinext[ std::size_t( k ) ] )
   ++d;
 return( d );
 }

template< class W , class Policy , class Offset >
std::vector< int > DynamicCsrGraph< W , Policy , Offset >::V( void ) const
{
 std::vector< int > out( static_cast< std::size_t >( n() ) );
 for( int u = 0 ; u < n() ; ++u )
  out[ std::size_t( u ) ] = u;
 return( out );
 }

template< class W , class Policy , class Offset >
std::vector< int > DynamicCsrGraph< W , Policy , Offset >::adj( int u ) const
{
 ADS_PRE( hasNode( u ) );
 std::vector< int > out;
 forEachAdj( u , [ & ]( int v ) { out.push_back( v ); } );
 return( out );
 }

template< class W , class Policy , class Offset >
template< class F >
ADS_ALWAYS_INLINE void
DynamicCsrGraph< W , Policy , Offset >::forEachOut( int u , F && f ) const
{
 ADS_PRE( hasNode( u ) );
 const Offset b = f_off[ std::size_t( u ) ] ,
   e = f_off[ std::size_t( u ) + 1 ];
 const int * const h = f_head.data();
 for( Offset k = b ; k < e ; ++k )
  f( k , h[ k ] );
 if( ! f_xfirst.empty() ) [[unlikely]] {
  const Offset a0 = rowArcs();
  for( Offset k = f_xfirst[ std::size_t( u ) ] ; k >= 0 ;
       k = f_xnext[ std::size_t( k ) ] )
   f( a0 + k , f_xhead[ std::size_t( k ) ] );
  }
 }

template< class W , class Policy , class Offset >
template< class F >
ADS_ALWAYS_INLINE void
DynamicCsrGraph< W , Policy , Offset >::forEachIn( int v , F && f ) const
{
 ADS_PRE( hasNode( v ) );
 const Offset b = f_ioff[ std::size_t( v ) ] ,
	      e = f_ioff[ std::size_t( v ) + 1 ];
 for( Offset k = b ; k < e ; ++k )
  f( f_iarc[ std::size_t( k ) ] , f_itail[ std::size_t( k ) ] );
 if( ! f_xifirst.empty() ) [[unlikely]] {
  const Offset a0 = rowArcs();
  for( Offset k = f_xifirst[ std::size_t( v ) ] ; k >= 0 ;
       k = f_xinext[ std::size_t( k ) ] )
   f( a0 + k , f_xtail[ std::size_t( k ) ] );
  }
 }

template< class W , class Policy , class Offset >
template< class F >
ADS_ALWAYS_INLINE void
DynamicCsrGraph< W , Policy , Offset >::forEachAdj( int u , F && f ) const
{
 forEachOut( u , [ & ]( Offset , int v ) { f( v ); } );
 }

template< class W , class Policy , class Offset >
template< class F >
ADS_ALWAYS_INLINE void
DynamicCsrGraph< W , Policy , Offset >::forEachEdge( int u , F && f ) const
 requires( weighted )
{
 forEachOut( u , [ & ]( Offset a , int v ) { f( v , weightOf( a ) ); } );
 }

template< class W , class Policy , class Offset >
int DynamicCsrGraph< W , Policy , Offset >::head( Offset a ) const
{
 ADS_PRE( hasArc( a ) );
 return( a < rowArcs() ? f_head[ std::size_t( a ) ]
			: f_xhead[ std::size_t( a - rowArcs() ) ] );
 }

template< class W , class Policy , class Offset >
int DynamicCsrGraph< W , Policy , Offset >::tail( Offset a ) const
{
 ADS_PRE( hasArc( a ) );
 if( a >= rowArcs() )
  return( f_xtail[ std::size_t( a - rowArcs() ) ] );
 // the last row whose first place is not above a
 const auto p = std::upper_bound( f_off.begin() , f_off.end() , a );
 return( int( p - f_off.begin() ) - 1 );
 }

template< class W , class Policy , class Offset >
Offset DynamicCsrGraph< W , Policy , Offset >::find( int u , int v ) const
{
 if( ! hasNode( u ) )
  return( Offset( -1 ) );
 const int * const a = f_head.data() + f_off[ std::size_t( u ) ];
 const int * const end = f_head.data() + f_off[ std::size_t( u ) + 1 ];
 const int * k = std::lower_bound( a , end , v );
 if( ( k != end ) && ( *k == v ) )
  return( Offset( k - f_head.data() ) );
 // the overflow, the first added of the arcs ( u , v ) last in the list
 Offset r = -1;
 if( ! f_xfirst.empty() )
  for( Offset x = f_xfirst[ std::size_t( u ) ] ; x >= 0 ;
       x = f_xnext[ std::size_t( x ) ] )
   if( f_xhead[ std::size_t( x ) ] == v )
    r = rowArcs() + x;
 return( r );
 }

template< class W , class Policy , class Offset >
std::optional< W > DynamicCsrGraph< W , Policy , Offset >::weight( int u ,
								 int v ) const
 requires( weighted )
{
 const Offset a = find( u , v );
 if( a < 0 )
  return( std::nullopt );
 return( weightOf( a ) );
 }

template< class W , class Policy , class Offset >
int DynamicCsrGraph< W , Policy , Offset >::addNode( void )
{
 const int u = n();
 checkLimit( std::size_t( u ) + 1 , std::uint64_t( INT_MAX ) - 1 ,
	     "DynamicCsrGraph: INT_MAX nodes" );
 f_off.push_back( f_off.back() );
 f_ioff.push_back( f_ioff.back() );
 if( ! f_xfirst.empty() ) {
  f_xfirst.push_back( -1 );
  f_xifirst.push_back( -1 );
  }
 if constexpr( Subject::template listened< NodeInserted > )
  if( f_sub.template wants< NodeInserted >() ) [[unlikely]]
   f_sub.tell( NodeInserted{ u , {} } );
 return( u );
 }

template< class W , class Policy , class Offset >
Offset DynamicCsrGraph< W , Policy , Offset >::addArc( int u , int v ,
						     const W & w )
{
 ADS_PRE( hasNode( u ) && hasNode( v ) && ( u != v ) );
 checkLimit( std::size_t( arcs() ) + 1 ,
	     std::uint64_t( std::numeric_limits< Offset >::max() ) - 1 ,
	     "DynamicCsrGraph: the largest offset or more arcs" );
 if( f_xfirst.empty() ) {  // the fronts, at the first arc added
  f_xfirst.assign( std::size_t( n() ) , Offset( -1 ) );
  f_xifirst.assign( std::size_t( n() ) , Offset( -1 ) );
  }
 const Offset k = overflow();
 f_xtail.push_back( u );
 f_xhead.push_back( v );
 if constexpr( weighted )
  f_xw.push_back( w );
 f_xnext.push_back( f_xfirst[ std::size_t( u ) ] );
 f_xinext.push_back( f_xifirst[ std::size_t( v ) ] );
 f_xfirst[ std::size_t( u ) ] = k;
 f_xifirst[ std::size_t( v ) ] = k;
 if constexpr( Subject::template listened< EdgeInserted< W > > )
  if( f_sub.template wants< EdgeInserted< W > >() ) [[unlikely]]
   f_sub.tell( EdgeInserted< W >{ mod::Arc<>{ u , v } , w } );
 return( rowArcs() + k );
 }

template< class W , class Policy , class Offset >
void DynamicCsrGraph< W , Policy , Offset >::setWeightCold( Offset a ,
							  const W & w )
 requires( weighted )
{
 W & x = weightAt( a );
 const W old = x;
 x = w;
 f_sub.tell(
   WeightChanged< W >{ mod::Arc<>{ tail( a ) , head( a ) } , old , w } );
 }

template< class W , class Policy , class Offset >
bool DynamicCsrGraph< W , Policy , Offset >::setWeight( int u , int v ,
						      const W & w )
 requires( weighted )
{
 ADS_PRE( hasNode( u ) && hasNode( v ) );
 const Offset a = find( u , v );
 if( a < 0 )
  return( false );
 setWeightOf( a , w );
 return( true );
 }

template< class W , class Policy , class Offset >
void DynamicCsrGraph< W , Policy , Offset >::rebuild(
  std::vector< Offset > * names )
{
 const std::size_t n = f_off.size() - 1;
 const std::size_t a0 = f_head.size() , na = a0 + f_xhead.size();
 // the arcs of the rows, row by row, then those of the overflow in the
 // order of their insertion, each with its old name
 const auto arcs = [ & ]( auto && f ) {
  for( std::size_t u = 0 ; u < n ; ++u )
   for( Offset k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k )
    f( int( u ) , k );
  for( std::size_t x = 0 ; x < f_xhead.size() ; ++x )
   f( f_xtail[ x ] , Offset( a0 + x ) );
  };
 Raw< Offset > off( n + 1 );
 Raw< Offset > from( na );  // the old name of the arc of each new place
 scatterRows( n , off.data() , arcs ,
	      [ & ]( Offset p , Offset k ) { from[ std::size_t( p ) ] = k; } );
 // each row by head, stably: an arc of the overflow after those of the row
 sortRows(
   n , off.data() , [ & ]( Offset k ) { return( head( k ) ); } , from.data() );
 Raw< int > hd( na );
 Raw< W > wt( weighted ? na : 0 );
 for( std::size_t p = 0 ; p < na ; ++p ) {
  const Offset k = from[ p ];
  hd[ p ] = head( k );
  if constexpr( weighted )
   wt[ p ] = std::move( weightAt( k ) );
  }
 if( names ) {
  names->assign( na , Offset( -1 ) );
  for( std::size_t p = 0 ; p < na ; ++p )
   ( *names )[ std::size_t( from[ p ] ) ] = Offset( p );
  }
 f_off = std::move( off );
 f_head = std::move( hd );
 f_w = std::move( wt );
 f_xtail.clear();
 f_xhead.clear();
 f_xw.clear();
 f_xnext.clear();
 f_xinext.clear();
 f_xfirst.clear();
 f_xifirst.clear();
 buildIn();
 ADS_INVARIANT( consistent() );
 if constexpr( Subject::template listened< mod::Rebuilt > )
  if( f_sub.template wants< mod::Rebuilt >() )
   f_sub.tell( mod::Rebuilt{} );
 }

template< class W , class Policy , class Offset >
bool DynamicCsrGraph< W , Policy , Offset >::consistent( void ) const
{
 const std::size_t a = f_head.size() , n = f_off.size() - 1;
 if( f_off.empty() || ( f_off[ 0 ] != 0 ) ||
     ( std::size_t( f_off.back() ) != a ) ||
     ( f_w.size() != ( weighted ? a : 0u ) ) || ( f_ioff.size() != n + 1 ) ||
     ( f_ioff[ 0 ] != 0 ) || ( std::size_t( f_ioff.back() ) != a ) ||
     ( f_iarc.size() != a ) || ( f_itail.size() != a ) )
  return( false );
 for( std::size_t u = 0 ; u < n ; ++u )
  if( ( f_off[ u ] > f_off[ u + 1 ] ) || ( f_ioff[ u ] > f_ioff[ u + 1 ] ) )
   return( false );
 std::vector< char > seen( a , 0 );
 for( std::size_t u = 0 ; u < n ; ++u ) {
  for( Offset k = f_off[ u ] ; k < f_off[ u + 1 ] ; ++k ) {
   const int v = f_head[ std::size_t( k ) ];
   if( ! hasNode( v ) || ( std::size_t( v ) == u ) ||
       ( ( k > f_off[ u ] ) && ( f_head[ std::size_t( k ) - 1 ] > v ) ) )
    return( false );
   }
  for( Offset k = f_ioff[ u ] ; k < f_ioff[ u + 1 ] ; ++k ) {
   const Offset x = f_iarc[ std::size_t( k ) ];
   if( ( x < 0 ) || ( std::size_t( x ) >= a ) || seen[ std::size_t( x ) ] ||
       ( std::size_t( f_head[ std::size_t( x ) ] ) != u ) ||
       ( tail( x ) != f_itail[ std::size_t( k ) ] ) )
    return( false );
   seen[ std::size_t( x ) ] = 1;
   }
  }
 return( true );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File DynamicCsrGraph.tpp ---------------------*/
/*--------------------------------------------------------------------------*/
