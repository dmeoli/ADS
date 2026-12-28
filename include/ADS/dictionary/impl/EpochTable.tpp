/*--------------------------------------------------------------------------*/
/*-------------------------- File EpochTable.tpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of EpochTable [see EpochTable.h], with their contracts.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- IMPLEMENTATION -----------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

template< class V , class E , class A >
EpochTable< V , E , A >::EpochTable( std::size_t m , const A & alloc )
    : f_C( m , CA( alloc ) )
{ }

template< class V , class E , class A >
const V * EpochTable< V , E , A >::find( std::size_t k ) const
{
 ADS_PRE( k < f_C.size() );
 const Cell & c = f_C[ k ];
 return( c.epoch == f_epoch ? &c.value : nullptr );
 }

template< class V , class E , class A >
V * EpochTable< V , E , A >::find( std::size_t k )
{
 ADS_PRE( k < f_C.size() );
 Cell & c = f_C[ k ];
 return( c.epoch == f_epoch ? &c.value : nullptr );
 }

template< class V , class E , class A >
template< class Make >
std::pair< V * , bool > EpochTable< V , E ,
				    A >::find_or_insert( std::size_t k ,
							      Make && make )
{
 ADS_PRE( k < f_C.size() );
 Cell & c = f_C[ k ];
 if( c.epoch == f_epoch )
  return( std::pair( &c.value , false ) );
 c.value = make();
 c.epoch = f_epoch;
 ++f_size;
 ADS_INVARIANT( ( f_C.size() > detail::auditFull ) || counted() );
 return( std::pair( &c.value , true ) );
 }

template< class V , class E , class A >
template< class K , class Make >
 requires std::is_pointer_v< V >
std::pair< V , bool > EpochTable< V , E , A >::find_or_insert( const K & ,
							    std::uint64_t hash ,
							    Make && make )
{
 ADS_PRE( hash < f_C.size() );
 Cell & c = f_C[ std::size_t( hash ) ];
 if( c.epoch == f_epoch )
  return( std::pair( c.value , false ) );
 V p = make();
 ADS_POST( p != nullptr );
 c.value = p;
 c.epoch = f_epoch;
 ++f_size;
 ADS_INVARIANT( ( f_C.size() > detail::auditFull ) || counted() );
 return( std::pair( p , true ) );
 }

template< class V , class E , class A >
template< class K >
 requires std::is_pointer_v< V >
V EpochTable< V , E , A >::find( const K & , std::uint64_t hash ) const
{
 ADS_PRE( hash < f_C.size() );
 const Cell & c = f_C[ std::size_t( hash ) ];
 return( c.epoch == f_epoch ? c.value : nullptr );
 }

template< class V , class E , class A >
bool EpochTable< V , E , A >::assign( std::size_t k , const V & v )
{
 ADS_PRE( k < f_C.size() );
 Cell & c = f_C[ k ];
 const bool fresh = c.epoch != f_epoch;
 c.value = v;
 c.epoch = f_epoch;
 f_size += fresh;
 ADS_POST( find( k ) != nullptr );
 ADS_INVARIANT( ( f_C.size() > detail::auditFull ) || counted() );
 return( fresh );
 }

template< class V , class E , class A >
bool EpochTable< V , E , A >::erase( std::size_t k )
{
 ADS_PRE( k < f_C.size() );
 Cell & c = f_C[ k ];
 if( c.epoch != f_epoch )
  return( false );
 c.epoch = 0;
 --f_size;
 ADS_POST( find( k ) == nullptr );
 ADS_INVARIANT( ( f_C.size() > detail::auditFull ) || counted() );
 return( true );
 }

template< class V , class E , class A >
void EpochTable< V , E , A >::clear( void )
{
 f_size = 0;
 if( f_epoch == std::numeric_limits< E >::max() ) {  // all of them used
  for( Cell & c : f_C )
   c.epoch = 0;
  f_epoch = 1;
  }
 else
  ++f_epoch;
 ADS_INVARIANT( ( f_C.size() > detail::auditFull ) || counted() );
 }

template< class V , class E , class A >
void EpochTable< V , E , A >::resize( std::size_t m )
{
 // new places, not a fill of the old ones, so that those of an allocator
 // of 0s are not written [see NoInitAllocator]
 std::vector< Cell , CA >( m , f_C.get_allocator() ).swap( f_C );
 f_size = 0;
 f_epoch = 1;
 }

template< class V , class E , class A >
void EpochTable< V , E , A >::prefetch( std::size_t k ) const
{
 if( k < f_C.size() )
  ADS::detail::prefetchLine( &f_C[ k ] , Locality::Low );
 }

template< class V , class E , class A >
template< class F >
void EpochTable< V , E , A >::forEach( F && f ) const
{
 for( std::size_t k = 0 ; k < f_C.size() ; ++k )
  if( f_C[ k ].epoch == f_epoch )
   f( k , f_C[ k ].value );
 }

template< class V , class E , class A >
bool EpochTable< V , E , A >::counted( void ) const
{
 std::size_t n = 0;
 for( const Cell & c : f_C )
  n += ( c.epoch == f_epoch );
 return( n == f_size );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File EpochTable.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
