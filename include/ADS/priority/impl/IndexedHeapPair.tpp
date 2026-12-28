/*--------------------------------------------------------------------------*/
/*------------------------ File IndexedHeapPair.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of IndexedHeapPair [see IndexedHeapPair.h], with their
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

template< class K , class Bd , unsigned D , class Sh >
inline void IndexedHeapPair< K , Bd , D , Sh >::push( int id , const K & k ,
						   const Bd & b )
 requires( ! single )
{
 f_key.push( id , k );
 try {
  f_bound.push( id , b );
  }
 catch( ... ) {  // the id out of the first heap again: no change
  f_key.erase( id );
  throw;
  }
 ADS_POST( contains( id ) && ( size() == f_bound.size() ) );
 }

template< class K , class Bd , unsigned D , class Sh >
inline void IndexedHeapPair< K , Bd , D , Sh >::update( int id , const K & k ,
						     const Bd & b )
 requires( ! single )
{
 ADS_PRE( contains( id ) );
 const K old( f_key.key( id ) );  // to put back if the second one throws
 f_key.update( id , k );
 try {
  f_bound.update( id , b );
  }
 catch( ... ) {
  f_key.update( id , old );
  throw;
  }
 }

template< class K , class Bd , unsigned D , class Sh >
inline void IndexedHeapPair< K , Bd , D , Sh >::erase( int id )
{
 ADS_PRE( contains( id ) );
 f_key.erase( id );
 if constexpr( ! single ) {
  f_bound.erase( id );
  ADS_POST( size() == f_bound.size() );
  }
 }

template< class K , class Bd , unsigned D , class Sh >
inline int IndexedHeapPair< K , Bd , D , Sh >::pop( void )
{
 ADS_PRE( ! empty() );
 const int id = f_key.pop().id;
 if constexpr( ! single ) {
  f_bound.erase( id );
  ADS_POST( size() == f_bound.size() );
  }
 return( id );
 }

template< class K , class Bd , unsigned D , class Sh >
inline int IndexedHeapPair< K , Bd , D , Sh >::popMinBound( void )
{
 ADS_PRE( ! empty() );
 if constexpr( single )
  return( pop() );
 else {
  const int id = f_bound.pop().id;
  f_key.erase( id );
  ADS_POST( size() == f_bound.size() );
  return( id );
  }
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------- End File IndexedHeapPair.tpp ----------------------*/
/*--------------------------------------------------------------------------*/
