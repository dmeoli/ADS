/*--------------------------------------------------------------------------*/
/*------------------------ File FastBccCompetitor.h ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * FAST-BCC of its authors (ucrparlay/FAST-BCC), the competitor of the
 * parallel biconnectedComponents() in the case bcc of bench/parallel.cpp,
 * compiled in the unit fastbcc_authors.cpp from the sources in the
 * directory of FASTBCC with its own ParlayLib, renamed there so that it
 * cannot clash with the one of the other cells. The graph of FAST-BCC
 * is built once per graph of the benchmark, out of the time; run() is the
 * call that its authors time (the BCC of a new solver and its
 * biconnectivity()), on the workers of that ParlayLib
 * (PARLAY_NUM_THREADS, which bench/parallel.cpp sets to t), and it keeps
 * the label of each node and its parent in the spanning forest, from
 * which blocks() and cutNodes() count, out of the time, the blocks and the
 * cut nodes that the benchmark checks against those of ADS. The unit
 * defines the functions below; the build defines ADS_HAS_FASTBCC where it
 * compiles it.
 *
 * \see X. Dong, L. Wang, Y. Gu, Y. Sun, Provably fast and space-efficient
 *      parallel biconnectivity, Proceedings of the 28th ACM SIGPLAN
 *      Symposium on Principles and Practice of Parallel Programming
 *      (PPoPP), 52-65, 2023, doi:10.1145/3572848.3577483
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/

#ifndef __ADS_FastBccCompetitor
 #define __ADS_FastBccCompetitor

#include <cstddef>

namespace fastbcc_authors
{

/// the graph of FAST-BCC of the compressed rows of an unoriented graph of
/// \f$ n \f$ nodes, the arcs of \f$ u \f$ in
/// \f$ \mathit{adj}[ \mathit{off}[ u ] , \mathit{off}[ u + 1 ] ) \f$, both
/// arcs of each edge
void * make( int n , const int * off , const int * adj );
void destroy( void * g );
/// the biconnectivity of FAST-BCC on \f$ g \f$, its result kept in it
void run( void * g );
/// the result of the last run() dropped
void clear( void * g );
/// the blocks of the last run(), the distinct labels but one per
/// connected component (the label of its root alone)
std::size_t blocks( const void * g );
/// the cut nodes of the last run(): the parent of a node of another label,
/// unless it is a root, which is a cut node when its children have two
/// labels or more
std::size_t cutNodes( const void * g );

}  // end( namespace fastbcc_authors )

#endif /* FastBccCompetitor.h included */

/*--------------------------------------------------------------------------*/
/*---------------------- End File FastBccCompetitor.h ----------------------*/
/*--------------------------------------------------------------------------*/
