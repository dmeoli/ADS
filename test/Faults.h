/*--------------------------------------------------------------------------*/
/*----------------------------- File Faults.h ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The faults that the tests inject into the containers, to check the
 * guarantee that each operation states when an operation of its items, of
 * its functors or of its allocator throws: a budget per kind of operation
 * (copy, move, hash, comparison, allocation) that throws `Injected` at the
 * \f$ k \f$-th call, an item that spends it on its copies and on its moves
 * (whose moves throw or not, as a parameter says) and counts the items
 * alive, a hash, an equality and an order that spend it on their calls, an
 * item with no default constructor, and an allocator that counts its
 * allocations and spends the budget of the allocations, as the
 * `__gnu_cxx::throw_allocator` of the testsuite of libstdc++ does; `sweep()`
 * runs an operation with each budget \f$ k = 0 , 1 , \ldots \f$, on a new
 * container each time, until the operation ends with no fault.
 *
 * The allocator takes its memory from `std::malloc()`, so that a test that
 * counts the calls of the global `operator new` sees those of the code that
 * bypasses the allocator only.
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

#ifndef __ADS_Faults
 #define __ADS_Faults
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <cstddef>
#include <cstdlib>
#include <functional>
#include <new>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

/*--------------------------------------------------------------------------*/
/*------------------------------ THE FAULTS --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS::test
{

/// the exception of a fault
struct Injected : std::runtime_error
{
 using std::runtime_error::runtime_error;
 };

/// the budgets of the operations: the call that finds its budget 0
/// throws, a negative budget never does
struct Faults
{
 static inline long copy = -1;     ///< the copies of the items
 static inline long move = -1;     ///< the moves of the items
 static inline long hash = -1;     ///< the calls of the hashes
 static inline long compare = -1;  ///< the calls of the orders and equalities
 static inline long alloc = -1;    ///< the allocations of `Allocator`

 static inline long live = 0;       ///< the items alive
 static inline long allocated = 0;  ///< the allocations of `Allocator`
 static inline long freed = 0;      ///< the deallocations of `Allocator`

 /// no budget
 static void reset( void ) { copy = move = hash = compare = alloc = -1; }

 /// throws `Injected( what )` if the budget \f$ b \f$ is spent
 static void spend( long & b , const char * what ) {
  if( b >= 0 && b-- == 0 )
   throw( Injected( what ) );
  }
 };

/// an item with memory of its own (a string longer than the small buffer)
/// whose copies, and whose moves if `ThrowingMoves`, spend the budget;
/// the items alive counted
template< bool ThrowingMoves >
struct Item
{
 std::string s;  ///< the content

 Item( void ) { ++Faults::live; }
 explicit Item( long i )
     : s( "an item long enough to own its memory: " + std::to_string( i ) ) {
  ++Faults::live;
  }
 Item( const Item & o ) : s( ( Faults::spend( Faults::copy , "copy" ) ,
			       o.s ) ) {
  ++Faults::live;
  }
 Item( Item && o ) noexcept( ! ThrowingMoves )
     : s( ( spendMove() , std::move( o.s ) ) ) {
  ++Faults::live;
  }
 Item & operator=( const Item & o ) {
  Faults::spend( Faults::copy , "copy" );
  s = o.s;
  return( *this );
  }
 Item & operator=( Item && o ) noexcept( ! ThrowingMoves ) {
  spendMove();
  s = std::move( o.s );
  return( *this );
  }
 ~Item() { --Faults::live; }

 bool operator==( const Item & o ) const { return( s == o.s ); }
 auto operator<=>( const Item & o ) const { return( s <=> o.s ); }

 private:
 static void spendMove( void ) noexcept( ! ThrowingMoves ) {
  if constexpr( ThrowingMoves )
   Faults::spend( Faults::move , "move" );
  }
 };

/// an item whose copies throw and whose moves do not, as `std::string`
/// under `std::bad_alloc`
using CopyItem = Item< false >;

/// an item whose copies and moves throw
using FussyItem = Item< true >;

/// an item with no default constructor
struct NoDefault
{
 long v;  ///< the content
 explicit NoDefault( long x ) : v( x ) { }
 bool operator==( const NoDefault & o ) const { return( v == o.v ); }
 auto operator<=>( const NoDefault & o ) const { return( v <=> o.v ); }
 };

/// a hash whose calls spend the budget of the hashes, not `noexcept`
template< class T >
struct Hash
{
 std::size_t operator()( const T & x ) const {
  Faults::spend( Faults::hash , "hash" );
  if constexpr( requires( const T & y ) { y.s; } )
   return( std::hash< std::string >()( x.s ) );
  else if constexpr( requires( const T & y ) { y.v; } )
   return( std::hash< long >()( x.v ) );
  else
   return( std::hash< T >()( x ) );
  }
 };

/// an equality whose calls spend the budget of the comparisons
template< class T >
struct Equal
{
 bool operator()( const T & a , const T & b ) const {
  Faults::spend( Faults::compare , "compare" );
  return( a == b );
  }
 };

/// an order whose calls spend the budget of the comparisons
template< class T >
struct Less
{
 bool operator()( const T & a , const T & b ) const {
  Faults::spend( Faults::compare , "compare" );
  return( a < b );
  }
 };

/// an allocator from `std::malloc()` whose allocations spend the budget
/// of the allocations, counted, all equal
template< class T >
struct Allocator
{
 using value_type = T;
 using is_always_equal = std::true_type;

 Allocator( void ) = default;
 template< class U >
 Allocator( const Allocator< U > & ) { }

 T * allocate( std::size_t n ) {
  if( Faults::alloc >= 0 && Faults::alloc-- == 0 )
   throw( std::bad_alloc() );
  void * p = std::malloc( n * sizeof( T ) + ( n == 0 ) );
  if( ! p )
   throw( std::bad_alloc() );
  ++Faults::allocated;
  return( static_cast< T * >( p ) );
  }
 void deallocate( T * p , std::size_t ) noexcept {
  ++Faults::freed;
  std::free( p );
  }

 template< class U >
 bool operator==( const Allocator< U > & ) const {
  return( true );
  }
 };

/// `op( c )` on `c = make()` with the budget `b` set to \f$ k = 0 , 1 ,
/// \ldots \f$, a new container each time, and `after( c , thrown )` on the
/// container after each, `thrown` true if a fault ended the operation;
/// until the operation ends with no fault: the number of the faults
template< class Make , class Op , class After >
long sweep( long & b , Make && make , Op && op , After && after )
{
 for( long k = 0 ; ; ++k ) {
  auto c = make();
  bool thrown = false;
  b = k;
  try {
   op( c );
   }
  catch( const Injected & ) {
   thrown = true;
   }
  catch( const std::bad_alloc & ) {
   thrown = true;
   }
  Faults::reset();
  after( c , thrown );
  if( ! thrown )
   return( k );
  }
 }

}  // end( namespace ADS::test )

/*--------------------------------------------------------------------------*/

#endif /* Faults.h included */

/*--------------------------------------------------------------------------*/
/*---------------------------- End File Faults.h ---------------------------*/
/*--------------------------------------------------------------------------*/
