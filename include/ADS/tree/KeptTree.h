/*--------------------------------------------------------------------------*/
/*---------------------------- File KeptTree.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A rooted tree kept in a `SegmentedVector` [see `SegmentedVector.h`], with
 * links of 32 bits, a visit pruned by a monotone test and the leaves
 * ordered by a bound, beyond the book (since 0.2.0): the tree of the nodes
 * of a search that is kept across its rounds, whose subtrees are cut when
 * their bound is no longer promising and whose leaves are the open nodes.
 *
 * Each node is a record of the vector: its value, its bound and four
 * handles (the parent, the first child, the next and the previous sibling),
 * `kNone` for none, i.e., 16 bytes of links where pointers take 32; a node
 * keeps its handle until it is pruned or the tree compacted. `addRoot()`
 * and `addChild()` make a node in \f$ O( \log \ell ) \f$ time for
 * \f$ \ell \f$ leaves (the child first among its siblings). `prune( h )`
 * cuts the subtree of \f$ h \f$ from its parent in \f$ O( 1 ) \f$ time and
 * erases its \f$ k \f$ nodes, leaving tombstones, in
 * \f$ O( k \log \ell ) \f$; a parent that loses its last child is a leaf
 * again. `visit( keep , f )` walks the tree top-down from the roots and
 * calls \f$ f \f$ on each node that \f$ \mathit{keep} \f$ accepts, skipping
 * the subtree of each node that it rejects, so that the walk costs the
 * nodes accepted and their children rejected, not the size of the tree: the
 * test is monotone (a node rejected has its descendants rejected too, as a
 * bound that only grows down the tree against an incumbent). The leaves
 * are the keys \f$ ( b , h ) \f$ of a `BTreeMap` [see `BTreeMap.h`], so
 * that `leaves( lo , hi , f )` visits the \f$ k \f$ leaves of bound in
 * \f$ [ \mathit{lo} , \mathit{hi} ) \f$ by increasing bound in
 * \f$ O( \log \ell + k ) \f$ time. `compact()` compacts the vector and
 * renumbers the links and the keys of the leaves by the moves.
 *
 * The contracts [see `Contract.h`]: a handle given is that of a live node;
 * the bound changed by `setBound()` only; the invariant, an \f$ O( m ) \f$
 * check at the level 3, is that the links are those of a forest (each child
 * names its parent, the siblings are linked both ways) and that the leaves
 * of the map are the live nodes with no child, with their bounds. The
 * operations are defined in `KeptTree.tpp`.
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

#ifndef __ADS_KeptTree
 #define __ADS_KeptTree
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/sequence/SegmentedVector.h"
#include "ADS/tree/BTreeMap.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*----------------------------- CLASS KeptTree -----------------------------*/
/*--------------------------------------------------------------------------*/

/// a forest of nodes of value `V` and bound `B` in a `SegmentedVector` of
/// segments of \f$ 2^K \f$, with links of 32 bits (since 0.2.0)
template< class V , class B = double , unsigned K = 10 ,
	  class A = std::allocator< V > >
class KeptTree
{

/*--------------------------------------------------------------------------*/
 public:
 using Value = V;               ///< the type of the values
 using Bound = B;               ///< the type of the bounds
 using Handle = std::uint32_t;  ///< the handle of a node

 /// no node
 static constexpr Handle kNone = std::numeric_limits< Handle >::max();

 /// a node: its value, its bound and its links
 struct Node
 {
  V value;                ///< the value
  B bound;                ///< the bound
  Handle parent = kNone;  ///< the parent
  Handle child = kNone;   ///< the first child
  Handle next = kNone;    ///< the next sibling
  Handle prev = kNone;    ///< the previous sibling
  };

 /// the empty forest on the allocator \f$ a \f$
 explicit KeptTree( const A & a = A() )
     : f_v( detail::RebindAlloc< A , Node >( a ) ) { }

/*------------------------------ THE NODES ---------------------------------*/

 /// the number of live nodes
 [[nodiscard]] std::size_t size( void ) const noexcept {
  return( f_v.size() );
  }

 /// the number of leaves, the live nodes with no child
 [[nodiscard]] std::size_t leafCount( void ) const noexcept {
  return( f_leaf.size() );
  }

 /// the number of slots of the vector, live and tombstones
 [[nodiscard]] std::size_t slots( void ) const noexcept {
  return( f_v.slots() );
  }

 /// true if \f$ h \f$ is the handle of a live node
 [[nodiscard]] bool alive( Handle h ) const noexcept {
  return( f_v.alive( h ) );
  }

 /// the node of \f$ h \f$, to be read
 /// \pre \f$ h \f$ is live
 [[nodiscard]] const Node & operator[]( Handle h ) const {
  return( f_v[ h ] );
  }

 /// the value of the node \f$ h \f$, to be written
 /// \pre \f$ h \f$ is live
 [[nodiscard]] V & value( Handle h ) { return( f_v[ h ].value ); }

 /// the vector of the nodes, to be read
 [[nodiscard]] const SegmentedVector< Node , K ,
				      detail::RebindAlloc< A , Node > > &
 store( void ) const noexcept {
  return( f_v );
  }

/*--------------------------- THE MODIFICATIONS ----------------------------*/

 /// a new root of value \f$ v \f$ and bound \f$ b \f$, a leaf; its handle
 ADS_LEVEL_TAG Handle addRoot( V v , B b );

 /// a new child of \f$ p \f$, of value \f$ v \f$ and bound \f$ b \f$, the
 /// first of its siblings and a leaf, in \f$ O( \log \ell ) \f$ time (the
 /// parent leaves the leaves if it was one); its handle
 /// \pre \f$ p \f$ is live
 ADS_LEVEL_TAG Handle addChild( Handle p , V v , B b );

 /// the bound of \f$ h \f$ made \f$ b \f$, in \f$ O( \log \ell ) \f$ time
 /// \pre \f$ h \f$ is live
 ADS_LEVEL_TAG void setBound( Handle h , B b );

 /// the subtree of \f$ h \f$ erased, its \f$ k \f$ nodes left as
 /// tombstones, in \f$ O( k \log \ell ) \f$ time; the parent of \f$ h \f$
 /// becomes a leaf if \f$ h \f$ was its only child; the number erased
 ///
 /// In pseudocode (beyond the book), \f$ p \f$ the parent of \f$ h \f$:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{prune}( h ) \cr
 /// 2 & \quad \text{unlink } h \text{ from its siblings and from } p \cr
 /// 3 & \quad \textbf{if}\ p \ne \textbf{nil}\ \textbf{and}\ p \text{ has no
 ///     child}\ \textbf{then}\ \text{add } ( b( p ) , p ) \text{ to the
 ///     leaves} \cr
 /// 4 & \quad \textbf{foreach}\ x \text{ of the subtree of } h \text{, by a
 ///     stack}\ \textbf{do} \cr
 /// 5 & \qquad \textbf{if}\ x \text{ has no child}\ \textbf{then}
 ///     \ \text{remove } ( b( x ) , x ) \text{ from the leaves} \cr
 /// 6 & \qquad \text{erase } x \text{, a tombstone}
 /// \end{array}}
 /// \f]
 /// \pre \f$ h \f$ is live
 ADS_LEVEL_TAG std::size_t prune( Handle h );

 /// the vector compacted [see `SegmentedVector::compact()`], the links and
 /// the leaves renumbered, in \f$ O( m + \ell \log \ell ) \f$ time;
 /// \f$ f( \mathit{old} , \mathit{new} ) \f$ called for each node that
 /// moves; the number of slots
 template< class F >
 ADS_LEVEL_TAG std::size_t compact( F && f );

 /// the same, with no call
 std::size_t compact( void ) {
  return( compact( []( Handle , Handle ) noexcept { } ) );
  }

/*------------------------------ THE VISITS --------------------------------*/

 /// the trees, depth first from each root (the last made first):
 /// \f$ f( h , x ) \f$ on each node \f$ x \f$ of handle \f$ h \f$ that
 /// \f$ \mathit{keep}( h , x ) \f$ accepts, before its descendants, the
 /// subtree of a node rejected skipped
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{visit}( \mathit{keep} , f ) \cr
 /// 2 & \quad S \gets \text{the roots} \cr
 /// 3 & \quad \textbf{while}\ S \ne \emptyset\ \textbf{do} \cr
 /// 4 & \qquad x \gets \mathrm{pop}( S ) \cr
 /// 5 & \qquad \textbf{if}\ \mathit{keep}( x )\ \textbf{then}\ f( x );
 ///     \ \text{push the children of } x \text{ on } S
 /// \end{array}}
 /// \f]
 /// the cost: the nodes accepted and their children
 template< class Keep , class F >
 void visit( Keep && keep , F && f ) const;

 /// \f$ f( h , x ) \f$ on each leaf \f$ x \f$ of bound in
 /// \f$ [ \mathit{lo} , \mathit{hi} ) \f$, by increasing bound (and
 /// handle), in \f$ O( \log \ell + k ) \f$ time for \f$ k \f$ of them
 template< class F >
 void leaves( B lo , B hi , F && f ) const;

 /// the handle of a leaf of least bound, `kNone` if there is none
 [[nodiscard]] Handle minLeaf( void ) const;

/*--------------------------------------------------------------------------*/
 private:
 using Key = std::pair< B , Handle >;

 void addLeaf( Handle h ) { f_leaf.insert( Key( f_v[ h ].bound , h ) , 0 ); }
 void dropLeaf( Handle h ) { f_leaf.remove( Key( f_v[ h ].bound , h ) ); }
 bool valid( void ) const;

 /// the nodes
 SegmentedVector< Node , K , detail::RebindAlloc< A , Node > > f_v;
 BTreeMap< Key , char > f_leaf;  ///< the leaves by bound
 Handle f_root = kNone;         ///< the first root

 };  // end( class KeptTree )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/tree/impl/KeptTree.tpp"

/*--------------------------------------------------------------------------*/

#endif /* KeptTree.h included */

/*--------------------------------------------------------------------------*/
/*--------------------------- End File KeptTree.h --------------------------*/
/*--------------------------------------------------------------------------*/
