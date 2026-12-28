/*--------------------------------------------------------------------------*/
/*------------------------------- File Pmr.h -------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The pools of ADS as memory resources of the standard library, beyond the
 * book: `PmrResource< R >` is a `std::pmr::memory_resource` on a resource
 * \f$ R \f$ of ADS with `allocate( b , a )` and `deallocate( p , b , a )`
 * (`PoolResource` of `PoolAllocator.h` by default), so that every container
 * of `std::pmr`, and those of Boost.Container on `std::pmr`, take the size
 * classes of ADS for their nodes. Each allocation is one virtual call, the
 * price of `std::pmr`, which the class known at compile time of
 * `PoolAllocator` avoids; the adapter is for the programs already written
 * on `std::pmr`. Two adapters are equal when they are on the same resource.
 * `PmrResource< PoolResource<> >` is the pages of size classes of
 * `PageHeap` [see `PageHeap.h`] as a memory resource, and
 * `PmrResource< ConcurrentPoolResource<> >` [see `ConcurrentPool.h`] the
 * same with the frees of any thread.
 *
 * `PmrResource< ObjectPool< T , A > >` (since 0.2.0) is an `ObjectPool`
 * [see `ObjectPool.h`] as a memory resource: a request of at most
 * `sizeof( T )` bytes aligned to at most `alignof( T )` takes a slot of the
 * pool, the last one freed first, and a larger one goes to an upstream
 * resource, the default one of `std::pmr` unless another is given, so that
 * `std::allocate_shared` on a `std::pmr::polymorphic_allocator`, whose
 * control block and object are one request of a size fixed by the type,
 * takes them from the slots of `ObjectPool< PmrSlot< b > >`, slots of
 * \f$ b \f$ bytes. A deallocation of \f$ b \f$ bytes aligned to
 * \f$ a \f$ goes where the allocation of the same \f$ b \f$ and
 * \f$ a \f$ went, as `std::pmr` guarantees.
 *
 * \see P. Halpern, Polymorphic memory resources, ISO/IEC JTC1 SC22 WG21
 *      N3916, 2014,
 *      https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n3916.pdf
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

#ifndef __ADS_interop_std_Pmr
 #define __ADS_interop_std_Pmr
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/memory/ObjectPool.h"
#include "ADS/memory/PoolAllocator.h"

#include <cstddef>
#include <memory_resource>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS PmrResource ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the resource \f$ r \f$ of ADS as a `std::pmr::memory_resource`
template< class R = PoolResource<> >
class PmrResource : public std::pmr::memory_resource
{

 public:
 /// the adapter of \f$ r \f$, which must outlive it and the memory it gives
 explicit PmrResource( R & r ) : f_r( &r ) { }

 /// the resource of ADS
 [[nodiscard]] R & resource( void ) const { return( *f_r ); }

 private:
 /// \f$ b \f$ bytes aligned to \f$ a \f$, `allocate( b , a )` of the resource
 void * do_allocate( std::size_t b , std::size_t a ) override {
  return( f_r->allocate( b , a ) );
  }

 /// the memory \f$ p \f$ given back, `deallocate( p , b , a )`
 void do_deallocate( void * p , std::size_t b , std::size_t a ) override {
  f_r->deallocate( p , b , a );
  }

 /// whether \f$ o \f$ is an adapter of the same resource
 bool do_is_equal(
   const std::pmr::memory_resource & o ) const noexcept override {
  const auto * q = dynamic_cast< const PmrResource * >( &o );
  return( ( q != nullptr ) && ( q->f_r == f_r ) );
  }

 R * f_r;  ///< the resource

 };  // end( class PmrResource )

/*--------------------------------------------------------------------------*/
/*----------------------------- STRUCT PmrSlot -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a slot of \f$ b \f$ bytes aligned to \f$ a \f$, the type of the objects
/// of an `ObjectPool` under a `PmrResource` (since 0.2.0)
template< std::size_t b , std::size_t a = alignof( std::max_align_t ) >
struct alignas( a ) PmrSlot
{
 unsigned char bytes[ b ];  ///< the bytes of the slot
 };

/*--------------------------------------------------------------------------*/
/*---------------------- CLASS PmrResource< ObjectPool > -------------------*/
/*--------------------------------------------------------------------------*/

/// the pool of objects \f$ p \f$ as a `std::pmr::memory_resource` for the
/// requests that fit in a slot, the upstream resource for the others
/// (since 0.2.0)
template< class T , class A >
class PmrResource< ObjectPool< T , A > > : public std::pmr::memory_resource
{

 public:
 /// the adapter of \f$ p \f$, the requests larger than a slot to
 /// \f$ u \f$; both must outlive the adapter and the memory it gives
 explicit PmrResource(
   ObjectPool< T , A > & p ,
   std::pmr::memory_resource * u = std::pmr::get_default_resource() )
     : f_r( &p ) , f_up( u ) { }

 /// the pool
 [[nodiscard]] ObjectPool< T , A > & resource( void ) const { return( *f_r ); }

 /// the upstream resource
 [[nodiscard]] std::pmr::memory_resource * upstream( void ) const {
  return( f_up );
  }

 /// whether a request of \f$ b \f$ bytes aligned to \f$ a \f$ fits in a
 /// slot of the pool
 [[nodiscard]] static constexpr bool fits( std::size_t b , std::size_t a ) {
  return( ( b <= sizeof( T ) ) && ( a <= alignof( T ) ) );
  }

 private:
 /// \f$ b \f$ bytes aligned to \f$ a \f$, a slot of the pool if they fit
 void * do_allocate( std::size_t b , std::size_t a ) override {
  if( fits( b , a ) )
   return( f_r->allocate() );
  return( f_up->allocate( b , a ) );
  }

 /// the memory \f$ p \f$ given back where it was taken
 void do_deallocate( void * p , std::size_t b , std::size_t a ) override {
  if( fits( b , a ) )
   f_r->deallocate( static_cast< T * >( p ) );
  else
   f_up->deallocate( p , b , a );
  }

 /// whether \f$ o \f$ is an adapter of the same pool and upstream
 bool do_is_equal(
   const std::pmr::memory_resource & o ) const noexcept override {
  const auto * q = dynamic_cast< const PmrResource * >( &o );
  return( ( q != nullptr ) && ( q->f_r == f_r ) && ( q->f_up == f_up ) );
  }

 ObjectPool< T , A > * f_r;          ///< the pool
 std::pmr::memory_resource * f_up;  ///< the resource of the larger requests

 };  // end( class PmrResource< ObjectPool > )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/

#endif /* Pmr.h included */

/*--------------------------------------------------------------------------*/
/*------------------------------ End File Pmr.h ----------------------------*/
/*--------------------------------------------------------------------------*/
