/*--------------------------------------------------------------------------*/
/*------------------------- File RowFingerprint.h --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The fingerprints of the rows of doubles, beyond the book: a hash of 64
 * bits of a dense row \f$ ( x_0 , \dots , x_{n-1} ) \f$ or of a sparse one,
 * its indices and values \f$ ( j_k , v_k ) \f$ in their order, for finding
 * the rows already seen, e.g., a cut generated twice, by a table of the
 * fingerprints; `sameRow()` then tells whether two rows with the same
 * fingerprint are really equal.
 *
 * The values are compared as numbers, not as bit patterns: \f$ +0 \f$ and
 * \f$ -0 \f$ are equal, and so are all the NaNs (whatever their sign and
 * payload), which the comparison of the doubles does not do. A value is
 * hence mapped to a canonical word before it is hashed: 0 for both zeros,
 * the quiet NaN \f$ 7FF8 \ldots 0_{16} \f$ for every NaN, its own bits
 * otherwise; two rows equal in this sense have the same words, hence the
 * same fingerprint. The words are canonical a block of 64 at a time, by
 * comparisons and blends that the compiler turns into vector operations,
 * and each block of 512 bytes goes through `hashBytes()` [see
 * `FastHash.h`], the hash of the previous block as its seed, so that a row
 * costs about what its bytes cost to hash; a sparse row hashes its indices,
 * as bytes, then its values.
 *
 * Two rows with different words collide with probability about
 * \f$ 2^{-64} \f$ for a hash that behaves at random, so that a table of
 * \f$ k \f$ fingerprints holds a false match with probability about
 * \f$ k^2 2^{-65} \f$ [the birthday bound]; but `hashBytes()` is not
 * cryptographic, so a match is confirmed by `sameRow()`, in time linear in
 * the row: first a comparison of the bytes of the two rows, which the
 * library does by vectors and which settles the common case of two copies
 * of the same row, then, if some byte differs, the comparison of the
 * values as numbers. The fingerprint of a dense row differs from that of
 * the same row as a sparse one, except for the empty row, whose two
 * fingerprints are both `hashBytes()` of no byte, and the order of the
 * indices of a sparse row counts.
 *
 * The quantized fingerprints (since 0.2.0) make equal also the rows whose
 * values differ by the rounding errors, e.g., the same cut computed twice
 * along two paths: each value goes through `quantize()`, i.e., it is rounded
 * to the nearest point of a grid that is relative down to a threshold and
 * absolute below it, both of steps that are powers of 2, and the rows are
 * then hashed as above, so that two rows whose values have the same
 * quantized values have the same fingerprint; but two values that differ by
 * little may lie on the two sides of a midpoint of the grid, which no
 * rounding avoids, so that the quantization makes equal most of the rows
 * that are close, not all of them. Their seed is 0 unless given, as for the
 * other fingerprints, never that of the process [see `processHashSeed()`],
 * and their words are hashed as little-endian ones on every machine, so that
 * the quantized fingerprint of a dense row is the same on every run and on
 * every platform; that of a sparse row hashes the bytes of its indices as
 * they are, so that it depends also on the type of the indices and on the
 * order of the bytes of the machine. `sameRow()` with a quantization then
 * compares the quantized values.
 *
 * The contracts [see `Contract.h`]: a sparse row has pointers that are not
 * nil when it has entries; a quantization keeps
 * \f$ \mathit{keep} \in [ 1 , 51 ] \f$ bits, with a minimum step
 * \f$ 2^{\mathit{minExp}} \f$ for
 * \f$ -1022 \le \mathit{minExp} \le 1023 - \mathit{keep} \f$. The
 * functions are defined in `RowFingerprint.tpp`.
 *
 * \see M. O. Rabin, Fingerprinting by random polynomials, Technical Report
 *      TR-15-81, Center for Research in Computing Technology, Harvard
 *      University, 1981 (the identity of objects by short fingerprints)
 * \see IEEE Standard for Floating-Point Arithmetic, IEEE Std 754-2019,
 *      2019, doi:10.1109/IEEESTD.2019.8766229 (the zeros and the NaNs)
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

#ifndef __ADS_RowFingerprint
 #define __ADS_RowFingerprint
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/dictionary/FastHash.h"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <type_traits>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

/// the canonical word of \f$ x \f$: 0 for \f$ +0 \f$ and \f$ -0 \f$, one
/// quiet NaN for every NaN, the bits of \f$ x \f$ otherwise
[[nodiscard]] inline std::uint64_t canonicalWord( double x );

/// the grid of the quantized fingerprints (since 0.2.0): `keep` explicit
/// bits of the significand, i.e., a relative step between
/// \f$ 2^{-\mathit{keep}-1} \f$ and \f$ 2^{-\mathit{keep}} \f$, and a
/// minimum absolute step \f$ 2^{\mathit{minExp}} \f$ [see `quantize()`];
/// by default, a relative step from \f$ 2^{-28} \f$ to \f$ 2^{-27} \f$ and
/// an absolute one of \f$ 2^{-27} \f$, below 1
struct Quantization
{
 int keep = 27;     ///< the explicit bits of the significand, in [ 1 , 51 ]
 int minExp = -27;  ///< the exponent of the minimum absolute step
 };

/// the value \f$ x \f$ rounded to the nearest point of the grid of `keep`
/// explicit bits and of minimum step \f$ h = 2^{\mathit{minExp}} \f$
/// (since 0.2.0), the ties away from 0:
/// \f[
/// q( x ) = \begin{cases}
///   \mathrm{sign}( x ) \, 2^{e - k} \, \lfloor | x | \, 2^{k - e} +
///   1 / 2 \rfloor & \text{if } | x | \ge 2^{\mathit{minExp} + k} , \cr
///   \mathrm{sign}( x ) \, h \, \lfloor | x | / h + 1 / 2 \rfloor &
///   \text{otherwise,}
/// \end{cases}
/// \f]
/// where \f$ k = \mathit{keep} \f$ and
/// \f$ e = \lfloor \log_2 | x | \rfloor \f$, i.e., a relative step
/// \f$ 2^{e - k} \f$ while it is at least \f$ h \f$ and the absolute step
/// \f$ h \f$ below \f$ 2^{\mathit{minExp} + k} \f$, so that the two grids
/// meet at a power of 2 and every value below \f$ h / 2 \f$ in absolute
/// value is \f$ +0 \f$, \f$ -0 \f$ included. The relative part drops the
/// \f$ d = 52 - k \f$ low bits of the bits \f$ u \f$ of \f$ | x | \f$ by
/// \f$ u \gets ( u + 2^{d - 1} ) \wedge \neg ( 2^d - 1 ) \f$, whose carry
/// into the exponent takes, e.g., \f$ 1 + 10^{-9} \f$ to 1 for
/// \f$ k = 27 \f$; a finite value that would round to \f$ 2^{1024} \f$
/// becomes the largest finite value of the grid,
/// \f$ ( 2 - 2^{-k} ) \, 2^{1023} \f$, so that no finite value becomes
/// infinite. The infinities and the NaNs are returned as they are.
/// \pre \f$ 1 \le \mathit{keep} \le 51 \f$ and
///      \f$ -1022 \le \mathit{minExp} \le 1023 - \mathit{keep} \f$
ADS_LEVEL_TAG [[nodiscard]] inline double quantize( double x , int keep = 27 ,
						    int minExp = -27 );

/// the fingerprint of the dense row \f$ x \f$ under the seed
///
/// In pseudocode (beyond the book), the canonical words hashed a block of 64
/// at a time, each block seeded by the hash of the one before:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{rowFingerprint}( x , h ) \cr
/// 2 & \quad \textbf{if}\ n = 0\ \textbf{then return}\ \mathrm{hashBytes}(
///     \text{nothing} , h ) \cr
/// 3 & \quad \textbf{foreach}\ \text{block } x_i , \ldots , x_{i + 63}
///     \text{ of } x\ \textbf{do} \cr
/// 4 & \qquad b \gets ( \mathrm{canonicalWord}( x_i ) , \ldots ,
///     \mathrm{canonicalWord}( x_{i + 63} ) ) \cr
/// 5 & \qquad h \gets \mathrm{hashBytes}( b , h ) \cr
/// 6 & \quad \textbf{return}\ h
/// \end{array}}
/// \f]
[[nodiscard]] std::uint64_t rowFingerprint( std::span< const double > x ,
					    std::uint64_t seed = 0 );

/// the fingerprint of the sparse row of the \f$ n \f$ entries
/// \f$ ( \mathit{ind}[ k ] , \mathit{val}[ k ] ) \f$ under the seed: the
/// values hashed as for a dense row, from the hash of the bytes of the
/// indices
/// \pre `ind` and `val` are not nil if \f$ n > 0 \f$
template< class I >
ADS_LEVEL_TAG [[nodiscard]] std::uint64_t
rowFingerprint( std::size_t n , const I * ind , const double * val ,
		std::uint64_t seed = 0 );

/// the quantized fingerprint of the dense row \f$ x \f$ under the seed
/// (since 0.2.0): that of the canonical words of the values
/// \f$ \mathrm{quantize}( x_i , \mathit{keep} , \mathit{minExp} ) \f$ of
/// the quantization \f$ q \f$, as little-endian words, so that it is the
/// same on every run and every platform
/// \pre \f$ q \f$ is valid [see `quantize()`]
ADS_LEVEL_TAG [[nodiscard]] inline std::uint64_t
rowFingerprint( std::span< const double > x , Quantization q ,
		std::uint64_t seed = 0 );

/// the quantized fingerprint of the sparse row of the \f$ n \f$ entries
/// \f$ ( \mathit{ind}[ k ] , \mathit{val}[ k ] ) \f$ under the seed
/// (since 0.2.0): the quantized values hashed as for a dense row, from the
/// hash of the bytes of the indices
/// \pre `ind` and `val` are not nil if \f$ n > 0 \f$, and \f$ q \f$ is
///      valid [see `quantize()`]
template< class I >
ADS_LEVEL_TAG [[nodiscard]] std::uint64_t
rowFingerprint( std::size_t n , const I * ind , const double * val ,
		Quantization q , std::uint64_t seed = 0 );

/// true if the dense rows \f$ a \f$ and \f$ b \f$ have the same length and
/// equal values, \f$ +0 \f$ equal to \f$ -0 \f$ and every NaN equal to
/// every NaN
///
/// In pseudocode (beyond the book), the bytes first, which settle the
/// common case of two copies of a row:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{sameRow}( a , b ) \cr
/// 2 & \quad \textbf{if}\ |a| \ne |b|\ \textbf{then return false} \cr
/// 3 & \quad \textbf{if}\ \text{the bytes of } a \text{ and } b \text{ are }
///     \text{equal}\ \textbf{then return true} \cr
/// 4 & \quad \textbf{for}\ i \gets 0\ \textbf{to}\ |a| - 1\ \textbf{do} \cr
/// 5 & \qquad \textbf{if}\ a_i \ne b_i\ \textbf{and not}\ ( a_i \text{ and }
///     b_i \text{ are NaN} )\ \textbf{then return false} \cr
/// 6 & \quad \textbf{return true}
/// \end{array}}
/// \f]
[[nodiscard]] bool sameRow( std::span< const double > a ,
			    std::span< const double > b );

/// true if the sparse rows of \f$ n_a \f$ and \f$ n_b \f$ entries have the
/// same indices in the same order and equal values, in the sense above
/// \pre the pointers are not nil where there are entries
template< class I >
ADS_LEVEL_TAG [[nodiscard]] bool sameRow( std::size_t na , const I * ia ,
					  const double * va , std::size_t nb ,
					  const I * ib , const double * vb );

/// true if the dense rows \f$ a \f$ and \f$ b \f$ have the same length and
/// the same quantized values under \f$ q \f$, in the sense above (since
/// 0.2.0), which holds for any two rows with the same quantized fingerprint
/// but for a collision of the hash
/// \pre \f$ q \f$ is valid [see `quantize()`]
ADS_LEVEL_TAG [[nodiscard]] inline bool sameRow( std::span< const double > a ,
						 std::span< const double > b ,
						 Quantization q );

/// true if the sparse rows of \f$ n_a \f$ and \f$ n_b \f$ entries have the
/// same indices in the same order and the same quantized values under
/// \f$ q \f$ (since 0.2.0)
/// \pre the pointers are not nil where there are entries, and \f$ q \f$ is
///      valid [see `quantize()`]
template< class I >
ADS_LEVEL_TAG [[nodiscard]] bool
sameRow( std::size_t na , const I * ia , const double * va , std::size_t nb ,
	 const I * ib , const double * vb , Quantization q );

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/dictionary/impl/RowFingerprint.tpp"

/*--------------------------------------------------------------------------*/

#endif /* RowFingerprint.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File RowFingerprint.h -----------------------*/
/*--------------------------------------------------------------------------*/
