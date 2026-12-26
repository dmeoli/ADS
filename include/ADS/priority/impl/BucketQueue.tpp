/*--------------------------------------------------------------------------*/
/*-------------------------- File BucketQueue.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of BucketQueue [see BucketQueue.h], with their contracts.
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

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline void BucketQueue< T , K , Tie , P , Sh >::push( const T & x , K f ,
						       K g )
{
 ADS_PRE( ! shifts || ! ( f_off.lowered( f ) < K( 0 ) ) );
 if constexpr( heard< Ins > )
  if( f_sub.template live< Ins >() ) [[unlikely]] {
   if constexpr( Subject::dynamic )
    pushCold( x , f , g );
   else {
    const Ins e{ x , f , g };  // before: x may be an item of the queue
    pushPlain( x , f_off.lowered( f ) , g );
    f_sub.emit( e );
    f_sub.audit( *this );
    }
   return;
   }
 pushPlain( x , f_off.lowered( f ) , g );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline void BucketQueue< T , K , Tie , P , Sh >::pushPlain( const T & x , K f ,
							K g )
{
 ADS_PRE( ( f >= 0 ) && ( g >= 0 ) );
 // the keys in 64 bits, which hold every K, and not in a std::size_t,
 // which has 32 bits on some targets
 const auto F = std::uint64_t( f ) , G = std::uint64_t( g );
 if( F >= f_layers.size() ) {
  if( F >= f_layers.max_size() )
   throw( std::length_error( "BucketQueue::push: too many layers" ) );
  f_layers.resize( std::size_t( F ) + 1 );
  }
 Layer & l = f_layers[ std::size_t( F ) ];
 if( ( G < D ) || l.dense() || ! pushRun( l , x , g ) ) {  // a dense list
  if( ( G >= S ) && ( G - S >= l.big.size() ) ) {
   if( G >= NIL )  // topG would not hold it
    throw( std::length_error( "BucketQueue::push: a second key of a dense "
			      "layer past 2^32 - 2" ) );
   l.big.resize( std::size_t( G - S + 1 ) , NIL );
   }
  Index & h = l.head( std::size_t( G ) );  // G < 2^32 - 1
  const Index c = cell( x );
  f_cells[ c ].next = h;
  h = c;
  if constexpr( Tie::least ) {
   if( ( l.count == 0 ) || ( G < l.topG ) )
    l.topG = Index( G );
   }
  else if( ( l.count == 0 ) || ( G > l.topG ) )
   l.topG = Index( G );
  }
 ++l.count;
 if( ( f_size++ == 0 ) || ( F < f_minF ) )
  f_minF = std::size_t( F );
 ADS_INVARIANT( counted() && ordered( l ) );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline auto BucketQueue< T , K , Tie , P , Sh >::cell( const T & x ) -> Index
{
 if( f_free != NIL ) {  // the cell freed last
  const Index c = f_free;
  f_cells[ c ].item = x;  // first, in case it throws
  f_free = f_cells[ c ].next;
  return( c );
  }
 if( f_cells.size() >= NIL )  // the next index would be NIL
  throw( std::length_error( "BucketQueue::push: more than 2^32 - 1 items" ) );
 f_cells.push_back( Cell{ x , NIL } );
 return( Index( f_cells.size() - 1 ) );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
bool BucketQueue< T , K , Tie , P , Sh >::pushRun( Layer & l , const T & x ,
						   K g )
{
 if( ( l.runs != NIL ) && ( f_runs[ l.runs ].size() == R ) ) {
  densify( l );  // one run too many: dense
  return( false );
  }
 Index k = l.runs;  // the runs of the layer
 if( k == NIL ) {
  if( f_spare.empty() ) {
   f_spare.reserve( f_runs.size() + 1 );  // release() will not throw
   f_runs.emplace_back();
   f_spare.push_back( Index( f_runs.size() - 1 ) );
   }
  k = f_spare.back();
  }
 Runs & v = f_runs[ k ];
 if( v.size() == v.capacity() )  // run() will not throw
  v.reserve( std::max< std::size_t >( 4 , 2 * v.size() ) );
 const Index c = cell( x );
 if( l.runs == NIL ) {  // the spare runs taken
  l.runs = k;
  f_spare.pop_back();
  }
 Index & h = run( v , g );
 f_cells[ c ].next = h;
 h = c;
 return( true );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
auto BucketQueue< T , K , Tie , P , Sh >::run( Runs & v , K g ) -> Index &
{
 // the runs by increasing g, or by decreasing g if the least comes first,
 // so that the last run is the top
 auto after = []( K a , K b ) {
  if constexpr( Tie::least )
   return( a < b );
  else
   return( a > b );
  };
 if( v.empty() || after( g , v.back().g ) ) {  // a new last run
  v.push_back( Run{ g , NIL } );
  return( v.back().head );
  }
 if( g == v.back().g )
  return( v.back().head );
 const auto it =
   std::lower_bound( v.begin() , v.end() , g , [ & ]( const Run & r , K k ) {
    return( after( k , r.g ) );
    } );
 if( it->g == g )
  return( it->head );
 return( v.insert( it , Run{ g , NIL } )->head );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::densify( Layer & l )
{
 const Runs & v = f_runs[ l.runs ];
 const auto G = std::uint64_t( Tie::least ? v.front().g : v.back().g );
 if( G >= NIL )  // topG would not hold it
  throw( std::length_error( "BucketQueue::push: a second key of a dense "
			    "layer past 2^32 - 2" ) );
 l.big.resize( std::size_t( G - S + 1 ) , NIL );  // more than D - S: dense
 for( const Run & r : v )
  l.big[ std::size_t( r.g ) - S ] = r.head;
 if constexpr( ! Tie::least )  // below them if least first
  l.topG = Index( G );         // above every dense g < D
 release( l );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::release( Layer & l )
{
 f_runs[ l.runs ].clear();     // kept for the next layer
 f_spare.push_back( l.runs );  // within its capacity
 l.runs = NIL;
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline bool BucketQueue< T , K , Tie , P , Sh >::inRuns( const Layer & l )
{
 // the dense lists first if the least g comes first, the runs otherwise
 if constexpr( Tie::least )
  return( l.topG >= l.lists() );
 else
  return( l.runs != NIL );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline auto BucketQueue< T , K , Tie , P , Sh >::top( Layer & l ) -> Index &
{
 return( inRuns( l ) ? f_runs[ l.runs ].back().head : l.head( l.topG ) );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline K BucketQueue< T , K , Tie , P , Sh >::topKey( const Layer & l ) const
{
 return( inRuns( l ) ? f_runs[ l.runs ].back().g : K( l.topG ) );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline auto BucketQueue< T , K , Tie , P , Sh >::front( void ) -> Layer &
{
 ADS_PRE( f_size > 0 );
 while( f_layers[ f_minF ].count == 0 )  // forward to the least f
  ++f_minF;
 Layer & l = f_layers[ f_minF ];
 if constexpr( Tie::least ) {  // forward to the least g
  while( ( l.topG < l.lists() ) && ( l.head( l.topG ) == NIL ) )
   ++l.topG;
  }
 else if( l.runs == NIL )
  while( l.head( l.topG ) == NIL )  // backward to the largest g
   --l.topG;
 return( l );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline const T & BucketQueue< T , K , Tie , P , Sh >::top( void )
{
 return( f_cells[ top( front() ) ].item );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline K BucketQueue< T , K , Tie , P , Sh >::topF( void )
{
 front();
 return( f_off.raised( K( f_minF ) ) );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
auto BucketQueue< T , K , Tie , P , Sh >::popEntry( void ) -> Entry
{
 const K g = topKey( front() ) , f = f_off.raised( K( f_minF ) );
 return( Entry{ pop() , f , g } );  // front() is now O( 1 )
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
auto BucketQueue< T , K , Tie , P , Sh >::topEntry( void ) -> TopEntry
{
 Layer & l = front();
 return( TopEntry{ f_cells[ top( l ) ].item , f_off.raised( K( f_minF ) ) ,
		    topKey( l ) } );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline K BucketQueue< T , K , Tie , P , Sh >::topG( void )
{
 return( topKey( front() ) );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline T BucketQueue< T , K , Tie , P , Sh >::pop( void )
{
 if constexpr( heard< Era > )
  if( f_sub.template live< Era >() ) [[unlikely]] {
   if constexpr( Subject::dynamic )
    return( popCold() );
   else {
    const TopEntry t = topEntry();
    const Era e{ t.item , t.f , t.g };
    T x = popPlain();
    f_sub.emit( e );
    f_sub.audit( *this );
    return( x );
    }
   }
 return( popPlain() );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline T BucketQueue< T , K , Tie , P , Sh >::popPlain( void )
{
 Layer & l = front();
 if( inRuns( l ) )  // from the last run
  return( popRun( l ) );
 T x = take( l.head( l.topG ) );
 taken( l );
 ADS_INVARIANT( counted() && ordered( l ) );
 return( x );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
T BucketQueue< T , K , Tie , P , Sh >::popRun( Layer & l )
{
 Runs & v = f_runs[ l.runs ];
 T x = take( v.back().head );
 if( v.back().head == NIL ) {  // the last run is empty
  v.pop_back();
  if( v.empty() )
   release( l );
  }
 taken( l );
 ADS_INVARIANT( counted() && ordered( l ) );
 return( x );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline T BucketQueue< T , K , Tie , P , Sh >::take( Index & h )
{
 const Index c = h;
 h = f_cells[ c ].next;
 T x = std::move( f_cells[ c ].item );
 f_cells[ c ].next = f_free;  // the cell is free
 f_free = c;
 --f_size;
 return( x );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
inline void BucketQueue< T , K , Tie , P , Sh >::taken( Layer & l )
{
 if( --l.count == 0 ) {  // free the heads of large g
  if( ! l.big.empty() )
   std::vector< Index >().swap( l.big );
  l.topG = 0;
  }
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
bool BucketQueue< T , K , Tie , P , Sh >::empty( void ) const
{
 return( f_size == 0 );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
std::size_t BucketQueue< T , K , Tie , P , Sh >::size( void ) const
{
 return( f_size );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::clear( void )
{
 std::vector< Layer >().swap( f_layers );
 f_cells = Cells();
 std::vector< Runs >().swap( f_runs );
 std::vector< Index >().swap( f_spare );
 f_free = NIL;
 f_minF = 0;
 f_size = 0;
 f_off.reset();
 if constexpr( heard< mod::Cleared > )
  if( f_sub.template live< mod::Cleared >() ) {
   f_sub.emit( mod::Cleared{} );
   f_sub.audit( *this );
   }
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
template< class F >
void BucketQueue< T , K , Tie , P , Sh >::prefetch( std::size_t d , F && f )
{
 if( f_size == 0 )
  return;
 Index c = top( front() );
 for( std::size_t k = 0 ; ( k < d ) && ( c != NIL ) ; ++k ) {
  const Cell & x = f_cells[ c ];
  f( std::as_const( x.item ) );
  c = x.next;
  }
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::prefetch( std::size_t d )
{
 if( f_size == 0 )
  return;
 Index c = top( front() );
 for( std::size_t k = 0 ; ( k < d ) && ( c != NIL ) ; ++k ) {
  const Cell & x = f_cells[ c ];
  if constexpr( std::is_pointer_v< T > )
   detail::prefetchLine( x.item );
  else
   detail::prefetchLine( &x );
  c = x.next;
  }
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
std::size_t BucketQueue< T , K , Tie , P , Sh >::bytes( void ) const
{
 std::size_t b = f_layers.capacity() * sizeof( Layer ) +
		 f_cells.capacity() * sizeof( Cell ) +
		 f_runs.capacity() * sizeof( Runs ) +
		 f_spare.capacity() * sizeof( Index );
 for( const Layer & l : f_layers )
  b += l.big.capacity() * sizeof( Index );
 for( const Runs & r : f_runs )
  b += r.capacity() * sizeof( Run );
 return( b );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::extract( K theta ,
					       std::vector< T > & out )
{
 while( ( f_size > 0 ) && ( topF() <= theta ) )
  out.push_back( pop() );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::pushCold( const T & x , K f , K g )
{
 const Ins e{ x , f , g };  // before: x may be an item of the queue
 pushPlain( x , f_off.lowered( f ) , g );
 f_sub.emit( e );
 f_sub.audit( *this );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
T BucketQueue< T , K , Tie , P , Sh >::popCold( void )
{
 const TopEntry t = topEntry();
 const Era e{ t.item , t.f , t.g };
 T x = popPlain();
 f_sub.emit( e );
 f_sub.audit( *this );
 return( x );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::shift_all( const Offset & delta )
 requires shifts
{
 f_off.off = K( f_off.off + delta );
 if constexpr( heard< mod::Shifted< mod::Key , K > > )
  if( f_sub.template live< mod::Shifted< mod::Key , K > >() ) {
   f_sub.emit( mod::Shifted< mod::Key , K >{ delta } );
   f_sub.audit( *this );
   }
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
bool BucketQueue< T , K , Tie , P , Sh >::counted( void ) const
{
 std::size_t n = 0;
 for( const Layer & l : f_layers )
  n += l.count;
 return( n == f_size );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
bool BucketQueue< T , K , Tie , P , Sh >::ordered( const Layer & l ) const
{
 if( l.runs == NIL )
  return( true );
 const Runs & v = f_runs[ l.runs ];
 if( v.empty() || l.dense() || ( v.size() > R ) )
  return( false );
 for( std::size_t i = 0 ; i < v.size() ; ++i )
  if( ( std::uint64_t( v[ i ].g ) < D ) || ( v[ i ].head == NIL ) ||
      ( i && ( Tie::least ? v[ i - 1 ].g <= v[ i ].g
			  : v[ i - 1 ].g >= v[ i ].g ) ) )
   return( false );
 return( true );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File BucketQueue.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
