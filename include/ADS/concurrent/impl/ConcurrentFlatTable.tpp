/*--------------------------------------------------------------------------*/
/*---------------------- File ConcurrentFlatTable.tpp ----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of ConcurrentFlatTable [see ConcurrentFlatTable.h], with
 * their contracts.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <algorithm>
#include <bit>
#include <cstring>
#include <new>
#include <stdexcept>
#include <thread>

#include "ADS/concurrent/impl/Spin.tpp"

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{
ADS_CONFIG_BEGIN( flat_cas16 , ADS_FLAT_CAS16 )

/// the mask of the bytes equal to 0 in the word w, their bits 7 set,
/// exactly (no false byte after a borrow)
[[nodiscard]] constexpr std::uint64_t zeroBytes64( std::uint64_t w )
{
 const std::uint64_t m = 0x7F7F7F7F7F7F7F7FULL;
 return( ~( ( ( w & m ) + m ) | w | m ) );
 }

/// the identities of the tables, never reused, so that a reservation of
/// nodes kept by a thread is never taken for one of another table
inline std::atomic< std::uint64_t > flatTableIds{ 0 };

/// the identities of the threads, which pick their counters
inline std::atomic< unsigned > flatThreadIds{ 0 };

ADS_CONFIG_END

ADS_CONFIG_BEGIN( shared_runtime , ADS_SHARED_RUNTIME )

/// the counter of the identities of the tables: `flatTableIds`, or the one
/// of the process in `ADS::runtime` with `ADS_SHARED_RUNTIME` [see
/// `Runtime.h`], so that a table made in a module and filled in another
/// never shares its identity with a table of the latter
[[nodiscard]] inline std::atomic< std::uint64_t > & flatIds( void )
{
 if constexpr( runtime::kShared ) {
  static std::atomic< std::uint64_t > & r =
    runtime::processWide< std::atomic< std::uint64_t > >(
      "ADS::detail::flatTableIds" );
  return( r );
  }
 else
  return( flatTableIds );
 }

ADS_CONFIG_END
}  // end( namespace detail )

ADS_CONFIG_BEGIN( flat_cas16 , ADS_FLAT_CAS16 )

/*------------------------------- THE WORDS --------------------------------*/

template< class K , class V , class H , class Eq , class C , class P >
template< class X >
std::uint64_t
ConcurrentFlatTable< K , V , H , Eq , C , P >::bits( const X & x ,
						     std::size_t at )
{
 std::uint64_t w = 0;
 std::memcpy( reinterpret_cast< unsigned char * >( &w ) + at , &x ,
	      sizeof( X ) );
 return( w );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint64_t ConcurrentFlatTable< K , V , H , Eq , C ,
				   P >::pack( const K & k ,
							      const V & v )
{
 if constexpr( valueBytes() == 0 ) {
  ( void )v;
  return( bits( k , 0 ) );
  }
 else
  return( bits( k , 0 ) | bits( v , sizeof( K ) ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
K ConcurrentFlatTable< K , V , H , Eq , C , P >::keyOf( std::uint64_t w )
{
 K k;
 std::memcpy( &k , &w , sizeof( K ) );
 return( k );
 }

template< class K , class V , class H , class Eq , class C , class P >
V ConcurrentFlatTable< K , V , H , Eq , C , P >::valueOf( std::uint64_t w )
{
 if constexpr( valueBytes() == 0 ) {
  ( void )w;
  return( V{} );
  }
 else {
  V v;
  std::memcpy( &v ,
	       reinterpret_cast< const unsigned char * >( &w ) + sizeof( K ) ,
	       sizeof( V ) );
  return( v );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
V ConcurrentFlatTable< K , V , H , Eq , C , P >::inValue( std::uint64_t w )
{
 V v;
 std::memcpy( &v , &w , sizeof( V ) );
 return( v );
 }

template< class K , class V , class H , class Eq , class C , class P >
bool ConcurrentFlatTable< K , V , H , Eq , C , P >::cas16(
  std::atomic< std::uint64_t > * p , std::uint64_t & k0 , std::uint64_t & v0 ,
  std::uint64_t k1 , std::uint64_t v1 )
{
#if ADS_FLAT_CAS16
 // the key in the word at the lower address, the value in the other
 struct alignas( 16 ) Pair
 {
  std::uint64_t k , v;
  };
 static_assert( boost::atomic_ref< Pair >::is_always_lock_free );
 Pair e{ k0 , v0 };
 boost::atomic_ref< Pair > r( *reinterpret_cast< Pair * >( p ) );
 if( r.compare_exchange_strong( e , Pair{ k1 , v1 } ,
				boost::memory_order_seq_cst ) )
  return( true );
 k0 = e.k;
 v0 = e.v;
 return( false );
#else
 ( void )p;
 ( void )k0;
 ( void )v0;
 ( void )k1;
 ( void )v1;
 return( false );  // never called
#endif
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint64_t ConcurrentFlatTable< K , V , H , Eq , C , P >::mark( void )
{
 // a byte 1 in the place of the first byte of the key, which is 0
 return( bits( static_cast< unsigned char >( 1 ) , 0 ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
bool ConcurrentFlatTable< K , V , H , Eq , C , P >::zeroKey( const K & k )
{
 if constexpr( ( packed || inlined ) && std::is_floating_point_v< K > )
  return( k == K( 0 ) );  // -0 too, equal to +0 by Eq
 else if constexpr( packed || inlined )
  return( bits( k , 0 ) == 0 );
 else {
  ( void )k;
  return( false );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
std::size_t ConcurrentFlatTable< K , V , H , Eq , C ,
				 P >::home( std::uint64_t h ,
							    const Table & T )
{
 return( std::size_t( h >> ( 64 - T.lg ) ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint8_t ConcurrentFlatTable< K , V , H , Eq , C ,
				  P >::tag( std::uint64_t h )
{
 // bits other than the top ones, which give the place
 return( std::uint8_t( 0x80 | ( ( h >> 24 ) & 0x7F ) ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint8_t
ConcurrentFlatTable< K , V , H , Eq , C , P >::tagged( Table & T ,
						       std::size_t i ,
						  std::uint64_t w ) const
{
 if constexpr( ! kTagged ) {
  ( void )T;
  ( void )i;
  ( void )w;
  return( 0 );
  }
 const auto t =
   std::uint8_t( T.G[ i >> 3 ].load( std::memory_order_relaxed ) >>
		 ( 8 * unsigned( i & 7 ) ) );
 return( t != 0 ? t : tagWith( T , i , hashOf( w ) ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint8_t
ConcurrentFlatTable< K , V , H , Eq , C , P >::tagWith( Table & T ,
							std::size_t i ,
						   std::uint64_t h ) const
{
 // the same value whoever writes it, after the word, with release: a
 // tag read with acquire shows the word it tags
 if constexpr( ! kTagged ) {
  ( void )T;
  ( void )i;
  ( void )h;
  return( 0 );
  }
 const unsigned sh = 8 * unsigned( i & 7 );
 const auto t =
   std::uint8_t( T.G[ i >> 3 ].load( std::memory_order_relaxed ) >> sh );
 if( t != 0 )
  return( t );
 const std::uint8_t u = tag( h );
 T.G[ i >> 3 ].fetch_or( std::uint64_t( u ) << sh ,
			 std::memory_order_release );
 return( u );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint64_t
ConcurrentFlatTable< K , V , H , Eq , C , P >::print( std::uint64_t h )
{
 // the low bits, independent of the top ones that give the place
 return( h & 0xFFFFFF );
 }

template< class K , class V , class H , class Eq , class C , class P >
bool ConcurrentFlatTable< K , V , H , Eq , C , P >::mayHold( std::uint64_t w ,
							std::uint64_t kb ,
							std::uint64_t h )
{
 if constexpr( kExact ) {
  ( void )h;
  return( ( w & kKeyBits ) == kb );
  }
 else {
  ( void )kb;
  return( bool( ( w != 0 ) & ( ( w >> kFp ) == print( h ) ) ) );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C ,
			  P >::node( std::uint64_t i ) const
  -> Node *
{
 // the segment j holds the nodes from 2^12 ( 2^j - 1 ), 2^( 12 + j ) of
 // them
 const int j = std::bit_width( ( i >> kLgSeg ) + 1 ) - 1;
 const std::uint64_t base = ( ( std::uint64_t( 1 ) << j ) - 1 ) << kLgSeg;
 return( f_seg[ j ].load( std::memory_order_acquire ) + ( i - base ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
bool ConcurrentFlatTable< K , V , H , Eq , C , P >::holds( std::uint64_t w ,
						      const K & k ,
						      std::uint64_t h ) const
{
 if constexpr( packed || inlined ) {
  ( void )h;
  return( f_eq( keyOf( w ) , k ) );
  }
 else {
  if( ( w >> kFp ) != print( h ) )
   return( false );
  const Node * p = node( ( w & ( ( std::uint64_t( 1 ) << kFp ) - 1 ) ) - 1 );
  return( ( p->h == h ) && f_eq( p->e.key , k ) );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint64_t
ConcurrentFlatTable< K , V , H , Eq , C , P >::hashOf( std::uint64_t w ) const
{
 if constexpr( packed || inlined )
  return( hash( keyOf( w ) ) );
 else
  return( node( ( w & ( ( std::uint64_t( 1 ) << kFp ) - 1 ) ) - 1 )->h );
 }

/*------------------------------- THE VECTORS ------------------------------*/

template< class K , class V , class H , class Eq , class C , class P >
ConcurrentFlatTable< K , V , H , Eq , C , P >::Table::Table( int l , Stamp e )
    : lg( l ) ,
      W( HugePageAllocator< std::atomic< std::uint64_t > >().allocate(
		 kWords << l ) ) ,
      G( nullptr )
{
 // on huge pages when large, so that a lookup misses the TLB once per 2 MB
 std::uninitialized_value_construct_n( W , kWords * places() );
 try {
  if constexpr( kTagged ) {
   G =
     HugePageAllocator< std::atomic< std::uint64_t > >().allocate( groups() );
   std::uninitialized_value_construct_n( G , groups() );
   }
  if constexpr( epochs ) {  // every group in use
   E = new std::atomic< Stamp >[ groups() ];
   for( std::size_t g = 0 ; g < groups() ; ++g )
    E[ g ].store( e , std::memory_order_relaxed );
   }
  else
   ( void )e;
  }
 catch( ... ) {
  if constexpr( epochs )  // the stamps refused
   if( G ) {
    std::destroy_n( G , groups() );
    HugePageAllocator< std::atomic< std::uint64_t > >().deallocate( G ,
								    groups() );
    }
  std::destroy_n( W , kWords * places() );
  HugePageAllocator< std::atomic< std::uint64_t > >().deallocate(
    W , kWords * places() );
  throw;
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
ConcurrentFlatTable< K , V , H , Eq , C , P >::Table::~Table()
{
 if constexpr( epochs )
  delete[] E;
 if constexpr( kTagged ) {
  std::destroy_n( G , groups() );
  HugePageAllocator< std::atomic< std::uint64_t > >().deallocate( G ,
								  groups() );
  }
 std::destroy_n( W , kWords * places() );
 HugePageAllocator< std::atomic< std::uint64_t > >().deallocate(
   W , kWords * places() );
 }

template< class K , class V , class H , class Eq , class C , class P >
ConcurrentFlatTable< K , V , H , Eq , C ,
		     P >::ConcurrentFlatTable( std::size_t n ,
							       H h , Eq eq )
    : f_S( std::make_unique< Stripe[] >( kStripes ) ) ,
      f_id( detail::flatIds().fetch_add( 1 ,
					 std::memory_order_relaxed ) + 1 ) ,
      f_h( h ) , f_eq( eq )
{
 start( n );
 }

template< class K , class V , class H , class Eq , class C , class P >
template< class... O >
 requires( sizeof...( O ) > 0 )
ConcurrentFlatTable< K , V , H , Eq , C ,
		     P >::ConcurrentFlatTable( std::size_t n ,
							       H h , Eq eq ,
							       O &... o )
    : f_S( std::make_unique< Stripe[] >( kStripes ) ) ,
      f_id( detail::flatIds().fetch_add( 1 ,
					 std::memory_order_relaxed ) + 1 ) ,
      f_h( h ) , f_eq( eq ) , f_sub( o... )
{
 start( n );
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::start( std::size_t n )
{
 for( auto & s : f_seg )
  s.store( nullptr , std::memory_order_relaxed );
 f_zero[ 0 ].store( 0 , std::memory_order_relaxed );
 f_zero[ 1 ].store( 0 , std::memory_order_relaxed );
 const int lg = std::max(
   kLeast ,
   int( std::bit_width( std::max< std::size_t >( 2 * n , 1 ) - 1 ) ) );
 if constexpr( epochs )
  f_epoch = 1;
 f_cur = std::make_unique< Table >( lg , now() );
 f_table.store( f_cur.get() , std::memory_order_release );
 nodes( n );
 }

template< class K , class V , class H , class Eq , class C , class P >
ConcurrentFlatTable< K , V , H , Eq , C , P >::~ConcurrentFlatTable()
{
 if constexpr( ! packed && ! inlined ) {
  const Table & T = *f_cur;
  if constexpr( ! epochs )  // else trivially destructible
   for( std::size_t i = 0 ; i < T.places() ; ++i )
    if( const std::uint64_t w = T.W[ i ].load( std::memory_order_relaxed ) )
     node( ( w & ( ( std::uint64_t( 1 ) << kFp ) - 1 ) ) - 1 )->~Node();
  for( int j = 0 ; j < kSegs ; ++j )
   if( Node * p = f_seg[ j ].load( std::memory_order_relaxed ) )
    HugePageAllocator< Node >().deallocate( p , std::size_t( 1 )
						 << ( kLgSeg + j ) );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint64_t
ConcurrentFlatTable< K , V , H , Eq , C , P >::hash( const K & k ) const
{
 if constexpr( detail::kAvalanching64< H , K > )
  return( detail::hash64( f_h , k ) );
 else
  return( hashWord( detail::hash64( f_h , k ) ) );
 }

/*------------------------------- THE NODES --------------------------------*/

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C , P >::slabs( void ) -> Slab *
{
 thread_local Slab s[ 4 ];
 return( s );
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::segment( int j ,
							     bool touch )
{
 // on huge pages when large, so that the nodes are faulted in 2 MB at a
 // time, and faulted at once if asked; the thread that loses the race
 // frees its own
 if( f_seg[ j ].load( std::memory_order_acquire ) )
  return;
 const std::size_t m = std::size_t( 1 ) << ( kLgSeg + j );
 Node * p = HugePageAllocator< Node >().allocate( m );
 if( touch )
  std::memset( static_cast< void * >( p ) , 0 , m * sizeof( Node ) );
 Node * e = nullptr;
 if( ! f_seg[ j ].compare_exchange_strong( e , p ,
					   std::memory_order_acq_rel ) )
  HugePageAllocator< Node >().deallocate( p , m );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint64_t ConcurrentFlatTable< K , V , H , Eq , C , P >::claim( void )
{
 const std::uint64_t id = f_id.load( std::memory_order_relaxed );
 Slab * S = slabs();
 Slab * s = nullptr;
 for( int i = 0 ; i < 4 ; ++i )
  if( S[ i ].id == id ) {
   s = S + i;
   break;
   }
 if( s && ( s->next < s->end ) )
  return( s->next );
 if( ! s ) {  // the least recently filled
  s = S;
  for( int i = 1 ; i < 4 ; ++i )
   if( S[ i ].end < s->end )
    s = S + i;
  }
 // 64 more nodes, all in one segment, since the segments start at
 // multiples of 2^12
 const std::uint64_t b = f_nodes.fetch_add( kSlab ,
					    std::memory_order_relaxed );
 const int j = std::bit_width( ( b >> kLgSeg ) + 1 ) - 1;
 if( ( j >= kSegs ) || ( b + kSlab >= ( std::uint64_t( 1 ) << kFp ) ) )
  throw( std::length_error( "ConcurrentFlatTable::claim: more than 2^40 "
			    "nodes" ) );
 segment( j , false );
 *s = Slab{ id , b , b + kSlab };
 return( b );
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::consume( std::uint64_t i )
{
 const std::uint64_t id = f_id.load( std::memory_order_relaxed );
 Slab * S = slabs();
 for( int j = 0 ; j < 4 ; ++j )
  if( ( S[ j ].id == id ) && ( S[ j ].next == i ) ) {
   ++S[ j ].next;
   return;
   }
 }

/*------------------------------- THE GROWTH -------------------------------*/

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C , P >::stripe( void ) const
  -> Stripe &
{
 thread_local const unsigned t =
   detail::flatThreadIds.fetch_add( 1 , std::memory_order_relaxed );
 return( f_S[ t % kStripes ] );
 }

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C ,
			  P >::enter( Stripe & s ) -> Table *
{
 // the protocol of Dekker: the counter raised, then the flag read, both
 // sequentially consistent, against the flag raised, then the counters
 // read, by the thread that grows the table
 for( ; ; ) {
  s.w.fetch_add( 1 , std::memory_order_seq_cst );
  if( ! f_grow.load( std::memory_order_seq_cst ) )
   return( f_table.load( std::memory_order_acquire ) );
  s.w.fetch_sub( 1 , std::memory_order_release );
  help();
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::copy( Table & T ,
							  Table & N )
{
 const std::size_t m = N.places() - 1;
 for( ; ; ) {
  const std::size_t b = T.claimed.fetch_add( 1 , std::memory_order_relaxed );
  if( b >= T.blocks() )
   return;
  const std::size_t e = std::min( T.places() , ( b + 1 ) * kBlock );
  for( std::size_t i = b * kBlock ; i < e ; ++i ) {
   const std::uint64_t w = wordAt( T , i );
   if( w == 0 )
    continue;
   const std::uint64_t h = hashOf( w );
   for( std::size_t j = home( h , N ) ; ; j = ( j + 1 ) & m ) {
    std::uint64_t x = 0;
    if constexpr( inlined ) {
     std::uint64_t y = 0;
     if( cas16( N.W + 2 * j , x , y , w ,
		T.W[ 2 * i + 1 ].load( std::memory_order_acquire ) ) ) {
      tagWith( N , j , h );
      break;
      }
     }
    else if( N.W[ j ].compare_exchange_strong( x , w ,
					       std::memory_order_relaxed ) ) {
     tagWith( N , j , h );
     break;
     }
    }
   }
  T.copied.fetch_add( 1 , std::memory_order_release );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::help( void )
{
 // the copy of the vector in use, once its next one is published; the
 // vectors replaced stay, so that a stale one has all its blocks claimed
 for( int n = 0 ; f_grow.load( std::memory_order_acquire ) ; ) {
  Table * T = f_table.load( std::memory_order_acquire );
  if( Table * N = T->next.load( std::memory_order_acquire );
      N && ( T->claimed.load( std::memory_order_relaxed ) < T->blocks() ) )
   copy( *T , *N );
  else if( ++n < 64 )
   detail::spinPause();
  else
   std::this_thread::yield();
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::grow( Table * T , int lg )
{
 bool e = false;
 if( ! f_grow.compare_exchange_strong( e , true ,
				       std::memory_order_seq_cst ) ) {
  help();  // another thread grows it
  return;
  }
 if( ( f_table.load( std::memory_order_relaxed ) != T ) || ( T->lg >= lg ) ) {
  f_grow.store( false , std::memory_order_release );
  return;  // grown meanwhile
  }
 for( int i = 0 ; i < kStripes ; ++i )  // the critical sections out
  for( int n = 0 ; f_S[ i ].w.load( std::memory_order_seq_cst ) & 0xFFFF ; )
   if( ++n < 64 )
    detail::spinPause();
   else
    std::this_thread::yield();
 std::unique_ptr< Table > N;
 try {
  N = std::make_unique< Table >( lg , now() );
  f_old.reserve( f_old.size() + 1 );
  }
 catch( ... ) {  // the table as it was
  f_grow.store( false , std::memory_order_release );
  throw;
  }
 T->next.store( N.get() , std::memory_order_release );
 copy( *T , *N );
 for( int n = 0 ; T->copied.load( std::memory_order_acquire ) < T->blocks() ; )
  if( ++n < 64 )
   detail::spinPause();
  else
   std::this_thread::yield();
 f_old.push_back( std::move( f_cur ) );  // a reader may be on it
 f_cur = std::move( N );
 f_table.store( f_cur.get() , std::memory_order_release );
 f_rehashes.fetch_add( 1 , std::memory_order_relaxed );
 f_grow.store( false , std::memory_order_release );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint64_t ConcurrentFlatTable< K , V , H , Eq , C , P >::period( int lg )
{
 // a sum of the 64 counters misses on up to 64 lines: once per 1024
 // insertions of a counter in a large vector, more often in a small one,
 // whose half it would otherwise pass by much
 return( std::uint64_t( 1 ) << std::clamp( lg - 10 , 0 , 10 ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::size_t ConcurrentFlatTable< K , V , H , Eq , C ,
				 P >::counted( void ) const
{
 std::uint64_t n = 0;
 for( int i = 0 ; i < kStripes ; ++i )
  n += f_S[ i ].w.load( std::memory_order_relaxed ) >> 16;
 return( std::size_t( n ) );
 }

/*------------------------------ THE LOOKUPS -------------------------------*/

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C , P >::locate( const K & k ,
						       std::uint64_t h ) const
  -> const std::atomic< std::uint64_t > *
{
 ADS_AUDIT( hash( k ) == h );
 if( zeroKey( k ) ) {
  const std::uint64_t w = f_zero[ 0 ].load( std::memory_order_acquire );
  return( w ? f_zero : nullptr );
  }
 // the bits of the key in its word, if they say all of it
 [[maybe_unused]] std::uint64_t kb = 0;
 if constexpr( kExact )
  kb = bits( k , 0 );
 for( ; ; ) {
  const Table * T = f_table.load( std::memory_order_acquire );
  if constexpr( ! kTagged ) {
   // the places of a line of 64 bytes read at once, from that of the key
   // on: those free and those whose word may hold the key marked, and only
   // the marked ones before the first free one compared, so that a key
   // there or a free place costs one miss and one branch
   const std::size_t m = T->places() - 1 , i0 = home( h , *T );
   std::uint32_t below = ~std::uint32_t( 0 ) << ( i0 & ( kLine - 1 ) );
   for( std::size_t b = i0 & ~( kLine - 1 ) , r = 0 ; r <= m ;
	b = ( b + kLine ) & m , r += kLine ) {
    std::uint64_t w[ kLine ] = {};
    std::uint32_t free = ( std::uint32_t( 1 ) << kLine ) - 1 , may = 0;
    if( live( *T , b >> 3 ) ) {  // a group out of use is free
     free = 0;
     for( std::size_t j = 0 ; j < kLine ; ++j ) {
      w[ j ] = T->W[ kWords * ( b + j ) ].load( std::memory_order_acquire );
      free |= std::uint32_t( w[ j ] == 0 ) << j;
      may |= std::uint32_t( mayHold( w[ j ] , kb , h ) ) << j;
      }
     }
    free &= below;
    may &= below;
    if( free )  // the places before the free one
     may &= free ^ ( free - 1 );
    for( ; may ; may &= may - 1 ) {
     const std::size_t j = std::size_t( std::countr_zero( may ) );
     if( kExact || holds( w[ j ] , k , h ) )
      return( T->W + kWords * ( b + j ) );
     }
    if( free )
     break;
    below = ~std::uint32_t( 0 );
    }
   if( f_table.load( std::memory_order_acquire ) == T )
    return( nullptr );
   continue;
   }
  // the tags of 8 places in one load, compared all at once, so that an
  // absent key costs one line of the tags and one branch, and the loads
  // of consecutive lookups overlap
  const std::uint64_t ones = 0x0101010101010101ULL;
  const std::uint64_t t = ones * tag( h );
  const std::size_t i0 = home( h , *T ) , q = T->groups() - 1;
  std::uint64_t below = ~std::uint64_t( 0 ) << ( 8 * ( i0 & 7 ) );
  // the line of the word of the place fetched while the tags are read, so
  // that a key there costs about one miss, the tags being in the cache
  detail::prefetch( T->W + kWords * i0 );
  for( std::size_t gi = i0 >> 3 , r = 0 ; r <= q ; gi = ( gi + 1 ) & q ,
       ++r ) {
   // a group out of use is free
   const std::uint64_t w8 =
     live( *T , gi ) ? T->G[ gi ].load( std::memory_order_acquire ) : 0;
   std::uint64_t stop = detail::zeroBytes64( w8 ) & below;
   std::uint64_t hit = detail::zeroBytes64( w8 ^ t ) & below;
   if( stop )  // the places before the free one
    hit &= stop ^ ( stop - 1 );
   for( ; hit ; hit &= hit - 1 ) {
    const std::size_t i = 8 * gi + std::size_t( std::countr_zero( hit ) >> 3 );
    const std::uint64_t w =
      T->W[ kWords * i ].load( std::memory_order_acquire );
    if( holds( w , k , h ) )
     return( T->W + kWords * i );
    }
   if( stop )
    break;
   below = ~std::uint64_t( 0 );
   }
  // absent at the free place read, unless the table grew meanwhile
  if( f_table.load( std::memory_order_acquire ) == T )
   return( nullptr );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
std::uint64_t
ConcurrentFlatTable< K , V , H , Eq , C , P >::lookup( const K & k ,
						  std::uint64_t h ) const
{
 const auto * p = locate( k , h );
 return( p ? p->load( std::memory_order_acquire ) : 0 );
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::prefetch(
  std::uint64_t h ) const
{
 const Table * T = f_table.load( std::memory_order_acquire );
 const std::size_t i = home( h , *T );
 if constexpr( kTagged )
  detail::prefetch( T->G + ( i >> 3 ) );
 detail::prefetch( T->W + kWords * i );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::optional< V >
ConcurrentFlatTable< K , V , H , Eq , C , P >::find( const K & k ,
						std::uint64_t h ) const
{
 if constexpr( inlined ) {
  const auto * p = locate( k , h );
  if( ! p )
   return( std::nullopt );
  return( std::optional< V >(
    inValue( p[ 1 ].load( std::memory_order_acquire ) ) ) );
  }
 const std::uint64_t w = lookup( k , h );
 if( w == 0 )
  return( std::nullopt );
 if constexpr( packed )
  return( std::optional< V >( valueOf( w ) ) );
 else
  return( std::optional< V >(
    node( ( w & ( ( std::uint64_t( 1 ) << kFp ) - 1 ) ) - 1 )->e.value ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::optional< V >
ConcurrentFlatTable< K , V , H , Eq , C , P >::find( const K & k ) const
{
 return( find( k , hash( k ) ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::optional< K >
ConcurrentFlatTable< K , V , H , Eq , C , P >::findKey( const K & k ,
						   std::uint64_t h ) const
{
 const auto * p = locate( k , h );
 if( ! p )
  return( std::nullopt );
 if( zeroKey( k ) )  // kept apart, the bytes of k
  return( std::optional< K >( k ) );
 const std::uint64_t w = p->load( std::memory_order_acquire );
 if constexpr( packed || inlined )
  return( std::optional< K >( keyOf( w ) ) );
 else
  return( std::optional< K >(
    node( ( w & ( ( std::uint64_t( 1 ) << kFp ) - 1 ) ) - 1 )->e.key ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::optional< K >
ConcurrentFlatTable< K , V , H , Eq , C , P >::findKey( const K & k ) const
{
 return( findKey( k , hash( k ) ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
bool ConcurrentFlatTable< K , V , H , Eq , C , P >::contains(
  const K & k , std::uint64_t h ) const
{
 return( locate( k , h ) != nullptr );
 }

template< class K , class V , class H , class Eq , class C , class P >
bool ConcurrentFlatTable< K , V , H , Eq , C ,
			  P >::contains( const K & k ) const
{
 return( locate( k , hash( k ) ) != nullptr );
 }

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C , P >::entry( const K & k ,
						      std::uint64_t h ) const
  -> Entry *
 requires( ! packed && ! inlined )
{
 const std::uint64_t w = lookup( k , h );
 if( w == 0 )
  return( nullptr );
 return( &node( ( w & ( ( std::uint64_t( 1 ) << kFp ) - 1 ) ) - 1 )->e );
 }

/*------------------------------ THE INSERTION -----------------------------*/

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C , P >::findOrInsert( const K & k ,
							     std::uint64_t h ,
							     const V & v )
  -> std::pair< Ref , bool >
{
 if constexpr( inlined && ! told )
  return( placeInline( k , h , v ) );
 else if constexpr( inlined ) {
  const auto r = placeInline( k , h , v );
  if( r.second )
   gather( std::span< const K >( &k , 1 ) );
  return( r );
  }
 else {
  const auto [ w , in ] = placeWord( k , h , v );
  if constexpr( told )
   if( in )
    gather( std::span< const K >( &k , 1 ) );
  return( std::pair< Ref , bool >( refOf( w ) , in ) );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
std::pair< K , bool >
ConcurrentFlatTable< K , V , H , Eq , C , P >::findOrInsertKey( const K & k ,
							   std::uint64_t h )
 requires( packed && ( valueBytes() == 0 ) )
{
 const auto [ w , in ] = placeWord( k , h , V{} );
 if constexpr( told )
  if( in )
   gather( std::span< const K >( &k , 1 ) );
 if( zeroKey( k ) )  // its word has the mark
  return( std::pair< K , bool >( k , in ) );
 return( std::pair< K , bool >( keyOf( w ) , in ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C ,
			  P >::refOf( std::uint64_t w ) const
  -> Ref
 requires( ! inlined )
{
 if constexpr( packed )
  return( valueOf( w ) );
 else
  return( node( ( w & ( ( std::uint64_t( 1 ) << kFp ) - 1 ) ) - 1 )->e );
 }

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C , P >::probeWord(
  Table & T , const K & k , std::uint64_t h , const V & v , std::uint64_t & w ,
  Node *& nd , std::uint64_t & idx ) -> Probe
{
 const std::size_t m = T.places() - 1;
 for( std::size_t i = home( h , T ) , r = 0 ; ; i = ( i + 1 ) & m ) {
  renew( T , i >> 3 );
  std::uint64_t x = T.W[ i ].load( std::memory_order_acquire );
  if( x == 0 ) {
   std::uint64_t y = 0;
   if constexpr( packed )
    y = pack( k , v );
   else {
    if( ! nd ) {
     idx = claim();
     nd = ::new( static_cast< void * >( node( idx ) ) ) Node{ h , { k , v } };
     }
    y = ( print( h ) << kFp ) | ( idx + 1 );
    }
   if( T.W[ i ].compare_exchange_strong( x , y , std::memory_order_acq_rel ,
					 std::memory_order_acquire ) ) {
    if constexpr( ! packed )
     consume( idx );
    tagWith( T , i , h );  // the insertion takes effect, if tagged
    ADS_INVARIANT( reached( T , i ) );
    w = y;
    return( Probe::inserted );
    }
   }
  // the tags of the places passed, as their insertions might not have
  // written them yet (a lookup that reads a tag 0 stops there), and a
  // key of another tag not compared
  if( ( ! kTagged || ( tagged( T , i , x ) == tag( h ) ) ) &&
      holds( x , k , h ) ) {  // there, or just inserted
   w = x;
   return( Probe::found );
   }
  if( ( ++r == T.places() ) ||  // full
      ( ( r == kProbe ) && ( 8 * counted() >= T.places() ) ) )
   return( Probe::crowded );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C , P >::probeInline(
  Table & T , const K & k , std::uint64_t h , const V & v , V & x ) -> Probe
{
 const std::uint64_t kb = bits( k , 0 ) , vb = bits( v , 0 );
 const std::size_t m = T.places() - 1;
 for( std::size_t i = home( h , T ) , r = 0 ; ; i = ( i + 1 ) & m ) {
  std::atomic< std::uint64_t > * p = T.W + 2 * i;
  renew( T , i >> 3 );
  std::uint64_t y0 = p[ 0 ].load( std::memory_order_acquire );
  if( y0 == 0 ) {
   std::uint64_t y1 = 0;
   if( cas16( p , y0 , y1 , kb , vb ) ) {
    tagWith( T , i , h );  // the insertion takes effect, if tagged
    ADS_INVARIANT( reached( T , i ) );
    return( Probe::inserted );
    }
   }
  if( ( ! kTagged || ( tagged( T , i , y0 ) == tag( h ) ) ) &&
      holds( y0 , k , h ) ) {  // as in probeWord()
   x = inValue( p[ 1 ].load( std::memory_order_acquire ) );
   return( Probe::found );
   }
  if( ( ++r == T.places() ) ||
      ( ( r == kProbe ) && ( 8 * counted() >= T.places() ) ) )
   return( Probe::crowded );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::leave( Stripe & s ,
							   Table * T ,
						      std::uint64_t n )
{
 // the pairs counted in the read-modify-write that leaves, and summed
 // when the count of the counter passes a multiple of the period
 const std::uint64_t c =
   s.w.fetch_add( ( n << 16 ) - 1 , std::memory_order_release ) >> 16;
 const std::uint64_t q = ~( period( T->lg ) - 1 );
 if( ( ( ( c + n ) & q ) != ( c & q ) ) && ( 2 * counted() > T->places() ) )
  grow( T , T->lg + 1 );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::pair< std::uint64_t , bool >
ConcurrentFlatTable< K , V , H , Eq , C , P >::placeWord( const K & k ,
						     std::uint64_t h ,
						     const V & v )
{
 ADS_AUDIT( hash( k ) == h );
 Stripe & s = stripe();
 if constexpr( packed )
  if( zeroKey( k ) ) {  // kept apart, with a mark
   const std::uint64_t w = pack( k , v ) | mark();
   std::uint64_t x = 0;
   if( f_zero[ 0 ].compare_exchange_strong( x , w ,
					    std::memory_order_acq_rel ) ) {
    s.w.fetch_add( std::uint64_t( 1 ) << 16 , std::memory_order_relaxed );
    return( std::pair< std::uint64_t , bool >( w , true ) );
    }
   return( std::pair< std::uint64_t , bool >( x , false ) );
   }
 Node * nd = nullptr;  // the node made, if any
 std::uint64_t idx = 0;
 for( ; ; ) {
  Table * T = enter( s );
  std::uint64_t w = 0;
  Probe p;
  {
   // the section left, and the node made destroyed, if the claim of a
   // node, a copy or the equality throws, so that no growth waits for ever
   detail::CommitGuard out( [ & ] {
    s.w.fetch_sub( 1 , std::memory_order_release );
    if constexpr( ! packed )
     if( nd )
      nd->~Node();
    } );
   p = probeWord( *T , k , h , v , w , nd , idx );
   out.dismiss();
   }
  if( p == Probe::inserted ) {
   leave( s , T , 1 );
   return( std::pair< std::uint64_t , bool >( w , true ) );
   }
  s.w.fetch_sub( 1 , std::memory_order_release );
  if( p == Probe::found ) {
   if constexpr( ! packed )
    if( nd )
     nd->~Node();
   return( std::pair< std::uint64_t , bool >( w , false ) );
   }
  grow( T , T->lg + 1 );  // crowded
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C , P >::placeInline( const K & k ,
							    std::uint64_t h ,
							    const V & v )
  -> std::pair< Ref , bool >
{
 ADS_AUDIT( hash( k ) == h );
 Stripe & s = stripe();
 if( zeroKey( k ) ) {  // kept apart, 1 in its first word
  std::uint64_t z0 = 0 , z1 = 0;
  if( cas16( f_zero , z0 , z1 , 1 , bits( v , 0 ) ) ) {
   s.w.fetch_add( std::uint64_t( 1 ) << 16 , std::memory_order_relaxed );
   return( std::pair< Ref , bool >( v , true ) );
   }
  return( std::pair< Ref , bool >( inValue( z1 ) , false ) );
  }
 for( ; ; ) {
  Table * T = enter( s );
  Probe p;
  V x = v;
  {
   // the section left if the equality throws
   detail::CommitGuard out(
     [ & ] { s.w.fetch_sub( 1 , std::memory_order_release ); } );
   p = probeInline( *T , k , h , v , x );
   out.dismiss();
   }
  if( p == Probe::inserted ) {
   leave( s , T , 1 );
   return( std::pair< Ref , bool >( v , true ) );
   }
  s.w.fetch_sub( 1 , std::memory_order_release );
  if( p == Probe::found )
   return( std::pair< Ref , bool >( x , false ) );
  grow( T , T->lg + 1 );  // crowded
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C , P >::findOrInsert( const K & k ,
							     const V & v )
  -> std::pair< Ref , bool >
{
 return( findOrInsert( k , hash( k ) , v ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
bool ConcurrentFlatTable< K , V , H , Eq , C , P >::insert( const K & k ,
						       const V & v )
{
 return( findOrInsert( k , hash( k ) , v ).second );
 }

template< class K , class V , class H , class Eq , class C , class P >
template< class F >
bool ConcurrentFlatTable< K , V , H , Eq , C , P >::update( const K & k ,
							    F && f )
 requires( packed || inlined )
{
 const std::uint64_t h = hash( k );
 if constexpr( inlined ) {
  if( zeroKey( k ) ) {
   std::uint64_t z0 = f_zero[ 0 ].load( std::memory_order_acquire );
   if( z0 == 0 )
    return( false );
   std::uint64_t z1 = f_zero[ 1 ].load( std::memory_order_acquire );
   while( ! cas16( f_zero , z0 , z1 , 1 , bits( f( inValue( z1 ) ) , 0 ) ) )
    ;
   return( true );
   }
  }
 else if( zeroKey( k ) ) {
  for( std::uint64_t x = f_zero[ 0 ].load( std::memory_order_acquire ) ; x ; )
   if( f_zero[ 0 ].compare_exchange_weak(
	 x , pack( k , f( valueOf( x ) ) ) | mark() ,
	 std::memory_order_acq_rel ) )
    return( true );
  return( false );
  }
 // a writer, so that no growth copies the word while it changes
 Stripe & s = stripe();
 Table * T = enter( s );
 // the section left also when f or the equality throws
 detail::CommitGuard out(
   [ & ] { s.w.fetch_sub( 1 , std::memory_order_release ); } );
 const std::size_t m = T->places() - 1;
 bool found = false;
 for( std::size_t i = home( h , *T ) , r = 0 ; r <= m ; i = ( i + 1 ) & m ,
      ++r ) {
  std::atomic< std::uint64_t > * p = T->W + kWords * i;
  std::uint64_t x = wordAt( *T , i );
  if( x == 0 )
   break;
  if( f_eq( keyOf( x ) , k ) ) {
   if constexpr( inlined ) {
    std::uint64_t y = p[ 1 ].load( std::memory_order_acquire );
    while( ! cas16( p , x , y , x , bits( f( inValue( y ) ) , 0 ) ) )
     ;
    }
   else
    while( ! p[ 0 ].compare_exchange_weak( x , pack( k , f( valueOf( x ) ) ) ,
					   std::memory_order_acq_rel ) )
     ;
   found = true;
   break;
   }
  }
 return( found );
 }

template< class K , class V , class H , class Eq , class C , class P >
ConcurrentFlatTable< K , V , H , Eq , C , P >::Inserter::Inserter(
  ConcurrentFlatTable & t )
    : f_t( t ) , f_s( t.stripe() ) , f_T( t.enter( f_s ) )
{ }

template< class K , class V , class H , class Eq , class C , class P >
ConcurrentFlatTable< K , V , H , Eq , C , P >::Inserter::~Inserter()
{
 // a growth refused for want of memory leaves the table as it is, to the
 // next insertion that counts its pair
 try {
  f_t.leave( f_s , f_T , f_n );
  }
 catch( ... ) {
  }
 if constexpr( told )  // the keys of the session, to those of the phase
  if( ! f_keys.empty() )
   f_t.gather( std::span< const K >( f_keys ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::Inserter::regrow( int lg )
{
 Table * T = f_T;
 f_s.w.fetch_add( ( f_n << 16 ) - 1 , std::memory_order_release );
 f_n = 0;
 try {
  f_t.grow( T , lg );
  }
 catch( ... ) {  // in the section again, for the destructor
  f_T = f_t.enter( f_s );
  throw;
  }
 f_T = f_t.enter( f_s );
 }

template< class K , class V , class H , class Eq , class C , class P >
auto ConcurrentFlatTable< K , V , H , Eq , C , P >::Inserter::findOrInsert(
  const K & k , std::uint64_t h , const V & v ) -> std::pair< Ref , bool >
{
 ADS_AUDIT( f_t.hash( k ) == h );
 if( zeroKey( k ) )  // kept apart, out of the critical section
  return( f_t.findOrInsert( k , h , v ) );
 // the pairs counted once per period, and the table grown if they pass
 // half of it
 auto count = [ this ]() {
  if( ++f_n < period( f_T->lg ) )
   return;
  f_s.w.fetch_add( f_n << 16 , std::memory_order_release );
  f_n = 0;
  if( 2 * f_t.counted() > f_T->places() )
   regrow( f_T->lg + 1 );
  };
 // the key kept for the phase, if someone listens
 auto keep = [ & ]( [[maybe_unused]] const K & x ) {
  if constexpr( told )
   if( f_t.f_sub.template live< BulkInserted >() )
    f_keys.push_back( x );
  };
 [[maybe_unused]] Node * nd = nullptr;  // the node made, if any
 [[maybe_unused]] std::uint64_t idx = 0;
 for( ; ; ) {
  if constexpr( inlined ) {
   V x = v;
   const Probe p = f_t.probeInline( *f_T , k , h , v , x );
   if( p == Probe::inserted ) {
    keep( k );
    count();
    return( std::pair< Ref , bool >( v , true ) );
    }
   if( p == Probe::found )
    return( std::pair< Ref , bool >( x , false ) );
   }
  else {
   std::uint64_t w = 0;
   const Probe p = f_t.probeWord( *f_T , k , h , v , w , nd , idx );
   if( p == Probe::inserted ) {
    std::pair< Ref , bool > r( f_t.refOf( w ) , true );
    keep( k );
    count();
    return( r );
    }
   if( p == Probe::found ) {
    if constexpr( ! packed )
     if( nd )
      nd->~Node();
    return( std::pair< Ref , bool >( f_t.refOf( w ) , false ) );
    }
   }
  regrow( f_T->lg + 1 );  // crowded
  }
 }

/*------------------------------ THE WHOLE -------------------------------- */

template< class K , class V , class H , class Eq , class C , class P >
std::size_t ConcurrentFlatTable< K , V , H , Eq , C , P >::size( void ) const
{
 return( counted() );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::size_t ConcurrentFlatTable< K , V , H , Eq , C ,
				 P >::capacity( void ) const
{
 return( f_table.load( std::memory_order_acquire )->places() );
 }

template< class K , class V , class H , class Eq , class C , class P >
std::size_t ConcurrentFlatTable< K , V , H , Eq , C ,
				 P >::rehashes( void ) const
{
 return( f_rehashes.load( std::memory_order_relaxed ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::nodes( std::size_t n )
{
 // the segments of the first n nodes and of the reservations of 64 threads
 if constexpr( ! packed && ! inlined ) {
  const std::uint64_t m = std::uint64_t( n ) + kSlab * kStripes;
  for( int j = 0 ; ( j < kSegs ) &&
		  ( ( ( ( std::uint64_t( 1 ) << j ) - 1 ) << kLgSeg ) < m ) ;
       ++j )
   segment( j , true );
  }
 else
  ( void )n;
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::reserve( std::size_t n )
{
 nodes( n );
 const int lg =
   int( std::bit_width( std::max< std::size_t >( 2 * n , 1 ) - 1 ) );
 for( Table * T = f_table.load( std::memory_order_acquire ) ; T->lg < lg ;
      T = f_table.load( std::memory_order_acquire ) )
  grow( T , lg );
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::clear( void )
{
 Table & T = *f_cur;
 if constexpr( epochs ) {
  // every group out of use at once; at the mark, the whole vector written
  // and the epochs again from 1, so that no stamp equals a new epoch
  if( Stamp( f_epoch + 1 ) != kBusy )
   ++f_epoch;
  else {
   f_epoch = 1;
   for( std::size_t i = 0 ; i < kWords * T.places() ; ++i )
    T.W[ i ].store( 0 , std::memory_order_relaxed );
   for( std::size_t g = 0 ; g < T.groups() ; ++g ) {
    if constexpr( kTagged )
     T.G[ g ].store( 0 , std::memory_order_relaxed );
    T.E[ g ].store( f_epoch , std::memory_order_relaxed );
    }
   }
  }
 else {
  for( std::size_t i = 0 ; i < T.places() ; ++i )
   if( const std::uint64_t w =
	 T.W[ kWords * i ].load( std::memory_order_relaxed ) ) {
    if constexpr( ! packed && ! inlined )
     node( ( w & ( ( std::uint64_t( 1 ) << kFp ) - 1 ) ) - 1 )->~Node();
    for( std::size_t j = 0 ; j < kWords ; ++j )
     T.W[ kWords * i + j ].store( 0 , std::memory_order_relaxed );
    }
  if constexpr( kTagged )
   for( std::size_t g = 0 ; g < T.groups() ; ++g )
    T.G[ g ].store( 0 , std::memory_order_relaxed );
  }
 f_zero[ 0 ].store( 0 , std::memory_order_relaxed );
 f_zero[ 1 ].store( 0 , std::memory_order_relaxed );
 for( int i = 0 ; i < kStripes ; ++i )
  f_S[ i ].w.store( 0 , std::memory_order_relaxed );
 // the nodes again from the first, under a new identity, so that no
 // thread uses a reservation made before
 f_nodes.store( 0 , std::memory_order_relaxed );
 f_id.store( detail::flatIds().fetch_add( 1 , std::memory_order_relaxed ) + 1 ,
	     std::memory_order_relaxed );
 f_old.clear();
 if constexpr( told )  // the keys of the phase, gone with their pairs
  f_got.keys.clear();
 if constexpr( Subject::template listened< mod::Cleared > )
  if( f_sub.template live< mod::Cleared >() ) {
   f_sub.emit( mod::Cleared{} );
   f_sub.audit( *this );
   }
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::gather(
  [[maybe_unused]] std::span< const K > k )
{
 if constexpr( told )
  if( f_sub.template live< BulkInserted >() ) {
   std::lock_guard< std::mutex > g( f_got.m );
   f_got.keys.insert( f_got.keys.end() , k.begin() , k.end() );
   }
 }

template< class K , class V , class H , class Eq , class C , class P >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::endPhase( void )
{
 if constexpr( told ) {
  std::vector< K > keys;
  {
   std::lock_guard< std::mutex > g( f_got.m );
   keys.swap( f_got.keys );
   }
  if( ! keys.empty() && f_sub.template live< BulkInserted >() ) {
   f_sub.emit( BulkInserted{ std::span< const K >( keys ) } );
   f_sub.audit( *this );
   }
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
template< class F >
void ConcurrentFlatTable< K , V , H , Eq , C , P >::forEach( F && f ) const
{
 if constexpr( packed )
  if( const std::uint64_t x = f_zero[ 0 ].load( std::memory_order_acquire ) )
   f( keyOf( 0 ) , valueOf( x ) );
 if constexpr( inlined )
  if( f_zero[ 0 ].load( std::memory_order_acquire ) )
   f( keyOf( 0 ) , inValue( f_zero[ 1 ].load( std::memory_order_acquire ) ) );
 const Table & T = *f_table.load( std::memory_order_acquire );
 for( std::size_t i = 0 ; i < T.places() ; ++i )
  if( const std::uint64_t w = wordAt( T , i ) ) {
   if constexpr( packed )
    f( keyOf( w ) , valueOf( w ) );
   else if constexpr( inlined )
    f( keyOf( w ) ,
       inValue( T.W[ 2 * i + 1 ].load( std::memory_order_acquire ) ) );
   else {
    const Node * p = node( ( w & ( ( std::uint64_t( 1 ) << kFp ) - 1 ) ) - 1 );
    f( p->e.key , p->e.value );
    }
   }
 }

template< class K , class V , class H , class Eq , class C , class P >
inline bool
ConcurrentFlatTable< K , V , H , Eq , C , P >::live( const Table & T ,
						std::size_t g ) const
{
 if constexpr( epochs )
  return( T.E[ g ].load( std::memory_order_acquire ) == f_epoch );
 else {
  ( void )T;
  ( void )g;
  return( true );
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
inline void
ConcurrentFlatTable< K , V , H , Eq , C , P >::renew( Table & T ,
						 std::size_t g ) const
{
 // the group taken by a compare-and-swap of its stamp to the mark, its
 // words (and tags) written 0, then the epoch stored with release, which a
 // lookup reads with acquire before the words (or the tags) of the group
 if constexpr( epochs ) {
  for( int n = 0 ; ; ) {
   Stamp e = T.E[ g ].load( std::memory_order_acquire );
   if( e == f_epoch )
    return;
   if( ( e != kBusy ) && T.E[ g ].compare_exchange_strong(
			   e , kBusy , std::memory_order_acquire ) ) {
    for( std::size_t i = 8 * kWords * g ; i < 8 * kWords * ( g + 1 ) ; ++i )
     T.W[ i ].store( 0 , std::memory_order_relaxed );
    if constexpr( kTagged )
     T.G[ g ].store( 0 , std::memory_order_relaxed );
    T.E[ g ].store( f_epoch , std::memory_order_release );
    return;
    }
   if( ++n < 64 )  // renewed by another thread
    detail::spinPause();
   else
    std::this_thread::yield();
   }
  }
 else {
  ( void )T;
  ( void )g;
  }
 }

template< class K , class V , class H , class Eq , class C , class P >
inline std::uint64_t
ConcurrentFlatTable< K , V , H , Eq , C , P >::wordAt( const Table & T ,
						  std::size_t i ) const
{
 if( ! live( T , i >> 3 ) )
  return( 0 );
 return( T.W[ kWords * i ].load( std::memory_order_acquire ) );
 }

template< class K , class V , class H , class Eq , class C , class P >
bool ConcurrentFlatTable< K , V , H , Eq , C , P >::reached( const Table & T ,
							std::size_t i ) const
{
 const std::size_t m = T.places() - 1;
 const std::uint64_t w = T.W[ kWords * i ].load( std::memory_order_acquire );
 const std::uint64_t h = hashOf( w );
 if constexpr( ! packed && ! inlined )
  if( ( w >> kFp ) != print( h ) )
   return( false );
 for( std::size_t j = home( h , T ) ; j != i ; j = ( j + 1 ) & m ) {
  const std::uint64_t x = wordAt( T , j );
  if( x == 0 )
   return( false );  // a free place in between
  bool twice;
  if constexpr( packed || inlined )
   twice = f_eq( keyOf( x ) , keyOf( w ) );
  else
   twice = ( x == w );
  if( twice )
   return( false );  // the key twice
  }
 return( true );
 }

template< class K , class V , class H , class Eq , class C , class P >
bool ConcurrentFlatTable< K , V , H , Eq , C , P >::consistent( void ) const
{
 const Table & T = *f_table.load( std::memory_order_acquire );
 if( ( &T != f_cur.get() ) || f_grow.load( std::memory_order_acquire ) )
  return( false );
 std::size_t n = f_zero[ 0 ].load( std::memory_order_acquire ) ? 1 : 0;
 for( std::size_t i = 0 ; i < T.places() ; ++i ) {
  const std::uint64_t w = wordAt( T , i );
  if constexpr( kTagged ) {
   const std::uint8_t g = live( T , i >> 3 ) ? T.tagAt( i ) : 0;
   if( w == 0 ? ( g != 0 ) : ( g != tag( hashOf( w ) ) ) )
    return( false );  // the tag of every place
   }
  if( w ) {
   ++n;
   if( ! reached( T , i ) )
    return( false );
   }
  }
 for( int i = 0 ; i < kStripes ; ++i )  // no thread inside
  if( f_S[ i ].w.load( std::memory_order_acquire ) & 0xFFFF )
   return( false );
 return( n == counted() );
 }

/*--------------------------------------------------------------------------*/

ADS_CONFIG_END

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------- End File ConcurrentFlatTable.tpp --------------------*/
/*--------------------------------------------------------------------------*/
