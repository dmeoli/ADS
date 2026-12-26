/*--------------------------------------------------------------------------*/
/*----------------------- File MultikeyQuickSort.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The sort of MultikeyQuickSort.h, with its contracts.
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

namespace detail
{

/// the character d of s, -1 at its end
inline int keyAt( const std::string & s , std::size_t d )
{
 return( d < s.size() ? int( static_cast< unsigned char >( s[ d ] ) ) : -1 );
 }

/// the sort of A[ lo .. hi ) by the characters from d on
template< StringStore Store >
void mkqs( Store && A , std::size_t lo , std::size_t hi , std::size_t d )
{
 while( hi - lo > 1 ) {
  if( hi - lo <= 10 ) {  // small: insertion from d
   for( std::size_t i = lo + 1 ; i < hi ; ++i )
    for( std::size_t j = i ;
	 ( j > lo ) && ( A[ j ].compare( d , std::string::npos , A[ j - 1 ] ,
					 d ,
					 std::string::npos ) < 0 ) ;
	 --j )
     std::swap( A[ j ] , A[ j - 1 ] );
   return;
   }
  std::swap( A[ lo ] , A[ lo + ( hi - lo ) / 2 ] );
  const int v = keyAt( A[ lo ] , d );         // the pivot character
  std::size_t lt = lo , gt = hi , i = lo + 1;  // < [ lo , lt ) , = , > [ gt ,
  while( i < gt ) {
   const int c = keyAt( A[ i ] , d );
   if( c < v )
    std::swap( A[ lt++ ] , A[ i++ ] );
   else if( c > v )
    std::swap( A[ i ] , A[ --gt ] );
   else
    ++i;
   }
  // the smaller ones and the larger ones by the same character, the equal
  // ones by the next (none if the strings ended there): the largest part
  // iterated, the others by a call, so that the depth of the calls is at
  // most log2 n, whatever the length of the strings
  struct Part
  {
   std::size_t lo , hi , d;
   };
  const Part P[ 3 ] = { { lo , lt , d } ,
			{ gt , hi , d } ,
			{ lt , v >= 0 ? gt : lt , d + 1 } };
  std::size_t m = 0;
  for( std::size_t j = 1 ; j < 3 ; ++j )
   if( P[ j ].hi - P[ j ].lo > P[ m ].hi - P[ m ].lo )
    m = j;
  for( std::size_t j = 0 ; j < 3 ; ++j )
   if( j != m )
    mkqs( A , P[ j ].lo , P[ j ].hi , P[ j ].d );
  lo = P[ m ].lo;
  hi = P[ m ].hi;
  d = P[ m ].d;
  }
 }

}  // end( namespace detail )

template< StringStore Store >
void multikeyQuickSort( Store && A )
{
 const auto before = detail::auditCopy( A );
 detail::mkqs( A , 0 , A.size() , 0 );
 ADS_AUDIT( detail::sortedPermutation( A , before , std::less<>() ) );
 }

// the vectors of the book, by a call of the sort on their storage

ADS_SORT_FORWARD void multikeyQuickSort( std::vector< std::string > & A )
{
 return( multikeyQuickSort( std::move( A ) ) );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*--------------------- End File MultikeyQuickSort.tpp ---------------------*/
/*--------------------------------------------------------------------------*/
