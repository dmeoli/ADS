/*--------------------------------------------------------------------------*/
/*---------------------------- File Rational.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The exact rational numbers of Knuth (section 4.5.1 of The Art of Computer
 * Programming), beyond the book: a fraction \f$ u / u' \f$ of integers of
 * any length [see `BigInteger.h`] kept in lowest terms, with \f$ u' > 0 \f$.
 * The sum and the product reduce by the greatest common divisors of the
 * smaller numbers, as Henrici suggested, instead of by that of the result:
 * for \f$ u / u' + v / v' \f$, with \f$ d_1 = \gcd( u' , v' ) \f$, the
 * numerator is \f$ t = u ( v' / d_1 ) + v ( u' / d_1 ) \f$ and, with
 * \f$ d_2 = \gcd( t , d_1 ) \f$, the result is
 * \f$ ( t / d_2 ) / ( ( u' / d_1 ) ( v' / d_2 ) ) \f$, already in lowest
 * terms; for the product, \f$ d_1 = \gcd( u , v' ) \f$ and
 * \f$ d_2 = \gcd( u' , v ) \f$ cancel crosswise. Since \f$ d_1 = 1 \f$ with
 * probability about \f$ 6 / \pi^2 \f$, the second gcd is most often
 * skipped, as is a division by a gcd of 1.
 *
 * With `ADS_WITH_GMP` [see `BigInteger.h`], every operation of two
 * fractions, the sum, the difference, the product, the quotient and the
 * comparison, goes to `mpq_add()`, `mpq_sub()`, `mpq_mul()`, `mpq_div()`
 * and `mpq_cmp()` of GMP, which follow the same method of Henrici, at
 * every length: GMP reads the terms as they are, in place, and the terms
 * of the result are copied from the fraction of GMP that receives it; the
 * reductions of the constructor go to GMP through the gcd and the exact
 * quotient of `BigInteger`. Without the macro, and with `ADS_RATIONAL_GMP`
 * defined to 0, `Rational` keeps the code of the book above on the
 * operations of `BigInteger` [see \ref theory_numeric_backends].
 *
 * The contracts [see `Contract.h`]: the denominator and a divisor are not
 * 0; the invariant is \f$ u' > 0 \f$ and \f$ \gcd( u , u' ) = 1 \f$, an
 * audit. The operations are defined in `Rational.tpp`.
 *
 * \see D. E. Knuth, The Art of Computer Programming, vol. 2, 3rd ed.,
 *      Addison-Wesley, 1998, section 4.5.1
 * \see T. Granlund and the GMP development team, GNU MP: The GNU Multiple
 *      Precision Arithmetic Library, version 6.3.0, 2023,
 *      https://gmplib.org/gmp-man-6.3.0.pdf, the layer mpq of the backend
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- DEFINITIONS --------------------------------*/
/*--------------------------------------------------------------------------*/

#ifndef __ADS_Rational
 #define __ADS_Rational
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/numeric/BigInteger.h"

#include <compare>
#include <concepts>
#include <cstddef>
#include <string>
#include <utility>

/// the backend of GMP, with ADS_WITH_GMP: the operations go to the mpq
/// layer of GMP, wherever BigInteger is on GMP
#ifndef ADS_RATIONAL_GMP
 #define ADS_RATIONAL_GMP ADS_BIGINT_GMP
#endif

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

class Rational;

/// the quotient of two fractions, a friend of `Rational` [see below],
/// declared first here, where it can carry the level of its contracts
ADS_LEVEL_TAG inline Rational operator/( const Rational & a ,
					 const Rational & b );

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS Rational ------------------------------*/
/*--------------------------------------------------------------------------*/

/// a fraction in lowest terms, the denominator positive
class Rational
{

/*--------------------------------------------------------------------------*/
 public:
 /// the fraction \f$ \mathit{num} / \mathit{den} \f$, brought to lowest
 /// terms with a positive denominator by one gcd
 /// \pre \f$ \mathit{den} \ne 0 \f$
 ADS_LEVEL_TAG Rational( BigInteger num = 0 , BigInteger den = 1 );

 /// the numerator \f$ u \f$
 [[nodiscard]] const BigInteger & num( void ) const { return( f_num ); }
 /// the denominator \f$ u' > 0 \f$
 [[nodiscard]] const BigInteger & den( void ) const { return( f_den ); }

 /// the text `u/u'`, or `u` when \f$ u' = 1 \f$
 [[nodiscard]] std::string toString( void ) const;

#if defined( ADS_WITH_GMP )
 /// the fraction of GMP \f$ q \f$ (an `mpq_t`), its terms copied [see
 /// `BigInteger::fromGmp()`] and brought to lowest terms if they are not
 /// \pre the denominator of \f$ q \f$ is not 0
 static Rational fromGmp( mpq_srcptr q );

 /// the fraction of the rational \f$ q \f$ of the C++ interface of GMP
 /// (`mpq_class`, or any type whose `get_mpq_t()` gives an `mpq_t`)
 template< class Q >
  requires requires( const Q & q ) {
   { q.get_mpq_t() } -> std::convertible_to< mpq_srcptr >;
   }
 explicit Rational( const Q & q ) : Rational( fromGmp( q.get_mpq_t() ) ) { }

 /// \f$ a \f$ written in the fraction of GMP \f$ q \f$, initialized, in
 /// canonical form
 void toGmp( mpq_ptr q ) const;

 /// \f$ a \f$ as a rational of the C++ interface of GMP, `toGmp<
 /// mpq_class >()`
 template< class Q >
  requires requires( Q & q ) {
   { q.get_mpq_t() } -> std::convertible_to< mpq_ptr >;
   }
 [[nodiscard]] Q toGmp( void ) const {
  Q q;
  toGmp( q.get_mpq_t() );
  return( q );
  }
#endif

 /// the sum \f$ a + b \f$, by the gcds of the smaller numbers
 ///
 /// In pseudocode (the method of Henrici, section 4.5.1 of Knuth, beyond the
 /// book), \f$ a = u / u' \f$ and \f$ b = v / v' \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ a + b \cr
 /// 2 & \quad d_1 \gets \mathrm{gcd}( u' , v' ) \cr
 /// 3 & \quad \textbf{if}\ d_1 = 1\ \textbf{then return}\ ( u v' + v u' ) /
 ///     ( u' v' ) \cr
 /// 4 & \quad t \gets u ( v' / d_1 ) + v ( u' / d_1 ) \cr
 /// 5 & \quad \textbf{if}\ t = 0\ \textbf{then return}\ 0 \cr
 /// 6 & \quad d_2 \gets \mathrm{gcd}( t , d_1 ) \cr
 /// 7 & \quad \textbf{return}\ ( t / d_2 ) / ( ( u' / d_1 ) ( v' / d_2 ) )
 /// \end{array}}
 /// \f]
 friend Rational operator+( const Rational & a , const Rational & b );
 /// the difference \f$ a - b \f$, as \f$ a + ( - b ) \f$
 friend Rational operator-( const Rational & a , const Rational & b );
 /// the product \f$ a b \f$, by the gcds that cancel crosswise
 ///
 /// In pseudocode (section 4.5.1 of Knuth, beyond the book),
 /// \f$ a = u / u' \f$ and \f$ b = v / v' \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ a \cdot b \cr
 /// 2 & \quad \textbf{if}\ u = 0\ \textbf{or}\ v = 0\ \textbf{then return}
 ///     \ 0 \cr
 /// 3 & \quad d_1 \gets \mathrm{gcd}( u , v' );\ d_2 \gets \mathrm{gcd}( u'
 ///     , v ) \cr
 /// 4 & \quad \textbf{return}\ ( ( u / d_1 ) ( v / d_2 ) ) / ( ( u' / d_2 )
 ///     ( v' / d_1 ) )
 /// \end{array}}
 /// \f]
 friend Rational operator*( const Rational & a , const Rational & b );

 /// the quotient \f$ a / b \f$, as \f$ a \f$ times the inverse of \f$ b \f$
 /// \pre \f$ b \ne 0 \f$
 friend Rational operator/( const Rational & a , const Rational & b );

 /// the opposite \f$ - u / u' \f$
 Rational operator-( void ) const;

 /// \f$ a \gets a + b \f$, so that the algorithms templated on their
 /// values, which accumulate by `+=`, run on fractions (since 0.2.0)
 Rational & operator+=( const Rational & b ) { return( *this = *this + b ); }
 /// \f$ a \gets a - b \f$ (since 0.2.0)
 Rational & operator-=( const Rational & b ) { return( *this = *this - b ); }
 /// \f$ a \gets a b \f$ (since 0.2.0)
 Rational & operator*=( const Rational & b ) { return( *this = *this * b ); }
 /// \f$ a \gets a / b \f$ (since 0.2.0)
 /// \pre \f$ b \ne 0 \f$
 Rational & operator/=( const Rational & b ) { return( *this = *this / b ); }

 /// true if the two fractions are equal, i.e., their terms are
 friend bool operator==( const Rational & a , const Rational & b ) = default;
 /// the order of \f$ a \f$ and \f$ b \f$, by the signs and then by
 /// \f$ u v' \f$ against \f$ v u' \f$
 friend std::strong_ordering operator<=>( const Rational & a ,
					  const Rational & b );

/*--------------------------------------------------------------------------*/
 private:
 struct Reduced
 { };  ///< the fraction is already in lowest terms

 /// the fraction \f$ \mathit{num} / \mathit{den} \f$, already in lowest
 /// terms
 ADS_LEVEL_TAG Rational( BigInteger num , BigInteger den , Reduced );

 /// the invariant: \f$ u' > 0 \f$ and \f$ \gcd( u , u' ) = 1 \f$
 [[nodiscard]] bool lowest( void ) const;

#if ADS_RATIONAL_GMP
 /// \f$ q \f$ as the read-only view of \f$ a \f$, its terms in place
 static mpq_srcptr gmpView( mpq_t q , const Rational & a );

 /// \f$ \mathit{op}( a , b ) \f$, a function of the mpq layer of GMP,
 /// on the terms in place
 static Rational gmpApply( const Rational & a , const Rational & b ,
			   void ( *op )( mpq_ptr , mpq_srcptr , mpq_srcptr ) );

 /// the comparison of \f$ a \f$ and \f$ b \f$ by `mpq_cmp()`, in place
 static int gmpCompare( const Rational & a , const Rational & b );
#endif

 BigInteger f_num ,  ///< the numerator
   f_den;           ///< the denominator

 };  // end( class Rational )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/numeric/impl/Rational.tpp"

/*--------------------------------------------------------------------------*/

#endif /* Rational.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File Rational.h ---------------------------*/
/*--------------------------------------------------------------------------*/
