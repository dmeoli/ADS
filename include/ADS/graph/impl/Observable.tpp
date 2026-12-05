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

template< class W >
std::pair< int , int > endsOf( const GraphEvent< W > & e )
{
 return( std::visit(
   []( const auto & x ) -> std::pair< int , int > {
    if constexpr( requires { x.v; } )
     return( std::pair< int , int >( x.u , x.v ) );
    else
     return( std::pair< int , int >( -1 , -1 ) );
    } ,
   e ) );
 }

namespace detail
{

/// whether two weights are equal, never if W has no ==
template< class W >
bool sameWeight( const W & a , const W & b )
{
 if constexpr( std::equality_comparable< W > )
  return( a == b );
 else
  return( false );
 }

/// the key of the hash of an edge
inline std::uint64_t edgeKey( int u , int v )
{
 return( ( std::uint64_t( std::uint32_t( u ) ) << 32 ) | std::uint32_t( v ) );
 }

/// the weight of the edge of \f$ e \f$ before it, none if it was absent
template< class W >
std::optional< W > edgeBefore( const GraphEvent< W > & e )
{
 if( const auto * x = std::get_if< EdgeDeleted< W > >( &e ) )
  return( x->w );
 if( const auto * x = std::get_if< WeightChanged< W > >( &e ) )
  return( x->from );
 return( std::nullopt );
 }

/// the weight of the edge of \f$ e \f$ after it, none if it is absent
template< class W >
std::optional< W > edgeAfter( const GraphEvent< W > & e )
{
 if( const auto * x = std::get_if< EdgeInserted< W > >( &e ) )
  return( x->w );
 if( const auto * x = std::get_if< WeightChanged< W > >( &e ) )
  return( x->to );
 return( std::nullopt );
 }

/// the event of the edge \f$ ( u , v ) \f$ from the weight \f$ b \f$
/// to the weight \f$ a \f$ (none for an absent edge), by (8) of
/// \ref theory_graph_dynamic, nothing if the two are the same
template< class W >
std::optional< GraphEvent< W > > edgeEvent( int u , int v ,
					    const std::optional< W > & b ,
					    const std::optional< W > & a )
{
 if( ! b && a )
  return( GraphEvent< W >( EdgeInserted< W >{ u , v , *a } ) );
 if( b && ! a )
  return( GraphEvent< W >( EdgeDeleted< W >{ u , v , *b } ) );
 if( b && a && ! sameWeight( *b , *a ) )
  return( GraphEvent< W >( WeightChanged< W >{ u , v , *b , *a } ) );
 return( std::nullopt );
 }

}  // end( namespace detail )

template< class W >
std::vector< GraphEvent< W > >
coalesce( std::span< const GraphEvent< W > > E )
{
 using Event = GraphEvent< W >;
 // the events of an edge composed by its state before the first and
 // after the last, by coalesceByKey() with every pair commuting, since
 // the nodes are put in order below; those on the nodes kept in place
 const auto key = []( const Event & e ) -> std::optional< std::uint64_t > {
  const auto [ u , v ] = endsOf( e );
  if( u < 0 )
   return( std::nullopt );
  return( detail::edgeKey( u , v ) );
  };
 const auto compose = []( const Event & y ,
			  const Event & x ) -> std::optional< Event > {
  const auto [ u , v ] = endsOf( y );
  return( detail::edgeEvent< W >( u , v , detail::edgeBefore( y ) ,
				   detail::edgeAfter( x ) ) );
  };
 const std::vector< Event > N = mod::coalesceByKey< GraphModifications< W > >(
   E , key , compose , mod::commute_all() );

 // the nodes born and gone, by their names (no node allocated per key)
 std::vector< int > ins , del;
 FlatHashTable< int , bool > born;
 FlatHashTable< int , bool > gone;
 for( const auto & e : N ) {
  if( const auto * x = std::get_if< NodeInserted >( &e ) ) {
   ins.push_back( x->u );
   born.insert( x->u , true );
   }
  else if( const auto * x = std::get_if< NodeDeleted >( &e ) ) {
   if( born.contains( x->u ) )
    gone.insert( x->u , true );  // inserted and deleted: no trace
   else
    del.push_back( x->u );
   }
  }

 std::vector< Event > out;
 out.reserve( N.size() );
 for( int u : ins )
  if( ! gone.contains( u ) )
   out.emplace_back( NodeInserted{ u } );
 for( const auto & e : N ) {
  const auto [ u , v ] = endsOf( e );
  if( ( u < 0 ) || gone.contains( u ) || gone.contains( v ) )
   continue;
  if( const auto * c = std::get_if< WeightChanged< W > >( &e ) )
   if( detail::sameWeight( c->from , c->to ) )
    continue;  // a touch
  out.push_back( e );
  }
 for( int u : del )
  out.emplace_back( NodeDeleted{ u } );
 return( out );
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
  if constexpr( Subject::template listened< EdgeInserted< Weight > > )
   if( f_sub.template live< EdgeInserted< Weight > >() )
    tell( EdgeInserted< Weight >{ a , b , w } );
  }
 else if constexpr( Subject::template listened< WeightChanged< Weight > > )
  if( f_sub.template live< WeightChanged< Weight > >() )
   tell( WeightChanged< Weight >{ a , b , *old , w } );
 }

template< Graph G , class Policy >
void ObservedGraph< G , Policy >::deleteEdgeTold( int u , int v )
{
 const std::optional< Weight > old = f_g.weight( u , v );
 f_g.deleteEdge( u , v );
 if( old ) {
  const auto [ a , b ] = key( u , v );
  tell( EdgeDeleted< Weight >{ a , b , *old } );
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
    tell( EdgeDeleted< Weight >{ a , b , w } );
    }
   for( const auto & [ x , w ] : in )
    tell( EdgeDeleted< Weight >{ x , u , w } );
   }
  else
   f_g.deleteNode( u );
  }
 else
  f_g.deleteNode( u );
 if constexpr( Subject::template listened< NodeDeleted > )
  if( f_sub.template live< NodeDeleted >() )
   tell( NodeDeleted{ u } );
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
 tell( WeightChanged< Weight >{ a , b , *old , w } );
 return( true );
 }

template< Graph G , class Policy >
bool ObservedGraph< G , Policy >::revertible( std::size_t t ) const
 requires( Subject::collects )
{
 const auto B = f_sub.collected();
 if( ( t > B.size() ) || ( f_sub.mask() != GraphEvents::ALL ) )
  return( false );
 for( std::size_t i = t ; i < B.size() ; ++i )
  if( ( kindOf( B[ i ] ) & GraphEvents::EDGES ) == 0 )
   return( false );  // a node: no inverse
 return( true );
 }

template< Graph G , class Policy >
void ObservedGraph< G , Policy >::rollback( std::size_t t )
 requires( Subject::collects )
{
 ADS_PRE( revertible( t ) );
 const auto B = f_sub.collected();
 const std::vector< Event > R( B.begin() + std::ptrdiff_t( t ) , B.end() );
 for( auto it = R.rbegin() ; it != R.rend() ; ++it )
  std::visit(
    [ & ]( const auto & x ) {
     if constexpr( mod::invertible< std::decay_t< decltype( x ) > > )
      apply( inverse( x ) );
     } ,
    *it );
 }

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File Observable.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
