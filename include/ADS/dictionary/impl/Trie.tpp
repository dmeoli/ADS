/*--------------------------------------------------------------------------*/
/*----------------------------- File Trie.tpp ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of Trie and RadixTree [see Trie.h], with their contracts.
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

template< class Node >
void detail::freeBelow( Node & x ) noexcept
{
 try {
  std::vector< std::unique_ptr< Node > > S;
  auto take = [ & ]( Node & y ) {  // the children with children kept
   for( auto & e : y.next )
    if( ! e.second->next.empty() )
     S.push_back( std::move( e.second ) );
   y.next.clear();
   };
  take( x );
  while( ! S.empty() ) {
   std::unique_ptr< Node > n = std::move( S.back() );
   S.pop_back();
   take( *n );
   }  // n freed with no child
  }
 catch( ... ) { }  // the rest freed by the destructors
 }

/*--------------------------------------------------------------------------*/
/*--------------------------------- TRIE -----------------------------------*/
/*--------------------------------------------------------------------------*/

template< class V >
auto Trie< V >::find( std::string_view p ) const -> const Node *
{
 const Node * x = &f_root;
 for( char c : p ) {
  const auto it = x->next.find( c );
  if( it == x->next.end() )
   return( nullptr );
  x = it->second.get();
  }
 return( x );
 }

template< class V >
std::optional< V > Trie< V >::lookup( std::string_view k ) const
{
 const Node * x = find( k );
 return( x ? x->value : std::nullopt );
 }

template< class V >
void Trie< V >::insert( std::string_view k , const V & v )
{
 f_deep = std::max( f_deep , k.size() );
 Node * x = &f_root;  // down the nodes of k that exist
 std::size_t d = 0;
 auto at = x->next.end();  // the place of k[ d ] among the children of x
 for( ; d < k.size() ; ++d ) {
  at = x->next.lower_bound( k[ d ] );
  if( ( at == x->next.end() ) || ( at->first != k[ d ] ) )
   break;
  x = at->second.get();
  }
 if( d == k.size() ) {  // the node of k exists
  const bool added = ! x->value;
  x->value = v;
  f_size += added ? 1 : 0;
  ADS_POST( contains( k ) );
  return;
  }
 // the rest of the path, with v; if an allocation or the copy of v
 // throws, its first node is taken out of x again and the nodes below it
 // freed with no recursion, so that nothing changes
 Node * y = x;
 try {
  for( std::size_t i = d ; i < k.size() ; ++i )  // past x, y has no child
   y = y->next.emplace_hint( i == d ? at : y->next.end() , k[ i ] ,
			     std::make_unique< Node >() )->second.get();
  y->value = v;
  }
 catch( ... ) {
  if( auto h = x->next.extract( k[ d ] ) ; ! h.empty() )
   detail::freeBelow( *h.mapped() );
  throw;
  }
 ++f_size;
 ADS_POST( contains( k ) );
 }

template< class V >
void Trie< V >::remove( std::string_view k )
{
 // down the path of k, then up from its node, each node with no value and
 // no child erased from its parent
 std::vector< Node * > P;  // the nodes of the path
 P.reserve( k.size() + 1 );
 Node * x = &f_root;
 P.push_back( x );
 for( char c : k ) {
  const auto it = x->next.find( c );
  if( it == x->next.end() )
   return;
  x = it->second.get();
  P.push_back( x );
  }
 if( ! x->value )
  return;
 x->value.reset();
 --f_size;
 for( std::size_t d = k.size() ; d > 0 ; --d ) {
  const Node * y = P[ d ];
  if( y->value || ! y->next.empty() )
   break;  // useful, and so are those above
  P[ d - 1 ]->next.erase( k[ d - 1 ] );
  }
 ADS_POST( ! contains( k ) );
 }

template< class V >
bool Trie< V >::contains( std::string_view k ) const
{
 return( lookup( k ).has_value() );
 }

template< class V >
std::size_t Trie< V >::size( void ) const
{
 return( f_size );
 }

template< class V >
void Trie< V >::collect( const Node * x , std::string & s ,
			 std::vector< std::string > & out )
{
 // in preorder by an explicit stack of the nodes and of their next child
 using It = decltype( x->next.begin() );
 std::vector< std::pair< const Node * , It > > S;
 if( x->value )
  out.push_back( s );
 S.emplace_back( x , x->next.begin() );
 while( ! S.empty() ) {
  auto & [ n , it ] = S.back();
  if( it == n->next.end() ) {
   S.pop_back();
   if( ! S.empty() )
    s.pop_back();  // the character of n
   continue;
   }
  const char c = it->first;
  const Node * m = ( it++ )->second.get();
  s.push_back( c );
  if( m->value )
   out.push_back( s );
  S.emplace_back( m , m->next.begin() );
  }
 }

template< class V >
std::vector< std::string >
Trie< V >::keysWithPrefix( std::string_view p ) const
{
 std::vector< std::string > out;
 if( const Node * x = find( p ) ) {
  std::string s( p );
  collect( x , s , out );
  }
 return( out );
 }

template< class V >
std::size_t Trie< V >::count( const Node * x )
{
 std::size_t n = 0;
 std::vector< const Node * > S( 1 , x );
 while( ! S.empty() ) {
  const Node * y = S.back();
  S.pop_back();
  ++n;
  for( const auto & e : y->next )
   S.push_back( e.second.get() );
  }
 return( n );
 }

template< class V >
std::size_t Trie< V >::nodes( void ) const
{
 return( count( &f_root ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ RADIX TREE --------------------------------*/
/*--------------------------------------------------------------------------*/

template< class V >
std::optional< V > RadixTree< V >::lookup( std::string_view k ) const
{
 const Node * x = &f_root;
 while( ! k.empty() ) {
  const auto it = x->next.find( k[ 0 ] );
  if( it == x->next.end() )
   return( std::nullopt );
  const std::string & l = it->second->label;
  if( k.substr( 0 , l.size() ) != l )
   return( std::nullopt );
  k.remove_prefix( l.size() );
  x = it->second.get();
  }
 return( x->value );
 }

template< class V >
void RadixTree< V >::insert( std::string_view k , const V & v )
{
 [[maybe_unused]] const std::string_view key = k;
 f_deep = std::max( f_deep , k.size() );
 Node * x = &f_root;
 while( ! k.empty() ) {
  auto it = x->next.find( k[ 0 ] );
  if( it == x->next.end() ) {  // a new leaf with the rest
   auto n = std::make_unique< Node >();
   n->label = std::string( k );
   n->value = v;
   x->next.emplace( k[ 0 ] , std::move( n ) );
   ++f_size;
   ADS_INVARIANT( ( f_size > detail::auditFull ) ||
		 compact( &f_root , true ) );
   return;
   }
  Node * y = it->second.get();
  std::size_t j = 0;  // the common prefix of label
  while( ( j < y->label.size() ) && ( j < k.size() ) &&
	 ( y->label[ j ] == k[ j ] ) )
   ++j;
  if( j < y->label.size() ) {  // split the edge at j
   // the node of the split, with v or with the leaf of the rest of k, its
   // place for y and the rest of the label made first, then only moves:
   // an allocation or a copy that throws changes nothing
   auto mid = std::make_unique< Node >();
   mid->label = y->label.substr( 0 , j );
   if( j == k.size() )
    mid->value = v;
   else {
    auto n = std::make_unique< Node >();
    n->label = std::string( k.substr( j ) );
    n->value = v;
    mid->next.emplace( k[ j ] , std::move( n ) );
    }
   const auto slot = mid->next.try_emplace( y->label[ j ] ).first;
   y->label.erase( 0 , j );  // with no allocation
   slot->second = std::move( it->second );
   it->second = std::move( mid );
   ++f_size;
   ADS_POST( contains( key ) );
   ADS_INVARIANT( compact( &f_root , true ) );
   return;
   }
  k.remove_prefix( j );
  x = y;
  }
 const bool added = ! x->value;
 x->value = v;
 f_size += added ? 1 : 0;
 ADS_POST( contains( key ) );
 ADS_INVARIANT( ( f_size > detail::auditFull ) ||
		 compact( &f_root , true ) );
 }

template< class V >
void RadixTree< V >::compress( Node * x )
{
 if( x->value || ( x->next.size() != 1 ) )
  return;
 std::unique_ptr< Node > & c = x->next.begin()->second;
 std::string l = x->label + c->label;  // may throw: nothing changed yet
 x->value = std::move( c->value );
 std::unique_ptr< Node > n = std::move( c );
 x->next = std::move( n->next );  // the empty place of c freed
 x->label = std::move( l );
 }

template< class V >
void RadixTree< V >::remove( std::string_view k )
{
 [[maybe_unused]] const std::string_view key = k;
 // down the path of k, then up from its node: a node with no value and no
 // child erased from its parent, one left with a single child merged
 using It = decltype( f_root.next.begin() );
 std::vector< std::pair< Node * , It > > P;  // each parent, and its edge
 Node * x = &f_root;
 while( ! k.empty() ) {
  const auto it = x->next.find( k[ 0 ] );
  if( it == x->next.end() )
   return;
  Node * y = it->second.get();
  if( k.substr( 0 , y->label.size() ) != y->label )
   return;
  P.emplace_back( x , it );
  k.remove_prefix( y->label.size() );
  x = y;
  }
 if( x->value ) {
  x->value.reset();
  --f_size;
  }
 for( std::size_t d = P.size() ; d > 0 ; --d ) {
  const auto [ p , it ] = P[ d - 1 ];
  Node * y = it->second.get();
  if( ! y->value && y->next.empty() )
   p->next.erase( it );  // useless: away
  else
   compress( y );  // one child left: merged
  }
 ADS_POST( ! contains( key ) );
 ADS_INVARIANT( ( f_size > detail::auditFull ) ||
		 compact( &f_root , true ) );
 }

template< class V >
bool RadixTree< V >::contains( std::string_view k ) const
{
 return( lookup( k ).has_value() );
 }

template< class V >
std::size_t RadixTree< V >::size( void ) const
{
 return( f_size );
 }

template< class V >
void RadixTree< V >::collect( const Node * x , std::string & s ,
			      std::vector< std::string > & out )
{
 // in preorder by an explicit stack of the nodes and of their next child
 using It = decltype( x->next.begin() );
 std::vector< std::pair< const Node * , It > > S;
 if( x->value )
  out.push_back( s );
 S.emplace_back( x , x->next.begin() );
 while( ! S.empty() ) {
  auto & [ n , it ] = S.back();
  if( it == n->next.end() ) {
   const std::size_t l = n->label.size();
   S.pop_back();
   if( ! S.empty() )
    s.resize( s.size() - l );  // the label of n
   continue;
   }
  const Node * m = ( it++ )->second.get();
  s += m->label;
  if( m->value )
   out.push_back( s );
  S.emplace_back( m , m->next.begin() );
  }
 }

template< class V >
std::vector< std::string >
RadixTree< V >::keysWithPrefix( std::string_view p ) const
{
 std::vector< std::string > out;
 const Node * x = &f_root;
 std::string s;
 while( ! p.empty() ) {  // down to the node below p
  const auto it = x->next.find( p[ 0 ] );
  if( it == x->next.end() )
   return( out );
  const std::string & l = it->second->label;
  const std::size_t m = std::min( l.size() , p.size() );
  if( l.compare( 0 , m , p.substr( 0 , m ) ) != 0 )
   return( out );
  s += l;
  p.remove_prefix( m );
  x = it->second.get();
  }
 collect( x , s , out );
 return( out );
 }

template< class V >
std::size_t RadixTree< V >::count( const Node * x )
{
 std::size_t n = 0;
 std::vector< const Node * > S( 1 , x );
 while( ! S.empty() ) {
  const Node * y = S.back();
  S.pop_back();
  ++n;
  for( const auto & e : y->next )
   S.push_back( e.second.get() );
  }
 return( n );
 }

template< class V >
std::size_t RadixTree< V >::nodes( void ) const
{
 return( count( &f_root ) );
 }

template< class V >
bool RadixTree< V >::compact( const Node * x , bool root )
{
 std::vector< std::pair< const Node * , bool > > S( 1 , { x , root } );
 while( ! S.empty() ) {
  const auto [ y , r ] = S.back();
  S.pop_back();
  if( ! r &&
      ( y->label.empty() || ( ! y->value && ( y->next.size() < 2 ) ) ) )
   return( false );
  for( const auto & [ c , n ] : y->next ) {
   if( n->label[ 0 ] != c )
    return( false );
   S.emplace_back( n.get() , false );
   }
  }
 return( true );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*--------------------------- End File Trie.tpp ----------------------------*/
/*--------------------------------------------------------------------------*/
