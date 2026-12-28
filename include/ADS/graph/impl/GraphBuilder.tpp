/*--------------------------------------------------------------------------*/
/*------------------------- File GraphBuilder.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of GraphBuilder [see GraphBuilder.h], with their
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

#include <climits>

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*----------------------------- THE OPERATIONS -----------------------------*/
/*--------------------------------------------------------------------------*/

template< class W >
GraphBuilder< W >::GraphBuilder( int n , bool directed )
    : f_directed( directed ) , f_n( n )
{
 ADS_PRE( n >= 0 );
 }

template< class W >
void GraphBuilder< W >::addEdge( int u , int v , const W & w )
{
 ADS_PRE( ( u >= 0 ) && ( u < f_n ) && ( v >= 0 ) && ( v < f_n ) &&
	  ( u != v ) );
 // the arcs, two for an unoriented edge, below the INT_MAX of the int
 // offsets of the two graphs it makes
 checkLimit( ( f_directed ? 1 : 2 ) * ( f_E.size() + 1 ) ,
	     std::uint64_t( INT_MAX ) - 1 ,
	     "GraphBuilder: INT_MAX arcs or more" );
 f_E.emplace_back( u , v , w );
 }

template< class W >
StaticGraph< W > GraphBuilder< W >::toStaticGraph( void ) const
{
 return( StaticGraph< W >( f_n , f_E , f_directed ) );
 }

template< class W >
ArrayGraph< W > GraphBuilder< W >::toArrayGraph( void ) const
{
 return( ArrayGraph< W >( f_n , f_E , f_directed ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File GraphBuilder.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
