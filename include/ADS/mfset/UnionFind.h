/*--------------------------------------------------------------------------*/
/*---------------------------- File UnionFind.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The MFSET of section 10.2 engineered, beyond the book [see `MFSet.h`]: the
 * forest of the parents in one vector of integers, where a root keeps minus
 * the size of its tree instead of a parent, so that the union by size needs no
 * second vector and a `find()` touches one array; `find()` halves the path
 * (every other node on the way is made a child of its grandparent), which
 * needs a single pass, no recursion and no stack, and keeps the bound of the
 * compression with the union by size (Tarjan and van Leeuwen): a sequence of
 * \f$ m \geq n \f$ operations on \f$ n \f$ elements takes
 * \f[
 *   O( n + m \, \alpha( m , n ) ) ,
 * \f]
 * \f$ \alpha \f$ the inverse of the function of Ackermann, at most 4 for any
 * \f$ n \f$ that fits a computer; a tree of root \f$ r \f$ has at least
 * \f$ 2^h \f$ nodes, \f$ h \f$ its height, so that a single `find()` is
 * \f$ O( \log n ) \f$ in the worst case. The space is \f$ 4 n \f$ bytes.
 * Patwary, Blair and Manne found the union by size or rank with halving
 * among the fastest variants, close to the splicing of Rem, which the
 * benchmark of this library finds slower up to \f$ 10^6 \f$ elements; the
 * splicing is the policy `Union::REM` (since 0.2.0), the forest then
 * holding \f$ x \f$ itself at a root and a parent larger than \f$ x \f$
 * elsewhere, as in `RemUnionFind` [see `RemUnionFind.h`], which keeps
 * indices of 32 bits for up to \f$ 2^{32} - 1 \f$ elements. It is the
 * union-find of the observer of the spanning forests [see
 * `Reoptimization.h`], while `kruskal()` takes any MFSET with `merge()`.
 *
 * The forest grows: `add()` and `grow()` (since 0.2.0) append singletons,
 * as an online Kruskal over a growing graph or the closed set of a search
 * needs, in \f$ O( 1 ) \f$ amortized time each. The number of elements
 * is an `int`, as the elements are: a constructor, `reset()` or `grow()`
 * that would pass \f$ 2^{31} - 1 \f$ elements throws
 * `std::length_error`, where a `std::size_t` used to narrow in silence.
 *
 * The forest tells its changes through the subject policy `Policy` [see
 * `Modification.h`], `NoObservers` by default, with which every operation
 * compiles to the code of the plain forest: `merge()` of two components
 * sends `Changed< Parent , int , int >` with the handle \f$ x \f$ of the
 * root made a child, from \f$ -1 \f$ to the root \f$ y \f$ of the other
 * tree (after the link, undone if an observer throws), and `reset()`
 * sends `Rebuilt`. Only the links of two roots are told: the shortening of
 * the paths by `find()` is internal maintenance, which leaves every
 * component as it was, so that an observer that keeps a parent for each
 * element from these events alone holds a forest with the components of
 * the structure, although not its shape. `grow()` sends `Rebuilt`, as
 * `reset()` does; `Union::REM`, whose splicing moves many parents in one
 * `merge()`, takes no observers.
 *
 * The contracts [see `Contract.h`]: \f$ n \ge 0 \f$, the elements are in
 * \f$ [ 0 , n ) \f$; the invariant is that the parents make a forest of
 * `count()` trees whose roots hold minus their sizes. The operations are
 * defined in `UnionFind.tpp`.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, section 10.2,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap10.pdf
 * \see R. E. Tarjan, J. van Leeuwen, Worst-case analysis of set union
 *      algorithms, Journal of the ACM 31(2), 245-281, 1984,
 *      doi:10.1145/62.2160
 * \see M. M. A. Patwary, J. Blair, F. Manne, Experiments on union-find
 *      algorithms for the disjoint-set data structure, Proceedings of SEA,
 *      LNCS 6049, 411-423, 2010, doi:10.1007/978-3-642-13193-6_35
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

#ifndef __ADS_UnionFind
 #define __ADS_UnionFind
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Modification.h"
#include "ADS/Portable.h"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS DisjointSets ---------------------------*/
/*--------------------------------------------------------------------------*/

/// how the roots of two trees are joined: the smaller tree under the root
/// of the larger, the lower rank under the higher, or by the splicing of
/// Rem, the node of smaller parent under the larger parent
enum class Union {
 SIZE ,  ///< the smaller tree under the root of the larger
 RANK ,  ///< the lower rank under the higher
 REM    ///< the splicing of Rem, parents larger than children (since 0.2.0)
 };

/// how `find()` shortens the path: halving it (every other node on the way
/// made a child of its grandparent, one pass), or compressing it (all the
/// nodes on the way made children of the root, two passes)
enum class Compression {
 HALVING ,  ///< half the path under grandparents
 FULL      ///< each node under the root
 };

/// the union of disjoint sets of \f$ [ 0 , n ) \f$, the roots joined by `L`,
/// the paths shortened by `C`, the links of the roots told through `Policy`
template< Union L = Union::SIZE , Compression C = Compression::HALVING ,
	  class Policy = NoObservers >
class DisjointSets : public mod::Observed< DisjointSets< L , C , Policy > >
{
 static_assert( ( L != Union::REM ) || std::is_same_v< Policy , NoObservers > ,
		"DisjointSets: the splicing of Rem takes no observers" );

/*--------------------------------------------------------------------------*/
 public:
 /// the link of a root under another root: the parent of the handle from
 /// \f$ -1 \f$ to the other root
 using Linked = mod::Changed< mod::Parent , int , int >;
 /// the events: a root linked under another, the forest made anew
 using modifications = mod::list< Linked , mod::Rebuilt >;
 /// the subject
 using Subject = typename Policy::template bind< modifications ,
						 DisjointSets >;

 /// no element
 DisjointSets( void ) : DisjointSets( 0 ) { }

 /// the \f$ n \f$ components \f$ \{ 0 \} , \ldots , \{ n - 1 \} \f$, from
 /// any integer type
 /// \pre \f$ n \ge 0 \f$
 /// \throw std::length_error if \f$ n > 2^{31} - 1 \f$
 template< std::integral I >
 explicit DisjointSets( I n );

 /// the \f$ n \f$ components \f$ \{ 0 \} , \ldots , \{ n - 1 \} \f$, the
 /// static observers `o...`
 /// \pre \f$ n \ge 0 \f$
 /// \throw std::length_error if \f$ n > 2^{31} - 1 \f$
 template< std::integral I , class... O >
  requires( sizeof...( O ) > 0 )
 DisjointSets( I n , O &... o );

 /// back to the \f$ n \f$ components
 /// \f$ \{ 0 \} , \ldots , \{ n - 1 \} \f$
 /// \pre \f$ n \ge 0 \f$
 /// \throw std::length_error if \f$ n > 2^{31} - 1 \f$, the structure
 /// left as it was
 template< std::integral I >
 void reset( I n );

 /// appends the \f$ k \f$ components \f$ \{ n \} , \ldots ,
 /// \{ n + k - 1 \} \f$ and returns \f$ n \f$, the first of them, in
 /// \f$ O( k ) \f$ amortized time (since 0.2.0)
 /// \pre \f$ k \ge 0 \f$
 /// \throw std::length_error if \f$ n + k > 2^{31} - 1 \f$, the structure
 /// left as it was
 template< std::integral I >
 ADS_LEVEL_TAG int grow( I k );

 /// appends the component \f$ \{ n \} \f$ and returns \f$ n \f$, in
 /// \f$ O( 1 ) \f$ amortized time (since 0.2.0)
 /// \throw std::length_error if \f$ n = 2^{31} - 1 \f$
 int add( void ) { return( grow( 1 ) ); }

 /// the number \f$ n \f$ of elements
 [[nodiscard]] int n( void ) const { return( int( f_p.size() ) ); }

 /// the number of components
 [[nodiscard]] int count( void ) const { return( f_count ); }

 /// the representative of the component of \f$ x \f$
 ///
 /// In pseudocode (the halving of Tarjan and van Leeuwen, beyond the book),
 /// \f$ p[ x ] < 0 \f$ at a root:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{find}( x ) \cr
 /// 2 & \quad \textbf{while}\ p[ x ] \ge 0\ \textbf{do} \cr
 /// 3 & \qquad y \gets p[ x ];\ \textbf{if}\ p[ y ] < 0\ \textbf{then
 ///     return}\ y \cr
 /// 4 & \qquad p[ x ] \gets p[ y ];\ x \gets p[ y ]\quad \triangleright
 ///     \ x \text{ under its grandparent} \cr
 /// 5 & \quad \textbf{return}\ x
 /// \end{array}}
 /// \f]
 /// and with `FULL` the two passes of `MFSet::find()`.
 /// \pre \f$ x \in [ 0 , n ) \f$
 ADS_LEVEL_TAG int find( int x );

 /// joins the components of \f$ x \f$ and \f$ y \f$, the smaller (of lower
 /// rank) under the larger, under the root of \f$ y \f$ if they tie; true if
 /// they were distinct
 ///
 /// In pseudocode (section 10.2.3, the union by size), a root \f$ r \f$
 /// holding \f$ p[ r ] = -\mathit{size}[ r ] \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{merge}( x , y ) \cr
 /// 2 & \quad x \gets \mathrm{find}( x );\ y \gets \mathrm{find}( y );
 ///     \ \textbf{if}\ x = y\ \textbf{then return false} \cr
 /// 3 & \quad \textbf{if}\ p[ y ] > p[ x ]\ \textbf{then}\ x \leftrightarrow
 ///     y\quad \triangleright\ \text{now } y \text{ is the larger tree} \cr
 /// 4 & \quad p[ y ] \gets p[ y ] + p[ x ];\ p[ x ] \gets y;
 ///     \ \textbf{return true}
 /// \end{array}}
 /// \f]
 /// and with `RANK` a root holds \f$ -1 - \mathit{rank}[ r ] \f$, the rank
 /// growing by 1 on a tie. With `REM` a root holds itself, and the two
 /// paths are walked together, the node of smaller parent spliced under the
 /// larger parent, as in `RemUnionFind::merge()`, until the two parents
 /// meet or a root is hung.
 /// \pre \f$ x , y \in [ 0 , n ) \f$
 ADS_LEVEL_TAG bool merge( int x , int y );

 /// whether \f$ x \f$ and \f$ y \f$ are in the same component
 /// \pre \f$ x , y \in [ 0 , n ) \f$
 bool same( int x , int y );

 /// the number of elements of the component of \f$ x \f$
 /// \pre \f$ x \in [ 0 , n ) \f$, the union by size
 int size( int x )
  requires( L == Union::SIZE );

/*--------------------------- THE OBSERVERS --------------------------------*/

 // subject(), attach() and detach(): those of mod::Observed

/*--------------------------------------------------------------------------*/
 private:
 /// the root \f$ x \f$ under the root \f$ y \f$, \f$ y \f$ the larger, as
 /// `merge()` does with nobody listening
 void link( int x , int y );

 /// the link of \f$ x \f$ under \f$ y \f$ when someone listens
 ADS_LEVEL_TAG void linkTold( int x , int y );

 /// the link when someone listens, out of the hot code
 ADS_COLD_PATH void linkCold( int x , int y ) { linkTold( x , y ); }

 /// a forest of `count()` trees, the roots holding minus their sizes (or
 /// minus one less their ranks, or themselves with `REM`, every other
 /// parent larger than its child)
 [[nodiscard]] bool forest( void ) const;

 /// whether \f$ x \f$ is a root
 [[nodiscard]] bool root( int x ) const {
  if constexpr( L == Union::REM )
   return( f_p[ x ] == x );
  else
   return( f_p[ x ] < 0 );
  }

 /// \f$ n \f$ as an `int`
 /// \pre \f$ n \ge 0 \f$
 /// \throw std::length_error if \f$ n > 2^{31} - 1 \f$
 template< std::integral I >
 ADS_LEVEL_TAG [[nodiscard]] static int checked( I n , const char * where );

 /// the \f$ n \f$ singletons in place of the forest
 void fill( int n );

 std::vector< int > f_p;  ///< the parents, the size or rank at a root
 int f_count = 0;         ///< the number of components
 friend class mod::Observed< DisjointSets< L , C , Policy > >;
 ADS_NO_UNIQUE_ADDRESS
 mod::SubjectMember< Policy , modifications , DisjointSets >
   f_sub;  ///< the observers

 };  // end( class DisjointSets )

/// the union by size with path halving
using UnionFind = DisjointSets<>;

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/mfset/impl/UnionFind.tpp"

/*--------------------------------------------------------------------------*/

#endif /* UnionFind.h included */

/*--------------------------------------------------------------------------*/
/*-------------------------- End File UnionFind.h --------------------------*/
/*--------------------------------------------------------------------------*/
