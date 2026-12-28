/*--------------------------------------------------------------------------*/
/*------------------------- File PersistentChain.h -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Persistent immutable lists that share their tails, in an arena, beyond
 * the book (since 0.2.0): the trails of the nodes of a search (the
 * decisions from the root, the items taken), where each node extends the
 * chain of its parent by one link and many nodes alive at once share the
 * links above them. `push( parent , args... )` makes a link of payload
 * built from `args` on the chain `parent` (none for a new root) and
 * returns the new chain, its last link; the links never change and never
 * move, so that a chain is a pointer, copied for free and read by any
 * number of nodes, and the links of a chain die all together with the
 * epoch of the arena that holds them, `clear()`, instead of one counter
 * of references per link, as a chain of `std::shared_ptr` would need,
 * with an atomic operation per copy and an allocation per link.
 *
 * Each link keeps its depth (the links of its chain, itself included) and,
 * besides its parent, the jump pointer of Myers, set at `push()` in
 * \f$ O( 1 ) \f$ time by the rule
 * \f[
 *   \mathit{jump}( x ) = \left\{ \begin{array}{ll}
 *     \mathit{jump}( \mathit{jump}( p ) ) & \mbox{if } d( p ) -
 *       d( \mathit{jump}( p ) ) = d( \mathit{jump}( p ) ) -
 *       d( \mathit{jump}( \mathit{jump}( p ) ) ) , \cr
 *     p & \mbox{otherwise,}
 *   \end{array} \right.
 * \f]
 * \f$ p \f$ the parent of \f$ x \f$ and \f$ d \f$ the depth (the empty
 * chain at depth 0), so that the jumps of a link follow the skew-binary
 * decomposition of its depth, and the jump of a link depends on its depth
 * alone. `ancestorAt( x , d )`, the link at depth \f$ d \f$ of the chain
 * \f$ x \f$, takes a jump while it does not pass \f$ d \f$ and a parent
 * otherwise, in \f$ O( \log d( x ) ) \f$ steps, and `meet( a , b )`, the
 * longest common chain of two chains (the lowest common ancestor of two
 * nodes), brings them to the same depth and then climbs both by jumps
 * while their jumps differ and by parents otherwise, also in
 * \f$ O( \log ) \f$ steps. The space is two pointers and a depth of 32 bits
 * per link besides its payload.
 *
 * The links come from an `Arena` [see `Arena.h`] on the allocator `A`
 * rebound, in blocks of \f$ n \f$ links; the store belongs to one thread,
 * and other threads may read its chains, each access happening before the
 * `clear()` of the owner (see \ref theory_memory_epochs).
 *
 * The contracts [see `Contract.h`]: a chain given to an operation is the
 * empty one or one made by the store in the epoch, `ancestorAt( x , d )`
 * needs \f$ d \le d( x ) \f$, and a chain has fewer than \f$ 2^{32} \f$
 * links. The operations are defined in `PersistentChain.tpp`.
 *
 * \see E. W. Myers, An applicative random-access stack, Information
 *      Processing Letters 17(5), 241-248, 1983,
 *      doi:10.1016/0020-0190(83)90106-0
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

#ifndef __ADS_PersistentChain
 #define __ADS_PersistentChain
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/memory/Arena.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------- CLASS PersistentChain --------------------------*/
/*--------------------------------------------------------------------------*/

/// persistent lists of payloads of type `P` sharing their tails, with the
/// jump pointers of Myers, in an arena of links (since 0.2.0)
template< class P , class A = std::allocator< P > >
class PersistentChain
{

/*--------------------------------------------------------------------------*/
 public:
 /// a link of a chain, never changed after `push()`
 struct Link
 {
  const Link * parent;  ///< the link before, nil for a root
  const Link * jump;    ///< the jump pointer of Myers, nil past the root
  std::uint32_t depth;  ///< the links of the chain up to this one, from 1
  P payload;            ///< the payload

  /// the link of parent \f$ p \f$, jump \f$ j \f$ and depth \f$ d \f$,
  /// its payload built from `args`
  template< class... Args >
  Link( const Link * p , const Link * j , std::uint32_t d , std::in_place_t ,
	Args &&... args )
      : parent( p ) , jump( j ) , depth( d ) ,
	payload( std::forward< Args >( args )... ) { }
  };

 /// a chain, its last link; nil is the empty chain
 using Chain = const Link *;

 /// the empty store, its links in blocks of \f$ n \f$ from `alloc`
 /// \pre \f$ n \ge 1 \f$
 explicit PersistentChain( std::size_t n = std::size_t( 1 ) << 12 ,
			   const A & alloc = A() )
     : f_links( n , LinkAlloc( alloc ) ) { }

 /// the chain `parent` extended by a link of payload built from `args`,
 /// in \f$ O( 1 ) \f$ time besides the payload
 ///
 /// In pseudocode (the stack of Myers, beyond the book), \f$ d \f$ the
 /// depth, 0 for nil:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{push}( p , \mathit{args} ) \cr
 /// 2 & \quad x \gets \text{a new link of } \mathit{args};
 ///     \ x.\mathit{parent} \gets p;\ x.d \gets d( p ) + 1 \cr
 /// 3 & \quad \textbf{if}\ p \ne \textbf{nil}\ \textbf{and}
 ///     \ p.\mathit{jump} \ne \textbf{nil}\ \textbf{and}
 ///     \ d( p ) - d( p.\mathit{jump} ) = d( p.\mathit{jump} ) -
 ///     d( p.\mathit{jump}.\mathit{jump} )\ \textbf{then} \cr
 /// 4 & \qquad x.\mathit{jump} \gets p.\mathit{jump}.\mathit{jump} \cr
 /// 5 & \quad \textbf{else}\ x.\mathit{jump} \gets p \cr
 /// 6 & \quad \textbf{return}\ x
 /// \end{array}}
 /// \f]
 /// \pre `parent` is nil or a chain of the epoch, of fewer than
 ///      \f$ 2^{32} - 1 \f$ links
 template< class... Args >
 ADS_LEVEL_TAG Chain push( Chain parent , Args &&... args );

 /// the number of links of the chain \f$ x \f$, 0 for nil
 [[nodiscard]] static std::size_t depth( Chain x ) noexcept {
  return( x ? x->depth : 0 );
  }

 /// the link at depth \f$ d \f$ of the chain \f$ x \f$ (nil for
 /// \f$ d = 0 \f$), in \f$ O( \log d( x ) ) \f$ time
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{ancestorAt}( x , d ) \cr
 /// 2 & \quad \textbf{while}\ d( x ) > d\ \textbf{do} \cr
 /// 3 & \qquad \textbf{if}\ d( x.\mathit{jump} ) \ge d\ \textbf{then}
 ///     \ x \gets x.\mathit{jump}\ \textbf{else}
 ///     \ x \gets x.\mathit{parent} \cr
 /// 4 & \quad \textbf{return}\ x
 /// \end{array}}
 /// \f]
 /// \pre \f$ d \le d( x ) \f$
 ADS_LEVEL_TAG [[nodiscard]] static Chain ancestorAt( Chain x ,
						      std::size_t d );

 /// the longest chain that \f$ a \f$ and \f$ b \f$ share (nil if none),
 /// in \f$ O( \log \max( d( a ) , d( b ) ) ) \f$ time
 ///
 /// In pseudocode (beyond the book):
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{meet}( a , b ) \cr
 /// 2 & \quad a \gets \mathrm{ancestorAt}( a , \min( d( a ) , d( b ) ) );
 ///     \ b \gets \mathrm{ancestorAt}( b , d( a ) ) \cr
 /// 3 & \quad \textbf{while}\ a \ne b\ \textbf{do} \cr
 /// 4 & \qquad \textbf{if}\ a.\mathit{jump} \ne b.\mathit{jump}
 ///     \ \textbf{then}\ ( a , b ) \gets ( a.\mathit{jump} ,
 ///     b.\mathit{jump} ) \cr
 /// 5 & \qquad \textbf{else}\ ( a , b ) \gets ( a.\mathit{parent} ,
 ///     b.\mathit{parent} ) \cr
 /// 6 & \quad \textbf{return}\ a
 /// \end{array}}
 /// \f]
 [[nodiscard]] static Chain meet( Chain a , Chain b );

 /// the calls `f( payload )` on the links of the chain \f$ x \f$, from the
 /// last to the root; a call that returns false stops the visit after it
 template< class F >
 static void forEach( Chain x , F && f ) {
  for( ; x ; x = x->parent )
   if constexpr( std::is_void_v< std::invoke_result_t< F & , const P & > > )
    f( x->payload );
   else if( ! bool( f( x->payload ) ) )
    return;
  }

 /// all the chains dropped, their links destroyed and the blocks kept for
 /// the next ones: a new epoch [see `Arena::clear()`]
 /// \pre no other thread reads a chain of the store: each of its reads
 ///      happens before the call
 void clear( void ) noexcept { f_links.clear(); }

 /// the number of links made in the epoch
 [[nodiscard]] std::size_t size( void ) const { return( f_links.size() ); }

 /// the memory of the blocks of the links, in bytes
 [[nodiscard]] std::size_t bytes( void ) const { return( f_links.bytes() ); }

 /// whether \f$ x \f$ is the empty chain or one made in the epoch, in
 /// \f$ O( \log \beta ) \f$ time for \f$ \beta \f$ blocks [see
 /// `Arena::fresh()`]
 [[nodiscard]] bool fresh( Chain x ) const {
  return( ( x == nullptr ) || f_links.fresh( x ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 using LinkAlloc =
   typename std::allocator_traits< A >::template rebind_alloc< Link >;

 Arena< Link , LinkAlloc > f_links;  ///< the links

 };  // end( class PersistentChain )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/sequence/impl/PersistentChain.tpp"

/*--------------------------------------------------------------------------*/

#endif /* PersistentChain.h included */

/*--------------------------------------------------------------------------*/
/*----------------------- End File PersistentChain.h -----------------------*/
/*--------------------------------------------------------------------------*/
