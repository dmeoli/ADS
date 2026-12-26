/*--------------------------------------------------------------------------*/
/*------------------------- File ParallelNumeric.h -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The parallel products of matrices, beyond the book: the products by a
 * vector of the sparse matrices `CsrMatrix` and `SellMatrix` [see
 * `CsrMatrix.h` and `SellMatrix.h`], and the product of dense matrices of
 * `gemm()` [see `DenseMatrix.h`], on the threads of an executor [see
 * `Executor.h`], with the same results as the sequential ones, bit for bit:
 * each entry of the output is computed by the same sequential code, with the
 * same order of the sums, by one thread, and each of its terms is added by
 * `detail::mulAdd()` [see `DenseMatrix.h`], i.e., by `std::fma()` where the
 * processor has the fused multiply-add and by a product and a sum where it
 * has not, so that the contraction into the FMA that a compiler makes in
 * some loops and not in others (e.g., g++ at `-march=x86-64-v4`) cannot
 * tell the parallel loop from the sequential one.
 *
 * - `multiply( ex , A , x , y )` for a `CsrMatrix` (or any `BasicCsrMatrix`,
 *   whatever its types of values and indices) of \f$ m \f$ rows and
 *   \f$ \mathit{nnz} \f$ nonzeros cuts the merge path of Merrill and
 *   Garland, i.e., the merge of the \f$ m \f$ ends of the rows with the
 *   \f$ \mathit{nnz} \f$ nonzeros, whose \f$ m + \mathit{nnz} \f$ steps
 *   are the work of the product (a nonzero, or the store of the sum of a
 *   row), into \f$ B = 4 p \f$ parts of equal length, and runs the product
 *   of each part on one thread. With `SpmvSplit::rows`, the default, a part
 *   is rounded to whole rows: the part \f$ q \f$ ends at the first row
 *   \f$ i \f$ with \f$ i + \mathit{start}( i ) \ge ( q + 1 ) ( m +
 *   \mathit{nnz} ) / B \f$, found by a binary search, since
 *   \f$ i + \mathit{start}( i ) \f$ grows with \f$ i \f$. A row is then
 *   never split among threads, so that each entry of the output is the
 *   sum of the sequential product, in its order; a row longer than a part
 *   is a part of its own, and a matrix with a few rows holding most of
 *   the nonzeros (e.g., rows whose lengths follow a power law) is
 *   unbalanced. With `SpmvSplit::merge` the parts are the exact shares of
 *   the path, found by a binary search on its diagonals, and a long row is
 *   split among the threads: each thread stores the sums of the rows it
 *   ends and keeps the partial sum of the row it stops in, which is added
 *   to that row after all the threads (the fix-up of the carries), so that
 *   every thread does at most \f$ \lceil ( m + \mathit{nnz} ) / B \rceil
 *   \f$ steps whatever the lengths of the rows, while the entries of the
 *   rows split are sums in another order, equal to those of the sequential
 *   product up to the rounding.
 * - `multiply( ex , A , x , y )` for a `SellMatrix` cuts its chunks of
 *   \f$ C \f$ rows in the same way by their places, padding included: with
 *   `SpmvSplit::rows` into whole chunks, with `SpmvSplit::merge` into
 *   exact shares of the path that merges the ends of the chunks with their
 *   columns of \f$ C \f$ places, a chunk split among threads by columns
 *   with a carry of \f$ C \f$ sums.
 * - `gemm( ex , ... )` with the backend of a CBLAS [see `DenseMatrix.h`]
 *   is one call of the CBLAS from the calling thread, as the sequential
 *   `gemm()`: the CBLAS runs on its own threads (e.g., those of
 *   `OPENBLAS_NUM_THREADS` for OpenBLAS), and the executor runs nothing,
 *   since the threads of both would multiply each other; the result is that
 *   of the sequential `gemm()`, bit for bit, as it is the same call. Without
 *   it, each of \f$ t = \min\{ p , m \} \f$ threads takes a range of
 *   the rows of \f$ C \f$, as evenly as they go, and computes them by the
 *   loops of the sequential `gemm()`, whose sums of each entry run in the
 *   order of the common index on every split of the rows.
 *
 * The products by a vector move \f$ 12 \mathit{nnz} + 8 ( m + n ) \f$ bytes
 * and are bound by the bandwidth of the memory, so that \f$ p \f$ threads
 * gain at most the ratio of the bandwidth of the socket to that of one core.
 *
 * The contracts [see `Contract.h`]: those of the sequential products. The
 * functions are defined in `ParallelNumeric.tpp`.
 *
 * \see D. Merrill, M. Garland, Merge-based parallel sparse matrix-vector
 *      multiplication, International Conference for High Performance
 *      Computing, Networking, Storage and Analysis (SC), 678-689, 2016,
 *      doi:10.1109/SC.2016.57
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

#ifndef __ADS_ParallelNumeric
 #define __ADS_ParallelNumeric
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/numeric/CsrMatrix.h"
#include "ADS/numeric/DenseMatrix.h"
#include "ADS/numeric/SellMatrix.h"
#include "ADS/parallel/Executor.h"

#include <algorithm>
#include <cstddef>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// how the parallel products by a vector cut the work among the threads
enum class SpmvSplit {
 rows ,  ///< whole rows (or chunks), each sum in the sequential order
 merge  ///< exact shares of the merge path, a long row split by threads
 };

/// the product \f$ y = A x \f$ of the sparse matrix \f$ A \f$ by rows on
/// the threads of `ex`, the work cut as `how` says
///
/// In pseudocode (the partition of the merge path of Merrill and Garland,
/// beyond the book), \f$ \mathit{start}[ 0 .. m ] \f$ the first nonzero of
/// each row, \f$ \mathit{nnz} = \mathit{start}[ m ] \f$:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{multiply}( \mathit{ex} , A , x , y ) \cr
/// 2 & \quad \textbf{if}\ p = 1\ \textbf{or}\ m + \mathit{nnz} < 2^{15}
///     \ \textbf{then}\ \text{the sequential product};\ \textbf{return} \cr
/// 3 & \quad B \gets \min\{ 4 p , m \} \cr
/// 4 & \quad \textbf{for}\ q \gets 0\ \textbf{to}\ B - 1
///     \ \textbf{do in parallel} \cr
/// 5 & \qquad r_0 \gets \text{the first } i \text{ with } i +
///     \mathit{start}[ i ] \ge \lfloor q ( m + \mathit{nnz} ) / B \rfloor
///     \quad \triangleright\ \text{by a binary search} \cr
/// 6 & \qquad r_1 \gets \text{the first } i \text{ with } i +
///     \mathit{start}[ i ] \ge \lfloor ( q + 1 ) ( m + \mathit{nnz} ) / B
///     \rfloor \cr
/// 7 & \qquad \textbf{for}\ i \gets r_0\ \textbf{to}\ r_1 - 1\ \textbf{do}
///     \ y[ i ] \gets \sum_{k = \mathit{start}[ i ]}^{\mathit{start}[ i + 1 ]
///     - 1} \mathit{val}[ k ] \, x[ \mathit{col}[ k ] ]
/// \end{array}}
/// \f]
/// and, with `SpmvSplit::merge` (the merge-based product of Merrill and
/// Garland), \f$ L = m + \mathit{nnz} \f$:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{multiplyMerge}( \mathit{ex} , A , x , y
///     ) \cr
/// 2 & \quad B \gets \min\{ 4 p , L \} \cr
/// 3 & \quad \textbf{for}\ q \gets 0\ \textbf{to}\ B - 1
///     \ \textbf{do in parallel} \cr
/// 4 & \qquad ( i , k ) \gets \text{the point of the diagonal }
///     \lfloor q L / B \rfloor\text{: the largest } i \text{ with }
///     \mathit{start}[ i ] \le \lfloor q L / B \rfloor - i \cr
/// 5 & \qquad ( i_1 , k_1 ) \gets \text{the point of the diagonal }
///     \lfloor ( q + 1 ) L / B \rfloor \cr
/// 6 & \qquad \textbf{for}\ i \gets i\ \textbf{to}\ i_1 - 1\ \textbf{do}
///     \ y[ i ] \gets \sum_{k}^{\mathit{start}[ i + 1 ] - 1}
///     \mathit{val}[ k ] \, x[ \mathit{col}[ k ] ];\ k \gets
///     \mathit{start}[ i + 1 ] \cr
/// 7 & \qquad \mathit{row}_q \gets i_1;\ \mathit{carry}_q \gets
///     \sum_{k}^{k_1 - 1} \mathit{val}[ k ] \, x[ \mathit{col}[ k ] ] \cr
/// 8 & \quad \textbf{for}\ q \gets 0\ \textbf{to}\ B - 1\ \textbf{do}
///     \ \textbf{if}\ \mathit{row}_q < m\ \textbf{then}
///     \ y[ \mathit{row}_q ] \gets y[ \mathit{row}_q ] + \mathit{carry}_q
/// \end{array}}
/// \f]
/// \pre \f$ x \f$ has `A.cols()` entries and \f$ y \f$ `A.rows()`, apart
///      from \f$ x \f$
template< Executor E , class T , std::integral I , std::integral P >
void multiply( E & ex , const BasicCsrMatrix< T , I , P > & A , const T * x ,
	       T * y ,
	       SpmvSplit how = SpmvSplit::rows );

/// the product \f$ A x \f$ of the sparse matrix \f$ A \f$ by rows on the
/// threads of `ex`, as a new vector, the work cut as `how` says
///
/// In pseudocode (beyond the book):
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{multiply}( \mathit{ex} , A , x ) \cr
/// 2 & \quad y \gets \text{a vector of } m \text{ entries};
///     \ \mathrm{multiply}( \mathit{ex} , A , x , y , \mathit{how} );
///     \ \textbf{return}\ y
/// \end{array}}
/// \f]
/// \pre \f$ x \f$ has `A.cols()` entries
template< Executor E , class T , std::integral I , std::integral P >
ADS_LEVEL_TAG [[nodiscard]] std::vector< T >
multiply( E & ex , const BasicCsrMatrix< T , I , P > & A ,
	  const std::vector< T > & x , SpmvSplit how = SpmvSplit::rows );

/// the product \f$ y = A x \f$ of the sparse matrix \f$ A \f$ by chunks of
/// \f$ C \f$ rows on the threads of `ex`, the work cut as `how` says
///
/// In pseudocode (beyond the book), the chunks cut as the rows of the
/// product of a `CsrMatrix` above, \f$ \mathit{start}[ c ] \f$ the first
/// place of the chunk \f$ c \f$ and \f$ \mathit{pl} \f$ the places of the
/// \f$ \mathit{ch} \f$ chunks:
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{multiply}( \mathit{ex} , A , x , y ) \cr
/// 2 & \quad \textbf{if}\ p = 1\ \textbf{or}\ \mathit{pl} + \mathit{ch} <
///     2^{15}\ \textbf{then}\ \text{the sequential product};
///     \ \textbf{return} \cr
/// 3 & \quad B \gets \min\{ 4 p , \mathit{ch} \} \cr
/// 4 & \quad \textbf{for}\ q \gets 0\ \textbf{to}\ B - 1
///     \ \textbf{do in parallel} \cr
/// 5 & \qquad c_0 \gets \text{the first } c \text{ with } c +
///     \mathit{start}[ c ] \ge \lfloor q ( \mathit{pl} + \mathit{ch} ) / B
///     \rfloor \cr
/// 6 & \qquad c_1 \gets \text{the first } c \text{ with } c +
///     \mathit{start}[ c ] \ge \lfloor ( q + 1 ) ( \mathit{pl} + \mathit{ch} )
///     / B \rfloor \cr
/// 7 & \qquad \text{the sequential product of the chunks } c_0 , \ldots ,
///     c_1 - 1
/// \end{array}}
/// \f]
/// and, with `SpmvSplit::merge`, the merge-based product above on the
/// path that merges the ends of the chunks with their columns of \f$ C
/// \f$ places, a carry being the \f$ C \f$ sums of the chunk where a part
/// stops, added to the rows of its lanes after all the threads.
/// \pre \f$ x \f$ has `A.cols()` entries and \f$ y \f$ `A.rows()`, apart
///      from \f$ x \f$
template< Executor E , std::size_t C >
void multiply( E & ex , const SellMatrix< C > & A , const double * x ,
	       double * y ,
	       SpmvSplit how = SpmvSplit::rows );

/// the product \f$ A x \f$ of the sparse matrix \f$ A \f$ by chunks on the
/// threads of `ex`, as a new vector, the work cut as `how` says
///
/// In pseudocode (beyond the book):
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{multiply}( \mathit{ex} , A , x ) \cr
/// 2 & \quad y \gets \text{a vector of } m \text{ entries};
///     \ \mathrm{multiply}( \mathit{ex} , A , x , y , \mathit{how} );
///     \ \textbf{return}\ y
/// \end{array}}
/// \f]
/// \pre \f$ x \f$ has `A.cols()` entries
template< Executor E , std::size_t C >
ADS_LEVEL_TAG [[nodiscard]] std::vector< double >
multiply( E & ex , const SellMatrix< C > & A ,
	  const std::vector< double > & x ,
	  SpmvSplit how = SpmvSplit::rows );

/// \f$ C \gets \alpha A B + \beta C \f$ on the threads of `ex`, for
/// \f$ A \f$ of \f$ m \times k \f$, \f$ B \f$ of \f$ k \times n \f$ and
/// \f$ C \f$ of \f$ m \times n \f$ by rows, as `gemm()`
///
/// In pseudocode (beyond the book):
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{procedure}\ \mathrm{gemm}( \mathit{ex} , m , n , k , \alpha ,
///     A , B , \beta , C ) \cr
/// 2 & \quad \textbf{if}\ \text{a CBLAS is the backend}\ \textbf{then}
///     \ C \gets \alpha A B + \beta C \text{ by one call};\ \textbf{return}
///     \cr
/// 3 & \quad t \gets \min\{ p , m \} \cr
/// 4 & \quad \textbf{for}\ u \gets 0\ \textbf{to}\ t - 1\ \textbf{do in}
///     \ \textbf{parallel} \cr
/// 5 & \qquad \mathrm{gemm}( \text{the rows } [ m u / t , m ( u + 1 ) / t )
///     \text{ of } A \text{ and } C )
/// \end{array}}
/// \f]
/// \pre \f$ \mathit{lda} \ge k \f$, \f$ \mathit{ldb} \ge n \f$,
///      \f$ \mathit{ldc} \ge n \f$
template< Executor E , class T >
void gemm( E & ex , std::size_t m , std::size_t n , std::size_t k , T alpha ,
	   const T * A , std::size_t lda , const T * B , std::size_t ldb ,
	   T beta ,
	   T * C , std::size_t ldc );

/// the product \f$ A B \f$ of two dense matrices on the threads of `ex`
///
/// In pseudocode (beyond the book):
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{multiply}( \mathit{ex} , A , B ) \cr
/// 2 & \quad C \gets \text{a matrix of } m \times n;\ \mathrm{gemm}(
///     \mathit{ex} , m , n , k , 1 , A , B , 0 , C );\ \textbf{return}\ C
/// \end{array}}
/// \f]
/// \pre `A.cols() == B.rows()`
template< Executor E , class T >
ADS_LEVEL_TAG [[nodiscard]] DenseMatrix< T >
multiply( E & ex , const DenseMatrix< T > & A , const DenseMatrix< T > & B );

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/parallel/impl/ParallelNumeric.tpp"

/*--------------------------------------------------------------------------*/

#endif /* ParallelNumeric.h included */

/*--------------------------------------------------------------------------*/
/*----------------------- End File ParallelNumeric.h -----------------------*/
/*--------------------------------------------------------------------------*/
