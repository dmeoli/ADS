/*--------------------------------------------------------------------------*/
/*-------------------------- File MappedFile.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of MappedFile [see MappedFile.h], with their contracts.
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

#include <cerrno>
#include <fstream>
#include <memory>
#include <new>
#include <string>
#include <system_error>
#include <utility>

#include "ADS/Namespace.h"

// the mapping by Boost.Interprocess, with ADS_WITH_BOOST
#if defined( ADS_WITH_BOOST ) && ! defined( ADS_MAPPEDFILE_BOOST )
 #define ADS_MAPPEDFILE_BOOST 1
#endif
#ifndef ADS_MAPPEDFILE_BOOST
 #define ADS_MAPPEDFILE_BOOST 0
#endif
#if ADS_MAPPEDFILE_BOOST
 #include <boost/interprocess/file_mapping.hpp>
 #include <boost/interprocess/mapped_region.hpp>
#endif

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*---------------------- THE MAPPING, ON BOOST OR NOT ----------------------*/
/*--------------------------------------------------------------------------*/

namespace detail
{

// the mapping of a file, whose code changes with Boost, in the inline
// namespace of ADS_MAPPEDFILE_BOOST [see Namespace.h], so that a unit with
// Boost and one without get two functions, each with its own release, and
// MappedFile stays one class for both
ADS_CONFIG_BEGIN( mappedfile_boost , ADS_MAPPEDFILE_BOOST )

/// gives the region \f$ r \f$ of `MappedFile` the bytes of the file
/// \f$ p \f$, of `r.size` bytes when they are read, mapped by Boost where
/// it is there (their number then that of the mapping) and otherwise read
/// into a block aligned to `Page`, and the function that releases them;
/// on a failure \f$ r \f$ holds nothing to release, and `fail` throws
template< std::size_t Page , class R , class F >
void mapRegion( R & r , const std::filesystem::path & p , const F & fail )
{
#if ADS_MAPPEDFILE_BOOST
 namespace bi = boost::interprocess;
 try {  // the mapping outlives the handle of the file
  const bi::file_mapping f( p.string().c_str() , bi::read_only );
  std::unique_ptr< bi::mapped_region > m(
    new bi::mapped_region( f , bi::copy_on_write ) );
  r.base = static_cast< std::byte * >( m->get_address() );
  r.size = m->get_size();  // the file as mapped, not as it was measured
  r.system = true;
  r.drop = []( R & q ) {
   delete static_cast< bi::mapped_region * >( q.handle );
   };
  r.handle = m.release();
  }
 catch( const bi::interprocess_exception & e ) {
  throw( PersistError( "ADS: " + p.string() +
		       ": cannot map the file: " + e.what() ) );
  }
 ( void )fail;
#else
 std::ifstream in( p , std::ios::binary );
 std::unique_ptr< std::byte , void ( * )( std::byte * ) > b(
   static_cast< std::byte * >(
     ::operator new( r.size , std::align_val_t( Page ) ) ) ,
   []( std::byte * q ) { ::operator delete( q ,
					    std::align_val_t( Page ) ); } );
 if( ! in.read( reinterpret_cast< char * >( b.get() ) ,
		std::streamsize( r.size ) ) )
  fail( "cannot read the file" , EIO );
 r.base = b.release();
 r.drop = []( R & q ) {
  ::operator delete( q.base , std::align_val_t( Page ) );
  };
#endif
 }

ADS_CONFIG_END

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS MappedFile ----------------------------*/
/*--------------------------------------------------------------------------*/

inline MappedFile::MappedFile( const std::filesystem::path & p )
{
 const auto fail = [ & ]( const char * what , int e ) {
  throw( PersistError( "ADS: " + p.string() + ": " + what + ": " +
		       std::generic_category().message( e ) ) );
  };
 std::error_code ec;
 const auto n = std::filesystem::file_size( p , ec );
 if( ec )
  fail( "cannot open the file" , ec.value() );
 // the region owned until it holds its bytes, so that a failure, or a
 // bad_alloc, leaks nothing
 auto r = std::make_unique< Region >();
 r->size = std::size_t( n );
 if( r->size > 0 )
  detail::mapRegion< kPage >( *r , p , fail );
 f_r = r.release();
 }

/*--------------------------------------------------------------------------*/

inline MappedFile::MappedFile( const MappedFile & o ) noexcept : f_r( o.f_r )
{
 if( f_r )
  f_r->refs.fetch_add( 1 , std::memory_order_relaxed );
 }

/*--------------------------------------------------------------------------*/

inline MappedFile::MappedFile( MappedFile && o ) noexcept
    : f_r( std::exchange( o.f_r , nullptr ) )
{ }

/*--------------------------------------------------------------------------*/

inline MappedFile & MappedFile::operator=( const MappedFile & o ) noexcept
{
 if( f_r != o.f_r ) {
  if( o.f_r )
   o.f_r->refs.fetch_add( 1 , std::memory_order_relaxed );
  release();
  f_r = o.f_r;
  }
 return( *this );
 }

/*--------------------------------------------------------------------------*/

inline MappedFile & MappedFile::operator=( MappedFile && o ) noexcept
{
 if( this != &o ) {
  release();
  f_r = std::exchange( o.f_r , nullptr );
  }
 return( *this );
 }

/*--------------------------------------------------------------------------*/

inline MappedFile::~MappedFile( void )
{
 release();
 }

/*--------------------------------------------------------------------------*/

inline void MappedFile::release( void ) noexcept
{
 if( ( ! f_r ) ||
     ( f_r->refs.fetch_sub( 1 , std::memory_order_acq_rel ) != 1 ) ) {
  f_r = nullptr;
  return;
  }
 if( f_r->drop )
  f_r->drop( *f_r );
 delete f_r;
 f_r = nullptr;
 }

/*--------------------------------------------------------------------------*/

inline std::span< std::byte > MappedFile::bytes( void ) const
{
 if( ! f_r )
  return( std::span< std::byte >() );
 return( std::span< std::byte >( f_r->base , f_r->size ) );
 }

/*--------------------------------------------------------------------------*/

inline bool MappedFile::mapped( void ) const
{
 return( f_r && f_r->system );
 }

/*--------------------------------------------------------------------------*/

inline bool MappedFile::holds( const void * p ) const
{
 if( ( ! f_r ) || ( ! f_r->base ) )
  return( false );
 const auto * b = static_cast< const std::byte * >( p );
 return( ( b >= f_r->base ) && ( b < f_r->base + f_r->size ) );
 }

/*--------------------------------------------------------------------------*/

inline void MappedFile::offer( void * p , std::size_t m ) const
{
 ADS_PRE( f_r && holds( p ) );
 f_r->offered = p;
 f_r->offeredSize = m;
 }

/*--------------------------------------------------------------------------*/

inline void * MappedFile::take( std::size_t m ) const
{
 if( ( ! f_r ) || ( ! f_r->offered ) || ( f_r->offeredSize != m ) )
  return( nullptr );
 f_r->adopted = static_cast< std::byte * >( f_r->offered );
 f_r->adoptedEnd = f_r->adopted + m;
 return( std::exchange( f_r->offered , nullptr ) );
 }

/*--------------------------------------------------------------------------*/

inline bool MappedFile::adopting( const void * p , std::size_t s ) const
{
 if( ( ! f_r ) || ( ! f_r->adopted ) )
  return( false );
 const auto * b = static_cast< const std::byte * >( p );
 if( ( b < f_r->adopted ) || ( b >= f_r->adoptedEnd ) )
  return( false );
 if( b + s >= f_r->adoptedEnd )  // the last item: the adoption ends
  f_r->adopted = f_r->adoptedEnd = nullptr;
 return( true );
 }

/*--------------------------------------------------------------------------*/

inline void MappedFile::withdraw( void ) const noexcept
{
 if( f_r ) {
  f_r->offered = nullptr;
  f_r->adopted = f_r->adoptedEnd = nullptr;
  }
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File MappedFile.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
