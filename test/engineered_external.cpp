/*--------------------------------------------------------------------------*/
/*--------------------- File engineered_external.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tests of the files of records on the disk, beyond the book: RecordFile at
 * its limits (a file that is not there, an empty one, records appended by
 * pieces, records larger than the buffer of a scan), RecordWriter with a
 * buffer of one record, flushed by its destructor, kept by the thousand
 * at once and filling its records in place with their padding 0 on the
 * file, TempDirectory removed with its files, the errors of a path that
 * cannot be written and a record left partial at the end of a file, a
 * writer that mixes emplace() and push() with at most its b records held
 * and one whose last records cannot be written counted by lost(),
 * MappedFile on a missing file, on an empty one and through its copies and
 * its offers, the adoption of its bytes ended at the last item, so that a
 * vector cleared and resized over them holds zeros, and the counts of the
 * external sorts on extreme parameters, which neither wrap nor loop, at the
 * level 3 of the contracts.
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

#include "ADS/external/ExternalSorting.h"
#include "ADS/external/MappedFile.h"
#include "ADS/external/RecordFile.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*------------------------------- TESTS ------------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace ADS;

namespace
{

/// a record of 40 bytes, with padding inside, as a node of a search
struct Rec
{
 std::uint64_t key;
 std::uint32_t g;
 std::uint8_t op;
 std::array< std::uint64_t , 3 > tail;
 };

/// the record of the key \f$ k \f$
Rec rec( std::uint64_t k )
{
 return(
   Rec{ k , std::uint32_t( k * 3 ) , std::uint8_t( k % 7 ) ,
	{ k , ~k , k * k } } );
 }

/// whether the two records hold the same fields
bool same( const Rec & a , const Rec & b )
{
 return( ( a.key == b.key ) && ( a.g == b.g ) && ( a.op == b.op ) &&
	  ( a.tail == b.tail ) );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/

ADS_TEST( "record-file-empty" )
{
 TempDirectory dir;
 RecordFile< std::uint64_t > f( dir / "none.dat" );
 CHECK( f.size() == 0 );  // not on the disk
 CHECK( f.empty() );
 CHECK( f.readAll().empty() );
 std::size_t calls = 0;
 f.forEach( [ & ]( std::uint64_t ) { ++calls; } );
 CHECK( calls == 0 );
 f.append( nullptr , 0 );  // makes it, empty
 CHECK( std::filesystem::exists( f.path() ) );
 CHECK( f.empty() );
 f.remove();
 CHECK( ! std::filesystem::exists( f.path() ) );
 f.remove();  // gone already: nothing
 f.clear();   // made again, empty
 CHECK( std::filesystem::exists( f.path() ) && f.empty() );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "record-file-append" )
{
 TempDirectory dir;
 RecordFile< Rec > f( dir / "recs.dat" );
 std::vector< Rec > all;
 std::mt19937_64 rng( 7 );
 for( std::size_t piece = 0 ; piece < 50 ; ++piece ) {
  std::vector< Rec > v( rng() % 300 );  // pieces of 0 to 299
  for( auto & x : v )
   x = rec( rng() );
  f.append( v.data() , v.size() );
  all.insert( all.end() , v.begin() , v.end() );
  CHECK( f.size() == all.size() );
  }
 for( std::size_t buffer :
      { std::size_t( 1 ) , std::size_t( 7 ) , all.size() , all.size() + 1 ,
	RecordFile< Rec >::defaultBuffer } ) {
  std::size_t i = 0;
  bool ok = true;
  f.forEach( [ & ]( const Rec & x ) { ok = ok && same( x , all[ i++ ] ); } ,
	     buffer );
  CHECK( ok && ( i == all.size() ) );
  }
 const auto back = f.readAll();
 CHECK( back.size() == all.size() );
 for( std::size_t i = 0 ; i < all.size() ; ++i )
  CHECK( same( back[ i ] , all[ i ] ) );
 RecordFile< Rec > g( f.path() );  // the same file, reopened
 CHECK( g.size() == all.size() );
 f.clear();
 CHECK( f.empty() && g.empty() );
 CHECK_THROWS( f.forEach( []( const Rec & ) { } , 0 ) , contract_violation );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "record-writer" )
{
 TempDirectory dir;
 RecordFile< std::uint32_t > f( dir / "w.dat" );
 {
  RecordWriter< std::uint32_t > w( f , 1 );  // a write per record
  for( std::uint32_t i = 0 ; i < 100 ; ++i ) {
   w.push( i );
   CHECK( w.pending() == 0 );
   CHECK( f.size() == i + 1 );
   }
  }
 {
  RecordWriter< std::uint32_t > w( f , 64 );
  for( std::uint32_t i = 100 ; i < 1000 ; ++i )
   w.push( i );
  CHECK( w.pending() == 900 % 64 );
  CHECK( f.size() == 100 + 900 - 900 % 64 );
  RecordWriter< std::uint32_t > m( std::move( w ) );  // the buffer moves
  CHECK( m.pending() == 900 % 64 );
  }  // flushed by m only
 const auto v = f.readAll();
 std::vector< std::uint32_t > expect( 1000 );
 std::iota( expect.begin() , expect.end() , 0u );
 CHECK( v == expect );
 CHECK_THROWS( RecordWriter< std::uint32_t >( f , 0 ) , contract_violation );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "record-writer-mixed" )
{
 // emplace() fills the buffer of b = 3 records and leaves it full; the
 // push() after it writes the 3 first, so that the writer never holds 4
 TempDirectory dir;
 RecordFile< std::uint32_t > f( dir / "m.dat" );
 RecordWriter< std::uint32_t > w( f , 3 );
 for( std::uint32_t i = 0 ; i < 3 ; ++i )
  w.emplace() = i;
 CHECK( ( w.pending() == 3 ) && ( f.size() == 0 ) );
 w.push( 3 );
 CHECK( ( w.pending() == 1 ) && ( f.size() == 3 ) );
 w.push( 4 );
 w.push( 5 );  // full again: written by the push itself
 CHECK( ( w.pending() == 0 ) && ( f.size() == 6 ) );
 w.emplace() = 6;
 w.flush();
 CHECK( f.readAll() ==
	std::vector< std::uint32_t >( { 0 , 1 , 2 , 3 , 4 , 5 , 6 } ) );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "record-writer-lost" )
{
 // a writer whose file cannot be written: its flush() throws and keeps
 // the buffer, and its destructor counts the records it could not write
 TempDirectory dir;
 RecordFile< std::uint64_t > f( dir / "no-dir" / "x.dat" );
 {
  RecordWriter< std::uint64_t > w( f , 8 );
  for( std::uint64_t i = 0 ; i < 5 ; ++i )
   w.push( i );
  CHECK_THROWS( w.flush() , std::runtime_error );
  CHECK( w.pending() == 5 );
  }
 CHECK( f.lost() == 5 );
 RecordFile< std::uint64_t > g( dir / "y.dat" );
 {
  RecordWriter< std::uint64_t > w( g , 8 );
  w.push( 1 );
  }
 CHECK( ( g.lost() == 0 ) && ( g.size() == 1 ) );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "record-writer-emplace" )
{
 // a record of 16 bytes, 4 of them padding: those filled in place by
 // emplace() reach the file with 0 there, also across the writes of the
 // buffer and mixed with push(); aligned to 8 also where a uint64_t is
 // aligned to 4, as on i386
 struct alignas( 8 ) Pad
 {
  std::uint64_t a;
  std::uint32_t b;
  };
 static_assert( sizeof( Pad ) == 16 );
 TempDirectory dir;
 RecordFile< Pad > f( dir / "e.dat" );
 constexpr std::size_t n = 100;
 {
  RecordWriter< Pad > w( f , 8 );
  for( std::size_t i = 0 ; i < n ; ++i ) {
   Pad & r = w.emplace();
   CHECK( w.pending() == ( i % 8 ) + 1 );  // full at the next call only
   r.a = 3 * i;
   r.b = std::uint32_t( i );
   }
  CHECK( f.size() == n - 4 );
  }  // the last 4 flushed by the destructor
 CHECK( f.size() == n );
 std::vector< unsigned char > bytes( n * sizeof( Pad ) );
 std::ifstream( f.path() , std::ios::binary )
   .read( reinterpret_cast< char * >( bytes.data() ) ,
	  std::streamsize( bytes.size() ) );
 bool ok = true;
 for( std::size_t i = 0 ; i < n ; ++i ) {
  Pad x;
  std::memcpy( &x , bytes.data() + i * sizeof( Pad ) , sizeof( Pad ) );
  ok = ok && ( x.a == 3 * i ) && ( x.b == i );
  for( std::size_t j = 12 ; j < 16 ; ++j )
   ok = ok && ( bytes[ i * sizeof( Pad ) + j ] == 0 );
  }
 CHECK( ok );

 // push() and emplace() mixed: the order and the count of the records
 f.clear();
 {
  RecordWriter< Pad > w( f , 3 );
  for( std::uint32_t i = 0 ; i < 50 ; ++i )
   if( i % 3 == 1 )
    w.push( Pad{ i , i } );
   else {
    Pad & r = w.emplace();
    r.a = i;
    r.b = i;
    }
  w.flush();
  CHECK( w.pending() == 0 );
  }
 const auto v = f.readAll();
 CHECK( v.size() == 50 );
 ok = true;
 for( std::size_t i = 0 ; i < v.size() ; ++i )
  ok = ok && ( v[ i ].a == i ) && ( v[ i ].b == i );
 CHECK( ok );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "record-writer-many-files" )
{
 // more writers than the descriptors a process may hold (1024 by default
 // on Linux), each with records in its buffer: a file is opened only to
 // write a buffer
 TempDirectory dir;
 constexpr std::size_t n = 3000;
 std::vector< RecordFile< std::uint64_t > > files;
 files.reserve( n );
 for( std::size_t i = 0 ; i < n ; ++i )
  files.emplace_back( dir / ( "b" + std::to_string( i ) + ".dat" ) );
 std::vector< RecordWriter< std::uint64_t > > ws;
 ws.reserve( n );
 for( auto & f : files )
  ws.emplace_back( f , 4 );
 for( std::uint64_t k = 0 ; k < 10 * n ; ++k )
  ws[ k % n ].push( k );
 for( auto & w : ws )
  w.flush();
 bool ok = true;
 for( std::size_t i = 0 ; i < n ; ++i ) {
  const auto v = files[ i ].readAll();
  ok = ok && ( v.size() == 10 );
  for( std::size_t j = 0 ; ok && ( j < v.size() ) ; ++j )
   ok = ( v[ j ] == i + j * n );
  }
 CHECK( ok );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "record-file-large-records" )
{
 // records of 2 MB, larger than the buffer of 1 MB: one record per read
 using Big = std::array< std::uint64_t , 1 << 18 >;
 static_assert( RecordFile< Big >::defaultBuffer == 1 );
 TempDirectory dir;
 RecordFile< Big > f( dir / "big.dat" );
 std::vector< Big > v( 3 );
 for( std::size_t r = 0 ; r < v.size() ; ++r )
  for( std::size_t i = 0 ; i < v[ r ].size() ; ++i )
   v[ r ][ i ] = r * 1000003 + i;
 f.append( v.data() , v.size() );
 CHECK( f.size() == 3 );
 std::size_t r = 0;
 bool ok = true;
 f.forEach( [ & ]( const Big & x ) { ok = ok && ( x == v[ r++ ] ); } );
 CHECK( ok && ( r == 3 ) );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "temp-directory" )
{
 std::filesystem::path p , q;
 {
  TempDirectory dir( {} , "ads-test-" );
  p = dir.path();
  CHECK( std::filesystem::is_directory( p ) );
  CHECK( p.filename().string().rfind( "ads-test-" , 0 ) == 0 );
  TempDirectory other;  // a name of its own
  CHECK( other.path() != p );
  std::filesystem::create_directories( dir / "sub" );
  RecordFile< int > f( dir.path() / "sub" / "x.dat" );
  const int x[] = { 1 , 2 , 3 };
  f.append( x , 3 );
  TempDirectory moved( std::move( other ) );  // removed once, by moved
  q = moved.path();
  CHECK( std::filesystem::is_directory( q ) );
  }
 CHECK( ! std::filesystem::exists( p ) );  // with what it held
 CHECK( ! std::filesystem::exists( q ) );
 TempDirectory outer;  // a parent not there yet
 {
  TempDirectory nested( outer.path() / "a" / "b" );
  CHECK( std::filesystem::is_directory( nested.path() ) );
  }
 CHECK( std::filesystem::is_directory( outer.path() / "a" / "b" ) );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "record-file-errors" )
{
 TempDirectory dir;
 RecordFile< int > f( dir / "missing-dir" / "x.dat" );  // no such directory
 const int x = 1;
 CHECK_THROWS( f.append( &x , 1 ) , std::runtime_error );
 CHECK_THROWS( f.clear() , std::runtime_error );
 CHECK_THROWS( f.append( nullptr , 1 ) , contract_violation );
 RecordFile< int > d( dir.path() );  // a directory, not a file
 CHECK_THROWS( d.append( &x , 1 ) , std::runtime_error );
 }

/*--------------------------------------------------------------------------*/

/// the bytes \f$ b \f$ written as the whole file at \f$ p \f$
static void writeBytes( const std::filesystem::path & p ,
			const std::string & b )
{
 std::ofstream out( p , std::ios::binary | std::ios::trunc );
 out.write( b.data() , std::streamsize( b.size() ) );
 }

ADS_TEST( "record-file-partial-record" )
{
 TempDirectory dir;
 RecordFile< std::uint32_t > f( dir / "partial.dat" );
 const std::uint32_t a[] = { 11 , 22 };
 f.append( a , 2 );
 // 2 bytes of a third record, as an interrupted write leaves them
 std::ofstream( f.path() , std::ios::binary | std::ios::app ).write( "xy" ,
								     2 );
 CHECK( std::filesystem::file_size( f.path() ) == 10 );
 CHECK( f.size() == 2 );
 CHECK( f.readAll() == std::vector< std::uint32_t >( { 11 , 22 } ) );
 std::size_t calls = 0;
 f.forEach( [ & ]( std::uint32_t ) { ++calls; } , 1 );
 CHECK( calls == 2 );
 // an append goes after the whole records, the partial one dropped
 const std::uint32_t c = 33;
 f.append( &c , 1 );
 CHECK( f.size() == 3 );
 CHECK( f.readAll() == std::vector< std::uint32_t >( { 11 , 22 , 33 } ) );
 {
  RecordWriter< std::uint32_t > w( f , 4 );
  std::ofstream( f.path() , std::ios::binary | std::ios::app ).write( "z" ,
								      1 );
  w.push( 44 );
  }
 CHECK( f.readAll() == std::vector< std::uint32_t >( { 11 , 22 , 33 , 44 } ) );
 // a file shorter than one record has none
 writeBytes( f.path() , "abc" );
 CHECK( f.size() == 0 && f.empty() && f.readAll().empty() );
 f.append( &c , 1 );
 CHECK( f.readAll() == std::vector< std::uint32_t >( { 33 } ) );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "record-file-contracts" )
{
 TempDirectory dir;
 RecordFile< int > f( dir / "c.dat" );
 const int x[] = { 1 , 2 , 3 };
 f.append( x , 3 );
 CHECK_THROWS( f.forEach( []( int ) { } , 0 ) , contract_violation );
 CHECK_THROWS( RecordWriter< int >( f , 0 ) , contract_violation );
 // a copy of a RecordFile names the same file
 RecordFile< int > g = f;
 g.append( x , 1 );
 CHECK( f.size() == 4 && g.readAll() == f.readAll() );
 // a moved writer writes its buffer once, by its new owner
 {
  RecordWriter< int > w( f , 8 );
  w.push( 7 );
  RecordWriter< int > v( std::move( w ) );
  CHECK( v.pending() == 1 );
  }
 CHECK( f.size() == 5 && f.readAll().back() == 7 );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "mapped-file" )
{
 TempDirectory dir;
 // no file: no mapping and nothing held
 const MappedFile none;
 CHECK( ! none && none.bytes().empty() && ! none.mapped() );
 CHECK( ! none.holds( &none ) && none.take( 1 ) == nullptr );
 CHECK_THROWS( none.offer( nullptr , 1 ) , contract_violation );
 CHECK_THROWS( MappedFile( dir / "missing.ads" ) , PersistError );
 // a file of 0 bytes: a file, with no byte, mapped or not
 writeBytes( dir / "empty.ads" , "" );
 const MappedFile e( dir / "empty.ads" );
 CHECK( bool( e ) && e.bytes().empty() && ! e.holds( &e ) );
 CHECK( e.take( 0 ) == nullptr );
 CHECK_THROWS( e.offer( &dir , 1 ) , contract_violation );
 // a file of 5000 bytes, on a page if mapped, on a line of the cache if
 // read
 std::string b( 5000 , '\0' );
 for( std::size_t i = 0 ; i < b.size() ; ++i )
  b[ i ] = char( i * 7 );
 writeBytes( dir / "data.ads" , b );
 MappedFile m( dir / "data.ads" );
 const auto s = m.bytes();
 CHECK( s.size() == b.size() &&
	std::memcmp( s.data() , b.data() , b.size() ) == 0 );
 const auto at = reinterpret_cast< std::uintptr_t >( s.data() );
 CHECK( at % ( m.mapped() ? 4096 : 64 ) == 0 );
 CHECK( m.holds( s.data() ) && m.holds( s.data() + s.size() - 1 ) );
 CHECK( ! m.holds( s.data() + s.size() ) );
 // a write stays in the process
 s[ 0 ] = std::byte( 0x5A );
 CHECK( MappedFile( dir / "data.ads" ).bytes()[ 0 ] == std::byte( b[ 0 ] ) );
 // an offer is taken once, and only at its size
 m.offer( s.data() + 64 , 128 );
 CHECK( m.take( 64 ) == nullptr );
 CHECK( m.take( 128 ) == s.data() + 64 && m.take( 128 ) == nullptr );
 CHECK_THROWS( m.offer( &dir , 8 ) , contract_violation );
 // the copies share the mapping, which outlives the first of them
 MappedFile c = m;
 CHECK( c == m && c.bytes().data() == s.data() );
 c.offer( s.data() , 8 );  // one offer, seen by every copy
 CHECK( m.take( 8 ) == s.data() );
 const MappedFile & self = c;
 c = self;  // a copy onto itself keeps the mapping
 CHECK( c == m );
 MappedFile v = std::move( m );
 CHECK( ! m && v == c );
 m = std::move( v );
 CHECK( m == c && ! v );
 m = MappedFile();
 CHECK( ! m && c.bytes()[ 0 ] == std::byte( 0x5A ) );
 c = e;  // the last copy released, the other mapping shared
 CHECK( c == e && c.bytes().empty() );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "mapped-file-adoption" )
{
 // a vector made over 64 words of a file keeps their bytes; cleared and
 // resized within its capacity, over the same bytes, it holds zeros, the
 // adoption having ended with its last item
 TempDirectory dir;
 std::string b( 64 * 8 , '\0' );
 for( std::size_t i = 0 ; i < b.size() ; ++i )
  b[ i ] = char( 1 + i % 251 );
 writeBytes( dir / "words.ads" , b );
 const MappedFile m( dir / "words.ads" );
 auto * p = m.bytes().data();
 using A = MappableAllocator< std::uint64_t >;
 m.offer( p , b.size() );
 std::vector< std::uint64_t , A > v{ A( m ) };
 v.reserve( 64 );
 CHECK( static_cast< void * >( v.data() ) == p );
 v.resize( 64 );
 CHECK( std::memcmp( v.data() , b.data() , b.size() ) == 0 );
 CHECK( ! m.adopting( p , 8 ) );  // ended
 v.clear();
 v.resize( 64 );
 CHECK( static_cast< void * >( v.data() ) == p );
 bool zeros = true;
 for( const std::uint64_t w : v )
  zeros = zeros && ( w == 0 );
 CHECK( zeros );
 // an offer withdrawn leaves nothing to take and nothing adopted
 m.offer( p , 16 );
 m.withdraw();
 CHECK( ( m.take( 16 ) == nullptr ) && ! m.adopting( p , 8 ) );
 }

/*--------------------------------------------------------------------------*/

ADS_TEST( "external-sort-extremes" )
{
 // counts that do not fit in 64 bits are 2^64 - 1, and the levels of the
 // merges are counted with no product past the runs, however large k
 constexpr std::size_t N = std::numeric_limits< std::size_t >::max();
 constexpr std::uint64_t TOP = std::numeric_limits< std::uint64_t >::max();
 const std::uint64_t a = mergeSortIOs( N , 1 , 1 , N / 2 + 1 );
 CHECK( a >= 2 * std::uint64_t( N ) || a == TOP );
 CHECK( mergeSortIOs( N , 4 , 2 , 2 ) >= std::uint64_t( N ) );
 CHECK( mergeSortIOs( 1000 , 100 , 10 , 2 ) == 2 * 100 * ( 1 + 4 ) );
 CHECK( sortingLowerBound( N , 4 , 2 ) >= std::uint64_t( N / 2 ) );
 CHECK( permutingLowerBound( N , 4 , 2 ) >= std::uint64_t( N / 2 ) );
 CHECK( sortingLowerBound( 0 , 4 , 2 ) == 0 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- MAIN ------------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 return( ADS::test::main( argc , argv ) );
 }

/*--------------------------------------------------------------------------*/
/*-------------------- End File engineered_external.cpp --------------------*/
/*--------------------------------------------------------------------------*/
