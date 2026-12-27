/*--------------------------------------------------------------------------*/
/*------------------------- File MasterTheorem.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The definitions of the functions of MasterTheorem.h [see MasterTheorem.h].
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

/// \f$ x \f$, or the integer within \f$ 10^{-12} \f$ of it: an exponent
/// computed in floating point that is an integer in exact arithmetic
/// (\f$ \log_{10} 1000 \f$ is 2.9999999999999996)
inline double snapExponent( double x )
{
 const double r = std::round( x );
 return( std::abs( x - r ) < 1e-12 ? r : x );
 }

}  // end( namespace detail )

inline Growth master( double a , double b , double beta , double k )
{
 ADS_PRE( ( a >= 1 ) && ( b > 1 ) );
 const double eps = 1e-12;
 const double alpha = detail::snapExponent( std::log( a ) / std::log( b ) );
 Growth g;
 if( beta < alpha - eps )
  g.p = alpha;
 else if( beta > alpha + eps ) {
  g.p = beta;
  g.q = k;
  }
 else {
  g.p = beta;  // the exact one of the two
  if( k > -1 + eps )
   g.q = k + 1;
  else if( k > -1 - eps )
   g.r = 1;
  }
 return( g );
 }

inline Growth linear( double a , double beta )
{
 ADS_PRE( a >= 1 );
 Growth g;
 if( a <= 1 + 1e-12 )  // a > 1: exponential, as for a >= 2
  g.p = beta + 1;
 else {
  g.c = a;
  g.p = beta;
  g.upper = true;
  }
 return( g );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File MasterTheorem.tpp -----------------------*/
/*--------------------------------------------------------------------------*/
