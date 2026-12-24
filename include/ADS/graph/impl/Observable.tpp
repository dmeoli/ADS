/*--------------------------------------------------------------------------*/
/*-------------------------- File Observable.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of ObservedGraph [see Observable.h], the coalescing of
 * the events, with their contracts.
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
/*------------------------------- THE EVENTS -------------------------------*/
/*--------------------------------------------------------------------------*/

namespace detail
{

/// the key of the hash of an edge
inline std::uint64_t edgeKey( int u , int v )
{
 return( ( std::uint64_t( std::uint32_t( u ) ) << 32 ) | std::uint32_t( v ) );
 }

}  // end( namespace detail )

template< class W >
std::pair< int , int > endsOf( const GraphEvent< W > & e )
{
 return( std::visit(
   []( const auto & x ) -> std::pair< int , int > {
    if constexpr( requires { x.h.v; } )
     return( std::pair< int , int >( x.h.u , x.h.v ) );
    else
     return( std::pair< int , int >( -1 , -1 ) );
    } ,
   e ) );
 }

template< class W >
std::vector< GraphEvent< W > >
coalesce( std::span< const GraphEvent< W > > E )
{
 // the rule of the batches, each event pushed on the chain of its node or
 // of its arc
 return( mod::coalesce_traits< GraphModifications< W > >::coalesce( E ) );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS ObservedGraph ---------------------------*/
/*--------------------------------------------------------------------------*/

template< Graph G , class Policy >
void ObservedGraph< G , Policy >::insertEdgeTold( int u , int v ,
						 const Weight & w )
{
 const std::optional< Weight > old = f_g.weight( u , v );
 f_g.insertEdge( u , v , w );
 const auto [ a , b ] = key( u , v );
 if( ! old ) {
  const EdgeInserted< Weight > e{ { a , b } , w };
  if constexpr( Subject::template listened< EdgeInserted< Weight > > )
   if( f_sub.template live< EdgeInserted< Weight > >() )
    tell( e );
  record( e );
  }
 else {
  const WeightChanged< Weight > e{ { a , b } , *old , w };
  if constexpr( Subject::template listened< WeightChanged< Weight > > )
   if( f_sub.template live< WeightChanged< Weight > >() )
    tell( e );
  record( e );
  }
 }

template< Graph G , class Policy >
void ObservedGraph< G , Policy >::deleteEdgeTold( int u , int v )
{
 const std::optional< Weight > old = f_g.weight( u , v );
 f_g.deleteEdge( u , v );
 if( old ) {
  const auto [ a , b ] = key( u , v );
  const EdgeDeleted< Weight > e{ { a , b } , *old };
  if constexpr( Subject::template listened< EdgeDeleted< Weight > > )
   if( f_sub.template live< EdgeDeleted< Weight > >() )
    tell( e );
  record( e );
  }
 }

template< Graph G , class Policy >
void ObservedGraph< G , Policy >::deleteNode( int u )
 requires DynamicGraph< G >
{
 ADS_PRE( f_g.hasNode( u ) );
 if constexpr( Subject::template listened< EdgeDeleted< Weight > > ) {
  if( f_sub.template live< EdgeDeleted< Weight > >() ) {
   // the edges of u, out of it and, if oriented, into it:
   // \f$ O( n + m ) \f$, as the deletion of the node in g
   std::vector< std::pair< int , Weight > > out , in;
   f_g.forEachEdge(
     u , [ & ]( int v , const Weight & w ) { out.emplace_back( v , w ); } );
   if( f_g.directed() )
    for( int x : f_g.V() )
     if( x != u )
      if( const auto w = f_g.weight( x , u ) )
       in.emplace_back( x , *w );
   f_g.deleteNode( u );
   for( const auto & [ v , w ] : out ) {
    const auto [ a , b ] = key( u , v );
    tell( EdgeDeleted< Weight >{ { a , b } , w } );
    }
   for( const auto & [ x , w ] : in )
    tell( EdgeDeleted< Weight >{ { x , u } , w } );
   }
  else
   f_g.deleteNode( u );
  }
 else
  f_g.deleteNode( u );
 if constexpr( Subject::template listened< NodeDeleted > )
  if( f_sub.template live< NodeDeleted >() )
   tell( NodeDeleted{ u , {} } );
 record( NodeDeleted{ u , {} } );  // the batch can no longer be undone
 }

template< Graph G , class Policy >
bool ObservedGraph< G , Policy >::setWeightTold( int u , int v ,
						const Weight & w )
{
 std::optional< Weight > old = f_g.weight( u , v );
 if constexpr( requires { f_g.setWeight( u , v , w ); } ) {
  if( ! f_g.setWeight( u , v , w ) )
   return( false );
  }
 else {
  if( ! old )
   return( false );
  f_g.insertEdge( u , v , w );  // only the weight changes
  }
 const auto [ a , b ] = key( u , v );
 const WeightChanged< Weight > e{ { a , b } , *old , w };
 if constexpr( Subject::template listened< WeightChanged< Weight > > )
  if( f_sub.template live< WeightChanged< Weight > >() )
   tell( e );
 record( e );
 return( true );
 }

template< Graph G , class Policy >
bool ObservedGraph< G , Policy >::revertible( std::size_t t ) const
 requires( Subject::collects )
{
 if( t > f_undo.size() )
  return( false );
 for( std::size_t i = t ; i < f_undo.size() ; ++i )
  if( ( kindOf( f_undo[ i ] ) & GraphEvents::EDGES ) == 0 )
   return( false );  // a node: no inverse
 return( true );
 }

template< Graph G , class Policy >
void ObservedGraph< G , Policy >::rollback( std::size_t t )
 requires( Subject::collects )
{
 ADS_PRE( revertible( t ) );
 const std::vector< Event > R( f_undo.begin() + std::ptrdiff_t( t ) ,
			       f_undo.end() );
 for( auto it = R.rbegin() ; it != R.rend() ; ++it )
  std::visit(
    [ & ]( const auto & x ) {
     if constexpr( mod::invertible< std::decay_t< decltype( x ) > > )
      apply( inverse( x ) );
     } ,
    *it );
 f_undo.resize( t );  // the changes of the undo too
 }

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File Observable.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
