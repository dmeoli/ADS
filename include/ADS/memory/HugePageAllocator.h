/*--------------------------------------------------------------------------*/
/*------------------------ File HugePageAllocator.h ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * An allocator for the large blocks of a structure, beyond the book: a
 * request of at least one huge page (2 MB) is aligned to a huge page and
 * rounded up to whole ones, so that a system which backs the large blocks
 * of memory by huge pages (the transparent huge pages of Linux under the
 * policy `always`, the default of several distributions) can give the
 * block whole huge pages; a smaller request goes to `std::allocator`. A
 * structure whose nodes are reached in no useful order, e.g., the trees of
 * a heap, then misses the TLB once per 2 MB instead of once per 4 KB page,
 * and its memory is faulted in a huge page at a time; the price is up to
 * one huge page more of address space per block, which is not touched, so
 * that it costs no memory. Neither the standard library nor Boost nor
 * hwloc can ask the system for huge pages, so that the allocator does not
 * ask: where the policy gives them only on request (`madvise`), the blocks
 * are only aligned, on pages of 4 KB.
 *
 * A block of 8 MB or more given back is kept by its thread, up to 16 blocks
 * and 64 MB per thread and 256 MB over all the threads (since 0.2.0), and
 * given again to the next request of the same size, as the size-class
 * allocators keep their freed spans (Berger et al.; Leijen et al.): its pages
 * are already faulted in, so that a structure that is built and destroyed
 * again and again, or that grows through the same sizes (a vector that
 * doubles, a pool whose blocks double), pays the faults once; a smaller block
 * goes back to the allocator of the system, which serves it again from its
 * heap, and the blocks kept go back to the system when the thread ends, or at
 * once by `releaseHugeBlocks()` (since 0.2.0), e.g., after the peak of a
 * phase. A block given again holds what its last owner left in it, as any
 * memory of an allocator.
 *
 * The allocators are all equal, and stateless.
 *
 * `ZeroPageAllocator` gives blocks of 0s by `std::calloc()`, a large block
 * aligned to a huge page within one huge page more. When the C library
 * takes a large block from the system as new pages, which the system gives
 * as 0s at their first access and does not write before, a structure whose
 * empty state is all 0 bits (the places of `PointerTable`, which then
 * builds nothing over them [see `PointerTable.h`]) writes no 0 over its
 * blocks and faults in only the pages it touches. This holds for a fresh
 * mapping only: a C library may serve a large block from its heap (glibc
 * does so below its threshold of mapping, which it raises after a free up
 * to 32 MiB on 64 bits), and then clears it with `memset()`, so that the
 * saving is lost but the blocks are 0s all the same. Its blocks are not
 * kept, and a request smaller than a huge page is a plain `std::calloc()`
 * (for the types whose alignment that of `std::max_align_t` covers).
 *
 * \see J. Navarro, S. Iyer, P. Druschel, A. Cox, Practical, transparent
 *      operating system support for superpages, ACM SIGOPS Operating
 *      Systems Review 36(SI), 89-104, 2002 (OSDI 2002),
 *      doi:10.1145/844128.844138
 * \see E. D. Berger, B. G. Zorn, K. S. McKinley, Reconsidering custom
 *      memory allocation, Proceedings of the 17th ACM SIGPLAN Conference
 *      on Object-Oriented Programming, Systems, Languages, and
 *      Applications (OOPSLA), 1-12, 2002, doi:10.1145/582419.582421
 * \see D. Leijen, B. Zorn, L. de Moura, Mimalloc: free list sharding in
 *      action, Programming Languages and Systems (APLAS 2019), Lecture
 *      Notes in Computer Science 11893, 244-265, 2019,
 *      doi:10.1007/978-3-030-34175-6_13
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- DEFINITIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef __ADS_HugePageAllocator
 #define __ADS_HugePageAllocator
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <memory>
#include <new>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

namespace detail
{

/// the bytes of the large blocks kept by all the threads [see `HugeCache`]
inline std::atomic< std::size_t > hugeCacheBytes{ 0 };

/// the large blocks given back and kept by a thread, for the requests of
/// the same size
struct HugeCache
{
 static constexpr int N = 16;                                   ///< the blocks
 static constexpr std::size_t BYTES = std::size_t( 64 ) << 20;  ///< all
 static constexpr std::size_t LEAST = std::size_t( 8 ) << 20;   ///< each
 /// the bytes kept by all the threads, so that a pool of many threads
 /// keeps no more than four of them after a peak
 static constexpr std::size_t ALL = std::size_t( 256 ) << 20;

 /// the blocks kept
 void * p[ N ];
 /// the bytes of each block kept
 std::size_t r[ N ];
 /// the number of the blocks kept
 int n = 0;
 /// the bytes of the blocks kept
 std::size_t bytes = 0;

 /// a block of \f$ s \f$ bytes kept, if any, and no more kept
 void * take( std::size_t s ) {
  for( int i = n ; i-- > 0 ; )
   if( r[ i ] == s ) {
    void * q = p[ i ];
    bytes -= s;
    hugeCacheBytes.fetch_sub( s , std::memory_order_relaxed );
    p[ i ] = p[ --n ];
    r[ i ] = r[ n ];
    return( q );
    }
  return( nullptr );
  }

 /// the block \f$ q \f$ of \f$ s \f$ bytes kept, if there is room
 bool keep( void * q , std::size_t s ) {
  if( ( s < LEAST ) || ( n == N ) || ( bytes + s > BYTES ) )
   return( false );
  std::size_t a = hugeCacheBytes.load( std::memory_order_relaxed );
  do
   if( a + s > ALL )
    return( false );
  while( ! hugeCacheBytes.compare_exchange_weak( a , a + s ,
						 std::memory_order_relaxed ) );
  p[ n ] = q;
  r[ n++ ] = s;
  bytes += s;
  return( true );
  }

 /// gives the blocks kept back to the system
 void release( void ) noexcept {
  while( n > 0 ) {
   --n;
   ::operator delete( p[ n ] , std::align_val_t( std::size_t( 1 ) << 21 ) );
   }
  hugeCacheBytes.fetch_sub( bytes , std::memory_order_relaxed );
  bytes = 0;
  }

 /// gives the blocks kept back to the system, when the thread ends
 ~HugeCache();
 };

/// the blocks of this thread are no longer kept: its cache is gone, and
/// the blocks given back after it (by the objects of static storage that
/// die later) go to the system
inline bool & hugeCacheGone( void )
{
 thread_local bool gone = false;  // no destructor: always there
 return( gone );
 }

inline HugeCache::~HugeCache()
{
 hugeCacheGone() = true;
 release();
 }

/// the blocks kept by this thread
inline HugeCache & hugeCache( void )
{
 thread_local HugeCache c;
 return( c );
 }

}  // end( namespace detail )

/// the large blocks that the calling thread keeps for `HugePageAllocator`
/// given back to the system at once, e.g., after the peak of a phase,
/// instead of when the thread ends (since 0.2.0)
inline void releaseHugeBlocks( void ) noexcept
{
 if( ! detail::hugeCacheGone() )
  detail::hugeCache().release();
 }

/// the bytes of the large blocks that all the threads keep for
/// `HugePageAllocator`, at most 256 MB (since 0.2.0)
[[nodiscard]] inline std::size_t hugeBlocksKept( void ) noexcept
{
 return( detail::hugeCacheBytes.load( std::memory_order_relaxed ) );
 }

/*--------------------------------------------------------------------------*/
/*----------------------- CLASS HugePageAllocator --------------------------*/
/*--------------------------------------------------------------------------*/

/// an allocator of objects of type `T`, on huge pages for the large blocks
template< class T >
class HugePageAllocator
{

/*--------------------------------------------------------------------------*/
 public:
 /// the objects
 using value_type = T;

 /// the size of a huge page, in bytes
 static constexpr std::size_t PAGE = std::size_t( 1 ) << 21;

 /// the allocator, which has no state
 HugePageAllocator( void ) = default;

 /// the allocator of objects of type `T`, from that of type `U`
 template< class U >
 HugePageAllocator( const HugePageAllocator< U > & ) noexcept { }

 /// room for \f$ n \f$ objects, on huge pages if they fill one at least
 ///
 /// In pseudocode (Navarro et al., beyond the book), \f$ P = 2^{21} \f$ the
 /// bytes of a huge page:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{allocate}( n ) \cr
 /// 2 & \quad b \gets n \cdot \mathrm{sizeof}( T ) \cr
 /// 3 & \quad \textbf{if}\ b < P\ \textbf{then return}\ \text{the memory}
 ///     \text{ of std::allocator} \cr
 /// 4 & \quad r \gets P \lceil b / P \rceil \cr
 /// 5 & \quad \textbf{if}\ \text{this thread keeps a block of } r \text{ }
 ///     \text{bytes}\ \textbf{then return}\ \text{it, no longer kept} \cr
 /// 6 & \quad \textbf{return}\ \text{a block of } r \text{ bytes aligned}
 ///     \text{ to } P
 /// \end{array}}
 /// \f]
 [[nodiscard]] T * allocate( std::size_t n ) {
  if( n > ( std::numeric_limits< std::size_t >::max() - PAGE ) / sizeof( T ) )
   throw( std::bad_array_new_length() );
  const std::size_t b = n * sizeof( T );
  if( b < PAGE )
   return( std::allocator< T >().allocate( n ) );
  const std::size_t r = ( b + PAGE - 1 ) & ~( PAGE - 1 );
  if( ! detail::hugeCacheGone() )  // a block kept
   if( void * q = detail::hugeCache().take( r ) )
    return( static_cast< T * >( q ) );
  return(
    static_cast< T * >( ::operator new( r , std::align_val_t( PAGE ) ) ) );
  }

 /// the room \f$ p \f$ of \f$ n \f$ objects given back: kept by the thread
 /// if it is of 8 MB or more and the cache has room, to the system
 /// otherwise
 /// \pre \f$ p \f$ was given by `allocate( n )`
 void deallocate( T * p , std::size_t n ) noexcept {
  const std::size_t b = n * sizeof( T );
  if( b < PAGE )
   std::allocator< T >().deallocate( p , n );
  else if( detail::hugeCacheGone() ||
	   ! detail::hugeCache().keep( p , ( b + PAGE - 1 ) & ~( PAGE - 1 ) ) )
   ::operator delete( p , std::align_val_t( PAGE ) );
  }

 /// true: the allocators are all equal
 template< class U >
 bool operator==( const HugePageAllocator< U > & ) const noexcept {
  return( true );
  }

 };  // end( class HugePageAllocator )

/*--------------------------------------------------------------------------*/
/*----------------------- CLASS ZeroPageAllocator --------------------------*/
/*--------------------------------------------------------------------------*/

/// an allocator of objects of type `T` on blocks of 0s, aligned to a huge
/// page if they fill one at least [see the file]
template< class T >
class ZeroPageAllocator
{

/*--------------------------------------------------------------------------*/
 public:
 static_assert( alignof( T ) <= alignof( std::max_align_t ) );

 /// the objects
 using value_type = T;

 /// the blocks are all 0 bits [see `PointerTable.h`]
 using is_zeroed = void;

 /// the size of a huge page, in bytes
 static constexpr std::size_t PAGE = std::size_t( 1 ) << 21;

 /// the allocator, which has no state
 ZeroPageAllocator( void ) = default;

 /// the allocator of objects of type `T`, from that of type `U`
 template< class U >
 ZeroPageAllocator( const ZeroPageAllocator< U > & ) noexcept { }

 /// room for \f$ n \f$ objects, all 0 bits: a block of \f$ b \f$ bytes
 /// of `std::calloc()` if \f$ b \f$ is less than a huge page, the place
 /// aligned to a huge page in one of \f$ b \f$ bytes, a huge page and a
 /// pointer, which holds the block, otherwise
 [[nodiscard]] T * allocate( std::size_t n ) {
  if( n >
      ( std::numeric_limits< std::size_t >::max() - 2 * PAGE ) / sizeof( T ) )
   throw( std::bad_array_new_length() );
  const std::size_t b = n * sizeof( T );
  if( b < PAGE ) {
   void * q = std::calloc( n ? n : 1 , sizeof( T ) );
   if( q == nullptr )
    throw( std::bad_alloc() );
   return( static_cast< T * >( q ) );
   }
  std::size_t r = b + PAGE + sizeof( void * );
  void * const q = std::calloc( r , 1 );
  if( q == nullptr )
   throw( std::bad_alloc() );
  void * a = static_cast< char * >( q ) + sizeof( void * );
  r -= sizeof( void * );
  std::align( PAGE , b , a , r );            // within the PAGE bytes more
  static_cast< void ** >( a )[ -1 ] = q;  // the block, before the place
  return( static_cast< T * >( a ) );
  }

 /// the room \f$ p \f$ of \f$ n \f$ objects given back to the system
 /// \pre \f$ p \f$ was given by `allocate( n )`
 void deallocate( T * p , std::size_t n ) noexcept {
  if( n * sizeof( T ) < PAGE )
   std::free( p );
  else
   std::free( reinterpret_cast< void ** >( p )[ -1 ] );
  }

 /// true: the allocators are all equal
 template< class U >
 bool operator==( const ZeroPageAllocator< U > & ) const noexcept {
  return( true );
  }

 };  // end( class ZeroPageAllocator )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* HugePageAllocator.h included */

/*--------------------------------------------------------------------------*/
/*---------------------- End File HugePageAllocator.h ----------------------*/
/*--------------------------------------------------------------------------*/
