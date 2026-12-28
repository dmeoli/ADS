/*--------------------------------------------------------------------------*/
/*------------------------ File PersistentChain.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of PersistentChain [see `PersistentChain.h`], with their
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

template< class P , class A >
template< class... Args >
typename PersistentChain< P , A >::Chain
PersistentChain< P , A >::push( Chain parent , Args &&... args )
{
 ADS_PRE( depth( parent ) < std::numeric_limits< std::uint32_t >::max() );
 ADS_AUDIT( fresh( parent ) );
 const Link * jump = parent;
 if( parent && parent->jump &&
     ( parent->depth - parent->jump->depth ==
       parent->jump->depth - depth( parent->jump->jump ) ) )
  jump = parent->jump->jump;
 return( f_links.make( parent , jump , std::uint32_t( depth( parent ) + 1 ) ,
			std::in_place , std::forward< Args >( args )... ) );
 }

template< class P , class A >
typename PersistentChain< P , A >::Chain
PersistentChain< P , A >::ancestorAt( Chain x , std::size_t d )
{
 ADS_PRE( d <= depth( x ) );
 while( depth( x ) > d )
  x = ( depth( x->jump ) >= d ) ? x->jump : x->parent;
 return( x );
 }

template< class P , class A >
typename PersistentChain< P , A >::Chain
PersistentChain< P , A >::meet( Chain a , Chain b )
{
 const std::size_t d = std::min( depth( a ) , depth( b ) );
 a = ancestorAt( a , d );
 b = ancestorAt( b , d );
 // at equal depths the jumps go to equal depths: the meet is above the
 // jumps when they differ
 while( a != b )
  if( a->jump != b->jump ) {
   a = a->jump;
   b = b->jump;
   }
  else {
   a = a->parent;
   b = b->parent;
   }
 return( a );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*---------------------- End File PersistentChain.tpp ----------------------*/
/*--------------------------------------------------------------------------*/
