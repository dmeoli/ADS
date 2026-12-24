/*--------------------------------------------------------------------------*/
/*--------------------------- File Executor.tpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The patterns of Executor.h: the fork and join, the loops, the reduction
 * and the prefix sums by decoupled look-back.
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

#include <thread>

namespace ADS
{

namespace detail
{

/// the first exception thrown by the calls of a pattern, and the flag that
/// stops the claim of new blocks
class FirstError
{
 public:
 /// true once a call has thrown
 [[nodiscard]] bool failed( void ) const noexcept {
  return( f_failed.load( std::memory_order_relaxed ) );
  }

 /// keeps the current exception if it is the first
 void keep( void ) noexcept {
  std::lock_guard< std::mutex > g( f_lock );
  if( ! f_error )
   f_error = std::current_exception();
  f_failed.store( true , std::memory_order_relaxed );
  }

 /// throws the exception kept, if any
 void rethrow( void ) const {
  if( f_error )
   std::rethrow_exception( f_error );
  }

 private:
 std::atomic< bool > f_failed{ false };
 std::mutex f_lock;
 std::exception_ptr f_error;
 };

/// a pause of the processor in a loop that waits for another thread
inline void spinPause( unsigned & k ) noexcept
{
 if( ++k < 1024 )
  detail::spinPause();
 else
  std::this_thread::yield();
 }

/// the state of a tile of the scan, on a line of its own: 0 nothing, 1 its
/// aggregate, 2 its inclusive prefix
template< class T >
struct alignas( 64 ) ScanTile
{
 std::atomic< std::uint8_t > flag{ 0 };
 std::optional< T > aggregate , prefix;
 };

/// the scan of the n items from in into out by decoupled look-back,
/// inclusive or not, or chained when \f$ \oplus \f$ is not exactly
/// associative on T; the total
template< bool Inclusive , class E , class I , class O , class T , class Op >
T lookBackScan( E & ex , I in , std::size_t n , O out , T init , Op & op )
{
 constexpr bool exact = exact_associative_v< Op , T >;
 const std::size_t p = ex.concurrency();
 // tiles of about 64 KB, at least 256 items
 const std::size_t tile =
   std::max< std::size_t >( 256 , ( std::size_t( 1 ) << 16 ) /
				   std::max< std::size_t >( sizeof( T ) ,
							    1 ) );
 const std::size_t tiles = ( n + tile - 1 ) / tile;
 // not exact: by tiles on one thread, grouped as the chain groups them
 if constexpr( ! exact )
  if( ( p == 1 ) || ( tiles <= 1 ) ) {
   T P = init;
   for( std::size_t lo = 0 ; lo < n ; lo += tile ) {
    const std::size_t hi = std::min( n , lo + tile );
    T run = P;
    std::optional< T > a;
    for( std::size_t i = lo ; i < hi ; ++i ) {
     T x = in[ i ];
     a = a ? op( *a , x ) : x;
     if constexpr( Inclusive ) {
      run = op( run , x );
      out[ i ] = run;
      }
     else {
      out[ i ] = run;
      run = op( run , x );
      }
     }
    P = op( P , *a );
    }
   return( P );
   }
 if( ( p == 1 ) || ( tiles <= 1 ) ) {  // one pass on one thread
  T acc = init;
  for( std::size_t i = 0 ; i < n ; ++i ) {
   T x = in[ i ];
   if constexpr( Inclusive ) {
    acc = op( acc , x );
    out[ i ] = acc;
    }
   else {
    out[ i ] = acc;
    acc = op( acc , x );
    }
   }
  return( acc );
  }
 std::unique_ptr< ScanTile< T >[] > S( new ScanTile< T >[ tiles ] );
 std::atomic< std::size_t > next{ 0 };
 FirstError error;
 ex.bulk( std::min( p , tiles ) , [ & ]( std::size_t ) {
  for( ; ; ) {
   const std::size_t c = next.fetch_add( 1 , std::memory_order_relaxed );
   if( c >= tiles )
    return;
   const std::size_t lo = c * tile , hi = std::min( n , lo + tile );
   try {
    if( error.failed() )
     throw( 0 );  // only to publish the tile
    // the aggregate of the tile, published at once
    T a = in[ lo ];
    for( std::size_t i = lo + 1 ; i < hi ; ++i )
     a = op( a , T( in[ i ] ) );
    T excl = init;
    if constexpr( ! exact ) {
     if( c > 0 ) {  // the chain: the prefix of the tile before, always
      unsigned k = 0;
      std::uint8_t f;
      while( ( f = S[ c - 1 ].flag.load( std::memory_order_acquire ) ) < 2 )
       spinPause( k );
      if( f == 3 )  // a tile that failed
       throw( 0 );
      excl = *S[ c - 1 ].prefix;
      }
     }
    else if( c > 0 ) {
     S[ c ].aggregate.emplace( a );
     S[ c ].flag.store( 1 , std::memory_order_release );
     // the look-back: aggregates on the left, until a prefix
     std::optional< T > acc;
     for( std::size_t j = c ; j-- > 0 ; ) {
      unsigned k = 0;
      std::uint8_t f;
      while( ( f = S[ j ].flag.load( std::memory_order_acquire ) ) == 0 )
       spinPause( k );
      if( f == 3 )  // a tile that failed
       throw( 0 );
      const T & v = ( f == 2 ) ? *S[ j ].prefix : *S[ j ].aggregate;
      acc = acc ? op( v , *acc ) : v;
      if( f == 2 )
       break;
      }
     excl = *acc;
     }
    else
     excl = init;
    S[ c ].prefix.emplace( op( excl , a ) );
    S[ c ].flag.store( 2 , std::memory_order_release );
    // the prefixes of the tile, from its cache
    T run = excl;
    for( std::size_t i = lo ; i < hi ; ++i ) {
     T x = in[ i ];
     if constexpr( Inclusive ) {
      run = op( run , x );
      out[ i ] = run;
      }
     else {
      out[ i ] = run;
      run = op( run , x );
      }
     }
    }
   catch( ... ) {
    if( ! error.failed() )
     error.keep();
    S[ c ].flag.store( 3 , std::memory_order_release );
    }
   }
  } );
 error.rethrow();
 return( *S[ tiles - 1 ].prefix );
 }

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/

template< Executor E , class F , class G >
void parallelInvoke( E & ex , F && f , G && g )
{
 if constexpr( requires { ex.invoke( f , g ); } )
  ex.invoke( f , g );
 else {
  detail::FirstError error;
  ex.bulk( 2 , [ & ]( std::size_t i ) {
   try {
    if( i == 0 )
     f();
    else
     g();
    }
   catch( ... ) {
    error.keep();
    }
   } );
  error.rethrow();
  }
 }

/*--------------------------------------------------------------------------*/

inline std::pair< std::size_t , std::size_t > blocksOf( std::size_t first ,
						       std::size_t last ,
						       std::size_t grain ,
						       std::size_t blocks )
{
 const std::size_t n = last > first ? last - first : 0;
 if( n == 0 )
  return( std::pair< std::size_t , std::size_t >( 0 , 0 ) );
 grain = std::max< std::size_t >( grain , 1 );
 blocks = std::max< std::size_t >( blocks , 1 );
 std::size_t size = std::max( grain , ( n + blocks - 1 ) / blocks );
 return(
   std::pair< std::size_t , std::size_t >( ( n + size - 1 ) / size , size ) );
 }

/*--------------------------------------------------------------------------*/

template< Executor E , class F >
void parallelForBlocks( E & ex , std::size_t first , std::size_t last ,
			F && f ,
			std::size_t grain , std::size_t blocks )
{
 const auto cut = blocksOf( first , last , grain , blocks );
 const std::size_t b = cut.first , size = cut.second;
 if( b == 0 )
  return;
 if( ( b == 1 ) || ( ex.concurrency() == 1 ) ) {
  for( std::size_t i = 0 ; i < b ; ++i )
   f( first + i * size , std::min( last , first + ( i + 1 ) * size ) );
  return;
  }
 detail::FirstError error;
 ex.bulk( b , [ & ]( std::size_t i ) {
  if( error.failed() )
   return;
  try {
   f( first + i * size , std::min( last , first + ( i + 1 ) * size ) );
   }
  catch( ... ) {
   error.keep();
   }
  } );
 error.rethrow();
 }

/*--------------------------------------------------------------------------*/

template< Executor E , class F >
void parallelFor( E & ex , std::size_t first , std::size_t last , F && f ,
		  std::size_t grain , std::size_t blocks )
{
 parallelForBlocks(
   ex , first , last ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    for( std::size_t i = lo ; i < hi ; ++i )
     f( i );
    } ,
   grain , blocks );
 }

/*--------------------------------------------------------------------------*/

template< Executor E , class T , class F , class Op >
T parallelReduce( E & ex , std::size_t first , std::size_t last , T id ,
		  F && f ,
		  Op op , std::size_t grain , std::size_t blocks )
{
 const auto cut = blocksOf( first , last , grain , blocks );
 const std::size_t b = cut.first , size = cut.second;
 if( b == 0 )
  return( id );
 // the partial results, a line each, so that their writers share none
 struct alignas( 64 ) Part
 {
  std::optional< T > v;
  };
 std::vector< Part > part( b );
 parallelForBlocks(
   ex , 0 , b ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    for( std::size_t i = lo ; i < hi ; ++i )
     part[ i ].v.emplace(
       f( first + i * size , std::min( last , first + ( i + 1 ) * size ) ) );
    } ,
   1 , b );
 // the tree of two levels: the groups of kReduceFan consecutive blocks,
 // each folded from its first, then the groups folded from id
 const std::size_t groups = ( b + kReduceFan - 1 ) / kReduceFan;
 if( groups > 1 )
  parallelForBlocks(
    ex , 0 , groups ,
    [ & ]( std::size_t lo , std::size_t hi ) {
     for( std::size_t k = lo ; k < hi ; ++k ) {
      const std::size_t f = k * kReduceFan ,
			l = std::min( b , f + kReduceFan );
      T g = std::move( *part[ f ].v );
      for( std::size_t i = f + 1 ; i < l ; ++i )
       g = op( std::move( g ) , std::move( *part[ i ].v ) );
      part[ f ].v.emplace( std::move( g ) );
      }
     } ,
    1 , groups );
 T r = std::move( id );
 for( std::size_t i = 0 ; i < b ; i += ( groups > 1 ? kReduceFan : 1 ) )
  r = op( std::move( r ) , std::move( *part[ i ].v ) );
 return( r );
 }

template< Executor E , class T , class F , class Less >
std::pair< T , std::size_t >
parallelForMin( E & ex , std::size_t first , std::size_t last , T id , F && f ,
		Less less , std::size_t grain , std::size_t blocks )
{
 using R = std::pair< T , std::size_t >;
 return( parallelReduce(
   ex , first , last , R( std::move( id ) , last ) ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    std::optional< R > r;
    for( std::size_t i = lo ; i < hi ; ++i ) {
     T v = f( i );
     if( ! r || less( v , r->first ) )
      r.emplace( std::move( v ) , i );
     }
    return( std::move( *r ) );
    } ,
   [ & ]( R a , R b ) { return( less( b.first , a.first ) ? b : a ); } ,
   grain ,
   blocks ) );
 }

/*--------------------------------------------------------------------------*/

template< Executor E , std::random_access_iterator I ,
	  std::random_access_iterator O , class T , class Op >
T parallelInclusiveScan( E & ex , I in , std::size_t n , O out , T init ,
			 Op op )
{
 return(
   detail::lookBackScan< true >( ex , in , n , out , std::move( init ) ,
				 op ) );
 }

template< Executor E , std::random_access_iterator I ,
	  std::random_access_iterator O , class T , class Op >
T parallelExclusiveScan( E & ex , I in , std::size_t n , O out , T init ,
			 Op op )
{
 return(
   detail::lookBackScan< false >( ex , in , n , out , std::move( init ) ,
				  op ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File Executor.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
