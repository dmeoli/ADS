/*--------------------------------------------------------------------------*/
/*--------------------------- File ods_lists.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the interfaces, the lists on arrays and the linked lists of
 * chapters 1, 2 and 3 of Morin's Open Data Structures, with their
 * exercises: each test is named after the section or the exercise it
 * covers ("ods-2.4", "ods-ex2.10"), checks the structure against the
 * standard library on random sequences of operations (at the ends, in the
 * middle and anywhere) and checks numerically the bounds that the
 * exercises claim (the places wasted, the balance, the uniformity of a
 * draw); at the level 3 of the contracts.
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
#include "CountedNew.h"

#include "ADS/ADT.h"
#include "ADS/dictionary/FlatHashTable.h"
#include "ADS/queue/MinDeque.h"
#include "ADS/queue/MinQueue.h"
#include "ADS/queue/RealTimeMinDeque.h"
#include "ADS/queue/RealTimeMinQueue.h"
#include "ADS/queue/RandomQueue.h"
#include "ADS/queue/RingDeque.h"
#include "ADS/sequence/ArraySequence.h"
#include "ADS/sequence/ContiguousDeque.h"
#include "ADS/sequence/CubishArrayStack.h"
#include "ADS/sequence/DualArrayDeque.h"
#include "ADS/sequence/IndexedList.h"
#include "ADS/sequence/List.h"
#include "ADS/sequence/RootishArrayStack.h"
#include "ADS/sequence/SEList.h"
#include "ADS/sequence/SinglyList.h"
#include "ADS/sequence/TieredVector.h"
#include "ADS/sequence/Treque.h"
#include "ADS/sequence/XorList.h"
#include "ADS/set/Bag.h"
#include "ADS/set/SetInterfaces.h"
#include "ADS/stack/ArrayStack.h"
#include "ADS/stack/MinStack.h"
#include "ADS/stack/SequenceStack.h"
#include "ADS/stack/StackAlgorithms.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <map>
#include <random>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- USING ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/*--------------------------------------------------------------------------*/
/*------------------------------- HELPERS ----------------------------------*/
/*--------------------------------------------------------------------------*/

/// an item that is not trivially copyable, so that the paths of the moves
/// that build and destroy run
std::string item( std::uint64_t k )
{
 return( std::to_string( k ) + std::string( k % 7 , 'x' ) );
 }

/// the items of \f$ l \f$ equal to those of \f$ r \f$, by rank and by the
/// iterators
template< class L , class R >
bool same( L & l , const R & r )
{
 if( l.size() != r.size() )
  return( false );
 std::size_t k = 0;
 for( const auto & x : l )
  if( ! ( x == r[ k++ ] ) )
   return( false );
 for( std::size_t i = 0 ; i < r.size() ; i += 1 + r.size() / 17 )
  if( ! ( l[ i ] == r[ i ] ) )
   return( false );
 return( true );
 }

/// \f$ m \f$ random insertions and removals at rank on the LIST `L`
/// against `std::deque`: at the front, at the back, in the middle and
/// anywhere, insertions with probability \f$ p / 10 \f$
template< class L >
void listRandom( L & l , std::size_t m , int p , std::uint64_t seed ,
		 bool front = true )
{
 std::mt19937_64 g( seed );
 std::deque< std::string > r( l.begin() , l.end() );  // what l holds
 for( std::size_t t = 0 ; t < m ; ++t ) {
  const std::size_t n = r.size();
  const int w = int( g() % 4 );
  if( ( n == 0 ) || ( int( g() % 10 ) < p ) ) {
   std::size_t i = w == 0 ? 0 : w == 1 ? n : w == 2 ? n / 2 : g() % ( n + 1 );
   if( ! front && ( w == 0 ) )
    i = n;
   const std::string x = item( g() % 100000 );
   l.insert( i , x );
   r.insert( r.begin() + std::ptrdiff_t( i ) , x );
   }
  else {
   std::size_t i = w == 0 ? 0 : w == 1 ? n - 1 : w == 2 ? n / 2 : g() % n;
   if( ! front && ( w == 0 ) )
    i = n - 1;
   l.erase( i );
   r.erase( r.begin() + std::ptrdiff_t( i ) );
   }
  if( ( t % 997 == 0 ) || ( t + 1 == m ) )
   CHECK( same( l , r ) );
  }
 }

/// random operations at the two ends of the double ended queue `D` against
/// `std::deque`, insertions with probability \f$ p / 10 \f$
template< class D >
void dequeRandom( D & d , std::size_t m , int p , std::uint64_t seed )
{
 std::mt19937_64 g( seed );
 std::deque< std::string > r( d.begin() , d.end() );
 for( std::size_t t = 0 ; t < m ; ++t ) {
  const bool atFront = g() % 2;
  if( r.empty() || ( int( g() % 10 ) < p ) ) {
   const std::string x = item( g() % 100000 );
   if( atFront ) {
    d.push_front( x );
    r.push_front( x );
    }
   else {
    d.push_back( x );
    r.push_back( x );
    }
   }
  else if( atFront ) {
   d.pop_front();
   r.pop_front();
   }
  else {
   d.pop_back();
   r.pop_back();
   }
  CHECK( d.size() == r.size() );
  if( ! r.empty() )
   CHECK( ( d.front() == r.front() ) && ( d.back() == r.back() ) );
  }
 CHECK( std::equal( d.begin() , d.end() , r.begin() , r.end() ) );
 }

/// a record equal to another by its key alone, for the bag
struct Record
{
 int key;      ///< the key, which the equality reads
 int payload;  ///< the rest, which it ignores
 bool operator==( const Record & o ) const { return( key == o.key ); }
 };

/// the hash of a record, its key
struct RecordHash
{
 std::uint64_t operator()( const Record & r ) const {
  return( std::uint64_t( r.key ) * 0x9E3779B97F4A7C15ULL );
  }
 };

/*--------------------------------------------------------------------------*/
/*--------------------------- CHAPTER 1 ------------------------------------*/
/*--------------------------------------------------------------------------*/

// the interfaces of section 1.2, as concepts, met by the realizations
static_assert( IndexedList< RingDeque< int > > );
static_assert( IndexedList< DualArrayDeque< int > > );
static_assert(
  IndexedList< DualArrayDeque< int , RootishArrayStack< int > > > );
static_assert( IndexedList< Treque< int > > );
static_assert( IndexedList< ContiguousDeque< int > > );
static_assert( IndexedList< RootishArrayStack< int > > );
static_assert( IndexedList< TieredVector< int > > );
static_assert( IndexedList< CubishArrayStack< int > > );
static_assert( IndexedList< SEList< int > > );
static_assert( IndexedDeque< RingDeque< int > > );
static_assert( IndexedDeque< DualArrayDeque< int > > );
static_assert( IndexedDeque< Treque< int > > );
static_assert( IndexedDeque< ContiguousDeque< int > > );
static_assert( IndexedDeque< TieredVector< int > > );
static_assert( IndexedDeque< SEList< int > > );
static_assert( IndexedDeque< XorList< int > > );
static_assert( USet< ArrayUSet< int > > );
static_assert( SSet< ArraySSet< int > > );
static_assert( USet< Bag< int > > );
static_assert( Stack< MinStack< int > > );
static_assert( Queue< MinQueue< int > > );
static_assert( Queue< RealTimeMinQueue< int > > );

ADS_TEST( "ods-1.2.interfaces" )
{
 // the same LIST through the concept, on every realization
 auto run = []< IndexedList L >( L l ) {
  for( int i = 0 ; i < 50 ; ++i )
   l.insert( l.size() / 2 , i );
  std::vector< int > r;
  for( int i = 0 ; i < 50 ; ++i )
   r.insert( r.begin() + r.size() / 2 , i );
  for( std::size_t i = 0 ; i < r.size() ; ++i )
   CHECK( l[ i ] == r[ i ] );
  };
 run( RingDeque< int >() );
 run( DualArrayDeque< int >() );
 run( Treque< int >() );
 run( ContiguousDeque< int >() );
 run( RootishArrayStack< int >() );
 run( TieredVector< int >() );
 run( CubishArrayStack< int >() );
 run( SEList< int >( 3 ) );
 }

ADS_TEST( "ods-ex1.1.lines" )
{
 // the nine problems of exercise 1.1, each with the structure it calls
 // for, against a direct solution
 std::mt19937_64 g( 11 );
 std::vector< std::string > in;
 for( int k = 0 ; k < 1000 ; ++k )
  in.push_back( g() % 9 == 0 ? std::string() : item( g() % 300 ) );
 // 1. the lines in the reverse order: a stack
 {
  SinglyList< std::string > s;
  for( const auto & x : in )
   s.push_front( x );
  CHECK( std::equal( s.begin() , s.end() , in.rbegin() , in.rend() ) );
  }
 // 2. blocks of 50 reversed, no more than 50 lines kept: a stack of 50
 {
  std::vector< std::string > out , ref;
  ArrayStack< std::string > s( 50 );
  for( const auto & x : in ) {
   s.push( x );
   if( s.size() == 50 )
    while( ! s.empty() )
     out.push_back( s.pop() );
   }
  while( ! s.empty() )
   out.push_back( s.pop() );
  for( std::size_t b = 0 ; b < in.size() ; b += 50 )
   for( std::size_t k = std::min( in.size() , b + 50 ) ; k > b ; --k )
    ref.push_back( in[ k - 1 ] );
  CHECK( out == ref );
  }
 // 3. a blank line gives the line 42 before it, 43 lines kept: a queue
 {
  std::vector< std::string > out , ref;
  RingDeque< std::string > q;
  for( const auto & x : in ) {
   q.push_back( x );
   if( q.size() > 43 )
    q.pop_front();
   if( x.empty() && ( q.size() == 43 ) )
    out.push_back( q.front() );
   }
  for( std::size_t k = 42 ; k < in.size() ; ++k )
   if( in[ k ].empty() )
    ref.push_back( in[ k - 42 ] );
  CHECK( out == ref && q.capacity() <= 64 );
  }
 // 4. and 5. the first and the later occurrences: a USet, a bag
 {
  std::vector< std::string > first , later , rf , rl;
  Bag< std::string > b;
  for( const auto & x : in ) {
   ( b.count( x ) ? later : first ).push_back( x );
   b.insert( x );
   }
  std::set< std::string > seen;
  for( const auto & x : in )
   ( seen.insert( x ).second ? rf : rl ).push_back( x );
  CHECK( first == rf && later == rl && b.distinct() == seen.size() );
  }
 // 6. and 7. sorted by length, then in order, once and with repetitions:
 // an SSet and a bag
 {
  auto shorter = []( const std::string & a , const std::string & b ) {
   return( a.size() != b.size() ? a.size() < b.size() : a < b );
   };
  ArraySSet< std::string , decltype( shorter ) > s( shorter );
  Bag< std::string > b;
  for( const auto & x : in ) {
   s.insert( x );
   b.insert( x );
   }
  std::vector< std::string > once( s.items() ) , all , ref( in );
  for( const auto & x : s.items() )
   for( std::size_t k = b.count( x ) ; k > 0 ; --k )
    all.push_back( x );
  std::sort( ref.begin() , ref.end() , shorter );
  CHECK( all == ref );
  ref.erase( std::unique( ref.begin() , ref.end() ) , ref.end() );
  CHECK( once == ref );
  }
 // 8. the even lines, then the odd ones: two queues
 {
  RingDeque< std::string > even , odd;
  for( std::size_t k = 0 ; k < in.size() ; ++k )
   ( k % 2 ? odd : even ).push_back( in[ k ] );
  std::vector< std::string > out( even.begin() , even.end() ) , ref;
  out.insert( out.end() , odd.begin() , odd.end() );
  for( std::size_t k = 0 ; k < in.size() ; k += 2 )
   ref.push_back( in[ k ] );
  for( std::size_t k = 1 ; k < in.size() ; k += 2 )
   ref.push_back( in[ k ] );
  CHECK( out == ref );
  }
 // 9. a random permutation: a random queue
 {
  RandomQueue< std::string > q( 5 );
  for( const auto & x : in )
   q.push( x );
  std::vector< std::string > out;
  while( ! q.empty() )
   out.push_back( q.pop() );
  CHECK( out != in &&
	 std::is_permutation( out.begin() , out.end() , in.begin() ,
			      in.end() ) );
  }
 }

ADS_TEST( "ods-ex1.2.dyck" )
{
 std::mt19937_64 g( 2 );
 for( int t = 0 ; t < 2000 ; ++t ) {
  std::vector< int > w( g() % 20 );
  for( int & c : w )
   c = g() % 5 < 3 ? 1 : -1;
  long s = 0;
  bool prefix = true , stack = true;
  for( int c : w )
   prefix = prefix && ( ( s += c ) >= 0 );
  ArrayStack< int > S( w.size() + 1 );  // the stack itself
  for( int c : w )
   if( c == 1 )
    S.push( 0 );
   else if( S.empty() ) {
    stack = false;
    break;
    }
   else
    ( void )S.pop();
  CHECK( isDyckWord( w ) == prefix && prefix == stack );
  }
 const std::vector< int > yes{ 1 , -1 , 1 , -1 } , no{ 1 , -1 , -1 , 1 };
 CHECK( isDyckWord( yes ) && ! isDyckWord( no ) );
 }

ADS_TEST( "ods-ex1.3.matched" )
{
 CHECK( isMatched( "{{()[]}}" ) && ! isMatched( "{{()]}" ) );
 CHECK( isMatched( "" ) && ! isMatched( "(" ) && ! isMatched( ")(" ) );
 // against the removal of the innermost pairs until nothing changes
 std::mt19937_64 g( 3 );
 const std::string B = "()[]{}";
 for( int t = 0 ; t < 3000 ; ++t ) {
  std::string s;
  for( std::size_t k = g() % 12 ; k > 0 ; --k )
   s += B[ g() % 6 ];
  std::string r = s;
  for( bool changed = true ; changed ; ) {
   changed = false;
   for( const char * p : { "()" , "[]" , "{}" } )
    for( std::size_t f ; ( f = r.find( p ) ) != std::string::npos ; ) {
     r.erase( f , 2 );
     changed = true;
     }
   }
  CHECK( isMatched( s ) == r.empty() );
  }
 }

ADS_TEST( "ods-ex1.4.reverse-stack" )
{
 ArrayStack< int > s( 100 );
 for( int i = 0 ; i < 100 ; ++i )
  s.push( i );
 reverseWithQueue( s );
 for( int i = 0 ; i < 100 ; ++i )
  CHECK( s.pop() == i );
 SequenceStack< List< std::string > > t;
 for( int i = 0 ; i < 30 ; ++i )
  t.push( item( i ) );
 reverseWithQueue( t );
 for( int i = 0 ; i < 30 ; ++i )
  CHECK( t.pop() == item( i ) );
 }

ADS_TEST( "ods-ex1.5.bag" )
{
 Bag< Record , RecordHash > b;
 std::multimap< int , int > r;
 std::mt19937_64 g( 4 );
 for( int t = 0 ; t < 20000 ; ++t ) {
  const Record x{ int( g() % 200 ) , t };
  if( g() % 3 ) {
   CHECK( b.insert( x ) );
   r.emplace( x.key , x.payload );
   }
  else {
   const auto range = r.equal_range( x.key );
   const bool there = range.first != range.second;
   CHECK( b.remove( x ) == there );
   if( there )
    r.erase( std::prev( range.second ) );  // the last added
   }
  const auto range = r.equal_range( x.key );
  const std::vector< Record > all = b.findAll( x );
  CHECK( all.size() ==
	 std::size_t( std::distance( range.first , range.second ) ) );
  auto it = range.first;
  for( const Record & y : all )
   CHECK( y.payload == ( it++ )->second );
  const Record * f = b.find( x );
  CHECK( ( f == nullptr ) == all.empty() );
  if( f )
   CHECK( f->payload == range.first->second );
  }
 CHECK( b.size() == r.size() );
 }

ADS_TEST( "ods-ex1.6.reference-sets" )
{
 ArrayUSet< int > u;
 ArraySSet< int > s;
 std::set< int > r;
 std::mt19937_64 g( 6 );
 for( int t = 0 ; t < 5000 ; ++t ) {
  const int x = int( g() % 300 );
  if( g() % 2 ) {
   const bool fresh = r.insert( x ).second;
   CHECK( u.insert( x ) == fresh && s.insert( x ) == fresh );
   }
  else {
   const bool there = r.erase( x ) > 0;
   CHECK( u.remove( x ) == there && s.remove( x ) == there );
   }
  const int y = int( g() % 310 );
  const auto lb = r.lower_bound( y );
  const int * p = s.lowerBound( y );
  CHECK( ( p == nullptr ) == ( lb == r.end() ) );
  if( p )
   CHECK( *p == *lb );
  CHECK( ( u.find( y ) != nullptr ) == r.contains( y ) );
  CHECK( ( s.find( y ) != nullptr ) == r.contains( y ) );
  }
 CHECK( u.size() == r.size() && s.size() == r.size() );
 CHECK( std::equal( s.items().begin() , s.items().end() , r.begin() ,
		    r.end() ) );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- CHAPTER 2 ------------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "ods-2.1.array-stack" )
{
 // the LIST of the ArrayStack and FastArrayStack (sections 2.1 and 2.2)
 ArraySequence< std::string > a;
 std::vector< std::string > r;
 std::mt19937_64 g( 21 );
 for( int t = 0 ; t < 4000 ; ++t ) {
  if( r.empty() || ( g() % 10 < 6 ) ) {
   const std::size_t i = g() % ( r.size() + 1 );
   const std::string x = item( g() % 1000 );
   a.insert( long( i ) , x );
   r.insert( r.begin() + std::ptrdiff_t( i ) , x );
   }
  else {
   const std::size_t i = g() % r.size();
   a.remove( long( i ) );
   r.erase( r.begin() + std::ptrdiff_t( i ) );
   }
  CHECK(
    a.size() == long( r.size() ) &&
    ( a.capacity() == 0 || 4 * a.size() > a.capacity() || a.size() == 0 ) );
  }
 CHECK( std::equal( a.begin() , a.end() , r.begin() , r.end() ) );
 }

ADS_TEST( "ods-ex2.1.add-all" )
{
 ArraySequence< int > a{ 1 , 2 , 3 };
 const std::vector< int > c{ 7 , 8 , 9 , 10 };
 a.insert( 1 , c.begin() , c.end() );
 const std::vector< int > r{ 1 , 7 , 8 , 9 , 10 , 2 , 3 };
 CHECK( std::equal( a.begin() , a.end() , r.begin() , r.end() ) );
 // the items of the sequence itself, inserted into it
 std::vector< int > own( a.begin() , a.end() );
 a.insert( 3 , a.begin() , a.end() );
 own.insert( own.begin() + 3 , own.begin() , own.end() );
 CHECK( std::equal( a.begin() , a.end() , own.begin() , own.end() ) );
 a.insert( a.size() , c.begin() , c.begin() );  // nothing
 CHECK( a.size() == long( own.size() ) );
 }

ADS_TEST( "ods-2.3.array-queue" )
{
 // a FIFO on the circular vector: the vector stops growing at the largest
 // size, and the items never move once there
 RingDeque< std::string > q;
 std::deque< std::string > r;
 std::mt19937_64 g( 23 );
 for( int t = 0 ; t < 20000 ; ++t ) {
  if( r.empty() || ( g() % 2 ) ) {
   const std::string x = item( t );
   q.push_back( x );
   r.push_back( x );
   }
  else {
   CHECK( q.front() == r.front() );
   q.pop_front();
   r.pop_front();
   }
  }
 CHECK( std::equal( q.begin() , q.end() , r.begin() , r.end() ) );
 }

ADS_TEST( "ods-2.4.array-deque" )
{
 RingDeque< std::string > d;
 listRandom( d , 20000 , 6 , 24 );
 listRandom( d , 20000 , 4 , 25 );
 // the shifts across the end of the vector, by runs (exercise 2.6)
 for( std::size_t h = 0 ; h < 16 ; ++h ) {
  RingDeque< int > e;
  std::deque< int > r;
  for( int k = 0 ; k < 16 ; ++k ) {
   e.push_back( k );
   r.push_back( k );
   }
  for( std::size_t k = 0 ; k < h ; ++k ) {  // the head moved by h
   e.push_back( e.front() );
   e.pop_front();
   r.push_back( r.front() );
   r.pop_front();
   }
  e.pop_back();
  r.pop_back();
  for( std::size_t i = 0 ; i <= r.size() ; ++i ) {
   RingDeque< int > f = e;
   std::deque< int > s = r;
   f.insert( i , 99 );
   s.insert( s.begin() + std::ptrdiff_t( i ) , 99 );
   CHECK( std::equal( f.begin() , f.end() , s.begin() , s.end() ) );
   f.erase( ( i * 7 ) % f.size() );
   s.erase( s.begin() + std::ptrdiff_t( ( i * 7 ) % s.size() ) );
   CHECK( std::equal( f.begin() , f.end() , s.begin() , s.end() ) );
   }
  }
 for( int k = 0 ; k < 3000 ; ++k )
  d.push_back( item( k ) );
 while( d.size() > 100 )
  d.pop_back();
 d.shrink_to_fit();
 CHECK( d.size() == 100 && d.capacity() == 128 );
 }

ADS_TEST( "ods-ex2.7.power-of-two" )
{
 RingDeque< int > d;
 for( int k = 0 ; k < 5000 ; ++k ) {
  d.push_front( k );
  CHECK( std::has_single_bit( d.capacity() ) && d.capacity() >= d.size() );
  }
 }

ADS_TEST( "ods-2.5.dual-array-deque" )
{
 DualArrayDeque< std::string > d;
 listRandom( d , 20000 , 6 , 25 );
 listRandom( d , 20000 , 4 , 26 );
 for( int k = 0 ; k < 3000 ; ++k )
  d.push_back( item( k ) );
 const std::size_t n = d.size() , f = d.frontSize();
 CHECK( 3 * f >= n - f && 3 * ( n - f ) >= f );  // the balance
 dequeRandom( d , 20000 , 5 , 27 );
 }

ADS_TEST( "ods-2.6.rootish-array-stack" )
{
 // the block of (1) against the definition, near the squares and far
 for( std::size_t i = 0 ; i < 200000 ; ++i ) {
  const std::size_t b = RootishArrayStack< int >::block( i );
  CHECK( b * ( b + 1 ) / 2 <= i && i < ( b + 1 ) * ( b + 2 ) / 2 );
  }
 for( std::size_t b : { std::size_t( 1 ) << 20 , std::size_t( 3000000 ) ,
			std::size_t( 1 ) << 26 } ) {
  if( b + 2 > std::numeric_limits< std::size_t >::max() / ( b + 1 ) / 2 )
   continue;  // ( b + 1 ) ( b + 2 ) / 2 past a std::size_t of 32 bits
  const std::size_t s = b * ( b + 1 ) / 2;
  CHECK( RootishArrayStack< int >::block( s ) == b );
  CHECK( RootishArrayStack< int >::block( s - 1 ) == b - 1 );
  CHECK( RootishArrayStack< int >::block( s + b ) == b );
  CHECK( RootishArrayStack< int >::block( s + b + 1 ) == b + 1 );
  }
 RootishArrayStack< std::string > r;
 listRandom( r , 20000 , 6 , 26 );
 listRandom( r , 20000 , 4 , 27 );
 // the places wasted: at most 2 r + 1 (Lemma 2.5 of Morin's book)
 RootishArrayStack< int > s;
 for( int k = 0 ; k < 100000 ; ++k ) {
  s.push_back( k );
  CHECK( s.capacity() - s.size() <= 2 * s.blocks() + 1 );
  }
 for( int k = 0 ; k < 100000 ; ++k ) {
  s.pop_back();
  CHECK( s.capacity() - s.size() <= 2 * s.blocks() + 1 );
  }
 CHECK( s.blocks() == 0 );
 }

ADS_TEST( "ods-ex2.2.random-queue" )
{
 // each of 8 items equally likely to come out first: the counts of 80000
 // draws within 5 standard deviations of 10000
 int c[ 8 ] = {};
 RandomQueue< int > q( 9 );
 for( int t = 0 ; t < 80000 ; ++t ) {
  for( int k = 0 ; k < 8 ; ++k )
   q.push( k );
  ++c[ q.pop() ];
  q.clear();
  }
 for( int k = 0 ; k < 8 ; ++k )
  CHECK( std::abs( c[ k ] - 10000 ) < 470 );
 // the draw of a place, uniform also for a range not a power of 2
 RandomQueue< int > u( 3 );
 std::vector< int > h( 3 );
 for( int t = 0 ; t < 30000 ; ++t )
  ++h[ u.uniform( 3 ) ];
 for( int k : h )
  CHECK( std::abs( k - 10000 ) < 500 );
 // the same items out as in
 std::multiset< int > in , out;
 for( int t = 0 ; t < 5000 ; ++t ) {
  if( q.empty() || ( t % 3 ) ) {
   q.push( t % 97 );
   in.insert( t % 97 );
   }
  else
   out.insert( q.pop() );
  }
 while( ! q.empty() )
  out.insert( q.pop() );
 CHECK( in == out );
 }

ADS_TEST( "ods-ex2.3.treque" )
{
 Treque< std::string > t;
 listRandom( t , 20000 , 6 , 28 );
 listRandom( t , 20000 , 4 , 29 );
 dequeRandom( t , 10000 , 5 , 30 );
 }

ADS_TEST( "ods-ex2.4.rotate-array" )
{
 for( std::size_t n = 0 ; n < 40 ; ++n )
  for( std::size_t r = 0 ; r < 2 * n + 2 ; ++r ) {
   std::vector< std::string > a , b;
   for( std::size_t k = 0 ; k < n ; ++k )
    a.push_back( item( k ) );
   b = a;
   rotateArray( std::span< std::string >( a ) , r );
   if( n )
    std::rotate( b.rbegin() , b.rbegin() + std::ptrdiff_t( r % n ) ,
		 b.rend() );
   CHECK( a == b );
   }
 }

ADS_TEST( "ods-ex2.5.rotate-list" )
{
 // the rotate() of the lists that have one, and the cycles on the others
 auto run = []< IndexedList L >( L l , std::size_t n ) {
  std::vector< int > r;
  for( std::size_t k = 0 ; k < n ; ++k ) {
   l.insert( l.size() , int( k ) );
   r.push_back( int( k ) );
   }
  for( std::size_t s : { std::size_t( 0 ) , std::size_t( 1 ) , n / 3 , n / 2 ,
			 n - 1 , n , 3 * n + 2 } ) {
   rotate( l , s );
   if( n )
    std::rotate( r.rbegin() , r.rbegin() + std::ptrdiff_t( s % n ) ,
		 r.rend() );
   for( std::size_t k = 0 ; k < n ; ++k )
    CHECK( l[ k ] == r[ k ] );
   }
  };
 for( std::size_t n : { 1 , 2 , 8 , 9 , 100 , 257 } ) {
  run( RingDeque< int >() , n );
  run( DualArrayDeque< int >() , n );
  run( Treque< int >() , n );
  run( TieredVector< int >() , n );
  run( RootishArrayStack< int >() , n );
  run( SEList< int >( 4 ) , n );
  }
 RingDeque< int > full;  // the head alone moves
 for( int k = 0 ; k < 8 ; ++k )
  full.push_back( k );
 CHECK( full.capacity() == 8 );
 full.rotate( 3 );
 CHECK( full[ 0 ] == 5 && full[ 3 ] == 0 && full[ 7 ] == 4 );
 }

ADS_TEST( "ods-ex2.8.contiguous-deque" )
{
 ContiguousDeque< std::string > d;
 listRandom( d , 20000 , 6 , 31 );
 listRandom( d , 20000 , 4 , 32 );
 dequeRandom( d , 20000 , 5 , 33 );
 CHECK( d.data() + d.size() == &*d.end() || d.empty() );
 // a FIFO running along the vector: the space stays linear
 ContiguousDeque< int > q;
 for( int k = 0 ; k < 200000 ; ++k ) {
  q.push_back( k );
  if( k % 2 )
   q.pop_front();
  CHECK( q.capacity() <= 9 * q.size() + 24 );
  }
 for( std::size_t i = 0 ; i < q.size() ; ++i )  // consecutive integers
  CHECK( q[ i ] == q.front() + int( i ) );
 }

/// an item that counts the items alive, moved-from ones included, and
/// their peak
struct Live
{
 int v = 0;
 static inline long alive = 0 , peak = 0;
 static void born( void ) { peak = std::max( peak , ++alive ); }
 Live( int x = 0 ) : v( x ) { born(); }
 Live( const Live & o ) : v( o.v ) { born(); }
 Live( Live && o ) noexcept : v( o.v ) { born(); }
 Live & operator=( const Live & ) = default;
 Live & operator=( Live && ) noexcept = default;
 ~Live() { --alive; }
 };

ADS_TEST( "ods-ex2.9.rootish-deque" )
{
 DualArrayDeque< std::string , RootishArrayStack< std::string > > d;
 listRandom( d , 20000 , 6 , 34 );
 listRandom( d , 20000 , 4 , 35 );
 dequeRandom( d , 20000 , 5 , 36 );
 // the balance in place: the insertions at the front unbalance the two
 // stacks again and again, and the items alive never exceed 3 n / 2 but
 // for the copies of the item passed (two stacks built anew would hold
 // 2 n)
 DualArrayDeque< Live , RootishArrayStack< Live > > e;
 for( int i = 0 ; i < 30000 ; ++i ) {
  Live::peak = Live::alive;
  e.push_front( Live( i ) );
  CHECK( 2 * Live::peak <= 3 * long( e.size() ) + 8 );
  }
 for( int i = 0 ; i < 30000 ; ++i ) {
  Live::peak = Live::alive;
  e.pop_back();  // the other side, the same
  CHECK( 2 * Live::peak <= 3 * long( e.size() + 1 ) + 8 );
  }
 CHECK( e.empty() && ( Live::alive == 0 ) );
 }

ADS_TEST( "ods-ex2.10.tiered-deque" )
{
 // the shifts toward the back of the tiered vector, the bound of
 // exercise 2.10; the places wasted below 2 b plus the gap
 TieredVector< std::string > v;
 listRandom( v , test::scaled< std::size_t >( 60000 , 6000 ) , 7 , 37 ,
	     false );
 CHECK( v.capacity() - v.size() < 2 * v.block() );
 }

ADS_TEST( "ods-ex2.11.tiered-deque" )
{
 // the shifts toward the front too, the bound of exercise 2.11, past a
 // rebuild of the blocks (4 b^2 items for b = 64)
 TieredVector< std::string > v;
 listRandom( v , test::scaled< std::size_t >( 60000 , 6000 ) , 9 , 38 );
 listRandom( v , test::scaled< std::size_t >( 30000 , 3000 ) , 4 , 39 );
 // the places wasted: a gap below 2 b, the last block and one kept empty
 CHECK( v.capacity() - v.size() < 4 * v.block() );
 dequeRandom( v , 20000 , 5 , 40 );
 TieredVector< int > w;
 for( int k = 0 ; k < 20000 ; ++k )
  w.push_front( k );
 for( int k = 0 ; k < 20000 ; ++k )
  CHECK( w[ std::size_t( k ) ] == 19999 - k );
 CHECK( w.block() * w.block() >= w.size() &&
	w.capacity() - w.size() < 4 * w.block() );
 while( ! w.empty() )
  w.pop_front();
 CHECK( w.capacity() == 0 );
 }

ADS_TEST( "ods-ex2.12.cubish" )
{
 CubishArrayStack< std::string > c;
 listRandom( c , test::scaled< std::size_t >( 80000 , 8000 ) , 9 , 41 );
 listRandom( c , test::scaled< std::size_t >( 40000 , 4000 ) , 3 , 42 );
 // the places wasted, O( n^{2/3} ): 2 b per middle block and 4 kept
 CubishArrayStack< int > w;
 for( int k = 0 ; k < test::scaled( 300000 , 40000 ) ; ++k ) {
  w.insert( std::size_t( k ) / 2 , k );
  if( k % 4096 == 0 ) {
   const double n = double( w.size() );
   CHECK( double( w.capacity() - w.size() ) <=
	  2.0 * double( w.block() ) *
	      ( n / double( w.block() * w.block() ) + 1 ) +
	    4.0 * double( w.block() ) );
   CHECK( double( w.block() ) <= 2.0 * std::cbrt( n ) + 16 );
   }
  }
 std::vector< int > r;
 for( int k = 0 ; k < test::scaled( 300000 , 40000 ) ; ++k )
  r.insert( r.begin() + k / 2 , k );
 for( std::size_t i = 0 ; i < r.size() ; i += 101 )
  CHECK( w[ i ] == r[ i ] );
 while( w.size() > 10 )
  w.erase( w.size() / 3 );
 CHECK( w.block() == 16 );
 }

// CubishArrayStack at three sizes, each a whole number of middle blocks:
// 1000 pairs { push_back(); pop_back() } at the boundary allocate one
// middle block at most (and the vector of the middle blocks), where a
// directory of 2 b leaves made and freed at each pair took
// Theta( n^{1/3} ) per pair
ADS_TEST( "ods-ex2.12.cubish-boundary" )
{
 for( int n : { 1 << 12 , 1 << 14 , 1 << 16 } ) {
  CubishArrayStack< int > w;
  for( int i = 0 ; i < n ; ++i )
   w.push_back( i );
  CHECK( n % int( w.block() * w.block() ) == 0 );
  test::CountedNew::start();
  for( int r = 0 ; r < 1000 ; ++r ) {
   w.push_back( n + r );
   w.pop_back();
   }
  test::CountedNew::stop();
  CHECK( test::CountedNew::calls.load() <= 4 );
  CHECK( ( w.size() == std::size_t( n ) ) && ( w[ 0 ] == 0 ) &&
	 ( w[ std::size_t( n - 1 ) ] == n - 1 ) );
  }
 }

/*--------------------------------------------------------------------------*/
/*--------------------------- CHAPTER 3 ------------------------------------*/
/*--------------------------------------------------------------------------*/

ADS_TEST( "ods-3.1.sllist" )
{
 SinglyList< std::string > s;
 std::deque< std::string > r;
 std::mt19937_64 g( 51 );
 for( int t = 0 ; t < 20000 ; ++t ) {
  const int w = int( g() % 3 );
  if( r.empty() || ( g() % 10 < 6 ) ) {
   const std::string x = item( t );
   if( w ) {
    s.push_front( x );
    r.push_front( x );
    }  // push(x)
   else {
    s.push_back( x );
    r.push_back( x );
    }  // add(x)
   }
  else {
   CHECK( s.pop_front() == r.front() );  // pop(), remove()
   r.pop_front();
   }
  CHECK( s.size() == r.size() );
  if( ! r.empty() )
   CHECK( s.front() == r.front() && s.back() == r.back() );
  }
 CHECK( std::equal( s.begin() , s.end() , r.begin() , r.end() ) );
 }

ADS_TEST( "ods-ex3.2-3.5.sllist" )
{
 SinglyList< int > s;
 std::vector< int > r;
 std::mt19937_64 g( 52 );
 for( int t = 0 ; t < 3000 ; ++t ) {
  if( r.empty() || ( g() % 10 < 6 ) ) {
   const std::size_t i = g() % ( r.size() + 1 );
   s.add( i , t );  // exercise 3.3
   r.insert( r.begin() + std::ptrdiff_t( i ) , t );
   }
  else if( g() % 2 ) {
   const std::size_t i = g() % r.size();
   CHECK( s.erase( i ) == r[ i ] );
   r.erase( r.begin() + std::ptrdiff_t( i ) );
   }
  else {
   const std::size_t i = g() % r.size();
   CHECK( s.set( i , -t ) == r[ i ] );
   r[ i ] = -t;
   }
  if( r.size() >= 2 )
   CHECK( s.secondLast() == r[ r.size() - 2 ] );  // 3.2
  if( ! r.empty() )
   CHECK( s.get( r.size() / 2 ) == r[ r.size() / 2 ] && s.back() == r.back() );
  }
 s.checkSize();  // exercise 3.5
 s.reverse();    // exercise 3.4
 CHECK( std::equal( s.begin() , s.end() , r.rbegin() , r.rend() ) );
 s.push_back( 1 );
 CHECK( s.back() == 1 );
 s.checkSize();
 }

ADS_TEST( "ods-3.2.dllist" )
{
 List< std::string > l;
 std::vector< std::string > r;
 std::mt19937_64 g( 53 );
 for( int t = 0 ; t < 3000 ; ++t ) {
  if( r.empty() || ( g() % 10 < 6 ) ) {
   const std::size_t i = g() % ( r.size() + 1 );
   const std::string x = item( t );
   l.add( i , x );
   r.insert( r.begin() + std::ptrdiff_t( i ) , x );
   }
  else if( g() % 2 ) {
   const std::size_t i = g() % r.size();
   CHECK( l.erase( i ) == r[ i ] );
   r.erase( r.begin() + std::ptrdiff_t( i ) );
   }
  else {
   const std::size_t i = g() % r.size();
   CHECK( l.set( i , item( t ) ) == r[ i ] );
   r[ i ] = item( t );
   }
  CHECK( l.size() == r.size() );
  if( ! r.empty() ) {
   const std::size_t i = g() % r.size();
   CHECK( l.get( i ) == r[ i ] );
   }
  }
 CHECK( std::equal( l.begin() , l.end() , r.begin() , r.end() ) );
 l.checkSize();
 }

/// the exercises 3.5 to 3.12 on a list of cells pooled or not
template< bool P >
void dllistExercises( void )
{
 using L = List< int , P >;
 // 3.6: insert() is addBefore()
 L a{ 1 , 3 };
 a.insert( a.next( a.head() ) , 2 );
 CHECK( a.get( 0 ) == 1 && a.get( 1 ) == 2 && a.get( 2 ) == 3 );
 // 3.7
 CHECK( ( L{ 1 , 2 , 1 } ).isPalindrome() && ( L{} ).isPalindrome() &&
	( L{ 4 , 4 } ).isPalindrome() && ! ( L{ 1 , 2 } ).isPalindrome() );
 // 3.8
 for( std::size_t n : { 1 , 2 , 7 , 50 } )
  for( std::size_t r :
       { std::size_t( 0 ) , std::size_t( 1 ) , n / 2 , n - 1 , n ,
	 2 * n + 1 } ) {
   L l;
   std::vector< int > v;
   for( std::size_t k = 0 ; k < n ; ++k ) {
    l.push_back( int( k ) );
    v.push_back( int( k ) );
    }
   l.rotate( r );
   std::rotate( v.rbegin() , v.rbegin() + std::ptrdiff_t( r % n ) , v.rend() );
   CHECK( std::equal( l.begin() , l.end() , v.begin() , v.end() ) );
   l.checkSize();
   }
 // 3.9 and 3.10
 for( std::size_t n : { 0 , 1 , 2 , 9 , 40 } )
  for( std::size_t i = 0 ; i <= n ; ++i ) {
   L l;
   for( std::size_t k = 0 ; k < n ; ++k )
    l.push_back( int( k ) );
   L t = l.truncate( i );
   CHECK( l.size() == i && t.size() == n - i );
   for( std::size_t k = 0 ; k < i ; ++k )
    CHECK( l.get( k ) == int( k ) );
   for( std::size_t k = i ; k < n ; ++k )
    CHECK( t.get( k - i ) == int( k ) );
   l.absorb( t );
   CHECK( t.empty() && t.size() == 0 && l.size() == n );
   for( std::size_t k = 0 ; k < n ; ++k )
    CHECK( l.get( k ) == int( k ) );
   l.checkSize();
   t.checkSize();
   t.push_back( 5 );  // the emptied list works
   CHECK( t.size() == 1 && t.get( 0 ) == 5 );
   }
 // 3.11
 for( std::size_t n : { 0 , 1 , 2 , 5 , 6 } ) {
  L l;
  for( std::size_t k = 0 ; k < n ; ++k )
   l.push_back( int( k ) );
  L o = l.deal();
  CHECK( l.size() == ( n + 1 ) / 2 && o.size() == n / 2 );
  for( std::size_t k = 0 ; k < l.size() ; ++k )
   CHECK( l.get( k ) == int( 2 * k ) );
  for( std::size_t k = 0 ; k < o.size() ; ++k )
   CHECK( o.get( k ) == int( 2 * k + 1 ) );
  }
 // 3.12
 L l{ 1 , 2 , 3 , 4 };
 l.reverse();
 CHECK( l == ( L{ 4 , 3 , 2 , 1 } ) && l.get( 0 ) == 4 );
 l.push_back( 0 );
 CHECK( l.get( 4 ) == 0 && l.size() == 5 );
 l.checkSize();  // 3.5
 }

ADS_TEST( "ods-ex3.5-3.12.dllist" )
{
 dllistExercises< true >();
 dllistExercises< false >();
 }

/// exercise 3.13 on a list pooled or not: the merge sort stable, by the
/// pairs ( key , rank )
template< bool P >
void dllistSort( void )
{
 using I = std::pair< int , int >;
 auto byKey = []( const I & a , const I & b ) { return( a.first < b.first ); };
 std::mt19937_64 g( P ? 54 : 55 );
 for( std::size_t n : { 0 , 1 , 2 , 3 , 17 , 100 , 1000 } ) {
  List< I , P > l;
  std::vector< I > v;
  for( std::size_t k = 0 ; k < n ; ++k ) {
   const I x{ int( g() % 10 ) , int( k ) };
   l.push_back( x );
   v.push_back( x );
   }
  l.mergeSort( byKey );
  std::stable_sort( v.begin() , v.end() , byKey );
  CHECK( std::equal( l.begin() , l.end() , v.begin() , v.end() ) );
  l.checkSize();
  }
 List< I , P > a , b , c;
 for( int k = 0 ; k < 50 ; ++k ) {
  a.push_back( { 2 * k , 0 } );
  b.push_back( { 3 * k , 1 } );
  }
 c.takeFirst( a );  // no cell made if not P
 CHECK( c.size() == 1 && a.size() == 49 && c.get( 0 ).first == 0 );
 a.absorb( c );  // back at the end
 a.mergeSort( byKey );
 List< I , P > m = List< I , P >::merge( a , b , byKey );
 CHECK( a.empty() && b.empty() && m.size() == 100 );
 for( std::size_t k = 1 ; k < m.size() ; ++k ) {
  const I &x = m.get( k - 1 ) , &y = m.get( k );
  CHECK( x.first < y.first || ( x.first == y.first && x.second <= y.second ) );
  }
 m.checkSize();
 }

ADS_TEST( "ods-ex3.13.merge-sort" )
{
 dllistSort< true >();
 dllistSort< false >();
 }

ADS_TEST( "ods-ex3.14.min-stack" )
{
 MinStack< int > s;
 std::vector< int > r;
 std::mt19937_64 g( 56 );
 for( int t = 0 ; t < 4000 ; ++t ) {
  if( r.empty() || ( g() % 10 < 6 ) ) {
   const int x = int( g() % 50 );
   s.push( x );
   r.push_back( x );
   }
  else {
   CHECK( s.pop() == r.back() );
   r.pop_back();
   }
  CHECK( s.size() == r.size() );
  if( ! r.empty() )
   CHECK( s.min() == *std::min_element( r.begin() , r.end() ) &&
	  s.top() == r.back() );
  }
 MinStack< int > inc;  // few minima kept
 for( int k = 0 ; k < 100 ; ++k )
  inc.push( k );
 CHECK( inc.minima() == 1 && inc.min() == 0 );
 }

ADS_TEST( "ods-ex3.15.min-queue" )
{
 MinQueue< int > q;
 std::deque< int > r;
 std::mt19937_64 g( 57 );
 for( int t = 0 ; t < 20000 ; ++t ) {
  if( r.empty() || ( g() % 10 < 6 ) ) {
   const int x = int( g() % 1000 );
   q.enqueue( x );
   r.push_back( x );
   }
  else {
   CHECK( q.top() == r.front() );
   CHECK( q.dequeue() == r.front() );
   r.pop_front();
   }
  CHECK( q.size() == r.size() );
  if( ! r.empty() )
   CHECK( q.min() == *std::min_element( r.begin() , r.end() ) );
  }
 }

/// an item that counts its copies and its moves, to bound the work of an
/// operation
struct Counted
{
 int v;
 static inline long made = 0;
 Counted( int x ) : v( x ) { }
 Counted( const Counted & o ) : v( o.v ) { ++made; }
 Counted( Counted && o ) noexcept : v( o.v ) { ++made; }
 Counted & operator=( const Counted & o ) {
  v = o.v;
  ++made;
  return( *this );
  }
 Counted & operator=( Counted && o ) noexcept {
  v = o.v;
  ++made;
  return( *this );
  }
 friend bool operator<( const Counted & a , const Counted & b ) {
  return( a.v < b.v );
  }
 };

ADS_TEST( "ods-ex3.15.real-time-min-queue" )
{
 // the queue of exercise 3.15 in O( 1 ) worst-case time: against
 // std::deque, and no operation copies or moves more than a few items,
 // also in the runs of enqueues and of dequeues that make the amortized
 // one move the whole back at once
 RealTimeMinQueue< Counted > q;
 std::deque< int > r;
 std::mt19937_64 g( 59 );
 long most = 0;
 for( int t = 0 ; t < 60000 ; ++t ) {
  const int phase = ( t / 5000 ) % 3;  // enqueues, mixed, dequeues
  const bool in =
    r.empty() || ( phase == 0 ) || ( ( phase == 1 ) && ( g() % 10 < 6 ) );
  const long before = Counted::made;
  if( in ) {
   const int x = int( g() % 1000 );
   q.enqueue( Counted( x ) );
   r.push_back( x );
   }
  else {
   CHECK( q.top().v == r.front() );
   CHECK( q.dequeue().v == r.front() );
   r.pop_front();
   }
  most = std::max( most , Counted::made - before );
  CHECK( q.size() == r.size() );
  if( ! r.empty() )
   CHECK( q.min().v == *std::min_element( r.begin() , r.end() ) );
  if( t % 4999 == 0 ) {
   std::vector< int > all;
   q.forEach( [ & ]( const Counted & x ) { all.push_back( x.v ); } );
   CHECK( std::equal( all.begin() , all.end() , r.begin() , r.end() ) );
   RealTimeMinQueue< Counted > c( q );
   CHECK( ( c.size() == q.size() ) &&
	  ( r.empty() || ( c.min().v == q.min().v ) ) );
   }
  }
 CHECK( most <= 8 );
 q.clear();
 CHECK( q.empty() );
 CHECK_THROWS( q.dequeue() , contract_violation );
 }

ADS_TEST( "ods-ex3.16.real-time-min-deque" )
{
 // the deque of exercise 3.16 in O( 1 ) worst-case time: against
 // std::deque, with runs at one end that keep one side empty, and no
 // operation copies or moves more than a few items
 RealTimeMinDeque< Counted > d;
 std::deque< int > r;
 std::mt19937_64 g( 60 );
 long most = 0;
 for( int t = 0 ; t < 80000 ; ++t ) {
  const int phase = ( t / 4000 ) % 4;
  const bool atFront = ( phase == 0 )   ? true
		       : ( phase == 1 ) ? false
					: g() % 2;
  const bool in = r.empty() || ( phase < 2        ? ( g() % 10 < 7 )
				 : ( phase == 2 ) ? g() % 2
						  : g() % 10 < 3 );
  const long before = Counted::made;
  if( in ) {
   const int x = int( g() % 1000 );
   if( atFront ) {
    d.push_front( Counted( x ) );
    r.push_front( x );
    }
   else {
    d.push_back( Counted( x ) );
    r.push_back( x );
    }
   }
  else if( atFront ) {
   CHECK( d.pop_front().v == r.front() );
   r.pop_front();
   }
  else {
   CHECK( d.pop_back().v == r.back() );
   r.pop_back();
   }
  most = std::max( most , Counted::made - before );
  CHECK( d.size() == r.size() );
  if( ! r.empty() )
   CHECK( ( d.min().v == *std::min_element( r.begin() , r.end() ) ) &&
	  ( d.front().v == r.front() ) && ( d.back().v == r.back() ) );
  if( t % 3999 == 0 ) {
   std::vector< int > all;
   d.forEach( [ & ]( const Counted & x ) { all.push_back( x.v ); } );
   CHECK( std::equal( all.begin() , all.end() , r.begin() , r.end() ) );
   }
  }
 CHECK( most <= 64 );
 RealTimeMinDeque< Counted > e( d );
 CHECK( e.size() == d.size() );
 d.clear();
 CHECK( d.empty() );
 CHECK_THROWS( d.pop_front() , contract_violation );
 }

ADS_TEST( "ods-ex3.16.min-deque" )
{
 MinDeque< int > d;
 std::deque< int > r;
 std::mt19937_64 g( 58 );
 for( int t = 0 ; t < 20000 ; ++t ) {
  const bool atFront = g() % 2;
  if( r.empty() || ( g() % 10 < 5 ) ) {
   const int x = int( g() % 1000 );
   if( atFront ) {
    d.push_front( x );
    r.push_front( x );
    }
   else {
    d.push_back( x );
    r.push_back( x );
    }
   }
  else if( atFront ) {
   CHECK( d.pop_front() == r.front() );
   r.pop_front();
   }
  else {
   CHECK( d.pop_back() == r.back() );
   r.pop_back();
   }
  CHECK( d.size() == r.size() );
  if( ! r.empty() )
   CHECK( d.min() == *std::min_element( r.begin() , r.end() ) &&
	  d.front() == r.front() && d.back() == r.back() );
  }
 }

// ods 3.3, Lemma 2.14 of the manual: the blocks of an SEList have b + 1
// places for any b, not only when b + 1 is a power of 2, so that the
// places left empty are at most 2 a block and b at each end, after pushes
// at both ends and insertions and removals at random ranks
ADS_TEST( "ods-3.3.selist-space" )
{
 for( std::size_t b : { 3 , 4 , 5 , 8 , 63 , 64 , 100 } ) {
  SEList< int > s( b );
  std::mt19937 g( static_cast< std::uint32_t >( b ) );
  for( int i = 0 ; i < 20000 ; ++i ) {
   const std::size_t n = s.size();
   if( ( n == 0 ) || ( g() % 3 ) ) {
    if( g() % 2 )
     s.push_back( i );
    else
     s.insert( g() % ( n + 1 ) , i );
    }
   else
    s.erase( g() % n );
   }
  CHECK( s.capacity() == s.blocks() * ( b + 1 ) );
  CHECK( s.capacity() - s.size() <= 2 * s.blocks() + 2 * b );
  }
 }

ADS_TEST( "ods-3.3.selist" )
{
 for( std::size_t b : { 3 , 4 , 5 , 8 , 63 } ) {
  SEList< std::string > s( b );
  listRandom( s , 20000 , 6 , 59 + b );
  listRandom( s , 20000 , 4 , 60 + b );
  // the space: n / ( b - 1 ) + 2 blocks at most
  CHECK( s.blocks() <= s.size() / ( b - 1 ) + 2 );
  }
 SEList< int > c( 4 ) , d = c;
 for( int k = 0 ; k < 1000 ; ++k )
  c.insert( c.size() / 2 , k );
 d = c;
 CHECK( d == c && d.size() == 1000 );
 SEList< int > e( std::move( d ) );
 CHECK( e == c && d.empty() );
 }

ADS_TEST( "ods-ex3.17-3.18.selist-ends" )
{
 // the operations at the ends, as a stack and as a double ended queue:
 // the blocks are those of a list built by them, all full but the ends
 for( std::size_t b : { 3 , 16 } ) {
  SEList< std::string > s( b );
  dequeRandom( s , 30000 , 6 , 61 + b );
  dequeRandom( s , 30000 , 4 , 62 + b );
  SEList< int > t( b );
  for( int k = 0 ; k < 10000 ; ++k )
   t.push_back( k );
  CHECK( t.blocks() == ( 10000 + b ) / ( b + 1 ) );
  for( int k = 0 ; k < 9990 ; ++k )
   t.pop_back();
  CHECK( t.size() == 10 && t.blocks() <= 10 / ( b + 1 ) + 1 );
  }
 }

ADS_TEST( "ods-3.4.xor-list" )
{
 XorList< std::string > x;
 dequeRandom( x , 5000 , 6 , 63 );
 std::vector< std::string > r( x.begin() , x.end() );
 x.reverse();
 CHECK( std::equal( x.begin() , x.end() , r.rbegin() , r.rend() ) );
 std::vector< std::string > back;
 for( auto it = x.end() ; it != x.begin() ; )
  back.push_back( *--it );
 CHECK( back == r );
 XorList< std::string > y = x;
 CHECK( y == x );
 y.push_back( "z" );
 CHECK( ! ( y == x ) && y.back() == "z" );
 }

ADS_TEST( "ods-ex3.19.xor-swap" )
{
 std::uint64_t a = 12345 , b = 0xFFFF0000FFFF0000ULL;
 xorSwap( a , b );
 CHECK( a == 0xFFFF0000FFFF0000ULL && b == 12345 );
 unsigned c = 7 , d = 7;
 xorSwap( c , d );
 CHECK( c == 7 && d == 7 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- CONTRACTS AND EDGES ----------------------------*/
/*--------------------------------------------------------------------------*/

/// the preconditions of a sequence `L` of int: on the empty one, on one
/// item and on \f$ n \f$ items, the operations at the ends and at rank
/// \f$ n \f$ (\f$ n + 1 \f$ for an insertion) throw `contract_violation`
/// and leave the items as they were; the extremes of int kept
template< class L >
void sequenceContracts( L l )
{
 constexpr bool ranked = requires( L & s ) { s.erase( std::size_t( 0 ) ); };
 constexpr bool front = requires( L & s ) { s.pop_front(); };
 constexpr bool ends = requires( L & s ) { s.back(); };
 const auto last = [ & ]( void ) -> const int & {
  if constexpr( ends )
   return( l.back() );
  else
   return( l[ l.size() - 1 ] );
  };
 const auto dead = [ & ]( std::size_t n ) {  // the calls that must throw
  if( n == 0 ) {
   CHECK_THROWS( l.pop_back() , contract_violation );
   CHECK_THROWS( last() , contract_violation );
   if constexpr( ends )
    CHECK_THROWS( l.front() , contract_violation );
   if constexpr( front )
    CHECK_THROWS( l.pop_front() , contract_violation );
   }
  if constexpr( ranked ) {
   CHECK_THROWS( l[ n ] , contract_violation );
   CHECK_THROWS( l.erase( n ) , contract_violation );
   CHECK_THROWS( l.insert( n + 1 , 0 ) , contract_violation );
   }
  CHECK( l.size() == n );
  };
 CHECK( l.empty() );
 dead( 0 );
 l.push_back( INT_MAX );
 dead( 1 );
 CHECK( ( *l.begin() == INT_MAX ) && ( last() == INT_MAX ) );
 l.pop_back();
 CHECK( l.empty() );
 dead( 0 );
 std::deque< int > r;
 for( int k = 0 ; k < 300 ; ++k ) {
  const int x = k % 2 ? INT_MIN + k : INT_MAX - k;
  l.push_back( x );
  r.push_back( x );
  }
 dead( 300 );
 CHECK( std::equal( l.begin() , l.end() , r.begin() , r.end() ) );
 while( ! r.empty() ) {
  CHECK( last() == r.back() );
  l.pop_back();
  r.pop_back();
  }
 dead( 0 );
 }

ADS_TEST( "ods-2.contracts" )
{
 sequenceContracts( DualArrayDeque< int >() );
 sequenceContracts( DualArrayDeque< int , RootishArrayStack< int > >() );
 sequenceContracts( Treque< int >() );
 sequenceContracts( RootishArrayStack< int >() );
 sequenceContracts( CubishArrayStack< int >() );
 sequenceContracts( ContiguousDeque< int >() );
 sequenceContracts( SEList< int >( 3 ) );
 sequenceContracts( SEList< int >() );
 sequenceContracts( XorList< int >() );
 CHECK_THROWS( SEList< int >( 2 ) , contract_violation );
 }

ADS_TEST( "ods-ex2.3.treque-balance" )
{
 // the threshold of balance(): one item moves when the two deques differ
 // by two, so that the invariant of level 3 (checked after each operation)
 // holds at every size from 0, by insertions all at the front, all at the
 // back, at the border of the two deques and just beside it, and by the
 // removals in the same places
 for( int where = 0 ; where < 4 ; ++where ) {
  Treque< int > t;
  std::deque< int > r;
  for( int k = 0 ; k < 64 ; ++k ) {
   const std::size_t n = r.size() , h = n / 2;
   const std::size_t i = where == 0   ? 0
			 : where == 1 ? n
			 : where == 2 ? h
				      : std::min( n , h + 1 );
   t.insert( i , k );
   r.insert( r.begin() + std::ptrdiff_t( i ) , k );
   CHECK( same( t , r ) );
   }
  while( ! r.empty() ) {
   const std::size_t n = r.size() , h = n / 2;
   const std::size_t i = where == 0   ? 0
			 : where == 1 ? n - 1
			 : where == 2 ? h
				      : ( h ? h - 1 : 0 );
   t.erase( i );
   r.erase( r.begin() + std::ptrdiff_t( i ) );
   CHECK( same( t , r ) );
   }
  }
 }

ADS_TEST( "ods-3.differential" )
{
 // the SEList at random ranks and the XorList at its ends against
 // std::deque, with int at the extremes, for small blocks and big ones
 for( std::size_t b : { 3 , 7 , 64 } ) {
  SEList< int > s( b );
  std::deque< int > r;
  std::mt19937_64 g( 70 + b );
  for( int t = 0 ; t < 30000 ; ++t ) {
   const std::size_t n = r.size();
   const int x = int( g() ) | ( t % 3 ? 0 : INT_MIN );
   const unsigned op = unsigned( g() % 6 );
   if( ( n == 0 ) || ( op < 2 ) ) {
    const std::size_t i = g() % ( n + 1 );
    s.insert( i , x );
    r.insert( r.begin() + std::ptrdiff_t( i ) , x );
    }
   else if( op == 2 ) {
    s.push_front( x );
    r.push_front( x );
    }
   else if( op == 3 ) {
    s.pop_front();
    r.pop_front();
    }
   else if( op == 4 ) {
    const std::size_t i = g() % n;
    s.erase( i );
    r.erase( r.begin() + std::ptrdiff_t( i ) );
    }
   else {
    CHECK( s.back() == r.back() );
    s.pop_back();
    r.pop_back();
    }
   if( ! r.empty() )
    CHECK( ( s.front() == r.front() ) && ( s.back() == r.back() ) );
   if( t % 1001 == 0 )
    CHECK( same( s , r ) );
   }
  CHECK( same( s , r ) );
  }
 XorList< int > x;
 std::deque< int > r;
 std::mt19937_64 g( 75 );
 for( int t = 0 ; t < 30000 ; ++t ) {
  const unsigned op = unsigned( g() % 9 );
  const int v = int( g() );
  if( r.empty() || ( op < 2 ) ) {
   x.push_front( v );
   r.push_front( v );
   }
  else if( op < 4 ) {
   x.push_back( v );
   r.push_back( v );
   }
  else if( op == 4 ) {
   x.pop_front();
   r.pop_front();
   }
  else if( op == 5 ) {
   x.pop_back();
   r.pop_back();
   }
  else if( op == 6 ) {
   x.reverse();
   std::reverse( r.begin() , r.end() );
   }
  else if( op == 7 ) {
   XorList< int > y( x );
   x = std::move( y );
   }
  CHECK( x.size() == r.size() );
  if( ! r.empty() )
   CHECK( ( x.front() == r.front() ) && ( x.back() == r.back() ) );
  if( t % 1001 == 0 )
   CHECK( std::equal( x.begin() , x.end() , r.begin() , r.end() ) );
  }
 CHECK( std::equal( x.begin() , x.end() , r.begin() , r.end() ) );
 }

ADS_TEST( "ods-ex3.14-3.16.min-edges" )
{
 // the stack, the queue and the deque with the minimum: empty pops throw,
 // one item is its own minimum, equal minima come out one by one, and the
 // extremes of int
 MinStack< int > s;
 CHECK_THROWS( s.pop() , contract_violation );
 CHECK_THROWS( s.top() , contract_violation );
 CHECK_THROWS( s.min() , contract_violation );
 s.push( INT_MAX );
 CHECK( ( s.min() == INT_MAX ) && ( s.top() == INT_MAX ) );
 CHECK( s.pop() == INT_MAX && s.empty() );
 for( int k = 0 ; k < 50 ; ++k )
  s.push( INT_MIN );
 s.push( INT_MAX );
 for( int k = 50 ; k > 0 ; --k ) {
  CHECK( s.min() == INT_MIN );
  s.pop();
  }
 CHECK( ( s.size() == 1 ) && ( s.min() == INT_MIN ) );
 s.pop();
 CHECK_THROWS( s.pop() , contract_violation );

 MinQueue< int > q;
 CHECK_THROWS( q.dequeue() , contract_violation );
 CHECK_THROWS( q.top() , contract_violation );
 CHECK_THROWS( q.min() , contract_violation );
 q.enqueue( INT_MIN );
 CHECK( ( q.min() == INT_MIN ) && ( q.top() == INT_MIN ) );
 CHECK( q.dequeue() == INT_MIN && q.empty() );
 for( int k = 0 ; k < 40 ; ++k )
  q.enqueue( k % 2 ? INT_MAX : 7 );
 for( int k = 0 ; k < 40 ; ++k ) {
  CHECK( q.min() == ( k < 39 ? 7 : INT_MAX ) );
  CHECK( q.dequeue() == ( k % 2 ? INT_MAX : 7 ) );
  }
 CHECK_THROWS( q.dequeue() , contract_violation );

 MinDeque< int > d;
 CHECK_THROWS( d.pop_front() , contract_violation );
 CHECK_THROWS( d.pop_back() , contract_violation );
 CHECK_THROWS( d.front() , contract_violation );
 CHECK_THROWS( d.back() , contract_violation );
 CHECK_THROWS( d.min() , contract_violation );
 d.push_front( INT_MAX );
 CHECK( ( d.min() == INT_MAX ) && ( d.front() == d.back() ) );
 CHECK( d.pop_back() == INT_MAX && d.empty() );
 for( int k = 0 ; k < 30 ; ++k ) {
  d.push_front( 5 );
  d.push_back( 5 );
  }
 for( int k = 0 ; k < 60 ; ++k ) {
  CHECK( d.min() == 5 );
  CHECK( ( k % 2 ? d.pop_back() : d.pop_front() ) == 5 );
  }
 CHECK_THROWS( d.pop_back() , contract_violation );
 d.push_back( INT_MIN );
 d.push_back( INT_MAX );
 CHECK( d.pop_front() == INT_MIN && d.min() == INT_MAX );

 RandomQueue< int > u( 3 );
 CHECK_THROWS( u.pop() , contract_violation );
 CHECK_THROWS( u.sample() , contract_violation );
 CHECK_THROWS( u.uniform( 0 ) , contract_violation );
 u.push( INT_MIN );
 CHECK( ( u.sample() == INT_MIN ) && ( u.pop() == INT_MIN ) && u.empty() );
 for( int k = 0 ; k < 20 ; ++k )
  u.push( INT_MAX );
 for( int k = 0 ; k < 20 ; ++k )
  CHECK( u.pop() == INT_MAX );
 CHECK_THROWS( u.pop() , contract_violation );
 CHECK( u.uniform( 1 ) == 0 );
 }

ADS_TEST( "ods-ex1.5.bag-edges" )
{
 // the empty bag, a removal of an absent item, copies and moves
 Bag< int > b;
 CHECK( b.empty() && ( b.size() == 0 ) && ( b.distinct() == 0 ) );
 CHECK( ! b.remove( 3 ) && ( b.find( 3 ) == nullptr ) );
 CHECK( b.findAll( 3 ).empty() && ( b.count( 3 ) == 0 ) );
 for( int k = 0 ; k < 100 ; ++k )
  b.insert( k % 2 ? INT_MIN : INT_MAX );
 CHECK( ( b.size() == 100 ) && ( b.distinct() == 2 ) );
 Bag< int > c( b );
 CHECK( ( c.count( INT_MIN ) == 50 ) && ( c.count( INT_MAX ) == 50 ) );
 Bag< int > m( std::move( c ) );
 CHECK( ( m.size() == 100 ) && ( m.count( INT_MIN ) == 50 ) );
 c = m;
 CHECK( ( c.size() == 100 ) && ( c.distinct() == 2 ) );
 for( int k = 0 ; k < 50 ; ++k )
  CHECK( m.remove( INT_MIN ) );
 CHECK( ! m.remove( INT_MIN ) && ( m.size() == 50 ) && ( m.distinct() == 1 ) );
 CHECK( ( b.size() == 100 ) && ( c.count( INT_MIN ) == 50 ) );  // apart
 Bag< int > e;
 e = std::move( m );
 CHECK( ( e.size() == 50 ) && ( e.count( INT_MAX ) == 50 ) );
 Bag< Record , RecordHash > r;  // equal by key, kept in order
 r.insert( { 1 , 10 } );
 r.insert( { 1 , 20 } );
 CHECK( ( r.find( { 1 , 0 } )->payload == 10 ) && r.remove( { 1 , 0 } ) );
 CHECK( ( r.findAll( { 1 , 0 } ).size() == 1 ) &&
	( r.find( { 1 , 0 } )->payload == 10 ) );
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
/*------------------------- End File ods_lists.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
