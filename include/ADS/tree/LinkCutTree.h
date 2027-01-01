/*--------------------------------------------------------------------------*/
/*--------------------------- File LinkCutTree.h ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The link-cut trees of Sleator and Tarjan, beyond the book: a forest of
 * rooted trees on the nodes \f$ 0 , \ldots , n - 1 \f$ that changes by
 * `link()` and `cut()` of an edge, and answers `connected()`,
 * `findRoot()`, the lowest common ancestor `lca()` and the aggregate of
 * the values of the nodes on the path between two nodes, `aggregate()`,
 * each in \f$ O( \log n ) \f$ amortized time (see
 * \ref theory_tree_dynamic). The forest is split into <em>preferred
 * paths</em>, each kept by a splay tree [see `SplayTree.h`] in the order of
 * the depths, whose root points to the parent of the top of the path; the
 * operation `access( v )` makes the path from the root of its tree to
 * \f$ v \f$ preferred, and every other operation is a few calls of it.
 * `evert( v )` makes \f$ v \f$ the root of its tree by reversing that path,
 * with a flag pushed down lazily, so that the trees are unrooted for
 * `link()`, `cut()` and `aggregate()`.
 *
 * As long as the paths are short the forest is kept as a vector of
 * parents instead, on which an operation walks the path (and an evert
 * reverses it), the path of the last walk from a node kept for an evert
 * of that node that follows; the experiments of Tarjan and Werneck find
 * such walks the fastest on shallow trees. The mean steps of the recent
 * walks are counted, and once they exceed a bound (about where an
 * operation on the splay trees costs as much) the vector becomes splay
 * trees in \f$ O( n ) \f$, each tree a path-parent pointer per node, and
 * stays so; `useSplay()` makes the change at once.
 *
 * The values are of the type `T`, combined by the operation `Op`, which
 * must be associative and commutative with the identity given to the
 * constructor (e.g., the maximum, the minimum or the sum): commutative,
 * since an evert reverses the order of the nodes of a path. The weights of
 * the edges are kept by a node in the middle of each edge, as the dynamic
 * minimum spanning forest of `SpanningForestObserver` does [see
 * `Reoptimization.h`]. The nodes are kept in vectors indexed by their
 * numbers, and an operation allocates only when a vector grows beyond its
 * largest size so far (the nodes, or a path longer than every earlier one).
 *
 * The forest tells its changes through the subject policy `Policy` [see
 * `Modification.h`], `NoObservers` by default, with which every operation
 * compiles to the code of the plain forest. What is told is the forest
 * without its roots and the values of its nodes, since `evert()` and
 * `aggregate()` move the root of a tree and leave its edges as they were
 * (and `lca()` changes neither): `addNode()` sends `Inserted< int , int , T >`
 * of the node, its number as handle and key, with its value, `setValue()`
 * sends `Assigned< int , T >` of the node, `link( u , v )` sends
 * `Inserted< std::uint64_t , std::pair< int , int > >` of the edge, whose
 * handle is `edgeOf( u , v )` (the same for \f$ [ u , v ] \f$ and
 * \f$ [ v , u ] \f$) and whose key is the pair of its ends, the least
 * first, and `cut( u , v )` and `cutParent( v )` send the `Erased` of the
 * edge, that of \f$ v \f$ and of its parent before the cut for
 * `cutParent()`; every event is told after the change, the insertions
 * and the changes undone if an observer throws, and the net events of a
 * batch go to every observer the erasures first, then the changes, then
 * the insertions, an order in which each step leaves a forest (on the
 * forest \f$ \{ [ 1 , 2 ] \} \f$ the batch `link( 0 , 2 )`, `cut( 0 , 2 )`,
 * `link( 0 , 1 )`, `cut( 1 , 2 )`, `link( 0 , 2 )` has the net events
 * \f$ +[ 0 , 2 ] \f$, \f$ +[ 0 , 1 ] \f$, \f$ -[ 1 , 2 ] \f$ in the order of
 * their first events, whose second closes a cycle). An observer that
 * applies these events to a graph keeps the edges and the values of the
 * forest, and thus its trees.
 *
 * The libraries of graphs do not have the dynamic trees (neither the Boost
 * Graph Library nor abLEMON), and those of competitive programming have them
 * for fixed numbers of nodes; the batch-parallel ones cited by
 * `JoinAlgorithms.h` answer batches of links and cuts instead.
 *
 * The contracts [see `Contract.h`]: the nodes are in \f$ [ 0 , n ) \f$;
 * `cut()` removes an edge that is there, `aggregate()` and `lca()` need
 * two nodes of the same tree, checks left out of the count of the walks
 * [see `joined()`]; at the level of the audits, `link()` joins two nodes
 * of two distinct trees (a walk to the roots, which would make \f$ n \f$
 * links of a path \f$ \Theta( n^2 ) \f$ at the level 1, since 0.2.0), and
 * each operation checks the parents, the children and the
 * aggregates of the splay trees it touched. The operations are defined in
 * `LinkCutTree.tpp`.
 *
 * \see D. D. Sleator, R. E. Tarjan, A data structure for dynamic trees,
 *      Journal of Computer and System Sciences 26(3), 362-391, 1983,
 *      doi:10.1016/0022-0000(83)90006-5
 * \see D. D. Sleator, R. E. Tarjan, Self-adjusting binary search trees,
 *      Journal of the ACM 32(3), 652-686, 1985, doi:10.1145/3828.3835
 * \see R. E. Tarjan, R. F. Werneck, Dynamic trees in practice, ACM Journal
 *      of Experimental Algorithmics 14, article 4.5, 2009,
 *      doi:10.1145/1498698.1594231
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

#ifndef __ADS_LinkCutTree
 #define __ADS_LinkCutTree
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/Modification.h"
#include "ADS/Portable.h"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS LinkCutTree -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a forest of dynamic trees whose nodes have values of the type `T`,
/// aggregated on the paths by the commutative monoid `Op`, its changes told
/// through `Policy`
template< class T = long long , class Op = std::plus< T > ,
	  class Policy = NoObservers >
class LinkCutTree : public mod::Observed< LinkCutTree< T , Op , Policy > >
{

/*--------------------------------------------------------------------------*/
 public:
 using Value = T;  ///< the type of the values

 /// a node added, its number as handle and key, with its value
 using NodeInserted = mod::Inserted< int , int , T >;
 /// the value of a node changed
 using ValueChanged = mod::Assigned< int , T >;
 /// an edge added, by `edgeOf()` and the pair of its ends
 using EdgeInserted = mod::Inserted< std::uint64_t , std::pair< int , int > >;
 /// an edge removed, by `edgeOf()` and the pair of its ends
 using EdgeErased = mod::Erased< std::uint64_t , std::pair< int , int > >;
 /// the events: a node added, a value changed, an edge added or removed,
 /// anything changed at the end of a mute
 using modifications = mod::list< NodeInserted , ValueChanged , EdgeInserted ,
				  EdgeErased , mod::Rebuilt >;
 /// the subject
 using Subject = typename Policy::template bind< modifications , LinkCutTree >;
 /// the net events of a batch sent the erasures first, then the changes,
 /// then the insertions, so that each step of them leaves a forest (the
 /// subsets of a forest are forests) [see `mod::Linearization`]
 static constexpr mod::Linearization linearization =
   mod::Linearization::ErasuresFirst;

 /// the handle of the edge \f$ [ u , v ] \f$, the same for
 /// \f$ [ v , u ] \f$: the least end in the high 32 bits, the other in the
 /// low ones
 [[nodiscard]] static constexpr std::uint64_t edgeOf( int u , int v ) {
  const int a = u < v ? u : v , b = u < v ? v : u;
  return( ( std::uint64_t( std::uint32_t( a ) ) << 32 ) |
	   std::uint32_t( b ) );
  }

 /// the ends of the edge \f$ [ u , v ] \f$, the least first
 [[nodiscard]] static constexpr std::pair< int , int > ends( int u , int v ) {
  return( u < v ? std::pair( u , v ) : std::pair( v , u ) );
  }

 /// the forest of \f$ n \f$ nodes with no edge, each of value
 /// \f$ \mathit{id} \f$, the identity of `op`
 /// \pre \f$ n \ge 0 \f$
 ADS_LEVEL_TAG explicit LinkCutTree( int n = 0 , const T & id = T() ,
				     Op op = Op() );

 /// the forest of \f$ n \f$ nodes with no edge, each of value
 /// \f$ \mathit{id} \f$, the identity of `op`, the static observers
 /// `o...`
 /// \pre \f$ n \ge 0 \f$
 template< class... O >
  requires( sizeof...( O ) > 0 )
 ADS_LEVEL_TAG LinkCutTree( int n , const T & id , Op op , O &... o );

 /// the number of nodes
 [[nodiscard]] int n( void ) const { return( int( f_t.size() ) ); }

 /// a new node of value \f$ x \f$, alone, and its number
 int addNode( const T & x );

 /// the value of \f$ v \f$
 /// \pre \f$ v \f$ is a node
 ADS_LEVEL_TAG [[nodiscard]] const T & value( int v ) const;

 /// the value of \f$ v \f$ set to \f$ x \f$, in \f$ O( \log n ) \f$
 /// amortized time
 /// \pre \f$ v \f$ is a node
 ADS_LEVEL_TAG void setValue( int v , const T & x );

 /// \f$ v \f$ made the root of its tree, in \f$ O( \log n ) \f$ amortized
 /// time
 ///
 /// In pseudocode (Sleator and Tarjan, beyond the book), on `access()`
 /// below:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{evert}( v ) \cr
 /// 2 & \quad \mathrm{access}( v );\ \mathit{rev}[ v ] \gets \textbf{not}
 ///     \ \mathit{rev}[ v ] \quad \triangleright\ \text{the path from the}
 ///     \text{ root to } v \text{ reversed}
 /// \end{array}}
 /// \f]
 /// \pre \f$ v \f$ is a node
 ADS_LEVEL_TAG void evert( int v );

 /// the root of the tree of \f$ v \f$, in \f$ O( \log n ) \f$ amortized
 /// time
 ///
 /// In pseudocode (Sleator and Tarjan, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{findRoot}( v ) \cr
 /// 2 & \quad \mathrm{access}( v );\ r \gets v \cr
 /// 3 & \quad \textbf{while}\ \mathit{left}[ r ] \ne \textbf{nil}
 ///     \ \textbf{do}\ r \gets \mathit{left}[ r ] \quad \triangleright
 ///     \ \text{the shallowest node of the path} \cr
 /// 4 & \quad \mathrm{splay}( r );\ \textbf{return}\ r
 /// \end{array}}
 /// \f]
 /// \pre \f$ v \f$ is a node
 ADS_LEVEL_TAG [[nodiscard]] int findRoot( int v );

 /// the splay trees from now on, whatever the lengths of the paths, in
 /// \f$ O( n ) \f$ time
 void useSplay( void );

 /// whether the splay trees are in use
 [[nodiscard]] bool splayed( void ) const { return( f_splay ); }

 /// whether \f$ u \f$ and \f$ v \f$ are in the same tree, in
 /// \f$ O( \log n ) \f$ amortized time
 ///
 /// In pseudocode (beyond the book): after \f$ \mathrm{access}( u ) \f$
 /// the node \f$ u \f$ roots the splay tree of the path from the root of
 /// its tree, with no parent, and \f$ \mathrm{access}( v ) \f$ gives it
 /// one if and only if it climbs into that path:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{connected}( u , v ) \cr
 /// 2 & \quad \textbf{if}\ u = v\ \textbf{then return true} \cr
 /// 3 & \quad \mathrm{access}( u );\ \mathrm{access}( v );
 ///     \ \textbf{return}\ \mathit{par}[ u ] \ne \textbf{nil}
 /// \end{array}}
 /// \f]
 /// \pre \f$ u \f$ and \f$ v \f$ are nodes
 ADS_LEVEL_TAG [[nodiscard]] bool connected( int u , int v );

 /// the edge \f$ [ u , v ] \f$, which joins two trees, \f$ u \f$ made a
 /// child of \f$ v \f$, in \f$ O( \log n ) \f$ amortized time
 ///
 /// In pseudocode (Sleator and Tarjan, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{link}( u , v ) \cr
 /// 2 & \quad \mathrm{evert}( u );\ \mathit{par}[ u ] \gets v \quad
 ///     \triangleright\ \text{a path-parent pointer}
 /// \end{array}}
 /// \f]
 /// \pre \f$ u \f$ and \f$ v \f$ are nodes of two distinct trees
 ADS_LEVEL_TAG void link( int u , int v );

 /// the edge \f$ [ u , v ] \f$ removed, in \f$ O( \log n ) \f$ amortized
 /// time
 ///
 /// In pseudocode (Sleator and Tarjan, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{cut}( u , v ) \cr
 /// 2 & \quad \mathrm{evert}( u );\ \mathrm{access}( v ) \quad
 ///     \triangleright\ \text{the path is } u , v \text{ alone} \cr
 /// 3 & \quad \mathit{left}[ v ] \gets \textbf{nil};\ \mathit{par}[ u ]
 ///     \gets \textbf{nil}
 /// \end{array}}
 /// \f]
 /// \pre \f$ [ u , v ] \f$ is an edge of the forest
 ADS_LEVEL_TAG void cut( int u , int v );

 /// the edge from \f$ v \f$ to its parent removed, in the trees as rooted
 /// now, \f$ v \f$ the root of its new tree; false if \f$ v \f$ is a root
 ///
 /// In pseudocode (Sleator and Tarjan, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{cutParent}( v ) \cr
 /// 2 & \quad \mathrm{access}( v ) \cr
 /// 3 & \quad \textbf{if}\ \mathit{left}[ v ] = \textbf{nil}\ \textbf{then}
 ///     \ \textbf{return}\ \textbf{false} \cr
 /// 4 & \quad \mathit{par}[ \mathit{left}[ v ] ] \gets \textbf{nil};
 ///     \ \mathit{left}[ v ] \gets \textbf{nil};\ \textbf{return}
 ///     \ \textbf{true}
 /// \end{array}}
 /// \f]
 /// \pre \f$ v \f$ is a node
 ADS_LEVEL_TAG bool cutParent( int v );

 /// the lowest common ancestor of \f$ u \f$ and \f$ v \f$ in the trees as
 /// rooted now, in \f$ O( \log n ) \f$ amortized time
 ///
 /// In pseudocode (Sleator and Tarjan, beyond the book): the last node at
 /// which `access( v )` enters the preferred path that `access( u )` left:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{lca}( u , v ) \cr
 /// 2 & \quad \mathrm{access}( u );\ \textbf{return}\ \mathrm{access}( v )
 /// \end{array}}
 /// \f]
 /// \pre \f$ u \f$ and \f$ v \f$ are nodes of the same tree
 ADS_LEVEL_TAG [[nodiscard]] int lca( int u , int v );

 /// the aggregate by `Op` of the values of the nodes on the path between
 /// \f$ u \f$ and \f$ v \f$, ends included, in \f$ O( \log n ) \f$
 /// amortized time; the root of the tree of \f$ u \f$ becomes \f$ u \f$
 ///
 /// In pseudocode (Sleator and Tarjan, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{aggregate}( u , v ) \cr
 /// 2 & \quad \mathrm{evert}( u );\ \mathrm{access}( v );\ \textbf{return}
 ///     \ \mathit{agg}[ v ] \quad \triangleright\ \text{the splay tree of}
 ///     \text{ the path}
 /// \end{array}}
 /// \f]
 /// \pre \f$ u \f$ and \f$ v \f$ are nodes of the same tree
 ADS_LEVEL_TAG [[nodiscard]] T aggregate( int u , int v );

/*--------------------------- THE OBSERVERS --------------------------------*/

 // subject(), attach() and detach(): those of mod::Observed

/*--------------------------------------------------------------------------*/
 private:
 static constexpr int NONE = -1;  ///< no node

 /// the operations of the plain forest, for those that tell them
 int addNodePlain( const T & x );
 void setValuePlain( int v , const T & x );      ///< as addNodePlain()
 ADS_LEVEL_TAG void linkPlain( int u , int v );  ///< as addNodePlain()
 ADS_LEVEL_TAG void cutPlain( int u , int v );   ///< as addNodePlain()
 ADS_LEVEL_TAG bool cutParentPlain( int v );    ///< as addNodePlain()

 /// the parent of \f$ v \f$ in the trees as rooted now, `NONE` at a root
 [[nodiscard]] int parentOf( int v );

 /// the changes of an operation when someone listens
 int addNodeTold( const T & x );
 void setValueTold( int v , const T & x );  ///< as addNodeTold()
 void linkTold( int u , int v );            ///< as addNodeTold()
 void cutTold( int u , int v );             ///< as addNodeTold()
 bool cutParentTold( int v );              ///< as addNodeTold()

 /// the changes when someone listens, out of the hot code
 ADS_TOLD_PATH int addNodeCold( const T & x ) { return( addNodeTold( x ) ); }
 ADS_TOLD_PATH void setValueCold( int v , const T & x ) {
  setValueTold( v , x );
  }
 ADS_TOLD_PATH void linkCold( int u , int v ) { linkTold( u , v ); }
 ADS_TOLD_PATH void cutCold( int u , int v ) { cutTold( u , v ); }
 ADS_TOLD_PATH bool cutParentCold( int v ) { return( cutParentTold( v ) ); }

 /// whether \f$ x \f$ is the root of its splay tree
 [[nodiscard]] bool isRoot( int x ) const;

 /// the aggregate of \f$ x \f$ from its value and those of its children
 void pull( int x );

 /// the reversal of \f$ x \f$, if any, given to its children
 void push( int x );

 /// \f$ x \f$ one level up in its splay tree
 void rotate( int x );

 /// \f$ x \f$ made the root of its splay tree by rotations in pairs
 ///
 /// In pseudocode (Sleator and Tarjan, beyond the book), with
 /// \f$ p \f$ the parent and \f$ g \f$ the grandparent in the splay tree:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{splay}( x ) \cr
 /// 2 & \quad \text{push the reversals down the path from the root of the}
 ///     \text{ splay tree to } x \cr
 /// 3 & \quad \textbf{while}\ x \text{ is not the root of its splay tree}
 ///     \ \textbf{do} \cr
 /// 4 & \qquad \textbf{if}\ p \text{ is not the root} \textbf{ and } x
 ///     , p \text{ are children on the same side}\ \textbf{then}
 ///     \ \mathrm{rotate}( p ) \quad \triangleright\ \text{zig-zig} \cr
 /// 5 & \qquad \textbf{else if}\ p \text{ is not the root}\ \textbf{then}
 ///     \ \mathrm{rotate}( x ) \quad \triangleright\ \text{zig-zag} \cr
 /// 6 & \qquad \mathrm{rotate}( x )
 /// \end{array}}
 /// \f]
 void splay( int x );

 /// the path from the root of the tree of \f$ v \f$ to \f$ v \f$ made
 /// preferred, \f$ v \f$ the root of its splay tree with no right child;
 /// the last node at which the climb entered a new path
 ///
 /// In pseudocode (Sleator and Tarjan, beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{access}( v ) \cr
 /// 2 & \quad \mathit{last} \gets \textbf{nil};\ x \gets v \cr
 /// 3 & \quad \textbf{while}\ x \ne \textbf{nil}\ \textbf{do} \cr
 /// 4 & \qquad \mathrm{splay}( x );\ \mathit{right}[ x ] \gets
 ///     \mathit{last};\ \mathrm{pull}( x ) \quad \triangleright
 ///     \ \text{the path below } x \text{ replaced} \cr
 /// 5 & \qquad \mathit{last} \gets x;\ x \gets \mathit{par}[ x ] \cr
 /// 6 & \quad \mathrm{splay}( v );\ \textbf{return}\ \mathit{last}
 /// \end{array}}
 /// \f]
 int access( int v );

 /// the root of the tree of \f$ v \f$ in the vector of parents; its
 /// path kept if `keep`, for `reverseUp( v )`
 int rootOf( int v , bool keep = false );

 /// the parents on the path from \f$ v \f$ to its root reversed, which
 /// makes \f$ v \f$ the root
 void reverseUp( int v );

 /// whether \f$ u \f$ and \f$ v \f$ are in the same tree, for the
 /// contracts: on the vector of parents, by two walks counted neither
 /// among the operations nor among the steps, so that the level of the
 /// contracts does not move the change to the splay trees
 [[nodiscard]] bool joined( int u , int v );

 /// an operation on the vector of parents counted, and every 16 of
 /// them `recount()`
 void count( void ) {
  if( ( ++f_ops & 15 ) == 0 )
   recount();
  }

 /// the recent mean of the steps of the walks updated, and the splay
 /// trees taken once it is long
 void recount( void );

 /// whether the splay trees are sound: the parents of the children, and
 /// the aggregates, up to the reversals still to push (audit)
 [[nodiscard]] bool wellFormed( void ) const;

 /// a node: its two children in the splay tree, the left one shallower,
 /// its parent there (or the path-parent of the root of a splay tree),
 /// the flag of a reversal still to push, its value and the aggregate of
 /// its subtree, together, so that a rotation reads one place per node
 struct Node
 {
  int ch[ 2 ];  ///< the left and the right child
  int par;      ///< the parent, or the path-parent
  char rev;     ///< whether the subtree is reversed
  T val;        ///< the value
  T agg;        ///< the aggregate of the subtree
  };

 std::vector< Node > f_t;    ///< the nodes
 std::vector< int > f_p;     ///< the parents, before the splay
			     ///< trees
 std::vector< T > f_pv;      ///< and the values, apart from the
			     ///< nodes
 std::vector< int > f_path;  ///< the path of a walk kept
 int f_pathOf = NONE;        ///< where it starts
 long long f_pathAt = -1;    ///< the version it was taken at
 long long f_version = 0;    ///< the changes of the parents
 bool f_splay = false;       ///< whether the splay trees are in use
 long long f_ops = 0;        ///< the operations on the parents
 long long f_steps = 0;      ///< the steps of the walks of the
			     ///< group of 16 operations of now
 double f_mean = 0;          ///< their recent mean, by operation
 /// the mean steps beyond which the splay trees are taken: about where an
 /// operation on them, \f$ O( \log n ) \f$ amortized with its constant,
 /// costs as much as the walks on the vector (a few nanoseconds a step,
 /// while the vector stays in the caches of the core), as measured
 static constexpr double f_limit = 512;
 std::vector< int > f_stack;  ///< the path of a splay
 T f_id;                      ///< the identity of `Op`
 Op f_op;                     ///< the operation
 friend class mod::Observed< LinkCutTree< T , Op , Policy > >;
 ADS_NO_UNIQUE_ADDRESS mod::SubjectMember< Policy , modifications ,
					   LinkCutTree >
   f_sub;  ///< the observers

 };  // end( class LinkCutTree )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/tree/impl/LinkCutTree.tpp"

/*--------------------------------------------------------------------------*/

#endif /* LinkCutTree.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File LinkCutTree.h --------------------------*/
/*--------------------------------------------------------------------------*/
