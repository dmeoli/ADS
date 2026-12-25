/*--------------------------------------------------------------------------*/
/*--------------------------- File ListGraph.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of ListGraph [see ListGraph.h], with their contracts.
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

template< class W , class T , class Policy >
ListGraph< W , T , Policy >::ListGraph( int n , bool directed )
    : B( n , directed ) , f_adj( n )
{
 ADS_INVARIANT( consistent() );
 }

template< class W , class T , class Policy >
template< class... O >
 requires( sizeof...( O ) > 0 )
ListGraph< W , T , Policy >::ListGraph( int n , bool directed , O &... o )
    : B( n , directed ) , f_adj( n ) , f_sub( o... )
{
 ADS_INVARIANT( consistent() );
 }

template< class W , class T , class Policy >
int ListGraph< W , T , Policy >::insertNode( const T & t )
{
 f_adj.emplace_back();
 const int u = B::addNode( t );
 ADS_POST( f_adj[ u ].empty() );
 if constexpr( Subject::template listened< NodeInserted > )
  if( f_sub.template wants< NodeInserted >() ) [[unlikely]]
   f_sub.tell( NodeInserted{ u , {} } );
 return( u );
 }

template< class W , class T , class Policy >
void ListGraph< W , T , Policy >::put( int u , int v , const W & w )
{
 B::edge( u , v );
 if( ! set( u , v , w ) ) {
  f_adj[ u ].insert( f_adj[ u ].next( f_adj[ u ].tail() ) , { v , w } );
  if( ! B::f_directed )
   f_adj[ v ].insert( f_adj[ v ].next( f_adj[ v ].tail() ) , { u , w } );
  ++B::f_m;
  }
 else if( ! B::f_directed )
  set( v , u , w );
 ADS_POST( hasEdge( u , v ) );
 ADS_INVARIANT( consistentAt( u , v ) && consistentAt( v , u ) );
 }

template< class W , class T , class Policy >
void ListGraph< W , T , Policy >::cut( int u , int v )
{
 B::edge( u , v );
 if( erase( u , v ) ) {
  if( ! B::f_directed )
   erase( v , u );
  --B::f_m;
  }
 ADS_POST( ! hasEdge( u , v ) );
 ADS_INVARIANT( consistentAt( u , v ) && consistentAt( v , u ) );
 }

template< class W , class T , class Policy >
void ListGraph< W , T , Policy >::deleteNode( int u )
{
 if constexpr( Subject::template listened< EdgeDeleted< W > > ||
	       Subject::template listened< NodeDeleted > )
  if( f_sub.template wants< EdgeDeleted< W > >() ||
      f_sub.template wants< NodeDeleted >() ) [[unlikely]] {
   deleteNodeCold( u );
   return;
   }
 drop( u );
 }

template< class W , class T , class Policy >
void ListGraph< W , T , Policy >::drop( int u )
{
 B::check( u );
 for( int v = 0 ; v < B::bound() ; ++v )
  if( B::f_alive[ v ] && ( v != u ) && erase( v , u ) && B::f_directed )
   --B::f_m;
 for( auto p = f_adj[ u ].head() ; ! f_adj[ u ].finished( p ) ;
      p = f_adj[ u ].remove( p ) )
  --B::f_m;
 B::f_alive[ u ] = false;
 --B::f_n;
 ADS_POST( ! B::hasNode( u ) );
 ADS_INVARIANT( consistent() );
 }

template< class W , class T , class Policy >
template< Graph G >
void ListGraph< W , T , Policy >::reverseOf( const G & g )
{
 ADS_PRE( ( B::bound() == g.bound() ) && ( B::m() == 0 ) &&
	  ( B::f_directed == g.directed() ) );
 for( int u = 0 ; u < g.bound() ; ++u )
  if( ! g.hasNode( u ) && B::f_alive[ u ] ) {
   B::f_alive[ u ] = false;
   --B::f_n;
   }
 for( int u = 0 ; u < g.bound() ; ++u )
  if( g.hasNode( u ) )
   g.forEachAdj( u , [ & ]( int v ) {
    auto & L = f_adj[ v ];
    if( ( v == u ) || ( ! L.empty() && ( L.read( L.tail() ).first == u ) ) )
     return;  // a loop, or a parallel arc
    L.insert( L.next( L.tail() ) , { u , W() } );
    if( B::f_directed || ( u < v ) )
     ++B::f_m;
    } );
 ADS_INVARIANT( consistent() );
 }

template< class W , class T , class Policy >
void ListGraph< W , T , Policy >::deleteNodeCold( int u )
{
 B::check( u );
 // the edges of u, out of it and into it, when their deletions are told:
 // O( n + m ), as the deletion
 std::vector< std::pair< mod::Arc<> , W > > gone;
 if( f_sub.template wants< EdgeDeleted< W > >() ) {
  for( const auto & [ v , w ] : f_adj[ u ] )
   gone.emplace_back( detail::arcOf( B::f_directed , u , v ) , w );
  if( B::f_directed )
   for( int x = 0 ; x < B::bound() ; ++x )
    if( B::f_alive[ x ] && ( x != u ) )
     if( const auto w = weight( x , u ) )
      gone.emplace_back( mod::Arc<>{ x , u } , *w );
  }
 drop( u );
 for( const auto & [ a , w ] : gone )
  f_sub.tell( EdgeDeleted< W >{ a , w } );
 if( f_sub.template wants< NodeDeleted >() )
  f_sub.tell( NodeDeleted{ u , {} } );
 }

template< class W , class T , class Policy >
void ListGraph< W , T , Policy >::insertEdgeCold( int u , int v , const W & w )
{
 const std::optional< W > old = weight( u , v );
 put( u , v , w );
 const mod::Arc<> a = detail::arcOf( B::f_directed , u , v );
 if( ! old ) {
  if( f_sub.template wants< EdgeInserted< W > >() )
   f_sub.tell( EdgeInserted< W >{ a , w } );
  }
 else if( f_sub.template wants< WeightChanged< W > >() )
  f_sub.tell( WeightChanged< W >{ a , *old , w } );
 }

template< class W , class T , class Policy >
void ListGraph< W , T , Policy >::deleteEdgeCold( int u , int v )
{
 const std::optional< W > old = weight( u , v );
 cut( u , v );
 if( old )
  f_sub.tell( EdgeDeleted< W >{ detail::arcOf( B::f_directed , u , v ) ,
				*old } );
 }

template< class W , class T , class Policy >
bool ListGraph< W , T , Policy >::hasEdge( int u , int v ) const
{
 return( B::hasNode( u ) && B::hasNode( v ) && find( u , v ) );
 }

template< class W , class T , class Policy >
std::optional< W > ListGraph< W , T , Policy >::weight( int u , int v ) const
{
 if( ! B::hasNode( u ) )
  return( std::nullopt );
 const auto & L = f_adj[ u ];
 for( auto p = L.head() ; ! L.finished( p ) ; p = L.next( p ) )
  if( L.read( p ).first == v )
   return( L.read( p ).second );
 return( std::nullopt );
 }

template< class W , class T , class Policy >
std::vector< int > ListGraph< W , T , Policy >::adj( int u ) const
{
 std::vector< int > out;
 forEachAdj( u , [ & ]( int v ) { out.push_back( v ); } );
 return( out );
 }

template< class W , class T , class Policy >
std::vector< int > ListGraph< W , T , Policy >::inAdj( int u ) const
{
 ( void )B::check( u );
 std::vector< int > in;
 if( ! B::directed() ) {
  in = adj( u );
  std::sort( in.begin() , in.end() );
  return( in );
  }
 for( int v = 0 ; v < B::bound() ; ++v )
  if( B::hasNode( v ) )
   forEachAdj( v , [ & ]( int w ) {
    if( w == u )
     in.push_back( v );
    } );
 return( in );
 }

template< class W , class T , class Policy >
template< class F >
ADS_ALWAYS_INLINE void ListGraph< W , T , Policy >::forEachAdj( int u ,
							      F && f ) const
{
 const auto & L = f_adj[ B::check( u ) ];
 for( auto p = L.head() ; ! L.finished( p ) ; p = L.next( p ) )
  f( L.read( p ).first );
 }

template< class W , class T , class Policy >
template< class F >
ADS_ALWAYS_INLINE void ListGraph< W , T , Policy >::forEachEdge( int u ,
							       F && f ) const
{
 const auto & L = f_adj[ B::check( u ) ];
 for( auto p = L.head() ; ! L.finished( p ) ; p = L.next( p ) )
  f( L.read( p ).first , L.read( p ).second );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ THE LISTS ---------------------------------*/
/*--------------------------------------------------------------------------*/

template< class W , class T , class Policy >
bool ListGraph< W , T , Policy >::find( int u , int v ) const
{
 return( weight( u , v ).has_value() );
 }

template< class W , class T , class Policy >
bool ListGraph< W , T , Policy >::set( int u , int v , const W & w )
{
 auto & L = f_adj[ u ];
 for( auto p = L.head() ; ! L.finished( p ) ; p = L.next( p ) )
  if( L.read( p ).first == v ) {
   L.write( p , { v , w } );
   return( true );
   }
 return( false );
 }

template< class W , class T , class Policy >
bool ListGraph< W , T , Policy >::erase( int u , int v )
{
 auto & L = f_adj[ u ];
 for( auto p = L.head() ; ! L.finished( p ) ; p = L.next( p ) )
  if( L.read( p ).first == v ) {
   L.remove( p );
   return( true );
   }
 return( false );
 }

template< class W , class T , class Policy >
bool ListGraph< W , T , Policy >::consistent( void ) const
{
 if( ! B::nodesCounted() || ( f_adj.size() != B::f_alive.size() ) )
  return( false );
 long count = 0;
 std::vector< int > seen( B::bound() , -1 );
 for( int u = 0 ; u < B::bound() ; ++u ) {
  const auto & L = f_adj[ u ];
  if( ! B::f_alive[ u ] ) {
   if( ! L.empty() )
    return( false );
   continue;
   }
  for( auto p = L.head() ; ! L.finished( p ) ; p = L.next( p ) ) {
   const int v = L.read( p ).first;
   if( ! B::hasNode( v ) || ( v == u ) || ( seen[ v ] == u ) )
    return( false );
   seen[ v ] = u;
   if( ! B::f_directed ) {
    const auto w = weight( v , u );
    if( ! w )
     return( false );
    if constexpr( std::equality_comparable< W > )
     if( ! ( *w == L.read( p ).second ) )
      return( false );
    }
   ++count;
   }
  }
 return( count == ( B::f_directed ? 1 : 2 ) * long( B::f_m ) );
 }

template< class W , class T , class Policy >
bool ListGraph< W , T , Policy >::consistentAt( int u , int v ) const
{
 std::vector< int > A;
 for( auto p = f_adj[ u ].head() ; ! f_adj[ u ].finished( p ) ;
      p = f_adj[ u ].next( p ) )
  A.push_back( f_adj[ u ].read( p ).first );
 std::sort( A.begin() , A.end() );
 if( std::adjacent_find( A.begin() , A.end() ) != A.end() )
  return( false );
 for( int x : A )
  if( ( x == u ) || ! B::hasNode( x ) )
   return( false );
 if( B::f_directed )
  return( true );
 const auto a = weight( u , v ) , b = weight( v , u );
 if( a.has_value() != b.has_value() )
  return( false );
 if constexpr( std::equality_comparable< W > )
  if( a && ! ( *a == *b ) )
   return( false );
 return( true );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------- End File ListGraph.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
