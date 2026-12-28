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
BucketQueue< T , K , Tie , P , Sh >::BucketQueue( BucketWindow w )
{
 ADS_PRE( w.width <= ( std::size_t( 1 ) << 30 ) );
 f_k =
   unsigned( std::bit_width( std::max< std::size_t >( w.width , 64 ) - 1 ) );
 }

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
 const auto F = std::uint64_t( f );
 const std::uint64_t j = F >> f_k;  // the block of f
 if( f_size == 0 )                  // the window where the first key is
  f_block = j;
 if( j != f_block ) {  // out of the window, out of the line too
  pushFar( x , f , g );
  return;
  }
 pushWindow( x , F , g );
 ++f_size;
 ADS_INVARIANT( counted() );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::pushFar( const T & x , K f , K g )
{
 const auto F = std::uint64_t( f );
 const std::uint64_t j = F >> f_k;
 if( j < f_block ) {  // x may be an item of the queue, which moves
  const T y = x;
  lower( j );
  pushWindow( y , F , g );
  }
 else {  // beyond the window
  if( f_size >= NIL )
   throw( std::length_error( "BucketQueue::push: more than 2^32 - 1 items" ) );
  if( std::uint64_t( g ) >= NIL )  // a dense layer would not hold it
   throw( std::length_error( "BucketQueue::push: a second key past "
			     "2^32 - 2 beyond the window" ) );
  pushOver( Over{ x , f , g } );
  }
 ++f_size;
 ADS_INVARIANT( counted() );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::pushWindow( const T & x ,
						      std::uint64_t F ,
						  K g )
{
 const auto G = std::uint64_t( g );
 const std::size_t i =
   std::size_t( F & ( ( std::uint64_t( 1 ) << f_k ) - 1 ) );
 if( i >= f_layers.size() ) {  // the window grows up to W layers
  f_used.resize( ( i >> 6 ) + 1 , 0 );
  f_layers.resize( i + 1 );
  }
 Layer & l = f_layers[ i ];
 if( ( G < D ) || l.dense() || ! pushRun( l , x , g ) ) {  // a dense list
  if( ( G >= S ) && ( G - S >= l.big.size() ) ) {
   if( G >= NIL )  // topG would not hold it
    throw( std::length_error( "BucketQueue::push: a second key of a dense "
			      "layer past 2^32 - 2" ) );
   l.big.resize( std::size_t( G - S + 1 ) , NIL );
   }
  Index & h = l.head( std::size_t( G ) );  // G < 2^32 - 1
  const Index c = cell( x );
  if( ( G < D ) && ( h == NIL ) )  // the list in use
   l.bits[ G >> 6 ] |= std::uint64_t( 1 ) << ( G & 63 );
  f_cells[ c ].next = h;
  h = c;
  if constexpr( Tie::least ) {
   if( ( l.count == 0 ) || ( G < l.topG ) )
    l.topG = Index( G );
   }
  else if( ( l.count == 0 ) || ( G > l.topG ) )
   l.topG = Index( G );
  }
 if( l.count++ == 0 )
  f_used[ i >> 6 ] |= std::uint64_t( 1 ) << ( i & 63 );
 if( ( f_inWindow++ == 0 ) || ( i < f_minF ) )
  f_minF = i;
 ADS_INVARIANT( ordered( l ) );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::pushOver( Over && e )
{
 const std::uint64_t j = std::uint64_t( e.f ) >> f_k , s = j >> f_k;
 const std::uint64_t S = f_block >> f_k;
 if( s == S ) {  // a block of the same superblock: its list, in order
  const std::size_t m =
    std::size_t( j & ( ( std::uint64_t( 1 ) << f_k ) - 1 ) );
  if( m >= f_mid.size() ) {
   f_midUsed.resize( ( m >> 6 ) + 1 , 0 );
   f_mid.resize( m + 1 );
   }
  f_mid[ m ].push_back( std::move( e ) );
  f_midUsed[ m >> 6 ] |= std::uint64_t( 1 ) << ( m & 63 );
  ++f_midSize;
  }
 else {  // the radix heap on the superblocks
  const auto r = std::size_t( std::bit_width( s ^ S ) );  // 1 at least
  std::vector< Over > & v = f_over[ r ];
  const bool fresh = v.empty();
  v.push_back( std::move( e ) );
  if( fresh || ( s < f_overMin[ r ] ) )
   f_overMin[ r ] = s;
  f_overUsed |= std::uint64_t( 1 ) << r;
  }
 ++f_overSize;
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::drain( void )
{
 if( f_midSize == 0 ) {
  // the first bucket in use holds the least superblock, whose items go to
  // the lists of its blocks; the others of the bucket differ from it below
  // the bit r - 1, and the other buckets keep their index for it
  const auto r = std::size_t( std::countr_zero( f_overUsed ) );
  std::vector< Over > v;
  v.swap( f_over[ r ] );
  f_overUsed &= ~( std::uint64_t( 1 ) << r );
  f_overSize -= v.size();
  f_block = f_overMin[ r ] << f_k;  // the window empty, before them all
  for( Over & e : v )               // in the order of their pushes
   if( ( std::uint64_t( e.f ) >> f_k ) == f_block )
    pushWindow( e.item , std::uint64_t( e.f ) , e.g );
   else
    pushOver( std::move( e ) );
  if( f_inWindow > 0 )
   return;
  }
 // the window to the first block with items of the superblock
 std::size_t w = 0;
 while( f_midUsed[ w ] == 0 )
  ++w;
 const std::size_t m =
   ( w << 6 ) + std::size_t( std::countr_zero( f_midUsed[ w ] ) );
 f_midUsed[ w ] &= f_midUsed[ w ] - 1;
 std::vector< Over > v;  // its memory freed after, as that of a bucket
 v.swap( f_mid[ m ] );
 f_block = ( ( f_block >> f_k ) << f_k ) | std::uint64_t( m );
 f_midSize -= v.size();
 f_overSize -= v.size();
 for( Over & e : v )  // in the order of their pushes
  pushWindow( e.item , std::uint64_t( e.f ) , e.g );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::spill( Index & h , K f , K g ,
					     std::vector< Over > & out )
{
 const std::size_t first = out.size();
 for( Index c = h ; c != NIL ; ) {  // from the last pushed
  Cell & x = f_cells[ c ];
  out.push_back( Over{ std::move( x.item ) , f , g } );
  const Index next = x.next;
  x.next = f_free;  // the cell is free
  f_free = c;
  c = next;
  }
 std::reverse( out.begin() + std::ptrdiff_t( first ) , out.end() );
 h = NIL;
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
void BucketQueue< T , K , Tie , P , Sh >::lower( std::uint64_t j )
{
 std::vector< Over > all;
 all.reserve( f_inWindow + f_overSize );
 for( std::size_t i = 0 ; ( f_inWindow > 0 ) && ( i < f_layers.size() ) ;
      ++i ) {
  Layer & l = f_layers[ i ];
  if( l.count == 0 )
   continue;
  const K f = K( ( f_block << f_k ) | std::uint64_t( i ) );
  for( std::size_t g = 0 ; g < l.lists() ; ++g )
   if( l.head( g ) != NIL )
    spill( l.head( g ) , f , K( g ) , all );
  if( l.runs != NIL ) {
   for( Run & u : f_runs[ l.runs ] )
    spill( u.head , f , u.g , all );
   release( l );
   }
  f_inWindow -= l.count;
  l = Layer();
  }
 std::fill( f_used.begin() , f_used.end() , std::uint64_t( 0 ) );
 for( std::vector< Over > & v : f_mid ) {  // equal keys in one list
  for( Over & e : v )
   all.push_back( std::move( e ) );
  v.clear();
  }
 std::fill( f_midUsed.begin() , f_midUsed.end() , std::uint64_t( 0 ) );
 for( std::vector< Over > & v : f_over ) {  // or in one bucket
  for( Over & e : v )
   all.push_back( std::move( e ) );
  v.clear();
  }
 f_overUsed = 0;
 f_overSize = 0;
 f_midSize = 0;
 f_block = j;
 for( Over & e : all )  // every block above j
  pushOver( std::move( e ) );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
auto BucketQueue< T , K , Tie , P , Sh >::sortedOverflow( void ) const
  -> std::shared_ptr< const std::vector< const Over * > >
{
 std::vector< std::pair< const Over * , std::size_t > > v;
 v.reserve( f_overSize );
 for( const std::vector< Over > & b : f_mid )
  for( const Over & e : b )
   v.emplace_back( &e , v.size() );
 for( const std::vector< Over > & b : f_over )
  for( const Over & e : b )
   v.emplace_back( &e , v.size() );
 // by f, then g by the ties, then the last pushed first: the items of one
 // key are in one bucket, in the order of their pushes
 std::sort( v.begin() , v.end() , []( const auto & a , const auto & b ) {
  if( a.first->f != b.first->f )
   return( a.first->f < b.first->f );
  if( a.first->g != b.first->g )
   return( Tie::least ? a.first->g < b.first->g : a.first->g > b.first->g );
  return( a.second > b.second );
  } );
 auto r = std::make_shared< std::vector< const Over * > >();
 r->reserve( v.size() );
 for( const auto & e : v )
  r->push_back( e.first );
 return( r );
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
 if( f_inWindow == 0 )  // the window to the least block of the overflow
  drain();
 if( f_layers[ f_minF ].count == 0 ) {  // forward to the least f, by the bits
  std::size_t w = f_minF >> 6;
  std::uint64_t m = f_used[ w ] & ( ~std::uint64_t( 0 ) << ( f_minF & 63 ) );
  while( m == 0 )
   m = f_used[ ++w ];
  f_minF = ( w << 6 ) + std::size_t( std::countr_zero( m ) );
  }
 Layer & l = f_layers[ f_minF ];
 const auto & bits = l.bits;
 if constexpr( Tie::least ) {  // forward to the least g
  if( ( l.topG < D ) && ( l.head( l.topG ) == NIL ) ) {  // by the bits
   std::size_t k = l.topG >> 6;
   std::uint64_t b = bits[ k ] & ( ~std::uint64_t( 0 ) << ( l.topG & 63 ) );
   while( ( b == 0 ) && ( ++k < D / 64 ) )
    b = bits[ k ];
   l.topG = ( b == 0 )
	      ? Index( D )
	      : Index( ( k << 6 ) + std::size_t( std::countr_zero( b ) ) );
   }
  while( ( l.topG < l.lists() ) && ( l.head( l.topG ) == NIL ) )
   ++l.topG;
  }
 else if( l.runs == NIL ) {  // backward to the largest g
  while( ( l.topG >= D ) && ( l.head( l.topG ) == NIL ) )
   --l.topG;
  if( ( l.topG < D ) && ( l.head( l.topG ) == NIL ) ) {  // by the bits
   std::size_t k = l.topG >> 6;
   std::uint64_t b =
     bits[ k ] & ( ~std::uint64_t( 0 ) >> ( 63 - ( l.topG & 63 ) ) );
   while( b == 0 )
    b = bits[ --k ];
   l.topG = Index( ( k << 6 ) + 63 - std::size_t( std::countl_zero( b ) ) );
   }
  }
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
 return( f_off.raised( minF() ) );
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
auto BucketQueue< T , K , Tie , P , Sh >::popEntry( void ) -> Entry
{
 const K g = topKey( front() ) , f = f_off.raised( minF() );
 return( Entry{ pop() , f , g } );  // front() is now O( 1 )
 }

template< class T , std::integral K , BucketTie Tie , class P , class Sh >
auto BucketQueue< T , K , Tie , P , Sh >::topEntry( void ) -> TopEntry
{
 Layer & l = front();
 return(
   TopEntry{ f_cells[ top( l ) ].item , f_off.raised( minF() ) ,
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
 Index & h = l.head( l.topG );
 T x = take( h );
 if( ( h == NIL ) && ( l.topG < D ) )  // the list no longer in use
  l.bits[ l.topG >> 6 ] &= ~( std::uint64_t( 1 ) << ( l.topG & 63 ) );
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
 --f_inWindow;
 if( --l.count == 0 ) {  // free the heads of large g
  if( ! l.big.empty() )
   std::vector< Index >().swap( l.big );
  l.topG = 0;
  const std::size_t i = std::size_t( &l - f_layers.data() );
  f_used[ i >> 6 ] &= ~( std::uint64_t( 1 ) << ( i & 63 ) );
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
 std::vector< std::uint64_t >().swap( f_used );
 for( std::vector< Over > & v : f_over )
  std::vector< Over >().swap( v );
 std::vector< std::vector< Over > >().swap( f_mid );
 std::vector< std::uint64_t >().swap( f_midUsed );
 f_overUsed = 0;
 f_overSize = 0;
 f_midSize = 0;
 f_free = NIL;
 f_minF = 0;
 f_size = 0;
 f_block = 0;
 f_inWindow = 0;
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
		 f_spare.capacity() * sizeof( Index ) +
		 f_used.capacity() * sizeof( std::uint64_t );
 for( const std::vector< Over > & v : f_over )
  b += v.capacity() * sizeof( Over );
 b += f_mid.capacity() * sizeof( std::vector< Over > ) +
      f_midUsed.capacity() * sizeof( std::uint64_t );
 for( const std::vector< Over > & v : f_mid )
  b += v.capacity() * sizeof( Over );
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
 std::size_t n = 0 , o = 0 , m = 0;
 for( const Layer & l : f_layers )
  n += l.count;
 for( const std::vector< Over > & v : f_mid )
  m += v.size();
 for( const std::vector< Over > & v : f_over )
  o += v.size();
 return( ( n == f_inWindow ) && ( m == f_midSize ) &&
	  ( m + o == f_overSize ) && ( n + m + o == f_size ) );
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
