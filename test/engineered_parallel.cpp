/*--------------------------------------------------------------------------*/
/*--------------------- File engineered_parallel.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the parallel algorithms, beyond the book: the executors (the
 * pool of ADS, and those of OpenMP, FastFlow and oneTBB when they are
 * compiled in) on empty jobs, jobs of one call, fewer calls than threads,
 * nested jobs and exceptions; the loops, the reductions and the prefix
 * sums against their sequential results, with operations that do not
 * commute; the parallel sorts against std::sort and std::stable_sort on
 * the inputs that stress their classifiers; the batches of the packed
 * memory arrays against those on the calling thread; at the level 3 of the
 * contracts. The tests that run on every executor are those of
 * engineered_parallel.h, one unit for each family of executors: this one,
 * on Sequential and the pools of ADS, with the tests that run on the pools
 * alone and the main.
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

#define ADS_EP_FAMILY ADS_EP_POOLS
#include "engineered_parallel.h"

/*--------------------------------------------------------------------------*/
/*---------------------- THE ALLOCATIONS THAT FAIL -------------------------*/
/*--------------------------------------------------------------------------*/

/// the allocations of this thread left before the one that fails with
/// `std::bad_alloc`, none if negative: the failures injected by the tests
/// of the exception contract, in the replaceable `operator new` below
static thread_local int tl_failNew = -1;

// the operators are not replaced under ThreadSanitizer, whose runtime may
// be linked whole into the program with its own (that of clang++, which
// then defines them twice), and the tests of the failures are then skipped
#if defined( ADS_SANITIZE_THREAD )
static constexpr bool kFailNew = false;
#else
static constexpr bool kFailNew = true;

/// the allocation of \f$ n \f$ bytes by malloc(), or the failure that
/// `tl_failNew` asks for
static void * allocate( std::size_t n )
{
 if( ( tl_failNew >= 0 ) && ( tl_failNew-- == 0 ) )
  throw( std::bad_alloc() );
 if( void * p = std::malloc( n ? n : 1 ) )
  return( p );
 throw( std::bad_alloc() );
 }

ADS_NOINLINE void * operator new( std::size_t n )
{
 return( allocate( n ) );
 }
ADS_NOINLINE void * operator new[]( std::size_t n )
{
 return( allocate( n ) );
 }
ADS_NOINLINE void operator delete( void * p ) noexcept
{
 std::free( p );
 }
ADS_NOINLINE void operator delete[]( void * p ) noexcept
{
 std::free( p );
 }
ADS_NOINLINE void operator delete( void * p , std::size_t ) noexcept
{
 std::free( p );
 }
ADS_NOINLINE void operator delete[]( void * p , std::size_t ) noexcept
{
 std::free( p );
 }

// the other forms of the replaceable operator new and delete, so that no
// block of the program comes from one family and goes back to the other
// (the nothrow new of the standard library, the temporary buffer of
// std::stable_sort, is not bound to the replaced new where the library is
// apart from the program, and AddressSanitizer pairs it with its own): the
// nothrow ones on malloc(), the aligned ones on a block of malloc() that
// keeps its start before the place returned, none of them with the
// failures of `tl_failNew`

/// \f$ n \f$ bytes aligned to \f$ a \f$, nullptr if malloc() fails
static void * allocateAligned( std::size_t n , std::align_val_t a ) noexcept
{
 const std::size_t al = std::max( std::size_t( a ) , sizeof( void * ) );
 char * b = static_cast< char * >( std::malloc( n + al + sizeof( void * ) ) );
 if( ! b )
  return( nullptr );
 const std::uintptr_t u =
   reinterpret_cast< std::uintptr_t >( b ) + sizeof( void * );
 void ** p = reinterpret_cast< void ** >( ( u + al - 1 ) / al * al );
 p[ -1 ] = b;
 return( p );
 }

/// the block of allocateAligned() at \f$ p \f$ given back
static void freeAligned( void * p ) noexcept
{
 if( p )
  std::free( static_cast< void ** >( p )[ -1 ] );
 }

ADS_NOINLINE void * operator new( std::size_t n ,
				  const std::nothrow_t & ) noexcept
{
 return( std::malloc( n ? n : 1 ) );
 }
ADS_NOINLINE void * operator new[]( std::size_t n ,
				    const std::nothrow_t & ) noexcept
{
 return( std::malloc( n ? n : 1 ) );
 }
ADS_NOINLINE void * operator new( std::size_t n , std::align_val_t a )
{
 if( void * p = allocateAligned( n , a ) )
  return( p );
 throw( std::bad_alloc() );
 }
ADS_NOINLINE void * operator new[]( std::size_t n , std::align_val_t a )
{
 return( operator new( n , a ) );
 }
ADS_NOINLINE void * operator new( std::size_t n , std::align_val_t a ,
				  const std::nothrow_t & ) noexcept
{
 return( allocateAligned( n , a ) );
 }
ADS_NOINLINE void * operator new[]( std::size_t n , std::align_val_t a ,
				    const std::nothrow_t & ) noexcept
{
 return( allocateAligned( n , a ) );
 }
ADS_NOINLINE void operator delete( void * p ,
				   const std::nothrow_t & ) noexcept
{
 std::free( p );
 }
ADS_NOINLINE void operator delete[]( void * p ,
				     const std::nothrow_t & ) noexcept
{
 std::free( p );
 }
ADS_NOINLINE void operator delete( void * p , std::align_val_t ) noexcept
{
 freeAligned( p );
 }
ADS_NOINLINE void operator delete[]( void * p , std::align_val_t ) noexcept
{
 freeAligned( p );
 }
ADS_NOINLINE void operator delete( void * p , std::size_t ,
				   std::align_val_t ) noexcept
{
 freeAligned( p );
 }
ADS_NOINLINE void operator delete[]( void * p , std::size_t ,
				     std::align_val_t ) noexcept
{
 freeAligned( p );
 }
ADS_NOINLINE void operator delete( void * p , std::align_val_t ,
				   const std::nothrow_t & ) noexcept
{
 freeAligned( p );
 }
ADS_NOINLINE void operator delete[]( void * p , std::align_val_t ,
				     const std::nothrow_t & ) noexcept
{
 freeAligned( p );
 }
#endif

/*--------------------------------------------------------------------------*/
/*-------------------------------- TESTS -----------------------------------*/
/*--------------------------------------------------------------------------*/

// the parallel algorithms at the sizes where they leave their sequential
// fallbacks, one below, at and one above each threshold, on a pool of 4
// threads against the sequential results: the LCP arrays at 2^15 symbols
// (a random text, a periodic one and one of a single letter), the multiway
// merge at 2^16 items in all (with equal keys across the ranges, and an
// unsorted range refused by the audit), the product of a CSR matrix at
// m + nnz = 2^15, and the visits and the components of graphs of 0 and 1
// node, with their contracts
ADS_TEST( "parallel-thresholds" )
{
 ThreadPool pool( 4 );
 std::mt19937_64 g( 29 );
 for( std::size_t n : { ( std::size_t( 1 ) << 15 ) - 1 ,
			std::size_t( 1 ) << 15 ,
			( std::size_t( 1 ) << 15 ) + 1 } ) {
  std::string r( n , 'a' ) , p( n , 'a' );
  for( std::size_t i = 0 ; i < n ; ++i ) {
   r[ i ] = char( 'a' + g() % 3 );
   p[ i ] = "abcab"[ i % 5 ];
   }
  for( const std::string & t : { r , p , std::string( n , 'z' ) } ) {
   const auto SA = suffixArraySais( t );
   CHECK( lcpArray( pool , t , SA ) == lcpArray( t , SA ) );
   const auto SA32 = suffixArray< std::uint32_t >( t );
   CHECK( lcpArrayPhi( pool , t , SA32 ) == lcpArrayPhi( t , SA32 ) );
   }
  const auto SA = suffixArraySais( r );
  CHECK_THROWS( ( void )lcpArray( pool , r.substr( 1 ) , SA ) ,
		contract_violation );
  }
 for( std::size_t N : { ( std::size_t( 1 ) << 16 ) - 1 ,
			std::size_t( 1 ) << 16 ,
			( std::size_t( 1 ) << 16 ) + 1 } )
  for( std::size_t k : { 2 , 3 } ) {
   std::vector< std::vector< Rec > > S( k );
   for( std::size_t j = 0 ; j < N ; ++j ) {
    const std::size_t i = j % k;
    S[ i ].push_back( Rec{ std::uint32_t( g() % 5 ) , std::uint32_t( i ) } );
    }
   for( auto & v : S )
    std::sort( v.begin() , v.end() , ByKey() );
   std::vector< std::pair< Rec * , Rec * > > R;
   for( auto & v : S )
    R.emplace_back( v.data() , v.data() + v.size() );
   std::vector< Rec > A( N ) , B( N );
   multiwayMerge( R , A.begin() , ByKey() );
   CHECK( multiwayMerge( pool , R , B.begin() , ByKey() ) == B.end() );
   CHECK( A == B );
   std::swap( S[ 0 ].front() , S[ 0 ].back() );  // unsorted
   if( S[ 0 ].front().key != S[ 0 ].back().key )
    CHECK_THROWS( multiwayMerge( pool , R , B.begin() , ByKey() ) ,
		  contract_violation );
   }
 for( std::size_t total :
      { ( std::size_t( 1 ) << 15 ) - 1 , std::size_t( 1 ) << 15 ,
	( std::size_t( 1 ) << 15 ) + 1 } ) {
  const std::size_t m = 1000 , nnz = total - m;
  std::vector< CsrMatrix::Triplet > T;
  for( std::size_t e = 0 ; e < nnz ; ++e )  // distinct places
   T.emplace_back( e % m , e / m , double( g() % 19 ) - 9 );
  const CsrMatrix A( m , 64 , T );
  CHECK( A.rows() + A.nonzeros() == total );
  std::vector< double > x( 64 );
  for( auto & v : x )
   v = double( g() % 7 );
  Sequential seq;
  CHECK( multiply( pool , A , x ) == multiply( seq , A , x ) );
  CHECK_THROWS( ( void )multiply( pool , A , std::vector< double >( 63 ) ) ,
		contract_violation );
  }
 using Graph = StaticGraph<>;
 const Graph E0( 0 , std::vector< std::pair< int , int > >() , false );
 CHECK( connectedComponents( pool , E0 ).empty() );
 CHECK_THROWS( ( void )bfsDistances( pool , E0 , 0 ) , contract_violation );
 for( bool directed : { false , true } ) {
  const Graph G( 1 , std::vector< std::pair< int , int > >() , directed ) ,
    GT = G.transpose();
  CHECK( bfsDistances( pool , G , 0 ) == std::vector< int >( { 0 } ) );
  CHECK( bfsDistances( pool , G , 0 , &GT ) == std::vector< int >( { 0 } ) );
  CHECK( connectedComponents( pool , G ) == std::vector< int >( { 0 } ) );
  CHECK_THROWS( ( void )bfsDistances( pool , G , 1 ) , contract_violation );
  CHECK_THROWS( ( void )bfsDistances( pool , G , -1 ) , contract_violation );
  CHECK_THROWS( ( void )bfsDistances( pool , G , 0 , &E0 ) ,
		contract_violation );
  }
 }

// the pool of the hardware threads, ThreadPool( 0 ), its loops and its
// reductions; and the room of the parallel algorithms: a block given back
// taken again by the next buffer that fits in it, a larger one replacing
// it, a buffer taken while the block is held getting a block of its own,
// a buffer of no item, and the buffers of an over-aligned type aligned
ADS_TEST( "thread-pool-scratch" )
{
 {
  ThreadPool pool( 0 );
  CHECK( pool.concurrency() ==
	 std::max< std::size_t >( std::thread::hardware_concurrency() , 1 ) );
  std::vector< int > v( 100000 , 0 );
  parallelFor( pool , 0 , v.size() ,
	       [ & ]( std::size_t i ) { v[ i ] = int( i % 7 ); } );
  const auto sum = parallelReduce(
    pool , 0 , v.size() , std::size_t( 0 ) ,
    [ & ]( std::size_t a , std::size_t b ) {
     std::size_t s = 0;
     for( std::size_t i = a ; i < b ; ++i )
      s += std::size_t( v[ i ] );
     return( s );
     } ,
    std::plus<>() );
  CHECK( sum == std::accumulate( v.begin() , v.end() , std::size_t( 0 ) ) );
  }
 using detail::ScratchBuffer;
 const std::size_t big = std::size_t( 1 ) << 20;  // 4 MB of ints
 const int * first;
 {
  ScratchBuffer< int > a( big );
  first = a.data();
  a.data()[ big - 1 ] = 1;
  }
 {
  ScratchBuffer< int > b( 1000 );  // the block kept, reused
  CHECK( b.data() == first );
  ScratchBuffer< int > c( 1000 );  // the block held: a block of its own
  CHECK( c.data() != first );
  c.data()[ 999 ] = 2;
  b.data()[ 999 ] = 3;
  CHECK( c.data()[ 999 ] == 2 );
  }
 const int * larger;
 {
  ScratchBuffer< int > d( 2 * big );  // larger than the block kept
  larger = d.data();
  CHECK( larger != first );
  d.data()[ 2 * big - 1 ] = 4;
  }
 {
  ScratchBuffer< int > e( 0 );  // no item: still a block, the larger one
  CHECK( e.data() == larger );
  }
 struct alignas( 256 ) Wide
 {
  unsigned char b[ 256 ];
  };
 {
  ScratchBuffer< int > hold( 1 );  // the block kept held
  std::vector< std::unique_ptr< ScratchBuffer< Wide > > > W;
  for( std::size_t n : { 1 , 2 , 3 , 5 , 8 , 13 , 21 , 34 } ) {
   W.push_back( std::make_unique< ScratchBuffer< Wide > >( n ) );
   CHECK( reinterpret_cast< std::uintptr_t >( W.back()->data() ) %
	    alignof( Wide ) ==
	  0 );
   W.back()->data()[ n - 1 ].b[ 255 ] = 1;
   }
  }
 }

// the room of the deque of work stealing made before its pushes: reserve()
// doubles it once for the pushes to come, which then leave it as it is,
// and an allocation that fails in it leaves the deque with its items
ADS_TEST( "exceptions-deque-reserve" )
{
 WorkStealingDeque< int > d( 4 );
 for( int i = 0 ; i < 3 ; ++i )
  d.push( i );
 d.reserve( 10 );
 const std::size_t c = d.capacity();
 CHECK( c == 16 );
 for( int i = 3 ; i < 13 ; ++i )
  d.push( i );
 CHECK( ( d.capacity() == c ) && ( d.size() == 13 ) );
 if constexpr( ! kFailNew )
  return;
 tl_failNew = 0;  // the next allocation of this thread fails
 CHECK_THROWS( d.reserve( 100 ) , std::bad_alloc );
 tl_failNew = -1;
 CHECK( ( d.capacity() == c ) && ( d.size() == 13 ) );
 for( int i = 12 ; i >= 0 ; --i )
  CHECK( d.take() == i );
 }

// the tokens of bulk() after an allocation that fails: bulk() nested 100
// deep in the call 0 of a run of 4, whose other calls hold the workers so
// that no token is stolen, the deque of 256 places filled by 3 tokens per
// level, and the first allocation of the thread failing, that of the
// doubling of the deque at the level 85; the bad_alloc goes up through the
// levels, no token of a call that returned is left behind (a thief would
// run its dead frame, and the level below would wait for it for ever),
// and the pool then runs another bulk(), all under a watchdog
ADS_TEST( "exceptions-bulk-tokens" )
{
 if constexpr( ! kFailNew )
  return;
 test::withinSeconds( 60 , [] {
  ThreadPool pool( 4 );
  std::atomic< bool > done{ false };
  std::atomic< int > deepest{ 0 };
  bool caught = false;
  std::function< void( int ) > level = [ & ]( int d ) {
   deepest = std::max( deepest.load() , d );
   tl_failNew = 0;  // the first allocation of a bulk below fails
   pool.bulk( 4 , [ & ]( std::size_t i ) {
    if( ( i == 0 ) && ( d < 100 ) )
     level( d + 1 );
    } );
   };
  pool.run( 4 , [ & ]( std::size_t i ) {
   if( i > 0 ) {  // held, so that no worker steals
    while( ! done.load() )
     std::this_thread::yield();
    return;
    }
   try {
    level( 0 );
    }
   catch( const std::bad_alloc & ) {
    caught = true;
    }
   tl_failNew = -1;
   done = true;
   } );
  CHECK( caught && ( deepest.load() < 100 ) );
  std::atomic< std::size_t > calls{ 0 };
  pool.bulk( 10000 , [ & ]( std::size_t ) { ++calls; } );
  CHECK( calls.load() == 10000 );
  } );
 }

// the jobs of bulk() on the board of the pool and as tokens on the deques
// at once: on 8 threads, bulks of 64 calls whose calls make bulks of 16,
// which find the board held by the job around them or race for it once
// its caller has withdrawn it, a fork of invoke() whose 64 leaves each
// make a bulk, and the bulks of a team of 3, whose places are at most 2;
// every call made exactly once, all under a watchdog
ADS_TEST( "thread-pool-board" )
{
 test::withinSeconds( 60 , [] {
  ThreadPool pool( 8 );
  std::vector< std::atomic< int > > made( 64 * 16 );
  for( int r = 0 ; r < 50 ; ++r )
   pool.bulk( 64 , [ & ]( std::size_t i ) {
    pool.bulk( 16 , [ & ]( std::size_t k ) {
     made[ 16 * i + k ].fetch_add( 1 , std::memory_order_relaxed );
     } );
    } );
  CHECK( std::all_of( made.begin() , made.end() ,
		      []( auto & h ) { return( h.load() == 50 ); } ) );
  std::vector< std::atomic< int > > leaf( 64 * 100 );
  std::function< void( int , int ) > fork = [ & ]( int lo , int hi ) {
   if( hi - lo == 1 ) {
    pool.bulk( 100 , [ & ]( std::size_t k ) {
     leaf[ 100 * std::size_t( lo ) + k ].fetch_add(
       1 , std::memory_order_relaxed );
     } );
    return;
    }
   const int m = ( lo + hi ) / 2;
   pool.invoke( [ & ] { fork( lo , m ); } , [ & ] { fork( m , hi ); } );
   };
  for( int r = 0 ; r < 20 ; ++r )
   fork( 0 , 64 );
  CHECK( std::all_of( leaf.begin() , leaf.end() ,
		      []( auto & h ) { return( h.load() == 20 ); } ) );
  auto team = pool.split( 3 );
  std::atomic< std::size_t > calls{ 0 };
  for( int r = 0 ; r < 100 ; ++r )
   team.bulk( 1000 , [ & ]( std::size_t ) {
    calls.fetch_add( 1 , std::memory_order_relaxed );
    } );
  CHECK( calls.load() == 100000 );
  } );
 }

// the concurrent union-find: 8 threads unite random pairs of 100000
// elements, then the roots are the least elements of the sets that a
// sequential union-find of the same pairs gives, sameSet() agrees, and
// unite() says false on a pair already in one set; the same with chains
// (each element with the next), where the trees would be the deepest
ADS_TEST( "concurrent-union-find" )
{
 for( int shape = 0 ; shape < 2 ; ++shape ) {
  const int n = 100000 , m = 60000;
  std::mt19937_64 g( 23 );
  std::vector< std::pair< int , int > > P( m );
  for( int i = 0 ; i < m ; ++i )
   P[ std::size_t( i ) ] =
     shape ? std::make_pair( i , i + 1 )
	   : std::make_pair( int( g() % n ) , int( g() % n ) );
  // the reference: the least element of each set, by a sequential forest
  std::vector< int > up( static_cast< std::size_t >( n ) );
  std::iota( up.begin() , up.end() , 0 );
  auto root = [ & ]( int x ) {
   while( up[ std::size_t( x ) ] != x )
    x = up[ std::size_t( x ) ];
   return( x );
   };
  for( const auto & [ a , b ] : P ) {
   const int x = root( a ) , y = root( b );
   if( x != y )
    up[ std::size_t( std::max( x , y ) ) ] = std::min( x , y );
   }
  ConcurrentUnionFind uf{ std::size_t( n ) };
  CHECK( uf.size() == std::size_t( n ) );
  std::vector< std::thread > T;
  std::atomic< int > merged{ 0 };
  for( int t = 0 ; t < 8 ; ++t )
   T.emplace_back( [ & , t ] {
    for( int i = t ; i < m ; i += 8 )
     merged +=
       uf.unite( P[ std::size_t( i ) ].first , P[ std::size_t( i ) ].second );
    } );
  for( auto & t : T )
   t.join();
  int sets = 0;
  bool same = true;
  for( int x = 0 ; x < n ; ++x ) {
   same = same && ( uf.find( x ) == root( x ) );
   sets += root( x ) == x;
   }
  CHECK( same && ( merged.load() == n - sets ) );
  for( int i = 0 ; i < 1000 ; ++i ) {
   const int a = int( g() % n ) , b = int( g() % n );
   CHECK( uf.sameSet( a , b ) == ( root( a ) == root( b ) ) );
   }
  CHECK( ! uf.unite( P[ 0 ].first , P[ 0 ].second ) );
  for( int x = 0 ; x < n ; ++x )
   uf.compress( x );
  bool flat = true;
  for( int x = 0 ; x < n ; ++x )
   flat = flat && ( uf.parent( x ) == root( x ) );
  CHECK( flat );
  }
 }

// the contracts of the concurrent union-find and its smallest cases: no
// element, one element, an element out of [ 0 , n ) refused by every
// operation, n = 2^31 refused before the parents are allocated; and the
// finds of 4 threads while 4 others unite the elements into chains, each
// root found the least element of its set at a moment of the call, so
// that it never grows as the unions go on
ADS_TEST( "concurrent-union-find-edges" )
{
 {
  ConcurrentUnionFind uf( 0 );
  CHECK( uf.size() == 0 );
  CHECK_THROWS( ( void )uf.find( 0 ) , contract_violation );
  CHECK_THROWS( ( void )uf.parent( 0 ) , contract_violation );
  CHECK_THROWS( uf.compress( 0 ) , contract_violation );
  CHECK_THROWS( uf.unite( 0 , 0 ) , contract_violation );
  CHECK_THROWS( ( void )uf.sameSet( 0 , 0 ) , contract_violation );
  }
 {
  ConcurrentUnionFind uf( 1 );
  CHECK( uf.find( 0 ) == 0 && uf.parent( 0 ) == 0 && uf.sameSet( 0 , 0 ) );
  CHECK( ! uf.unite( 0 , 0 ) );
  uf.compress( 0 );
  CHECK( uf.parent( 0 ) == 0 );
  for( const std::int32_t x : { -1 , 1 } ) {
   CHECK_THROWS( ( void )uf.find( x ) , contract_violation );
   CHECK_THROWS( ( void )uf.parent( x ) , contract_violation );
   CHECK_THROWS( uf.compress( x ) , contract_violation );
   CHECK_THROWS( uf.unite( 0 , x ) , contract_violation );
   CHECK_THROWS( uf.unite( x , 0 ) , contract_violation );
   CHECK_THROWS( ( void )uf.sameSet( x , 0 ) , contract_violation );
   }
  }
 CHECK_THROWS( ConcurrentUnionFind( std::size_t( 1 ) << 31 ) ,
	       std::length_error );
 CHECK_THROWS( ConcurrentUnionFind( std::size_t( -1 ) ) , std::length_error );
 // the parents written by the blocks of a parallel loop
 {
  ThreadPool pool( 4 );
  ConcurrentUnionFind uf( 100000 , [ & ]( std::size_t m , auto && body ) {
   parallelForBlocks( pool , 0 , m , body , 4096 );
   } );
  bool alone = true;
  for( std::int32_t x = 0 ; x < 100000 ; ++x )
   alone = alone && ( uf.parent( x ) == x );
  CHECK( alone && uf.unite( 7 , 99999 ) && ( uf.find( 99999 ) == 7 ) );
  }
 const int n = 40000;
 ConcurrentUnionFind uf{ std::size_t( n ) };
 std::atomic< bool > done{ false } , right{ true };
 std::vector< std::thread > T;
 for( int t = 0 ; t < 4 ; ++t )  // the chains i, i + 4, i + 8, ...
  T.emplace_back( [ & , t ] {
   for( int i = n - 1 - t ; i >= 4 ; i -= 4 )
    uf.unite( i , i - 4 );
   } );
 for( int t = 0 ; t < 4 ; ++t )
  T.emplace_back( [ & , t ] {
   std::mt19937_64 g( std::uint64_t( 31 + t ) );
   std::vector< std::int32_t > last( static_cast< std::size_t >( n ) );
   std::iota( last.begin() , last.end() , 0 );
   while( ! done.load() ) {
    const auto x = std::int32_t( g() % n );
    const std::int32_t r = uf.find( x );
    // the root of x: in its chain, not above x, never above the last one
    if( ( r % 4 != x % 4 ) || ( r > last[ std::size_t( x ) ] ) )
     right = false;
    last[ std::size_t( x ) ] = r;
    }
   } );
 for( int t = 0 ; t < 4 ; ++t )
  T[ std::size_t( t ) ].join();
 done = true;
 for( std::size_t t = 4 ; t < T.size() ; ++t )
  T[ t ].join();
 CHECK( right.load() );
 for( int x = 0 ; x < n ; ++x )
  right = right && ( uf.find( x ) == x % 4 );
 CHECK( right.load() && ! uf.sameSet( 0 , 1 ) && uf.sameSet( 3 , n - 1 ) );
 }

/// f( ex ) on Sequential and on the pools of 1 to 8 threads
template< class F >
void onPools( F && f )
{
 Sequential s;
 f( s );
 for( std::size_t p = 1 ; p <= 8 ; ++p ) {
  ThreadPool pool( p );
  f( pool );
  }
 }

/// the string monoid of the concatenation, which does not commute
struct Concat
{
 using Value = std::string;
 static Value identity( void ) { return( std::string() ); }
 static Value combine( const Value & a , const Value & b ) { return( a + b ); }
 };

/// a hash of 64 bits that sends every key of the semisort to one of 3
/// values, so that the runs of equal hashes hold distinct keys
struct Hash3
{
 std::uint64_t hash64( std::uint64_t x ) const { return( x % 3 ); }
 std::size_t operator()( std::uint64_t x ) const { return( x % 3 ); }
 };

// the prefix doubling of the suffix array, on Sequential and on the pools
// of 1 to 8 threads, against the SA-IS of SuffixSorting.h on 32 and 64
// bits: the empty text, one symbol, all equal, random texts of 2, 4 and 256
// symbols (the byte 0 included, 9 bits a code), DNA, Fibonacci strings,
// periodic texts, and sizes around the blocks of the loops and of the packs
// and around 2^14 and 2^15, where the parallel refinement and the
// sequential fallback begin; the LCP arrays of the results too
ADS_TEST( "parallel-suffix-array" )
{
 std::mt19937_64 g( 23 );
 std::vector< std::string > texts = {
  "" , "a" , "aa" , "ab" , "ba" , "banana" , "mississippi" ,
  std::string( 1 , '\0' )
  };
 auto random = [ & ]( std::size_t n , unsigned sigma ) {
  std::string t( n , 'a' );
  for( auto & c : t )
   c = char( sigma == 256 ? g() % 256 : 'a' + g() % sigma );
  return( t );
  };
 for( std::size_t n :
      { std::size_t( 2047 ) , std::size_t( 2048 ) , std::size_t( 4097 ) ,
	( std::size_t( 1 ) << 14 ) - 1 , std::size_t( 1 ) << 14 ,
	( std::size_t( 1 ) << 14 ) + 1 , ( std::size_t( 1 ) << 15 ) + 1 ,
	std::size_t( 70000 ) } )
  for( unsigned sigma : { 2u , 4u , 256u } )
   texts.push_back( random( n , sigma ) );
 {
  std::string a = "b" , b = "a";  // the Fibonacci strings
  while( b.size() < 50000 ) {
   std::string c = b + a;
   a = std::move( b );
   b = std::move( c );
   }
  texts.push_back( b );
  texts.push_back( b.substr( 0 , std::size_t( 1 ) << 14 ) );
  }
 for( std::size_t n : { std::size_t( 1000 ) , std::size_t( 40000 ) } ) {
  texts.push_back( std::string( n , 'z' ) );
  std::string t;
  while( t.size() < n )
   t += "abracadabra";
  texts.push_back( t );
  // DNA with long repeats: a random block copied with a few mutations
  std::string d = random( n / 4 , 4 );
  for( auto & c : d )
   c = "acgt"[ c - 'a' ];
  std::string e = d + d + d + d;
  for( int k = 0 ; k < 8 ; ++k )
   e[ g() % e.size() ] = 'n';
  texts.push_back( e );
  }
 std::vector< std::vector< std::uint32_t > > ref32;
 std::vector< std::vector< std::uint64_t > > ref64;
 for( const auto & t : texts ) {
  ref32.push_back( suffixArray< std::uint32_t >( t ) );
  ref64.push_back( suffixArray< std::uint64_t >( t ) );
  }
 onPools( [ & ]( auto & ex ) {
  for( std::size_t k = 0 ; k < texts.size() ; ++k ) {
   const auto & t = texts[ k ];
   const auto SA = detail::suffixDoubling< std::uint32_t >( ex , t );
   CHECK( SA == ref32[ k ] );
   CHECK( detail::suffixDoubling< std::uint64_t >( ex , t ) == ref64[ k ] );
   CHECK( suffixArray( ex , t ) == ref32[ k ] );
   CHECK( suffixArray< std::uint64_t >( ex , t ) == ref64[ k ] );
   CHECK( lcpArrayPhi( ex , t , SA ) == lcpArrayPhi( t , ref32[ k ] ) );
   }
  } );
 // from suffixDoublingThreads threads on, suffixArray( ex , T ) is the
 // doubling on the texts of 2^15 symbols or more
 ThreadPool many( suffixDoublingThreads );
 for( std::size_t k = 0 ; k < texts.size() ; ++k ) {
  CHECK( suffixArray( many , texts[ k ] ) == ref32[ k ] );
  CHECK( suffixArray< std::uint64_t >( many , texts[ k ] ) == ref64[ k ] );
  }
 }

// the packs, the filter and the flattening against copy_if and the
// concatenation of the standard library, at the sizes around the blocks of
// 2048 indices, with lists of no item, more lists than 2^14 and a list of
// more than 2^16 items; tabulate, tokens and split against sequential
// loops, with spaces at the ends and runs of separators
ADS_TEST( "parallel-pack-flatten" )
{
 std::mt19937_64 g( 31 );
 onPools( [ & ]( auto & ex ) {
  for( std::size_t n :
       { std::size_t( 0 ) , std::size_t( 1 ) , std::size_t( 2047 ) ,
	 std::size_t( 2048 ) , std::size_t( 2049 ) ,
	 std::size_t( 100000 ) } ) {
   std::vector< std::uint64_t > A( n );
   for( auto & x : A )
    x = g() % 1000;
   const auto T =
     tabulate( ex , n , [ & ]( std::size_t i ) { return( A[ i ] * 2 ); } );
   CHECK( T.size() == n );
   CHECK( std::equal( T.begin() , T.end() , A.begin() ,
		      []( auto a , auto b ) { return( a == 2 * b ); } ) );
   std::vector< char > f( n );
   for( std::size_t i = 0 ; i < n ; ++i )
    f[ i ] = A[ i ] % 3 == 0;
   std::vector< std::uint64_t > e;
   std::vector< std::size_t > ei;
   for( std::size_t i = 0 ; i < n ; ++i )
    if( f[ i ] ) {
     e.push_back( A[ i ] );
     ei.push_back( i );
     }
   CHECK( pack( ex , A , f ) == e );
   CHECK( filter( ex , A , []( std::uint64_t x ) { return( x % 3 == 0 ); } ) ==
	  e );
   CHECK( packIndex( ex , n , [ & ]( std::size_t i ) {
	   return( f[ i ] != 0 );
	   } ) == ei );
   }
  for( std::size_t m : { std::size_t( 0 ) , std::size_t( 1 ) ,
			 std::size_t( 100 ) , std::size_t( 20000 ) } ) {
   std::vector< std::vector< int > > L( m );
   for( auto & l : L )
    l.resize( g() % 4 == 0 ? 0 : g() % 10 );
   if( m == 100 )
    L[ 50 ].resize( 70000 );
   int c = 0;
   for( auto & l : L )
    for( auto & x : l )
     x = c++;
   std::vector< int > head = { -3 , -2 , -1 } , e = head;
   for( const auto & l : L )
    e.insert( e.end() , l.begin() , l.end() );
   CHECK( flatten( ex , L , head ) == e );
   CHECK( flatten( ex , L ) == std::vector< int >( e.begin() + 3 , e.end() ) );
   }
  auto sp = []( char c ) { return( c == ' ' ); };
  for( std::string s :
       { std::string() , std::string( "   " ) , std::string( "a" ) ,
	 std::string( "  ab c   def " ) , std::string( "x,,y," ) } ) {
   std::string big;
   for( int k = 0 ; k < 5000 ; ++k )
    big += s + ( k % 7 == 0 ? "  " : " " );
   for( const std::string & u : { s , big } ) {
    std::vector< std::string_view > tk , fl;
    std::size_t i = 0;
    while( i < u.size() ) {
     while( ( i < u.size() ) && sp( u[ i ] ) )
      ++i;
     std::size_t j = i;
     while( ( j < u.size() ) && ! sp( u[ j ] ) )
      ++j;
     if( j > i )
      tk.push_back( std::string_view( u ).substr( i , j - i ) );
     i = j;
     }
    std::size_t l = 0;
    for( std::size_t k = 0 ; k <= u.size() ; ++k )
     if( ( k == u.size() ) || ( u[ k ] == ',' ) ) {
      fl.push_back( std::string_view( u ).substr( l , k - l ) );
      l = k + 1;
      }
    CHECK( tokens( ex , u , sp ) == tk );
    CHECK( split( ex , u , []( char c ) { return( c == ',' ); } ) == fl );
    }
   }
  } );
 }

// the histograms (by blocks and by atomic increments), the counting sort
// and the integer sort against counts and std::stable_sort, the sort with
// records that keep their places so that the stability is seen: keys of 0,
// 1, 8, 13, 32 and 64 bits, all equal, the largest key of 64 bits, sizes
// around 2^14, where the sort leaves its sequential case
ADS_TEST( "parallel-integer-sort" )
{
 std::mt19937_64 g( 37 );
 onPools( [ & ]( auto & ex ) {
  for( std::size_t n :
       { std::size_t( 0 ) , std::size_t( 1 ) , ( std::size_t( 1 ) << 14 ) - 1 ,
	 std::size_t( 1 ) << 14 , ( std::size_t( 1 ) << 14 ) + 1 ,
	 std::size_t( 200000 ) } ) {
   for( std::size_t m : { std::size_t( 1 ) , std::size_t( 7 ) ,
			  std::size_t( 256 ) , std::size_t( 100000 ) } ) {
    std::vector< std::uint32_t > K( n );
    for( auto & k : K )
     k = std::uint32_t( g() % m );
    std::vector< std::size_t > e( m , 0 );
    for( auto k : K )
     ++e[ k ];
    CHECK( histogram( ex , K , m ) == e );
    if( m > 1000 )
     continue;
    std::vector< std::pair< std::uint32_t , std::size_t > > A( n );
    for( std::size_t i = 0 ; i < n ; ++i )
     A[ i ] = { K[ i ] , i };
    auto B = A;
    std::stable_sort(
      B.begin() , B.end() ,
      []( const auto & a , const auto & b ) { return( a.first < b.first ); } );
    const auto at = countingSort(
      ex , A , []( const auto & x ) { return( std::size_t( x.first ) ); } ,
      m );
    CHECK( A == B );
    CHECK( at.size() == m + 1 );
    std::size_t s = 0;
    for( std::size_t k = 0 ; k < m ; ++k ) {
     CHECK( at[ k ] == s );
     s += e[ k ];
     }
    CHECK( at[ m ] == n );
    }
   for( int b : { 0 , 1 , 8 , 13 , 32 , 64 } )
    for( int kind = 0 ; kind < 3 ; ++kind ) {
     const std::uint64_t mask =
       b == 64 ? ~std::uint64_t( 0 ) : ( std::uint64_t( 1 ) << b ) - 1;
     std::vector< std::pair< std::uint64_t , std::size_t > > A( n );
     for( std::size_t i = 0 ; i < n ; ++i )
      A[ i ] = { kind == 0   ? g() & mask
		 : kind == 1 ? mask
			     : ( g() % 5 ) & mask ,
		 i };
     auto B = A;
     std::stable_sort( B.begin() , B.end() ,
		       []( const auto & x , const auto & y ) {
			return( x.first < y.first );
		        } );
     integerSort( ex , A , []( const auto & x ) { return( x.first ); } , b );
     CHECK( A == B );
     }
   }
  } );
 }

// the semisort and the primitives on it against std::map: keys at random
// among few or many values, all distinct, all equal, strings, and a hash of
// 3 values, whose runs hold distinct keys to regroup; the random shuffle,
// a permutation equal on every executor for a seed and different for
// another; the reduction and the scan by monoids, one of which (the
// concatenation of strings) does not commute
ADS_TEST( "parallel-semisort-shuffle" )
{
 std::mt19937_64 g( 41 );
 std::vector< std::vector< std::size_t > > perms;
 onPools( [ & ]( auto & ex ) {
  for( std::size_t n : { std::size_t( 0 ) , std::size_t( 1 ) ,
			 std::size_t( 5000 ) , std::size_t( 100000 ) } )
   for( std::uint64_t range :
	{ std::uint64_t( 1 ) , std::uint64_t( 10 ) , std::uint64_t( 1000 ) ,
	  ~std::uint64_t( 0 ) } ) {
    std::vector< std::pair< std::uint64_t , std::size_t > > A( n );
    for( std::size_t i = 0 ; i < n ; ++i )
     A[ i ] = { range == ~std::uint64_t( 0 ) ? i * 7919 : g() % range , i };
    std::map< std::uint64_t , std::vector< std::size_t > > e;
    for( const auto & a : A )
     e[ a.first ].push_back( a.second );
    auto G = groupByKey( ex , A );
    CHECK( G.size() == e.size() );
    std::map< std::uint64_t , std::vector< std::size_t > > got( G.begin() ,
							       G.end() );
    CHECK( got == e );
    std::vector< std::uint64_t > K( n );
    for( std::size_t i = 0 ; i < n ; ++i )
     K[ i ] = A[ i ].first;
    auto H = histogramByKey( ex , K );
    std::map< std::uint64_t , std::size_t > hc( H.begin() , H.end() );
    CHECK( hc.size() == e.size() );
    bool same = true;
    for( const auto & [ k , v ] : e )
     same = same && ( hc[ k ] == v.size() );
    CHECK( same );
    auto D = removeDuplicates( ex , K );
    std::sort( D.begin() , D.end() );
    std::vector< std::uint64_t > ek;
    for( const auto & kv : e )
     ek.push_back( kv.first );
    CHECK( D == ek );
    if( n <= 5000 ) {  // the hash of 3 values: quadratic regroupings
     auto S = K;
     semisort( ex , S , []( std::uint64_t x ) { return( x ); } , Hash3() );
     auto R = histogramByKey( ex , S , Hash3() );
     std::map< std::uint64_t , std::size_t > rc( R.begin() , R.end() );
     CHECK( rc.size() == e.size() );
     auto T = S;
     std::sort( T.begin() , T.end() );
     auto U = K;
     std::sort( U.begin() , U.end() );
     CHECK( T == U );
     }
    }
  std::vector< std::string > W;
  for( int k = 0 ; k < 30000 ; ++k )
   W.push_back( "w" + std::to_string( g() % 500 ) );
  std::map< std::string , std::size_t > wc;
  for( const auto & w : W )
   ++wc[ w ];
  auto HW = histogramByKey( ex , W );
  const std::map< std::string , std::size_t > hw( HW.begin() , HW.end() );
  CHECK( hw == wc );
  // the shuffles
  for( std::size_t n :
       { std::size_t( 0 ) , std::size_t( 1 ) , std::size_t( 4095 ) ,
	 std::size_t( 3 * 4096 + 1 ) , std::size_t( 100000 ) } ) {
   const auto P = randomPermutation( ex , n , 7 );
   auto Q = P;
   std::sort( Q.begin() , Q.end() );
   bool id = true;
   for( std::size_t i = 0 ; i < n ; ++i )
    id = id && ( Q[ i ] == i );
   CHECK( id );
   if( n == 100000 ) {
    perms.push_back( P );
    CHECK( randomPermutation( ex , n , 8 ) != P );
    }
   }
  // the monoids
  for( std::size_t n : { std::size_t( 0 ) , std::size_t( 1 ) ,
			 std::size_t( 3000 ) , std::size_t( 200000 ) } ) {
   std::vector< std::uint64_t > A( n );
   for( auto & x : A )
    x = g() % 1000;
   std::uint64_t s = 0 , mx = 0;
   std::vector< std::uint64_t > pre( n );
   for( std::size_t i = 0 ; i < n ; ++i ) {
    pre[ i ] = s;
    s += A[ i ];
    mx = std::max( mx , A[ i ] );
    }
   CHECK( reduceOf< SumOf< std::uint64_t > >( ex , A ) == s );
   CHECK( reduceOf< MaxOf< std::uint64_t > >( ex , A ) == mx );
   const auto sc = scanOf< SumOf< std::uint64_t > >( ex , A );
   CHECK( ( sc.first == pre ) && ( sc.second == s ) );
   if( n > 3000 )
    continue;
   std::vector< std::string > C( n );
   std::string all;
   std::vector< std::string > cp( n );
   for( std::size_t i = 0 ; i < n ; ++i ) {
    C[ i ] = std::string( 1 , char( 'a' + A[ i ] % 26 ) );
    cp[ i ] = all;
    all += C[ i ];
    }
   CHECK( reduceOf< Concat >( ex , C ) == all );
   const auto cs = scanOf< Concat >( ex , C );
   CHECK( ( cs.first == cp ) && ( cs.second == all ) );
   }
  } );
 for( const auto & P : perms )
  CHECK( P == perms[ 0 ] );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 // the marks of the units of the families compiled in, which the program
 // does not link without
 bool linked = true;
#if defined( _OPENMP )
 linked = linked && test::kUnitOpenMP;
#endif
#if defined( ADS_WITH_FASTFLOW )
 linked = linked && test::kUnitFastFlow;
#endif
#if defined( ADS_WITH_TBB )
 linked = linked && test::kUnitTBB;
#endif
#if defined( ADS_WITH_STDPAR )
 linked = linked && test::kUnitStdPar;
#endif
#if defined( ADS_WITH_STDEXEC )
 linked =
   linked && test::kUnitStdexec && test::kUnitStdexec2 && test::kUnitStdexec3;
#endif
#if defined( ADS_WITH_TASKFLOW )
 linked = linked && test::kUnitTaskflow;
#endif
#if defined( ADS_WITH_KOKKOS )
 linked = linked && test::kUnitKokkos;
#endif
 if( ! linked )
  return( 1 );
 return( ADS::test::main( argc , argv ) );
 }

/// a word whose default constructions are counted, still trivially
/// copyable
struct Made
{
 static inline std::atomic< long > count{ 0 };
 std::uint64_t v;
 Made( void ) : v( 0 ) { count.fetch_add( 1 , std::memory_order_relaxed ); }
 explicit Made( std::uint64_t x ) : v( x ) { }
 };

// randomShuffle() on items trivially copyable at three sizes: no item
// default-constructed (the buffer of the chunks is not a vector of n
// items zeroed on the caller), and a permutation of the items
ADS_TEST( "parallel-shuffle-scratch" )
{
 static_assert( std::is_trivially_copyable_v< Made > );
 onPools( [ & ]( auto & ex ) {
  for( std::size_t n : { std::size_t( 1 ) << 14 , std::size_t( 1 ) << 16 ,
			 std::size_t( 1 ) << 18 } ) {
   std::vector< Made > A;
   A.reserve( n );
   for( std::size_t i = 0 ; i < n ; ++i )
    A.emplace_back( std::uint64_t( i ) );
   Made::count = 0;
   randomShuffle( ex , A , 7 );
   CHECK( Made::count.load() == 0 );
   std::vector< char > seen( n , 0 );
   bool perm = true;
   for( const Made & x : A ) {
    perm = perm && ( x.v < n ) && ! seen[ x.v ];
    if( x.v < n )
     seen[ x.v ] = 1;
    }
   CHECK( perm );
   }
  } );
 }

/*--------------------------------------------------------------------------*/
/*-------------------- End File engineered_parallel.cpp --------------------*/
/*--------------------------------------------------------------------------*/
