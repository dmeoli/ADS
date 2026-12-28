/*--------------------------------------------------------------------------*/
/*---------------------------- File memory.cpp -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the engineered memory beyond the arena and the pool: the large
 * blocks kept by a thread for the requests of the same size, the allocator
 * by size classes and the segments of the heap of pages, at the level 3 of
 * the contracts; the plain operator new is replaced, to count its calls.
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

#include "ADSTest.h"

#include "ADS/memory/HugePageAllocator.h"
#include "ADS/memory/ObjectPool.h"
#include "ADS/memory/PageHeap.h"
#include "ADS/memory/SizeClassAllocator.h"

#include <atomic>
#include <barrier>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <memory>
#include <string>
#include <random>
#include <thread>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/// whether the calls of the plain operator new are counted, and how many
std::atomic< bool > countNews{ false };
std::atomic< long > news{ 0 };

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*------------------------- THE OPERATOR NEW -------------------------------*/
/*--------------------------------------------------------------------------*/

// the plain operator new on malloc(), its calls counted on demand, and the
// two deletes that go with it, none of them inlined, so that GCC sees a new
// and a delete, not a malloc() or a free() on one side alone, which it
// would take for a mismatched pair; the aligned ones are those of the
// library

ADS_NOINLINE void * operator new( std::size_t n )
{
 if( countNews.load( std::memory_order_relaxed ) )
  news.fetch_add( 1 , std::memory_order_relaxed );
 if( void * p = std::malloc( n ? n : 1 ) )
  return( p );
 throw( std::bad_alloc() );
 }

ADS_NOINLINE void operator delete( void * p ) noexcept
{
 std::free( p );
 }

ADS_NOINLINE void operator delete( void * p , std::size_t ) noexcept
{
 std::free( p );
 }

namespace
{

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// the blocks of 8 MB or more given back are kept by the thread and given
// again to a request of the same size, aligned to a huge page, with their
// contents writable; a request of another size takes a new block; no
// more than 16 blocks and 64 MB in all are kept; a small block is not
// kept; another
// thread keeps its own blocks, freed when it ends; a vector and a pool
// built twice reuse the blocks
ADS_TEST( "huge-page-cache" )
{
 using A = HugePageAllocator< std::uint64_t >;
 A a;
 const std::size_t n = ( std::size_t( 8 ) << 20 ) / 8;  // 8 MB
 std::uint64_t * p = a.allocate( n );
 std::memset( p , 1 , n * 8 );
 a.deallocate( p , n );
 std::uint64_t * q = a.allocate( n );  // the same block again
 CHECK( q == p && reinterpret_cast< std::uintptr_t >( q ) % A::PAGE == 0 );
 q[ n - 1 ] = 7;
 std::uint64_t * r = a.allocate( 2 * n );  // another size: a new one
 CHECK( r != q );
 a.deallocate( q , n );
 a.deallocate( r , 2 * n );
 std::vector< std::uint64_t * > V;  // more than 16 blocks
 for( int i = 0 ; i < 20 ; ++i )
  V.push_back( a.allocate( A::PAGE / 8 ) );
 for( auto * v : V )
  a.deallocate( v , A::PAGE / 8 );
 const std::size_t big = ( std::size_t( 80 ) << 20 ) / 8;  // over 64 MB
 std::uint64_t * b = a.allocate( big );
 a.deallocate( b , big );
 std::uint64_t * s = a.allocate( 16 );  // a small block
 a.deallocate( s , 16 );
 std::thread t( []() {  // a thread of its own
  A c;
  std::uint64_t * x = c.allocate( ( std::size_t( 2 ) << 20 ) / 8 );
  c.deallocate( x , ( std::size_t( 2 ) << 20 ) / 8 );
  } );
 t.join();
 for( int round = 0 ; round < 2 ; ++round ) {  // built twice
  std::vector< std::uint64_t , A > W;
  for( std::uint64_t i = 0 ; i < ( std::uint64_t( 1 ) << 20 ) ; ++i )
   W.push_back( i );
  CHECK( W[ 12345 ] == 12345 );
  ObjectPool< std::uint64_t > P;
  for( int i = 0 ; i < 300000 ; ++i )
   CHECK( *P.make( std::uint64_t( i ) ) == std::uint64_t( i ) );
  }
 }

// the blocks kept by all the threads stay within 256 MB: 5 threads give
// back 8 blocks of 8 MB each at once, 320 MB, of which the caches keep 256
// (no page is touched, so that the address space only is taken); each
// thread gives its blocks back by releaseHugeBlocks(), and the count
// returns to what it was
ADS_TEST( "huge-page-cache-cap" )
{
 using A = HugePageAllocator< std::byte >;
 const std::size_t n = std::size_t( 8 ) << 20 , base = hugeBlocksKept();
 releaseHugeBlocks();  // those of this thread
 const std::size_t mine = hugeBlocksKept();
 CHECK( mine <= base );
 std::barrier sync( 6 );
 std::vector< std::thread > T;
 for( int t = 0 ; t < 5 ; ++t )
  T.emplace_back( [ & ]( void ) {
   A a;
   std::vector< std::byte * > V;
   for( int i = 0 ; i < 8 ; ++i )
    V.push_back( a.allocate( n ) );
   for( std::byte * v : V )
    a.deallocate( v , n );
   sync.arrive_and_wait();  // all given back
   sync.arrive_and_wait();  // counted
   releaseHugeBlocks();
   sync.arrive_and_wait();  // all released
   } );
 sync.arrive_and_wait();
 CHECK( hugeBlocksKept() <= detail::HugeCache::ALL );
 CHECK( hugeBlocksKept() + n > detail::HugeCache::ALL );  // full
 sync.arrive_and_wait();
 sync.arrive_and_wait();
 CHECK( hugeBlocksKept() == mine );
 for( std::thread & t : T )
  t.join();
 }

// the path without huge pages: a request below a huge page goes to
// std::allocator, aligned as its type asks (256 bytes for an over-aligned
// one), and never to the cache of the blocks; one of a huge page or more,
// of the over-aligned type too, is aligned to a huge page; a request whose
// bytes overflow the size throws std::bad_array_new_length
ADS_TEST( "huge-page-small-path" )
{
 struct alignas( 256 ) Wide
 {
  unsigned char b[ 256 ];
  };
 using A = HugePageAllocator< Wide >;
 A a;
 std::vector< Wide * > V;
 for( std::size_t n :
      { std::size_t( 1 ) , std::size_t( 3 ) ,
	A::PAGE / sizeof( Wide ) - 1 } ) {
  Wide * p = a.allocate( n );
  CHECK( reinterpret_cast< std::uintptr_t >( p ) % alignof( Wide ) == 0 );
  std::memset( p , 3 , n * sizeof( Wide ) );
  a.deallocate( p , n );
  }
 const std::size_t page = A::PAGE / sizeof( Wide );
 Wide * h = a.allocate( page );
 CHECK( reinterpret_cast< std::uintptr_t >( h ) % A::PAGE == 0 );
 a.deallocate( h , page );
 CHECK_THROWS( ( void )a.allocate( std::size_t( -1 ) / sizeof( Wide ) ) ,
	       std::bad_array_new_length );
 HugePageAllocator< char > c;
 char * x = c.allocate( 1 );  // one byte, from std::allocator
 *x = 'x';
 c.deallocate( x , 1 );
 CHECK( a == HugePageAllocator< char >() );
 std::vector< Wide , A > W( 10 );
 CHECK( reinterpret_cast< std::uintptr_t >( W.data() ) % 256 == 0 );
 }

// the allocator by size classes: each class the least not below its
// requests, its size the class of itself, the waste below 25% past 128
// bytes; random requests of 1 to 40000 bytes (beyond the classes too)
// and releases, each block filled with its number and checked when given
// back, so that two blocks never overlap; the alignment to 16 bytes; a
// block given back taken again first; a move, and release()
ADS_TEST( "size-class-allocator" )
{
 using S = SizeClassAllocator;
 for( unsigned c = 0 ; c < 41 ; ++c )
  CHECK( S::sizeClass( S::classSize( c ) ) == c );
 for( std::size_t n = 1 ; n <= S::LARGEST ; ++n ) {
  const std::size_t z = S::classSize( S::sizeClass( n ) );
  CHECK( z >= n && ( n <= 128 ? z - n < 16 : 4 * ( z - n ) < z ) );
  CHECK( ( n == 1 ) || ( S::sizeClass( n - 1 ) <= S::sizeClass( n ) ) );
  }
 CHECK_THROWS( S().allocate( 0 ) , contract_violation );
 S A;
 struct Live
 {
  unsigned char * p;
  std::size_t n;
  unsigned char tag;
  };
 std::vector< Live > L;
 std::mt19937 g( 4 );
 for( int t = 0 ; t < 20000 ; ++t )
  if( L.empty() || ( g() % 3 ) ) {
   const std::size_t n = ( g() % 10 ) ? 1 + g() % 600 : 1 + g() % 40000;
   auto * p = static_cast< unsigned char * >( A.allocate( n ) );
   CHECK( ( n <= 8 ) ||
	  ( reinterpret_cast< std::uintptr_t >( p ) % 16 == 0 ) );
   const auto tag = static_cast< unsigned char >( t );
   std::memset( p , tag , n );
   L.push_back( { p , n , tag } );
   }
  else {
   const std::size_t i = g() % L.size();
   for( std::size_t k = 0 ; k < L[ i ].n ; ++k )
    if( L[ i ].p[ k ] != L[ i ].tag ) {
     CHECK( false );
     break;
     }
   A.deallocate( L[ i ].p , L[ i ].n );
   L[ i ] = L.back();
   L.pop_back();
   }
 for( const Live & l : L )
  A.deallocate( l.p , l.n );
 void * q = A.allocate( 100 );  // the last one given back
 A.deallocate( q , 100 );
 CHECK( A.allocate( 100 ) == q );
 S B( std::move( A ) );  // a move
 CHECK( A.bytes() == 0 && B.bytes() > 0 );
 B.deallocate( q , 100 );
 B.release();
 CHECK( B.bytes() == 0 );
 void * r = B.allocate( 7 );  // usable after release()
 B.deallocate( r , 7 );
 // the large classes fill their pages after the header: 2 blocks of 32768
 // bytes, 4 of 16384 and 2 of 24576 in one page each
 for( const auto & [ n , k ] : { std::pair< std::size_t , int >( 32768 , 2 ) ,
				{ 16384 , 4 } ,
				{ 24576 , 2 } ,
				{ 8192 , 8 } } ) {
  S C;
  std::vector< void * > P;
  for( int i = 0 ; i < k ; ++i )
   P.push_back( C.allocate( n ) );
  CHECK( C.bytes() == 16 + std::size_t( k ) * n );
  P.push_back( C.allocate( n ) );  // a second page
  CHECK( C.bytes() == 2 * ( 16 + std::size_t( k ) * n ) );
  for( void * p : P )
   C.deallocate( p , n );
  }
 }

// the raw slots of ObjectPool: allocate() gives a slot not built, the
// caller builds and destroys its object, deallocate() takes it back for
// the next allocate() or make(), the slot given back last first; size()
// counts the slots given
ADS_TEST( "pool-raw-slots" )
{
 ObjectPool< std::string > P;
 std::string * a = P.allocate();
 ::new( static_cast< void * >( a ) ) std::string( 50 , 'a' );
 std::string * b = P.make( 40 , 'b' );
 CHECK( P.size() == 2 && *a == std::string( 50 , 'a' ) );
 std::destroy_at( a );
 P.deallocate( a );
 CHECK( P.size() == 1 );
 std::string * c = P.make( "c" );  // the slot of a again
 CHECK( c == a && *c == "c" );
 P.free( b );
 P.free( c );
 CHECK( P.size() == 0 );
 CHECK_THROWS( P.deallocate( nullptr ) , contract_violation );
 }

// the vector of the segments of a PageHeap grows by doubling: 16 segments
// cut into pages of the largest class, 8 slots each, take fewer than 8
// allocations of the vector (5 for the room of 1, 3, 7, 15 and 31
// segments), where a growth by one place took 16
ADS_TEST( "page-heap-segments" )
{
 constexpr std::size_t C = 1023 , S = 16;
 auto H = std::make_unique< detail::PageHeap< C > >();
 const std::size_t slots =
   S * ( detail::PageHeap< C >::SEGMENT / detail::PageHeap< C >::PAGE ) * 8;
 news = 0;
 countNews = true;
 for( std::size_t i = 0 ; i < slots ; ++i )
  if( ! H->local( C - 1 ) )
   ( void )H->more( C - 1 );
 countNews = false;
 CHECK( H->bytes() == S * detail::PageHeap< C >::SEGMENT );
 CHECK( H->live() == slots );
 CHECK( news.load() < long( S / 2 ) );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File memory.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
