/*--------------------------------------------------------------------------*/
/*----------------------- File ConcurrentFlatTable.h -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * A hash table that many threads read and grow at once, beyond the book:
 * open addressing with linear probing on a vector of atomic words of 64
 * bits, the <em>folklore</em> table that Maier, Sanders and Dementiev found
 * the fastest to read, made to grow while the threads work and to keep its
 * pairs where they are. It is meant as the CLOSED set of a parallel search:
 * `findOrInsert( k , h , v )` takes a key with its hash of 64 bits,
 * computed once by the caller, and either finds the key or inserts it with
 * the value \f$ v \f$, returning in both cases the pair that the table
 * holds, so that the threads that reach the same state at once agree on
 * one pair and only one of them is told that it inserted it.
 *
 * A word of the vector is 0 when its place is free, and is written once,
 * by a compare-and-swap from 0, never changed afterwards but by
 * `update()`: there are no removals. The pairs are kept in one of three
 * ways, chosen by their types and by the processor.
 * - When the key and the value are trivially copyable and fit in 8 bytes
 *   together (e.g., a key of 32 bits with a value of 32 bits, or a key of
 *   64 bits with an empty value, a set), the word is the pair itself
 *   (`packed` is then true): a lookup reads one line of cache, compares
 *   the keys in the words and returns a copy of the value. The pairs whose
 *   key is made of zero bytes, whose word could be 0, are kept apart in
 *   one atomic word, and with them a floating point key \f$ -0 \f$, which
 *   is the key \f$ +0 \f$ by `==` (since 0.2.0).
 * - When they do not, but each fits in 8 bytes (e.g., keys and values of
 *   64 bits), and the compare-and-swap of 16 bytes of Boost.Atomic is free
 *   of locks (`cmpxchg16b` on x86-64, the pairs of AArch64; `inlined` is
 *   then true), a place is two words, the key and the value, written
 *   together by that compare-and-swap: a lookup reads the key, and the
 *   value after it, from the same line, and returns a copy of the value;
 *   the key of zero bytes is kept apart in one place of two words. The
 *   choice is made when compiling: with `ADS_WITH_BOOST`, Boost.Atomic
 *   tells whether the instruction may be used (e.g., with `-mcx16` or
 *   `-march=native` on x86-64), and `ADS_FLAT_CAS16` defined to 0 turns
 *   it off; without Boost the pairs are in nodes, as below.
 * - Otherwise the word holds the index of a node, where the pair lies
 *   with its hash, and 24 bits of the hash, so that a lookup follows the
 *   index only when those bits match (once in \f$ 2^{24} \f$ for another
 *   key); the nodes never move, and the pair returned is a reference to
 *   the node, valid as long as the table. The nodes are cut from segments
 *   of \f$ 2^{12} , 2^{13} , \ldots \f$ nodes, of which each thread
 *   reserves 64 at a time, so that an insertion takes no lock and calls
 *   no allocator but once per 64 nodes; the segments of 2 MB or more are
 *   on huge pages [see `HugePageAllocator.h`], and those of the pairs for
 *   which the table is made, or reserved, are faulted in at once.
 *
 * The place of a key with the hash \f$ h \f$ in a vector of \f$ 2^l \f$
 * words is the top \f$ l \f$ bits of \f$ h \f$, and the key is looked for
 * from there on, cyclically, up to its word or to a word 0. A lookup reads
 * the places of a line of cache at once (8 words, or 4 places of two words
 * when `inlined`), from that of the key on: it loads their words, marks
 * those that are 0 and those that may hold the key, and compares only the
 * marked ones before the first 0. A word of a pair in the words may hold
 * the key when its bits are those of the key, which then says all, as the
 * bytes of the key say all of it and `Eq` is `std::equal_to` (otherwise
 * the places have tags, below); a word of a node when the 24 bits of the
 * hash in it match. The words are thus their own metadata, compared a line
 * at a time as the groups of tags of the tables of Swiss and F14 kind: a
 * key there or a free place, which ends most lookups within the first
 * line at the loads below, costs one miss and one branch, the same line
 * that the phase-concurrent table of Shun and Blelloch reads, and no
 * second line of tags.
 *
 * When the pairs lie in the words but a word cannot tell its key by its
 * bits (an `Eq` of the objects that the keys point to, or keys of
 * floating point), each place has also a tag of a byte, 0 or 7 bits of the
 * hash of its key with the high bit set, kept apart from the words, 8 to
 * an atomic word (the metadata of the tables of Swiss and F14 kind, a byte
 * per place), so that `Eq` reads only the keys of the tag of the key, once
 * in 128 times for another key. A lookup then reads the tags from the
 * place on, 8 at a time, compares them all with its own in one step,
 * compares only the keys of the places whose tag matches, and stops at the
 * first tag 0, while the line of the words of the place is fetched ahead.
 * A tag is written after the word it tags, by the insertion or by any
 * thread that passes the place while inserting, with the same value: a
 * lookup that stops at a tag 0 stops before every key whose insertion has
 * taken effect.
 *
 * The reads of a lookup are atomic loads with acquire: no lock, no
 * read-modify-write, no store, and no check of versions, since a word or a
 * tag, once written, stays. A lookup that ends at a free place reads the
 * vector in use again, and starts over on the new one if the table grew
 * meanwhile (see \ref theory_concurrent_flat). A lookup is thus wait-free
 * when the table does not grow.
 *
 * The insertions (and `update()`) exclude a growth, and the growth
 * excludes them, by a protocol of Dekker over 64 counters on lines of
 * their own, as in the growth of Maier et al. that synchronizes the
 * threads: a thread adds 1 to the counter of its own (a sequentially
 * consistent read-modify-write) and then reads the flag of the growth,
 * while the thread that grows the table raises the flag and then reads
 * the counters; in the single order of the sequentially consistent
 * accesses one of the two comes first, and the other sees it, so that no
 * insertion runs on a vector that is being copied. The thread that grows
 * the table waits for the counters to drop to 0, allocates a vector twice
 * as large, and the threads that come to insert meanwhile help it copy
 * the old vector in blocks of 4096 words, claimed by a counter; the new
 * vector replaces the old one when all the blocks are copied. The lookups
 * never wait: they read the old vector, which no longer changes, until
 * the new one is in use. The vectors replaced are kept until the table is
 * destroyed, since a reader may still be on one; with sizes that double
 * they occupy less than the vector in use.
 *
 * The table grows when its pairs pass half its places, a load at which a
 * lookup of linear probing reads 1.5 words when it succeeds and 2.5 when
 * it fails, on average, most of them on the same line (Knuth); the pairs
 * are counted on the 64 counters above, the count in their upper 48 bits,
 * so that the insertion that leaves the critical section counts its pair
 * in the same read-modify-write, and the sum, which reads 64 lines, is
 * taken once per 1024 insertions of a counter (fewer in a vector of less
 * than \f$ 2^{20} \f$ places, whose half 64 counters would otherwise pass
 * by much). An insertion that reads more than 128 words
 * also grows the table, if it is at least one eighth full; a table less
 * full than that, which only keys of equal hash can make so crowded, is
 * read on to its first free place instead (see
 * \ref theory_concurrent_flat).
 *
 * An `Inserter` is a session of insertions of one thread, which enters
 * the critical section above once, when it is made, and leaves it once,
 * when it is destroyed, counting its pairs in the same read-modify-write:
 * its insertions cost the probe and one compare-and-swap, as those of the
 * phase-concurrent table of Shun and Blelloch, while lookups, insertions
 * and other sessions run at once. It adds its pairs to its counter once
 * per period above, and when they pass half the places, or when a probe
 * is crowded, it leaves, grows the table and enters again. A growth waits
 * for the sessions in course to end, or to leave: a thread that holds a
 * session therefore holds no other session of the table, neither waits
 * for another thread nor calls `insert()`, `findOrInsert()`, `update()`
 * or `reserve()` of the table, and it holds the session for a bounded
 * batch of insertions (e.g., a block of a parallel loop), which a growth
 * started elsewhere then waits for at most.
 *
 * `clear()` writes 0 to every place, in \f$ O( 2^l ) \f$ time, unless the
 * policy `C` of the table is `EpochClear< S >`, which makes it
 * \f$ O( 1 + 2^l / 2^{|S|} ) \f$ amortized, i.e., \f$ O( 1 ) \f$ when
 * \f$ 2^{|S|} \f$ is at least about the capacity, for a table cleared
 * often and filled little in between (the restarts of an incremental
 * search): each group of 8 places has a
 * stamp of the type \f$ S \f$ (32 bits by default, half a byte per place),
 * and the group is in use only if its stamp is the epoch of the table,
 * which `clear()` raises, so that all the groups fall out of use at once.
 * A lookup reads the words (or the tags) of a group only if its stamp is
 * the epoch (a group out of use is free: the lookup stops there), and an
 * insertion that reaches a group out of use first renews it: it takes the
 * group by a compare-and-swap of its stamp to a mark, writes 0 to its
 * words (and to its tags), and stores the epoch with release; the other
 * insertions that reach the group meanwhile wait for the store, a few
 * words long, and the lookups see the group free until then, which is
 * right, since no insertion of the new epoch has taken effect in it. A
 * growth copies only the groups in use, into a vector whose groups all
 * have the epoch. When the epoch would reach the mark, the
 * largest value of \f$ S \f$, `clear()` writes 0 to the whole vector and
 * starts again from the epoch 1, once per \f$ 2^{|S|} - 2 \f$ clears, so
 * that no stamp left from an old epoch can equal a new one; this write
 * gives the amortized bound above (\f$ O( 1 ) \f$ with the default
 * \f$ S \f$ of 32 bits, but not, e.g., with `EpochClear< std::uint8_t >` on
 * \f$ 2^{20} \f$ places). The epochs need
 * keys and values trivially destructible, since the pairs of a table
 * neither `packed` nor `inlined` are dropped with their nodes, which the
 * insertions of the next epoch reuse, with no destructor called; with the
 * default policy, `ZeroingClear`, the table is the same as without it.
 *
 * The insertions are told by phases through the subject policy `P` [see
 * `Modification.h`], `NoObservers` by default, with which the table and
 * its sessions hold no member for the observers and run no code for them.
 * With another policy, and while someone listens, a session keeps the keys
 * it inserts and its destruction appends them to the keys of the phase,
 * under a lock of the table, while `insert()`, `findOrInsert()` and
 * `findOrInsertKey()` of the table append theirs one at a time;
 * `endPhase()`, called by one thread with no session alive and no
 * insertion running, tells them as one `mod::BulkInserted`, each key once,
 * and `clear()` tells `mod::Cleared`, dropping the keys not yet told. No
 * event is told per compare-and-swap: a key written may already have been
 * read by another thread, so that its insertion can be neither refused nor
 * undone, and `prepare()` is not asked.
 *
 * Each operation of a key is linearizable: a lookup at the read of the
 * word that holds the key or of the free place (of its tag, when the
 * places have tags), an insertion that adds its key at its
 * compare-and-swap (at the write of the tag of its word, when the places
 * have tags), and one that finds its key at the read of the word that
 * holds it.
 * `clear()`, `forEach()` and `consistent()` may not run with other
 * operations. The hash of a key is \f$ h( k ) \f$, taken as it is if `H`
 * declares `is_avalanching` [see `FastHash.h`] and mixed by `hashWord()`
 * otherwise; `hash()` gives it, and the hash passed to the operations must
 * be that one.
 *
 * The exception contract (since 0.2.0; see
 * \ref theory_concurrent_exceptions): an insertion or an `update()` whose
 * claim of a node, copy of the key or of the value, equality or function
 * throws leaves its critical section (by a guard, as a session does), so
 * that a later growth does not wait for it, and inserts nothing; the place
 * of a node it made is not reused.
 *
 * The contracts [see `Contract.h`]: the hash passed is `hash( k )`
 * (audit); the invariant is that each key is reached from its place
 * without a free place in between, checked on the key of each operation,
 * and `consistent()` checks it on every pair, with the counters. The
 * operations are defined in `ConcurrentFlatTable.tpp`.
 *
 * \see T. Maier, P. Sanders, R. Dementiev, Concurrent hash tables: fast
 *      and general(?)!, ACM Transactions on Parallel Computing 5(4), 16,
 *      2019, doi:10.1145/3309206
 * \see J. Shun, G. E. Blelloch, Phase-concurrent hash tables for
 *      determinism, ACM Symposium on Parallelism in Algorithms and
 *      Architectures (SPAA), 96-107, 2014, doi:10.1145/2612669.2612687
 * \see C. Purcell, T. Harris, Non-blocking hashtables with open
 *      addressing, International Symposium on Distributed Computing (DISC),
 *      LNCS 3724, 108-121, 2005, doi:10.1007/11561927_10
 * \see D. E. Knuth, The Art of Computer Programming, Volume 3: Sorting and
 *      Searching, 2nd edition, Addison-Wesley, 1998, section 6.4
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

#ifndef __ADS_ConcurrentFlatTable
 #define __ADS_ConcurrentFlatTable
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Abi.h"
#include "ADS/Contract.h"
#include "ADS/Modification.h"
#include "ADS/Portable.h"
#include "ADS/Runtime.h"
#include "ADS/dictionary/FastHash.h"
#include "ADS/memory/HugePageAllocator.h"

#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

#if ADS_FLAT_CAS16
 #include <boost/atomic/atomic_ref.hpp>
#endif

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

ADS_CONFIG_BEGIN( flat_cas16 , ADS_FLAT_CAS16 )

/*--------------------------------------------------------------------------*/
/*------------------------ THE POLICIES OF clear() -------------------------*/
/*--------------------------------------------------------------------------*/

/// the `clear()` of `ConcurrentFlatTable` that writes 0 to every place, in
/// time linear in its capacity; the default
struct ZeroingClear
{ };

/// the `clear()` of `ConcurrentFlatTable` by epochs, in
/// \f$ O( 1 + c / 2^{|S|} ) \f$ amortized time for \f$ c \f$ places: a
/// stamp of the unsigned type \f$ S \f$ per group of 8 places, the group in
/// use only if its stamp is the epoch that `clear()` raises
template< std::unsigned_integral S = std::uint32_t >
 requires( ! std::same_as< S , bool > )
struct EpochClear
{
 using Stamp = S;  ///< the type of the stamps and of the epoch
 };

ADS_CONFIG_END

namespace detail
{
ADS_CONFIG_BEGIN( flat_cas16 , ADS_FLAT_CAS16 )

/// the type of the stamps of the policy C of clear(), and whether it has
/// epochs
template< class C >
struct ClearStamps
{
 using Stamp = std::uint8_t;
 static constexpr bool epochs = false;
 };

template< class S >
 requires( ! std::same_as< S , bool > )
struct ClearStamps< EpochClear< S > >
{
 using Stamp = S;
 static constexpr bool epochs = true;
 };

ADS_CONFIG_END
}  // end( namespace detail )

ADS_CONFIG_BEGIN( flat_cas16 , ADS_FLAT_CAS16 )

/// a policy of `clear()` of `ConcurrentFlatTable`
template< class C >
concept FlatClear =
  std::same_as< C , ZeroingClear > || detail::ClearStamps< C >::epochs;

/*--------------------------------------------------------------------------*/
/*----------------------- CLASS ConcurrentFlatTable ------------------------*/
/*--------------------------------------------------------------------------*/

/// a DICTIONARY shared by threads, by linear probing on atomic words, that
/// grows while they work and never removes; cleared in
/// \f$ O( 1 + c / 2^{|S|} ) \f$ amortized time for \f$ c \f$ places by the
/// policy `EpochClear< S >`, its insertions told by phases through the
/// policy `P`
template< class K , class V , class H = DefaultHash< K > ,
	  class Eq = std::equal_to< K > , class C = ZeroingClear ,
	  class P = NoObservers >
class ConcurrentFlatTable
{

 static_assert( FlatClear< C > ,
		"the policy of clear() is ZeroingClear or EpochClear" );

 /// the bytes of the value in a word, none if it is empty
 static constexpr std::size_t valueBytes( void ) {
  return( std::is_empty_v< V > ? 0 : sizeof( V ) );
  }

 /// whether the bytes of the key say all of it
 static constexpr bool plainKey( void ) {
  return( std::has_unique_object_representations_v< K > ||
	   std::is_floating_point_v< K > );
  }

/*--------------------------------------------------------------------------*/
 public:
 using Key = K;    ///< the type of the keys
 using Value = V;  ///< the type of the values
 using Clear = C;  ///< the policy of `clear()`

 /// true if `clear()` goes by the epochs of `EpochClear`, in
 /// \f$ O( 1 + c / 2^{|S|} ) \f$ amortized time for \f$ c \f$ places
 static constexpr bool epochs = detail::ClearStamps< C >::epochs;

 static_assert( ! epochs || ( std::is_trivially_destructible_v< K > &&
			      std::is_trivially_destructible_v< V > ) ,
		"the epochs drop the pairs with no destructor" );

 /// true if the pairs lie in the words: the key and the value trivially
 /// copyable, the bytes of the key all significant, 8 bytes at most
 static constexpr bool packed =
   std::is_trivially_copyable_v< K > && std::is_trivially_copyable_v< V > &&
   plainKey() && ( sizeof( K ) + valueBytes() <= 8 );

 /// true if the pairs lie in places of two words written by one
 /// compare-and-swap of 16 bytes: not `packed`, the key and the value
 /// trivially copyable, 8 bytes at most each, the bytes of the key all
 /// significant, and the instruction there
 static constexpr bool inlined =
   ( ADS_FLAT_CAS16 != 0 ) && ! packed && std::is_trivially_copyable_v< K > &&
   std::is_trivially_copyable_v< V > && plainKey() && ( sizeof( K ) <= 8 ) &&
   ( sizeof( V ) <= 8 );

 /// a pair of a table neither `packed` nor `inlined`, in a node that never
 /// moves
 struct Entry
 {
  const K key;  ///< the key
  V value;      ///< the value, the caller's to synchronize
  };

 /// what an operation returns of the pair held: a copy of the value if
 /// `packed` or `inlined`, the pair itself otherwise
 using Ref = std::conditional_t< packed || inlined , V , Entry & >;

 /// the keys inserted in a phase, told by `endPhase()`
 using BulkInserted = mod::BulkInserted< K >;

 /// the events: the keys inserted in a phase, the table emptied
 using modifications = mod::list< BulkInserted , mod::Cleared >;

 /// the subject
 using Subject =
   typename P::template bind< modifications , ConcurrentFlatTable >;

 /// true if someone may listen to the insertions, which are then gathered
 /// for `endPhase()`; false with `NoObservers`, whose table holds no member
 /// and runs no code for them
 static constexpr bool told = Subject::template listened< BulkInserted >;

 /// the empty table, with room for \f$ n \f$ pairs (and their nodes)
 /// before it grows, the hash `h` and the equality `eq`
 explicit ConcurrentFlatTable( std::size_t n = 0 , H h = H() , Eq eq = Eq() );

 /// the empty table above, the arguments `o...` of its subject (the static
 /// observers, or the outer subject of `Relay` and its observers)
 template< class... O >
  requires( sizeof...( O ) > 0 )
 ConcurrentFlatTable( std::size_t n , H h , Eq eq , O &... o );

 /// no copy, since the threads share it by its address
 ConcurrentFlatTable( const ConcurrentFlatTable & ) = delete;
 /// no copy, since the threads share it by its address
 ConcurrentFlatTable & operator=( const ConcurrentFlatTable & ) = delete;

 /// the frees of the pairs and of the vectors
 ~ConcurrentFlatTable();

 /// the hash of 64 bits of the key \f$ k \f$ that the operations take
 [[nodiscard]] std::uint64_t hash( const K & k ) const;

 /// the pair of the key \f$ k \f$, of hash \f$ h \f$, inserted with the
 /// value \f$ v \f$ if absent; true if it was inserted
 ///
 /// In pseudocode (the folklore table of Maier et al. that grows, beyond
 /// the book), \f$ W[ 0 .. 2^l - 1 ] \f$ the words of the vector in use,
 /// \f$ c_t \f$ the counter of the thread and \f$ g \f$ the flag of the
 /// growth:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{findOrInsert}( k , h , v ) \cr
 /// 2 & \quad \textbf{loop} \cr
 /// 3 & \qquad c_t \gets c_t + 1\quad \triangleright\ \text{sequentially}
 ///     \text{ consistent} \cr
 /// 4 & \qquad \textbf{if}\ g\ \textbf{then}\ c_t \gets c_t - 1;
 ///     \ \mathrm{help}();\ \textbf{continue} \cr
 /// 5 & \qquad w \gets \text{the word of } ( k , v ) \text{, or of a new}
 ///     \text{ node of } ( h , k , v ) \cr
 /// 6 & \qquad i \gets \lfloor h / 2^{64 - l} \rfloor;\ r \gets 0 \cr
 /// 7 & \qquad \textbf{loop} \cr
 /// 8 & \qquad\quad x \gets W[ i ] \cr
 /// 9 & \qquad\quad \textbf{if}\ x = 0\ \textbf{and}\ \mathrm{CAS}( W[ i ] ,
 ///     0 , w )\ \textbf{then} \cr
 /// 10 & \qquad\qquad c_t \gets c_t - 1 + 2^{16}\quad \triangleright
 ///     \ \text{the pairs of the thread from the bit 16} \cr
 /// 11 & \qquad\qquad \textbf{if}\ \text{they are a multiple of } 2^{\min(
 ///     \max( l - 10 , 0 ) , 10 )} \cr
 ///   & \qquad\qquad\quad \text{and the pairs of all the threads pass }
 ///     2^{l-1} \ \textbf{then}\ \mathrm{grow}( l + 1 ) \cr
 /// 12 & \qquad\qquad \textbf{return}\ ( w , \textbf{true} ) \cr
 /// 13 & \qquad\quad \textbf{if}\ x = 0\ \textbf{then}\ x \gets W[ i ]
 ///     \quad \triangleright\ \text{written by another thread} \cr
 /// 14 & \qquad\quad \textbf{if}\ x \text{ holds } k\ \textbf{then}
 ///     \ c_t \gets c_t - 1;\ \textbf{return}\ ( x , \textbf{false} ) \cr
 /// 15 & \qquad\quad i \gets ( i + 1 ) \bmod 2^l;\ r \gets r + 1 \cr
 /// 16 & \qquad\quad \textbf{if}\ r > 128\ \textbf{and}\ \text{the table}
 ///     \text{ is } 1/8 \text{ full}\ \textbf{then break} \cr
 /// 17 & \qquad c_t \gets c_t - 1;\ \mathrm{grow}( l + 1 ) \cr
 /// 18 & \textbf{procedure}\ \mathrm{grow}( l' ) \cr
 /// 19 & \quad \textbf{if}\ \mathrm{CAS}( g , \textbf{false} , \textbf{true}
 ///     )\ \textbf{then} \cr
 /// 20 & \qquad \textbf{while}\ \text{some } c_t > 0\ \textbf{do}
 ///     \ \text{a pause} \cr
 /// 21 & \qquad W' \gets 2^{l'} \text{ words } 0;\ \text{publish } W'
 ///     \text{ for the helpers} \cr
 /// 22 & \qquad \mathrm{help}();\ \textbf{wait until}\ \text{all the}
 ///     \text{ blocks are copied} \cr
 /// 23 & \qquad W \gets W';\ g \gets \textbf{false}\quad \triangleright
 ///     \ \text{release} \cr
 /// 24 & \quad \textbf{else}\ \mathrm{help}() \cr
 /// 25 & \textbf{procedure}\ \mathrm{help}() \cr
 /// 26 & \quad \textbf{while}\ g\ \textbf{do} \cr
 /// 27 & \qquad \textbf{foreach}\ \text{block of } 4096 \text{ words of } W
 ///     \text{ claimed by a counter}\ \textbf{do} \cr
 /// 28 & \qquad\quad \textbf{foreach}\ x \ne 0 \text{ in the block}
 ///     \ \textbf{do}\ \text{put } x \text{ at the first free place of its}
 ///     \text{ key in } W' \text{, by a CAS}
 /// \end{array}}
 /// \f]
 /// \pre `hash( k )` is \f$ h \f$ (audit)
 std::pair< Ref , bool > findOrInsert( const K & k , std::uint64_t h ,
				      const V & v );

 /// `findOrInsert()` above, with the hash computed
 std::pair< Ref , bool > findOrInsert( const K & k , const V & v );

 /// the key held equal to \f$ k \f$, of hash \f$ h \f$, which is
 /// \f$ k \f$ itself if absent and then inserted; true if it was inserted,
 /// for a `packed` set (an empty value)
 ///
 /// The key held is equal to \f$ k \f$ by `Eq`, not by its bytes: in a set
 /// of pointers to objects compared by `Eq` as the objects themselves, the
 /// threads that insert at once pointers to equal objects all get the
 /// pointer of the one that inserted it, the intrusive set that a parallel
 /// search keeps of its nodes, a word of 8 bytes for each.
 /// \pre `hash( k )` is \f$ h \f$ (audit)
 std::pair< K , bool > findOrInsertKey( const K & k , std::uint64_t h )
  requires( packed && ( valueBytes() == 0 ) );

 /// inserts the pair \f$ ( k , v ) \f$ if \f$ k \f$ is absent; true if it
 /// was, as `findOrInsert()`
 bool insert( const K & k , const V & v );

 /// a session of insertions of one thread, in the critical section from
 /// its construction to its destruction [see below]
 class Inserter;

 /// a copy of the value of the key \f$ k \f$ of hash \f$ h \f$, or nothing
 ///
 /// In pseudocode (beyond the book), with the notation of
 /// `findOrInsert()` above:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{find}( k , h ) \cr
 /// 2 & \quad \textbf{loop} \cr
 /// 3 & \qquad T \gets \text{the vector in use } W\quad \triangleright
 ///     \ \text{acquire} \cr
 /// 4 & \qquad i \gets \lfloor h / 2^{64 - l} \rfloor \cr
 /// 5 & \qquad \textbf{while}\ T[ i ] \ne 0\ \textbf{do}\quad
 ///     \triangleright\ \text{acquire} \cr
 /// 6 & \qquad\quad \textbf{if}\ T[ i ] \text{ holds } k\ \textbf{then}
 ///     \ \textbf{return}\ \text{its value} \cr
 /// 7 & \qquad\quad i \gets ( i + 1 ) \bmod 2^l \cr
 /// 8 & \qquad \textbf{if}\ T \text{ is still the vector in use}
 ///     \ \textbf{then return nil}
 /// \end{array}}
 /// \f]
 /// \pre `hash( k )` is \f$ h \f$ (audit)
 [[nodiscard]] std::optional< V > find( const K & k , std::uint64_t h ) const;

 /// `find()` above, with the hash computed
 [[nodiscard]] std::optional< V > find( const K & k ) const;

 /// a copy of the key held equal to \f$ k \f$ by `Eq`, of hash \f$ h \f$, or
 /// nothing; never inserts
 ///
 /// The lookup of `find()`, which returns the key of the word found
 /// instead of its value: in a set of pointers to objects compared by `Eq`
 /// as the objects themselves, a thread reads the pointer that the table
 /// holds for a state equal to that of \f$ k \f$, so that the set keeps
 /// one word per pointer and no copy of it in the value. As `find()`, it
 /// may run with insertions and growths of any thread, takes no lock and
 /// writes nothing, is wait-free while the table does not grow, and
 /// linearizable at the read of the word that holds the key or of the free
 /// place; the key returned was inserted, whole, before that read.
 /// \pre `hash( k )` is \f$ h \f$ (audit)
 [[nodiscard]] std::optional< K > findKey( const K & k ,
					   std::uint64_t h ) const;

 /// `findKey()` above, with the hash computed
 [[nodiscard]] std::optional< K > findKey( const K & k ) const;

 /// whether the key \f$ k \f$ of hash \f$ h \f$ is there, as `find()`
 /// \pre `hash( k )` is \f$ h \f$ (audit)
 [[nodiscard]] bool contains( const K & k , std::uint64_t h ) const;

 /// `contains()` above, with the hash computed
 [[nodiscard]] bool contains( const K & k ) const;

 /// the line of the words that a lookup of the hash \f$ h \f$ reads first
 /// fetched into the cache, with no wait: a thread about to
 /// look up or insert several keys prefetches them all first, so that
 /// their misses overlap
 void prefetch( std::uint64_t h ) const;

 /// the pair of the key \f$ k \f$ of hash \f$ h \f$, or nil, as `find()`;
 /// for a table neither `packed` nor `inlined`
 /// \pre `hash( k )` is \f$ h \f$ (audit)
 [[nodiscard]] Entry * entry( const K & k , std::uint64_t h ) const
  requires( ! packed && ! inlined );

 /// sets the value \f$ x \f$ of the key \f$ k \f$ to `f( x )`, by a
 /// compare-and-swap of its word (of its place), for a `packed` (an
 /// `inlined`) table; true if \f$ k \f$ is there
 template< class F >
 bool update( const K & k , F && f )
  requires( packed || inlined );

 /// the number of the pairs, the sum of the counters, exact when no
 /// operation runs
 [[nodiscard]] std::size_t size( void ) const;

 /// whether `size()` is 0
 [[nodiscard]] bool empty( void ) const { return( size() == 0 ); }

 /// the number of the places of the vector in use
 [[nodiscard]] std::size_t capacity( void ) const;

 /// the number of the growths of the table so far
 [[nodiscard]] std::size_t rehashes( void ) const;

 /// room for \f$ n \f$ pairs before the table grows: the vector grown to
 /// \f$ 2 n \f$ places at least, as by an insertion, and the nodes of
 /// \f$ n \f$ pairs allocated
 void reserve( std::size_t n );

 /// removes every pair, keeping the capacity; with no other operation
 /// running. Linear in the capacity \f$ c \f$ by default,
 /// \f$ O( 1 + c / 2^{|S|} ) \f$ amortized with `EpochClear< S >`, i.e.,
 /// \f$ O( 1 ) \f$ when \f$ 2^{|S|} \f$ is at least about \f$ c \f$
 /// (the vectors replaced by the growths are freed in both, and once per
 /// \f$ 2^{|S|} - 2 \f$ clears the vector is written whole)
 void clear( void );

 /// the epoch of the table, raised by each `clear()` and back to 1 after
 /// the largest; always 1 without `EpochClear`
 [[nodiscard]] std::uint64_t epoch( void ) const { return( now() ); }

 /// applies `f( const K & , const V & )` to every pair; with no insertion
 /// running
 template< class F >
 void forEach( F && f ) const;

 /// each key once, reached from its place without a free place in
 /// between, and the counters summing to the pairs; with no other
 /// operation running
 [[nodiscard]] bool consistent( void ) const;

 /// the end of a phase of insertions: the keys inserted since the last
 /// call (by the sessions and by `insert()`, `findOrInsert()` and
 /// `findOrInsertKey()`), each once, told to the observers as one
 /// `BulkInserted`, from the calling thread, if there are some and someone
 /// listens; nothing with `NoObservers`. The insertions are made when they
 /// are told, since a compare-and-swap that other threads may already have
 /// seen can be neither refused nor undone: `prepare()` is not asked, and
 /// an observer that throws leaves them made
 /// \pre no session alive and no insertion running
 void endPhase( void );

 /// the subject, for `ADS::batch()`
 [[nodiscard]] Subject & subject( void ) { return( f_sub ); }
 /// the subject
 [[nodiscard]] const Subject & subject( void ) const { return( f_sub ); }

 /// attaches the observer \f$ o \f$ and gives its number
 /// \pre no batch is open, no insertion running
 template< class O >
 int attach( O & o )
  requires( Subject::dynamic )
 {
  return( f_sub.attach( o ) );
  }

 /// detaches the observer number \f$ \mathit{id} \f$
 /// \pre it is attached, no batch is open, no insertion running
 void detach( int id )
  requires( Subject::dynamic )
 {
  f_sub.detach( id );
  }

/*--------------------------------------------------------------------------*/
 private:
 static constexpr int kLeast = 6;     ///< log2 of the least vector
 static constexpr int kStripes = 64;  ///< the counters of the threads
 static constexpr int kProbe = 128;   ///< the words read before a
				      ///< growth
 static constexpr int kBlock = 4096;  ///< the words of a block copied
 static constexpr int kSlab = 64;     ///< the nodes a thread reserves
 static constexpr int kLgSeg = 12;    ///< log2 of the first segment
 static constexpr int kSegs = 29;     ///< the segments, at most
 static constexpr int kFp = 40;       ///< the bits of a node index

 using Stamp = typename detail::ClearStamps< C >::Stamp;  ///< of a group

 /// the stamp of a group being renewed, never an epoch
 static constexpr Stamp kBusy = std::numeric_limits< Stamp >::max();

 /// what takes the place of the stamps and of the epoch without EpochClear
 struct NoStamps
 { };

 /// the stamps of the groups of a vector
 using Stamps = std::conditional_t< epochs , std::atomic< Stamp > * ,
				    NoStamps >;

 /// the epoch now, 1 without EpochClear
 [[nodiscard]] Stamp now( void ) const {
  if constexpr( epochs )
   return( f_epoch );
  else
   return( 1 );
  }

 /// a node: the pair with its hash
 struct Node
 {
  /// the hash of the key
  std::uint64_t h;
  /// the pair
  Entry e;
  };

 /// a counter of the threads: in the critical section in the low 16 bits,
 /// pairs inserted above them
 struct alignas( 64 ) Stripe
 {
  /// the two counters in one word
  std::atomic< std::uint64_t > w{ 0 };
  };

 /// a vector of 2^lg words, and its copy into the next one
 struct Table
 {
  /// log2 of the places
  int lg;
  /// the words
  std::atomic< std::uint64_t > * W;
  /// the tags of the places, if they have tags, a byte each, 8 to a word:
  /// 0 for a place free or whose pair is not yet inserted, 7 bits of its
  /// hash with the high bit set otherwise; the byte j of the word g is the
  /// place 8 g + j; nil if the places have no tags
  std::atomic< std::uint64_t > * G = nullptr;
  /// the stamps of the groups of 8 places, with EpochClear; nothing
  /// otherwise
  ADS_NO_UNIQUE_ADDRESS Stamps E{};
  /// the vector it is being copied into, or nil
  std::atomic< Table * > next{ nullptr };
  /// the blocks claimed and those copied
  std::atomic< std::size_t > claimed{ 0 } , copied{ 0 };
  /// the vector of 2^l words 0, its groups stamped e with EpochClear
  Table( int l , Stamp e );
  /// no copy, since it owns its words
  Table( const Table & ) = delete;
  /// no copy, since it owns its words
  Table & operator=( const Table & ) = delete;
  /// frees the words
  ~Table();
  /// the number of the places
  [[nodiscard]] std::size_t places( void ) const {
   return( std::size_t( 1 ) << lg );
   }
  /// the number of the groups of 8 places, and of the words of the tags
  [[nodiscard]] std::size_t groups( void ) const { return( places() >> 3 ); }
  /// the tag of the place i, if the places have tags
  [[nodiscard]] std::uint8_t tagAt( std::size_t i ) const {
   return( std::uint8_t( G[ i >> 3 ].load( std::memory_order_acquire ) >>
			  ( 8 * ( i & 7 ) ) ) );
   }
  /// the number of the blocks copied by the growth
  [[nodiscard]] std::size_t blocks( void ) const {
   return( ( places() + kBlock - 1 ) / kBlock );
   }
  };

 /// the reservation of a thread: the nodes [ next , end ) of the table id
 struct Slab
 {
  /// the table
  std::uint64_t id = 0;
  /// the nodes reserved and not used
  std::uint64_t next = 0 , end = 0;
  };

 /// the bytes of x as a word, the rest 0
 template< class X >
 [[nodiscard]] static std::uint64_t bits( const X & x , std::size_t at );

 /// the words of a place: 2 if inlined, 1 otherwise
 static constexpr std::size_t kWords = inlined ? 2 : 1;

 /// the places of a line of 64 bytes, which a lookup reads at once
 static constexpr std::size_t kLine = 8 / kWords;

 /// whether a word holds the key when its bits of the key are those of
 /// the key: the pairs in the words, all the bytes of the key significant
 /// (not a floating point) and `Eq` the equality of `std::equal_to`
 static constexpr bool kExact =
   ( packed || inlined ) && std::has_unique_object_representations_v< K > &&
   ( std::is_same_v< Eq , std::equal_to< K > > ||
     std::is_same_v< Eq , std::equal_to<> > );

 /// whether the places have tags: if the pairs lie in the words and a
 /// word cannot tell its key by its bits alone (`Eq` of the objects
 /// pointed to, keys of floating point), so that a lookup compares by `Eq`
 /// only the keys of its tag; the pairs in nodes cost a second miss
 /// anyway, and a third for the tags would slow down the lookups that find
 /// their key
 static constexpr bool kTagged = ( packed || inlined ) && ! kExact;

 /// the bits of the key in the word of a pair in the words
 static constexpr std::uint64_t kKeyBits =
   sizeof( K ) >= 8
     ? ~std::uint64_t( 0 )
     : ( std::uint64_t( 1 ) << ( 8 * ( sizeof( K ) % 8 ) ) ) - 1;

 /// how the probe of an insertion in a vector ended
 enum class Probe {
  inserted ,  ///< the pair written into a free place
  found ,     ///< the key there
  crowded    ///< more than 128 words read at a load of 1/8 at least
  };

 /// the value in the word w of a place of an inlined table
 [[nodiscard]] static V inValue( std::uint64_t w );

 /// the place of two words at p set from ( k0 , v0 ) to ( k1 , v1 ) by a
 /// compare-and-swap of 16 bytes; false and ( k0 , v0 ) the place found
 /// if it was not ( k0 , v0 )
 static bool cas16( std::atomic< std::uint64_t > * p , std::uint64_t & k0 ,
		    std::uint64_t & v0 , std::uint64_t k1 , std::uint64_t v1 );

 /// the insertion of findOrInsert() into a table not `inlined`: the word
 /// that holds the key, and true if it was inserted
 ADS_LEVEL_TAG std::pair< std::uint64_t , bool >
 placeWord( const K & k , std::uint64_t h , const V & v );

 /// findOrInsert() of an inlined table
 ADS_LEVEL_TAG std::pair< Ref , bool >
 placeInline( const K & k , std::uint64_t h , const V & v );

 /// the probe of the insertion of ( k , v ), of hash h, into T, within
 /// the critical section, for a table not `inlined`: the word that holds
 /// the key in w; the node made, if any, in nd and idx, kept for the probe
 /// again after a growth
 ADS_LEVEL_TAG Probe probeWord( Table & T , const K & k , std::uint64_t h ,
				const V & v , std::uint64_t & w , Node *& nd ,
				std::uint64_t & idx );

 /// the probe of the insertion of ( k , v ), of hash h, into T, within
 /// the critical section, for an inlined table: the value held in x
 ADS_LEVEL_TAG Probe probeInline( Table & T , const K & k , std::uint64_t h ,
				  const V & v , V & x );

 /// the pair of the word w of a table not `inlined`, as returned
 [[nodiscard]] Ref refOf( std::uint64_t w ) const
  requires( ! inlined );

 /// the critical section of the counter s left, the n pairs inserted
 /// counted, and the vector T grown if they pass half its places
 void leave( Stripe & s , Table * T , std::uint64_t n );

 /// the place of the key k of hash h in the vector in use, its first word,
 /// or nil
 ADS_LEVEL_TAG [[nodiscard]] const std::atomic< std::uint64_t > *
 locate( const K & k , std::uint64_t h ) const;

 /// the word of the pair ( k , v ) of a packed table
 [[nodiscard]] static std::uint64_t pack( const K & k , const V & v );

 /// the key of the word w of a packed table
 [[nodiscard]] static K keyOf( std::uint64_t w );

 /// the value of the word w of a packed table
 [[nodiscard]] static V valueOf( std::uint64_t w );

 /// the mark of the word of the key of zero bytes, kept apart
 [[nodiscard]] static std::uint64_t mark( void );

 /// whether the bytes of k are all 0, the key kept apart if packed
 [[nodiscard]] static bool zeroKey( const K & k );

 /// the place of the hash h in T
 [[nodiscard]] static std::size_t home( std::uint64_t h , const Table & T );

 /// the tag of the hash h, never 0
 [[nodiscard]] static std::uint8_t tag( std::uint64_t h );

 /// the tag of the place i of T, holding the word w, set if not yet; 0
 /// if the places have no tags
 std::uint8_t tagged( Table & T , std::size_t i , std::uint64_t w ) const;

 /// the tag of the place i of T, holding a word of hash h, set if not
 /// yet; 0 if the places have no tags
 std::uint8_t tagWith( Table & T , std::size_t i , std::uint64_t h ) const;

 /// whether the word w of a table without tags may hold the key: its
 /// bits of the key are kb, if they say all of the key, or it is not 0
 /// and its 24 bits of the hash are those of h, if the pairs are in nodes
 [[nodiscard]] static bool mayHold( std::uint64_t w , std::uint64_t kb ,
				    std::uint64_t h );

 /// the 24 bits of the hash h in a word that is not packed
 [[nodiscard]] static std::uint64_t print( std::uint64_t h );

 /// the node of the index i, 0 on
 [[nodiscard]] Node * node( std::uint64_t i ) const;

 /// whether the word w holds the key k of hash h
 [[nodiscard]] bool holds( std::uint64_t w , const K & k ,
			   std::uint64_t h ) const;

 /// the hash of the pair of the word w
 [[nodiscard]] std::uint64_t hashOf( std::uint64_t w ) const;

 /// the word that holds k of hash h in the vector in use, or 0
 [[nodiscard]] std::uint64_t lookup( const K & k , std::uint64_t h ) const;

 /// the counter of this thread
 [[nodiscard]] Stripe & stripe( void ) const;

 /// the critical section entered, waiting out a growth; the vector in use
 Table * enter( Stripe & s );

 /// the segment j of the nodes, allocated if it is not yet, its pages
 /// faulted if touch
 void segment( int j , bool touch );

 /// the segments of the first n nodes allocated and faulted, if not
 /// packed
 void nodes( std::size_t n );

 /// the index of a free node of the reservation of this thread
 std::uint64_t claim( void );

 /// the node of the index i, the first free one of the reservation of
 /// this thread, used
 void consume( std::uint64_t i );

 /// the reservations of this thread, for the tables it used last
 [[nodiscard]] static Slab * slabs( void );

 /// the copy of T into its next vector helped while a growth runs
 void help( void );

 /// the blocks of T copied into N, as many as claimed
 void copy( Table & T , Table & N );

 /// the vector grown from T to 2^lg places, by this thread or another
 void grow( Table * T , int lg );

 /// the insertions of a counter between two sums of the counters, for
 /// a vector of 2^lg places
 [[nodiscard]] static std::uint64_t period( int lg );

 /// the sum of the pairs of the counters
 [[nodiscard]] std::size_t counted( void ) const;

 /// whether the group g of T is in use: its stamp is the epoch, always
 /// without EpochClear
 [[nodiscard]] bool live( const Table & T , std::size_t g ) const;

 /// the group g of T in use, renewed by this thread or by another, which
 /// this one waits for, if its stamp is older; within the critical section
 /// of an insertion
 ///
 /// In pseudocode (beyond the book), \f$ E_g \f$ the stamp of the group
 /// \f$ g \f$, \f$ \epsilon \f$ the epoch of the table and \f$ \beta \f$
 /// the mark of a group being renewed:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{renew}( T , g ) \cr
 /// 2 & \quad \textbf{loop} \cr
 /// 3 & \qquad e \gets E_g\quad \triangleright\ \text{acquire} \cr
 /// 4 & \qquad \textbf{if}\ e = \epsilon\ \textbf{then return} \cr
 /// 5 & \qquad \textbf{if}\ e \ne \beta\ \textbf{and}\ \mathrm{CAS}( E_g ,
 ///     e , \beta )\ \textbf{then} \cr
 /// 6 & \qquad\quad \text{write 0 to the words (and to the tags) of } g
 ///     \cr
 /// 7 & \qquad\quad E_g \gets \epsilon\quad \triangleright\ \text{release};
 ///     \ \textbf{return} \cr
 /// 8 & \qquad \text{a pause, or a yield after 64 of them}\quad
 ///     \triangleright\ \text{renewed by another thread}
 /// \end{array}}
 /// \f]
 void renew( Table & T , std::size_t g ) const;

 /// the first word of the place i of T, read with acquire, 0 if its group
 /// is not in use
 [[nodiscard]] std::uint64_t wordAt( const Table & T , std::size_t i ) const;

 /// whether the word w is reached from its place in T without a free
 /// place in between
 [[nodiscard]] bool reached( const Table & T , std::size_t i ) const;

 std::unique_ptr< Stripe[] > f_S;            ///< the counters of the threads
 std::atomic< bool > f_grow{ false };        ///< the flag of a growth
 std::atomic< Table * > f_table{ nullptr };  ///< the vector in use
 std::vector< std::unique_ptr< Table > > f_old;  ///< the vectors replaced
 std::unique_ptr< Table > f_cur;                 ///< the vector in use, owned
 /// the pair of the key of zero bytes: in the first word if packed, in
 /// both with 1 in the first if inlined
 alignas( 16 ) std::atomic< std::uint64_t > f_zero[ 2 ];
 std::atomic< Node * > f_seg[ kSegs ];        ///< the segments of the nodes
 std::atomic< std::uint64_t > f_nodes{ 0 };   ///< the nodes reserved
 std::atomic< std::uint64_t > f_id;           ///< the identity of the nodes
 std::atomic< std::size_t > f_rehashes{ 0 };  ///< the growths
 /// the epoch, with EpochClear
 ADS_NO_UNIQUE_ADDRESS std::conditional_t< epochs , Stamp ,
					   NoStamps > f_epoch{};
 H f_h;
 Eq f_eq;

 /// the keys inserted in the phase, under a lock, when someone may listen
 struct Gathered
 {
  std::mutex m;           ///< the lock
  std::vector< K > keys;  ///< the keys
  };

 /// nothing gathered, with no observer
 struct NoGathered
 { };

 /// the keys of k appended to those of the phase, if someone listens now
 void gather( std::span< const K > k );

 /// the segments, the vector and the nodes of the empty table with room
 /// for n pairs
 void start( std::size_t n );

 /// the keys of the phase, when someone may listen
 ADS_NO_UNIQUE_ADDRESS std::conditional_t< told , Gathered ,
					   NoGathered > f_got;
 ADS_NO_UNIQUE_ADDRESS Subject f_sub;  ///< the observers

 static_assert( ! std::is_same_v< P , NoObservers > ||
		  ( ! told && std::is_empty_v< Subject > ) ,
		"with NoObservers, no member and no code for the observers" );

 };  // end( class ConcurrentFlatTable )

/*--------------------------------------------------------------------------*/
/*------------------- CLASS ConcurrentFlatTable::Inserter ------------------*/
/*--------------------------------------------------------------------------*/

/// a session of insertions of one thread into a `ConcurrentFlatTable`:
/// the critical section entered once, when it is made, and left once, when
/// it is destroyed, so that each insertion costs its probe and one
/// compare-and-swap; lookups, insertions and other sessions run at once
///
/// Its pairs are added to the counter of the thread once per period of the
/// table, and the session leaves, grows the table and enters again when
/// they pass half the places, or when a probe is crowded; the destruction
/// counts the pairs left and grows the table if they pass half of it (a
/// growth that fails for want of memory there leaves the table as it is,
/// to the next insertion that counts). A growth waits for the sessions in
/// course to end, or to leave. When someone listens to the table, the
/// session keeps the keys it inserts, and its destruction appends them to
/// those of the phase, under the lock of the table, once [see
/// `endPhase()`].
/// \pre the thread that holds a session holds no other session of the
///      table, waits for no other thread, and calls neither `insert()`,
///      `findOrInsert()`, `update()` nor `reserve()` of the table, until
///      it destroys the session
template< class K , class V , class H , class Eq , class C , class P >
class ConcurrentFlatTable< K , V , H , Eq , C , P >::Inserter
{
 public:
 /// the session of this thread on the table \f$ t \f$, its critical
 /// section entered (after a growth in course, which it helps)
 explicit Inserter( ConcurrentFlatTable & t );

 /// no copy, since it holds the critical section of its thread
 Inserter( const Inserter & ) = delete;
 /// no copy, since it holds the critical section of its thread
 Inserter & operator=( const Inserter & ) = delete;

 /// the critical section left, the pairs inserted counted, and the table
 /// grown if they pass half its places
 ~Inserter();

 /// the pair of the key \f$ k \f$, of hash \f$ h \f$, inserted with the
 /// value \f$ v \f$ if absent, as `ConcurrentFlatTable::findOrInsert()`;
 /// true if it was inserted
 /// \pre `hash( k )` is \f$ h \f$ (audit)
 ADS_LEVEL_TAG std::pair< Ref , bool >
 findOrInsert( const K & k , std::uint64_t h , const V & v );

 /// `findOrInsert()` above, with the hash computed
 std::pair< Ref , bool > findOrInsert( const K & k , const V & v ) {
  return( findOrInsert( k , f_t.hash( k ) , v ) );
  }

 /// inserts the pair \f$ ( k , v ) \f$ if \f$ k \f$ is absent; true if it
 /// was
 bool insert( const K & k , const V & v ) {
  return( findOrInsert( k , f_t.hash( k ) , v ).second );
  }

 /// the number of the pairs inserted by the session and not yet counted
 [[nodiscard]] std::uint64_t pending( void ) const { return( f_n ); }

/*--------------------------------------------------------------------------*/
 private:
 /// the pairs counted and the section left, the table grown to 2^lg
 /// places at least (if lg is greater than its own), the section entered
 /// again
 void regrow( int lg );

 ConcurrentFlatTable & f_t;  ///< the table
 Stripe & f_s;               ///< the counter of the thread
 Table * f_T;                ///< the vector in use while in the section
 std::uint64_t f_n = 0;      ///< the pairs inserted and not counted
 /// the keys inserted by the session, when someone may listen
 ADS_NO_UNIQUE_ADDRESS std::conditional_t< told , std::vector< K > ,
					   NoGathered >
   f_keys;
 };  // end( class ConcurrentFlatTable::Inserter )

/*--------------------------------------------------------------------------*/

ADS_CONFIG_END

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/concurrent/impl/ConcurrentFlatTable.tpp"

/*--------------------------------------------------------------------------*/

#endif /* ConcurrentFlatTable.h included */

/*--------------------------------------------------------------------------*/
/*---------------------- End File ConcurrentFlatTable.h --------------------*/
/*--------------------------------------------------------------------------*/
