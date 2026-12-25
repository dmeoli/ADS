/*--------------------------------------------------------------------------*/
/*------------------------ File ObservableArray.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of ObservableArray [see `ObservableArray.h`], with their
 * contracts.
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

namespace ADS
{

template< class T , class P >
void ObservableArray< T , P >::erase_bulk( std::span< const std::size_t > I )
{
 ADS_PRE( std::is_sorted( I.begin() , I.end() ) &&
	  ( std::adjacent_find( I.begin() , I.end() ) == I.end() ) &&
	  ( I.empty() || ( I.back() < f_a.size() ) ) );
 if( I.empty() )
  return;
 // the values between two erased indices moved back, in one pass
 std::size_t w = I.front();
 for( std::size_t k = 0 ; k < I.size() ; ++k ) {
  const std::size_t e = k + 1 < I.size() ? I[ k + 1 ] : f_a.size();
  for( std::size_t r = I[ k ] + 1 ; r < e ; ++r )
   f_a[ w++ ] = std::move( f_a[ r ] );
  }
 f_a.erase( f_a.begin() + std::ptrdiff_t( w ) , f_a.end() );
 if constexpr( Subject::template listened< BulkErased > )
  if( f_sub.template live< BulkErased >() ) {
   f_sub.emit( BulkErased{ I } );
   f_sub.audit( *this );
   }
 }

template< class T , class P >
void ObservableArray< T , P >::clear( void )
{
 f_a.clear();
 if constexpr( Subject::template listened< mod::Cleared > )
  if( f_sub.template live< mod::Cleared >() ) {
   f_sub.emit( mod::Cleared{} );
   f_sub.audit( *this );
   }
 }

template< class T , class P >
template< std::input_iterator I >
void ObservableArray< T , P >::assign( I first , I last )
{
 f_a.assign( first , last );
 if constexpr( Subject::template listened< mod::Rebuilt > )
  if( f_sub.template live< mod::Rebuilt >() ) {
   f_sub.emit( mod::Rebuilt{} );
   f_sub.audit( *this );
   }
 }

template< class T , class P >
void ObservableArray< T , P >::setTold( std::size_t i , const T & v )
{
 const Assigned e{ i , f_a[ i ] , v };
 f_a[ i ] = v;
 f_sub.emit( e );
 f_sub.audit( *this );
 }

template< class T , class P >
void ObservableArray< T , P >::pushTold( const T & v )
{
 // the event before the change: v may be an item of the array, which the
 // growth of the vector frees
 const Inserted e{ f_a.size() , f_a.size() , v };
 f_a.push_back( v );
 f_sub.emit( e );
 f_sub.audit( *this );
 }

template< class T , class P >
void ObservableArray< T , P >::popTold( void )
{
 const std::size_t i = f_a.size() - 1;
 const Erased e{ i , i , std::move( f_a[ i ] ) };
 f_a.pop_back();
 f_sub.emit( e );
 f_sub.audit( *this );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------- End File ObservableArray.tpp ----------------------*/
/*--------------------------------------------------------------------------*/
