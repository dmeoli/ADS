/*--------------------------------------------------------------------------*/
/*----------------------------- File MaxFlow.h -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The maximum flow of section 15.2 in a network
 * \f$ G = ( V , E , s , t , c ) \f$, with integer capacities, and the minimum
 * cut. The network keeps for each edge its residual twin, so that the residual
 * capacity \f$ c_f( u , v ) = c( u , v ) - f( u , v ) \f$ of both directions
 * is at hand. By Theorem 15.1 (maximum flow / minimum cut) \f$ f \f$ is
 * maximum if and only if there is no augmenting path, a path from \f$ s \f$
 * to \f$ t \f$ in the residual network, and then the nodes \f$ S \f$
 * reached from \f$ s \f$ give a cut \f$ ( S , V \setminus S ) \f$ of
 * capacity \f$ | f | \f$. The local search augments the flow along
 * augmenting paths:
 *
 * - `FORD_FULKERSON`, any path, by a depth first visit:
 *   \f$ O( ( n + m ) |f^*| ) \f$;
 * - `EDMONDS_KARP`, a shortest path, by a breadth first visit:
 *   \f$ O( n m^2 ) \f$;
 * - `DINIC`, the blocking flows of the levels of a breadth first visit:
 *   \f$ O( n^2 m ) \f$, \f$ O( m \sqrt{n} ) \f$ on the unit networks
 *   (unit capacities, and each node but \f$ s \f$ and \f$ t \f$ with a
 *   single edge in or a single edge out), e.g., the bipartite matching,
 *   and \f$ O( m \min( \sqrt{m} , n^{2/3} ) ) \f$ with unit capacities
 *   alone (Even and Tarjan, 1975) (the bound that the book gives for the
 *   algorithm of the three Indians, Karzanov, Malhotra, Kumar and
 *   Maheshwari, of which this is the forerunner);
 * - `PUSH_RELABEL`, beyond the book, the push-relabel of Goldberg and
 *   Tarjan, which keeps a preflow and labels that bound the distances from
 *   \f$ t \f$, with its global relabelings and gaps and its warm start from
 *   the flow there is [see `PushRelabel.h`, which this header includes].
 *
 * The best bound that the book attributes to Karmarkar (1984),
 * \f$ O( n m \log( n^2 / m ) ) \f$, is the one of the push-relabel of
 * Goldberg and Tarjan (1988) with the dynamic trees; Karmarkar's is the
 * interior point method for linear programming. Every way starts from the
 * flow there is, and `setCapacity()` may lower a capacity below the flow
 * of its edge, which leaves an excess and a deficit for the next
 * `maxFlow()` to route first (the reparametrization of the dynamic cuts of
 * Kohli and Torr), so that a flow is reoptimized after any change of the
 * capacities [see `MaxFlowObserver` of `Reoptimization.h`]. The network
 * keeps the ends of the flow there is: a `maxFlow()` for other ends, or
 * after `assignFlow()`, first takes the net flow into every node but the
 * new ends as an excess or a deficit of the same kind, in
 * \f$ O( n + m ) \f$, so that it starts from a flow from s to t and not
 * from one that is conserved elsewhere.
 * After `maxFlow( s , t )` the network keeps a certificate of the flow, the
 * nodes \f$ S \f$ that \f$ s \f$ reaches in the residual network and
 * those \f$ T \f$ that reach \f$ t \f$, computed at their first need:
 * by Picard and Queyranne all the minimum cuts lie between them, so that an
 * arc \f$ ( a , b ) \f$ that enters the residual network opens an
 * augmenting path if and only if \f$ a \in S \f$ and \f$ b \in T \f$,
 * and otherwise grows \f$ S \f$ or \f$ T \f$ by the nodes it joins; the
 * next `maxFlow( s , t )` then returns 0 in \f$ O( 1 ) \f$, and a
 * repair needs no visit to know that it has work to do.
 * `feasibleCirculation()` decides whether a circulation with lower and
 * upper bounds on the edges exists, by a maximum flow from a new source
 * that gives each node the lower bounds entering it.
 *
 * The contracts [see `Contract.h`]: a network has \f$ n \ge 0 \f$ nodes,
 * an edge joins two of them with a capacity \f$ c \ge 0 \f$, `maxFlow()`
 * needs two distinct nodes; the invariant is the skew symmetry of the flow
 * on each edge and its twin, within the capacity. At the level of the
 * audits `maxFlow()` ensures that no augmenting path is left, and
 * `feasibleCirculation()` that the flows it gives are within the bounds
 * and conserved at every node.
 * The operations are defined in `MaxFlow.tpp`.
 *
 * \see A. Montresor, Algoritmi e Strutture Dati, 2025, section 15.2,
 *      https://algoritmicamente.it/materiali/libro/capitoli/cap15.pdf
 * \see L. R. Ford, D. R. Fulkerson, Maximal flow through a network,
 *      Canadian Journal of Mathematics 8, 399-404, 1956,
 *      doi:10.4153/CJM-1956-045-5
 * \see J. Edmonds, R. M. Karp, Theoretical improvements in algorithmic
 *      efficiency for network flow problems, Journal of the ACM 19(2),
 *      248-264, 1972, doi:10.1145/321694.321699
 * \see E. A. Dinic, Algorithm for solution of a problem of maximum flow in
 *      a network with power estimation, Soviet Mathematics Doklady 11,
 *      1277-1280, 1970
 * \see A. V. Karzanov, Determining the maximal flow in a network by the
 *      method of preflows, Soviet Mathematics Doklady 15, 434-437, 1974
 * \see V. M. Malhotra, M. P. Kumar, S. N. Maheshwari, An \f$ O( |V|^3 ) \f$
 *      algorithm for finding maximum flows in networks, Information
 *      Processing Letters 7(6), 277-278, 1978,
 *      doi:10.1016/0020-0190(78)90016-9
 * \see S. Even, R. E. Tarjan, Network flow and testing graph
 *      connectivity, SIAM Journal on Computing 4(4), 507-518, 1975,
 *      doi:10.1137/0204043
 * \see N. Karmarkar, A new polynomial-time algorithm for linear
 *      programming, Combinatorica 4(4), 373-395, 1984,
 *      doi:10.1007/BF02579150
 * \see A. V. Goldberg, R. E. Tarjan, A new approach to the maximum-flow
 *      problem, Journal of the ACM 35(4), 921-940, 1988,
 *      doi:10.1145/48014.61051
 * \see J.-C. Picard, M. Queyranne, On the structure of all minimum cuts
 *      in a network and applications, Mathematical Programming Study 13,
 *      8-16, 1980, doi:10.1007/BFb0120902
 * \see P. Kohli, P. H. S. Torr, Dynamic graph cuts for efficient inference
 *      in Markov random fields, IEEE Transactions on Pattern Analysis and
 *      Machine Intelligence 29(12), 2079-2088, 2007,
 *      doi:10.1109/TPAMI.2007.1128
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

#ifndef __ADS_MaxFlow
 #define __ADS_MaxFlow
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/// the way of increasing the flow
enum class Augment {
 FORD_FULKERSON ,  ///< any augmenting path, by a visit in depth
 EDMONDS_KARP ,    ///< a shortest augmenting path, by a visit in breadth
 DINIC ,           ///< a blocking flow on the levels of a visit in breadth
 PUSH_RELABEL     ///< the pushes and the relabelings of a preflow
 };

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS FlowNetwork ----------------------------*/
/*--------------------------------------------------------------------------*/

/// a network of flow with integer capacities
class FlowNetwork
{

/*--------------------------------------------------------------------------*/
 public:
 /// the network of the nodes \f$ 0 , \ldots , n - 1 \f$, with no edge
 /// \pre \f$ n \ge 0 \f$
 ADS_LEVEL_TAG explicit FlowNetwork( int n );

 /// the number of nodes
 [[nodiscard]] int n( void ) const { return( int( f_adj.size() ) ); }

 /// the edge \f$ ( u , v ) \f$ of capacity \f$ c \f$, and its number
 /// \pre \f$ u \f$ and \f$ v \f$ are nodes, \f$ c \ge 0 \f$, at most
 ///      \f$ 2^{30} - 1 \f$ edges in all, since the edges and their twins
 ///      are numbered by `int`
 ADS_LEVEL_TAG int addEdge( int u , int v , long long c );

 /// a new node, with no edge, and its number
 int addNode( void );

 /// the capacity of the edge number \f$ e \f$ set to \f$ c \f$, its flow
 /// kept if at most \f$ c \f$ and cut to \f$ c \f$ otherwise, the
 /// difference left as an excess at the tail and a deficit at the head,
 /// which the next `maxFlow()` routes before it increases the flow
 /// \pre \f$ e \f$ is the number of an edge, \f$ c \ge 0 \f$
 ADS_LEVEL_TAG void setCapacity( int e , long long c );

 /// the flow on the edge number \f$ e \f$
 /// \pre \f$ e \f$ is the number of an edge
 ADS_LEVEL_TAG [[nodiscard]] long long flow( int e ) const;

 /// the capacity of the edge number \f$ e \f$
 /// \pre \f$ e \f$ is the number of an edge
 ADS_LEVEL_TAG [[nodiscard]] long long capacity( int e ) const;

 /// the number of the places of the edges: the edge \f$ e \f$, an even
 /// number, and its residual twin \f$ e + 1 \f$
 [[nodiscard]] int places( void ) const { return( int( f_to.size() ) ); }

 /// the tail of the edge number \f$ e \f$
 /// \pre \f$ e \f$ is the number of an edge or of a twin
 ADS_LEVEL_TAG [[nodiscard]] int tail( int e ) const {
  ADS_PRE( ( e >= 0 ) && ( e < places() ) );
  return( f_to[ std::size_t( e ^ 1 ) ] );
  }

 /// the head of the edge number \f$ e \f$
 /// \pre \f$ e \f$ is the number of an edge or of a twin
 ADS_LEVEL_TAG [[nodiscard]] int head( int e ) const {
  ADS_PRE( ( e >= 0 ) && ( e < places() ) );
  return( f_to[ std::size_t( e ) ] );
  }

 /// the flow of each edge \f$ e \f$ set to \f$ F[ e / 2 ] \f$, e.g., one
 /// that another solver computed, and the excesses and the deficits left by
 /// `setCapacity()` forgotten, in \f$ O( n + m ) \f$ time; the next
 /// `maxFlow()` routes first what \f$ F \f$ does not conserve at the nodes
 /// other than its ends
 /// \pre \f$ |F| \f$ is the number of edges, \f$ 0 \le F[ e / 2 ] \le
 ///      c( e ) \f$
 ADS_LEVEL_TAG void assignFlow( const std::vector< long long > & F );

 /// the flow of every edge set to zero, and the excesses and the deficits
 /// left by `setCapacity()` forgotten, in \f$ O( n + m ) \f$ time, as
 /// `assignFlow()` of the zero flow with no vector to give
 ADS_LEVEL_TAG void clearFlow( void );

 /// the maximum flow from \f$ s \f$ to \f$ t \f$, starting from the flow
 /// there is, after the excesses and the deficits left by `setCapacity()`
 /// are routed: the change of its value \f$ | f | \f$, the net flow into
 /// \f$ t \f$; if the flow there is was computed for other ends, or given
 /// by `assignFlow()`, the net flow into each node other than \f$ s \f$
 /// and \f$ t \f$ is first taken as its excess, in \f$ O( n + m ) \f$,
 /// and routed as those of `setCapacity()`, and the change is from the net
 /// flow into \f$ t \f$ there was; the augmenting paths found go to
 /// `*paths`, if given (none
 /// for `PUSH_RELABEL`). `PUSH_RELABEL` leaves the call to `DINIC` when the
 /// residual capacities out of \f$ s \f$ and the excesses left by
 /// `setCapacity()` sum to more than `LLONG_MAX`, since the excesses of its
 /// preflow, which sum to as much, would overflow a `long long`; the flow
 /// itself must fit one
 ///
 /// In pseudocode (section 15.2), \f$ c_f( u , v ) = c( u , v ) -
 /// f( u , v ) \f$ the residual capacity, each edge with its twin of
 /// opposite flow:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{maxFlow}( s , t , \mathit{how} )\quad
 ///     \triangleright\ c_f \text{ the residual capacity} \cr
 /// 2 & \quad \textbf{if}\ f \text{ is not for } ( s , t )\ \textbf{then}
 ///     \ e( x ) \gets \text{the net flow into } x \text{ for each } x
 ///     \notin \{ s , t \} \cr
 ///   & \quad \mathrm{rebalance}( s , t ) \cr
 /// 3 & \quad \textbf{if}\ \mathit{how} = \mathrm{PUSH\_RELABEL}
 ///     \textbf{ and } c_f \text{ out of } s \text{ and the excesses sum}
 ///     \text{ to at most } 2^{63} - 1 \cr
 ///   & \qquad \textbf{then}\ \mathrm{pushRelabel}( s , t );
 ///     \ \textbf{return}\ | f | \cr
 /// 4 & \quad \textbf{loop} \cr
 /// 5 & \qquad \textbf{if}\ \mathit{how} = \mathrm{DINIC}\ \textbf{then} \cr
 /// 6 & \qquad\quad \ell \gets
 ///     \text{the levels of the nodes in a visit in breadth from } s
 ///     \text{ along } c_f > 0 \cr
 /// 7 & \qquad\quad \textbf{if}\ \ell( t ) = \infty\ \textbf{then return}\ |
 ///     f |\quad \triangleright\ \text{no augmenting path} \cr
 /// 8 & \qquad\quad \text{push a blocking flow on the edges } ( u , v )
 ///     \text{ with } \ell( v ) = \ell( u ) + 1;\ \textbf{continue} \cr
 /// 9 & \qquad P \gets \text{a path from } s \text{ to } t \text{ along }
 ///     c_f > 0 \text{: by a visit in depth for } \mathrm{FORD\_FULKERSON}
 ///     \text{,} \cr
 ///   & \qquad\quad \text{a shortest one by a visit in breadth for }
 ///     \mathrm{EDMONDS\_KARP} \cr
 /// 10 & \qquad \textbf{if}\ P = \textbf{nil}\ \textbf{then return}\ | f |
 ///     \cr
 /// 11 & \qquad \delta \gets \text{the least } c_f( u , v )
 ///     \text{ of an edge of } P \cr
 /// 12 & \qquad \textbf{foreach}\ ( u , v ) \in P\ \textbf{do}\ f( u , v )
 ///     \gets f( u , v ) + \delta;\ f( v , u ) \gets f( v , u ) -
 ///     \delta\quad \triangleright\ \text{skew symmetry}
 /// \end{array}}
 /// \f]
 /// \pre \f$ s \f$ and \f$ t \f$ are distinct nodes
 /// \post no augmenting path from \f$ s \f$ to \f$ t \f$ (audit)
 ADS_LEVEL_TAG long long maxFlow( int s , int t ,
				  Augment how = Augment::DINIC ,
				  long long * paths = nullptr );

 /// the visits in breadth made so far by the routings of the excesses and
 /// of the deficits that `setCapacity()` leaves, one per shortest path and
 /// one per phase of Dinic of `rebalance()` (since 0.2.0)
 [[nodiscard]] std::size_t rebalanceVisits( void ) const {
  return( f_visits );
  }

 /// the side \f$ S \f$ of a minimum cut, the nodes reached from \f$ s \f$ in
 /// the residual network, after `maxFlow()`: a copy of the side of the
 /// certificate when it is those nodes, and a visit otherwise
 ///
 /// In pseudocode (Theorem 15.1): with \f$ f \f$ maximum, the nodes reached
 /// from \f$ s \f$ by edges of positive residual capacity are one side of a
 /// cut of capacity \f$ | f | \f$.
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{minCut}( s )\quad \triangleright
 ///     \ \text{after } \mathrm{maxFlow} \text{: no edge with } c_f > 0
 ///     \text{ leaves the set} \cr
 /// 2 & \quad \textbf{return}\ \text{the nodes that a visit from } s
 ///     \text{ along the edges with } c_f( u , v ) > 0 \text{ reaches}
 /// \end{array}}
 /// \f]
 /// \pre \f$ s \f$ is a node
 ADS_LEVEL_TAG [[nodiscard]] std::vector< bool > minCut( int s ) const;

 /// whether the flow there is is a maximum flow from \f$ s \f$ to
 /// \f$ t \f$ by the certificate that the network keeps, in \f$ O( 1 )
 /// \f$, so that `maxFlow( s , t )` returns 0 at once (since 0.2.0): true
 /// after `maxFlow( s , t )` or `certify( s , t )` until a change that may
 /// raise the flow, a capacity cut below the flow of its edge, an arc
 /// \f$ ( a , b ) \f$ entering the residual network with \f$ a \in S \f$
 /// and \f$ b \in T \f$ [see `sourceSide()` and `sinkSide()`],
 /// `assignFlow()` or `clearFlow()`
 [[nodiscard]] bool certified( int s , int t ) const {
  return( ( f_cs >= 0 ) && ( f_cs == s ) && ( f_ct == t ) );
  }

 /// the flow there is declared a maximum flow from \f$ s \f$ to \f$ t \f$,
 /// conserved at every other node, as after `maxFlow( s , t )`, e.g., one
 /// that another solver gave by `assignFlow()` (since 0.2.0)
 /// \pre \f$ s \f$ and \f$ t \f$ are distinct nodes, the flow is a
 ///      maximum flow from \f$ s \f$ to \f$ t \f$ (audit) with no excess
 ///      left by `setCapacity()`
 ADS_LEVEL_TAG void certify( int s , int t );

 /// the side \f$ S \f$ of the certificate, a set of nodes that holds
 /// \f$ s \f$, not \f$ t \f$, and no tail of an arc of the residual
 /// network whose head is out of it, so that \f$ ( S , V \setminus S ) \f$
 /// is a minimum cut (since 0.2.0): the nodes reached from \f$ s \f$ when
 /// it is computed, by a visit, at the first need after `maxFlow()` (or
 /// from the levels of the last visit of `DINIC`, which are those nodes),
 /// then grown by the nodes that an arc entering the residual network
 /// makes reachable, and kept when an arc leaves it
 /// \pre `certified( s , t )` for some \f$ s \f$ and \f$ t \f$
 ADS_LEVEL_TAG [[nodiscard]] const std::vector< bool > & sourceSide( void );

 /// the side \f$ T \f$ of the certificate, a set of nodes that holds
 /// \f$ t \f$, not \f$ s \f$, and no head of an arc of the residual
 /// network whose tail is out of it (since 0.2.0): the nodes that reach
 /// \f$ t \f$ when it is computed, by a visit backwards, then grown and
 /// kept as \f$ S \f$ [see `sourceSide()`]
 /// \pre `certified( s , t )` for some \f$ s \f$ and \f$ t \f$
 ADS_LEVEL_TAG [[nodiscard]] const std::vector< bool > & sinkSide( void );

 /// the arcs scanned by the visits that compute and grow the sides of the
 /// certificate (since 0.2.0)
 [[nodiscard]] std::size_t certificateScans( void ) const {
  return( f_certScans );
  }

/*--------------------------------------------------------------------------*/
 private:
 /// no bound
 static constexpr long long INF = std::numeric_limits< long long >::max();

 /// the residual capacity of the edge number \f$ e \f$
 long long residual( int e ) const;

 /// \f$ d \f$ units more on the edge number \f$ e \f$, and \f$ d \f$ less
 /// on its twin; the counters are told by `account()`, once a path
 void push( int e , long long d );

 /// the counters told that \f$ d \f$ units went from \f$ a \f$ to
 /// \f$ b \f$ along a path of the residual network: \f$ d \f$ more into
 /// \f$ b \f$ and less into \f$ a \f$, \f$ d \f$ less room out of
 /// \f$ a \f$ and more out of \f$ b \f$, nothing at the nodes within the
 /// path, where the flow is conserved and an edge in is a twin out
 void account( int a , int b , long long d );

 /// the residual capacity out of \f$ u \f$ changed by \f$ d \f$ on an edge
 /// that is not a loop, for the counter of the room out of the source
 void roomChanged( int u , long long d );

 /// the net flow into \f$ t \f$: the counter, in \f$ O( 1 ) \f$, if it
 /// is that of \f$ t \f$, and otherwise the sum on the edges of \f$ t \f$,
 /// which becomes the counter
 [[nodiscard]] long long inflow( int t );

 /// the residual capacities out of \f$ s \f$ summed, the loops apart: the
 /// counter, in \f$ O( 1 ) \f$, if it is that of \f$ s \f$, and
 /// otherwise the sum on the edges of \f$ s \f$, which becomes the counter
 /// if it fits a `long long`; \f$ -1 \f$ if it does not
 [[nodiscard]] long long room( int s );

 /// whether the counters are the sums that they keep
 [[nodiscard]] bool countersHold( void ) const;

 /// the net flow into each node other than \f$ s \f$ and \f$ t \f$ as
 /// its excess, positive, or its deficit, negative, for `rebalance()`,
 /// in \f$ O( n + m ) \f$: the flow there is made one from \f$ s \f$ to
 /// \f$ t \f$ by the next routing
 void adopt( int s , int t );

 /// the excesses (if `excesses`) and the deficits of `setCapacity()`
 /// routed, a flow again if `excesses`, and a preflow otherwise, whose
 /// excesses the push-relabel takes as they are
 ///
 /// In pseudocode (beyond the book; the reparametrization of the dynamic
 /// cuts of Kohli and Torr, without their terminal edges), with
 /// \f$ e( x ) \f$ the excess of \f$ x \f$, negative for a deficit;
 /// \f$ s \f$ and \f$ t \f$ give and take any amount, and a path always
 /// exists, by the decomposition of the flow before the cut into paths and
 /// cycles. Each of the two routings is a maximum flow from a source
 /// \f$ \sigma \f$ joined to the nodes to route by arcs of capacity
 /// \f$ | e( x ) | \f$ to a sink \f$ \tau \f$ joined from the ends that
 /// take them: first by shortest paths, one visit in breadth each, up to
 /// \f$ 4 k \f$ of them for the \f$ k \f$ nodes listed by the changes (the
 /// two ends of each arc changed), which on a few changes is all that is
 /// needed, then by the phases of Dinic, so that it makes at most
 /// \f$ 4 k + n \f$ visits in breadth and costs \f$ O( k m + n^2 m ) \f$
 /// time whatever the change:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{rebalance}( s , t ,
 ///     \mathit{excesses} ) \quad
 ///     \triangleright\ \text{the excesses only if } \mathit{excesses}
 ///     \cr
 /// 2 & \quad \textbf{foreach}\ \mathit{sign} \in \{ + , - \}
 ///     \ \textbf{do}\quad \triangleright\ X \text{ the nodes }
 ///     x \notin \{ s , t \} \text{ with } e( x ) \text{ of that sign}
 ///     \cr
 /// 3 & \qquad \textbf{for}\ 4 k \text{ times, while } X \ne \emptyset
 ///     \ \textbf{do}\ \text{push along a shortest path } P \text{
 ///     from an } x \in X \text{ to an end } y \cr
 /// 4 & \qquad \textbf{while}\ X \ne \emptyset\ \textbf{do} \cr
 /// 5 & \qquad\quad \ell \gets \text{the levels of a visit in breadth
 ///     from all of } X \text{ along } c_f > 0 \text{ (backwards for }
 ///     - \text{),} \cr
 ///   & \qquad\qquad \text{stopped at the level } h \text{ of the first
 ///     end met: } s \text{, } t \text{ or a node of the other sign} \cr
 /// 6 & \qquad\quad \textbf{foreach}\ x \in X\ \textbf{do}
 ///     \ \textbf{while}\ e( x ) \ne 0 \text{ and a path } P
 ///     \text{ of the levels from } x \text{ to an end } y \text{ of
 ///     level } h \text{ is left} \cr
 /// 7 & \qquad\qquad \text{push along } P \text{ the least of }
 ///     | e( x ) | ,\ \min_P c_f \text{ and } | e( y ) |
 ///     \text{ (} \infty \text{ for } s \text{ and } t \text{)}
 /// \end{array}}
 /// \f]
 ADS_LEVEL_TAG void rebalance( int s , int t , bool excesses = true );

 /// the maximum flow from \f$ s \f$ to \f$ t \f$ by the push-relabel of
 /// Goldberg and Tarjan, from the flow there is and the excesses left by
 /// `setCapacity()` [see `PushRelabel.h`, which defines it]
 ADS_LEVEL_TAG void pushRelabel( int s , int t );

 /// whether the excesses of the push-relabel fit a `long long`: their sum
 /// is at most that of the residual capacities out of \f$ s \f$, which it
 /// pushes at once, and of the excesses left by `setCapacity()`, and true
 /// if that sum is at most `LLONG_MAX`
 [[nodiscard]] bool preflowFits( int s );

 /// one augmenting path by a breadth first visit
 long long bfsAugment( int s , int t );

 /// one augmenting path by a depth first visit, iterative
 long long dfsAugment( int s , int t );

 /// the levels of the breadth first visit from \f$ s \f$; true if \f$ t \f$ is
 /// reached
 bool levels( int s , int t );

 /// a path of the levels from \f$ u \f$ to \f$ t \f$, of at most \f$ d \f$
 /// units
 ///
 /// In pseudocode, \f$ \ell \f$ the levels, \f$ \mathit{next}[ x ] \f$ the
 /// place of the first edge of \f$ x \f$ not yet passed in the phase and
 /// \f$ P \f$ the stack of the edges of the path:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{blocking}( u , t , d ) \cr
 /// 2 & \quad P \gets () \cr
 /// 3 & \quad \textbf{while}\ u \ne t\ \textbf{do} \cr
 /// 4 & \qquad \textbf{if}\ \mathit{next}[ u ] < \deg( u )\ \textbf{then} \cr
 /// 5 & \qquad\quad ( u , v ) \gets \text{the edge } \mathit{next}[ u ]
 ///     \text{ of } u \cr
 /// 6 & \qquad\quad \textbf{if}\ c_f( u , v ) > 0\ \textbf{and}
 ///     \ \ell( v ) = \ell( u ) + 1\ \textbf{then}\ \text{push }
 ///     ( u , v ) \text{ on } P;\ u \gets v \cr
 /// 7 & \qquad\quad \textbf{else}\ \mathit{next}[ u ] \gets
 ///     \mathit{next}[ u ] + 1 \cr
 /// 8 & \qquad \textbf{else if}\ P = ()\ \textbf{then return}\ 0 \cr
 /// 9 & \qquad \textbf{else}\ \text{pop } ( x , u ) \text{ from } P;
 ///     \ u \gets x;\ \mathit{next}[ u ] \gets \mathit{next}[ u ] + 1
 ///     \quad \triangleright\ \text{a dead end} \cr
 /// 10 & \quad \delta \gets \min( d , \min_{e \in P} c_f( e ) ) \cr
 /// 11 & \quad \textbf{foreach}\ ( x , y ) \in P\ \textbf{do}\ f( x , y )
 ///     \gets f( x , y ) + \delta;\ f( y , x ) \gets f( y , x ) - \delta \cr
 /// 12 & \quad \textbf{return}\ \delta
 /// \end{array}}
 /// \f]
 long long blocking( int u , int t , long long d );

 /// each edge and its twin carry opposite flows within their capacities
 [[nodiscard]] bool skewSymmetric( void ) const;

 /// the certificate dropped: no ends whose flow is known to be maximum
 void uncertify( void );

 /// the sides of the certificate that are not kept computed on the
 /// residual network there is, \f$ S \f$ forwards from the source and
 /// \f$ T \f$ backwards from the sink; false, and the certificate
 /// dropped, if one reaches the other end
 bool sides( void );

 /// the side \f$ S \f$ (if `forward`) grown by the nodes that \f$ x \f$
 /// reaches in the residual network, or \f$ T \f$ by those that reach
 /// \f$ x \f$, \f$ x \f$ included
 void grow( bool forward , int x );

 /// the arc \f$ ( a , b ) \f$ entered the residual network, of a residual
 /// capacity 0 before: the certificate dropped if \f$ a \in S \f$ and
 /// \f$ b \in T \f$, an augmenting path through it then known to exist
 /// if no arc left the residual network since the sides were computed,
 /// and otherwise \f$ S \f$ grown from \f$ b \f$ if \f$ a \in S \f$,
 /// \f$ T \f$ from \f$ a \f$ if \f$ b \in T \f$
 ///
 /// In pseudocode (beyond the book; the two sides of Picard and Queyranne,
 /// between which lie all the minimum cuts), \f$ S \f$ closed forwards and
 /// \f$ T \f$ backwards in the residual network before the arc entered:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{procedure}\ \mathrm{arcEntered}( a , b ) \cr
 /// 2 & \quad \textbf{if}\ a \in S \textbf{ and } b \in T\ \textbf{then}
 ///     \ \text{drop the certificate}\quad \triangleright\ s \leadsto a
 ///     \to b \leadsto t \cr
 /// 3 & \quad \textbf{else if}\ a \in S \textbf{ and } b \notin S
 ///     \ \textbf{then}\ S \gets S \cup \{ x : b \leadsto x \} \cr
 /// 4 & \quad \textbf{else if}\ b \in T \textbf{ and } a \notin T
 ///     \ \textbf{then}\ T \gets T \cup \{ x : x \leadsto a \}
 /// \end{array}}
 /// \f]
 ADS_LEVEL_TAG void arcEntered( int a , int b );

 /// an edge out of a node: its number and its head, kept together so
 /// that a visit reads the edge only when its head is of use
 struct Incidence
 {
  int e;   ///< the number of the edge
  int to;  ///< its head
  };

 std::vector< std::vector< Incidence > > f_adj;  ///< the edges out of
						 ///< each node
 std::vector< int > f_to;                        ///< the head of each edge,
						 ///< each and its twin
 std::vector< long long > f_cap;                 ///< the capacities
 std::vector< long long > f_res;                 ///< the residual capacities,
						 ///< apart, so that a visit
						 ///< reads 8 bytes per edge
 std::vector< int > f_level;                     ///< the levels of Dinic,
						 ///< -1 off the last visit
 std::vector< int > f_lq;                        ///< the nodes of the last
						 ///< visit of the levels
 std::vector< std::size_t > f_next;              ///< the next edge of Dinic
 std::vector< long long > f_imb;                 ///< the excesses left by
						 ///< `setCapacity()`
 bool f_unbalanced = false;                      ///< whether there are some
 std::vector< int > f_imbNodes;                  ///< the nodes that have them

 /// the counters of the value of the flow and of the room out of the
 /// source, which `maxFlow()` reads instead of the stars of \f$ t \f$ and
 /// \f$ s \f$, updated by each path pushed, each change of a capacity and
 /// each run of the push-relabel in \f$ O( 1 ) \f$; a node \f$ -1 \f$ if a
 /// counter is not kept, as after `assignFlow()`
 int f_es = -1;             ///< the ends of the flow there is, -1 if
 int f_et = -1;             ///< it is zero
 bool f_ends = true;        ///< whether the flow is conserved at every
			    ///< node but f_es and f_et, false after
			    ///< `assignFlow()`
 int f_vt = -1;             ///< the node whose net inflow is counted
 long long f_vin = 0;       ///< its net inflow
 std::size_t f_visits = 0;  ///< the visits of `rebalance()`
 int f_rs = -1;             ///< the node whose room out is counted
 long long f_room = 0;      ///< its residual capacity out, the loops apart

 /// the certificate of the flow there is: the ends whose flow it proves
 /// maximum, and its two sides, each computed at its first need
 int f_cs = -1;                ///< the source, -1 with no certificate
 int f_ct = -1;                ///< the sink
 bool f_haveS = false;         ///< whether f_cS is computed
 bool f_haveT = false;         ///< whether f_cT is computed
 bool f_exactS = false;        ///< whether f_cS is the nodes reached
 bool f_exactT = false;        ///< whether f_cT is the nodes reaching
 std::vector< bool > f_cS;     ///< the side S
 std::vector< bool > f_cT;     ///< the side T
 std::vector< int > f_cQ;      ///< the stack of their visits
 std::size_t f_certScans = 0;  ///< the arcs scanned by those visits
 int f_ps = -1;                ///< the ends between which an augmenting
 int f_pt = -1;                ///< path is known to exist, -1 if none

 /// the work arrays of `pushRelabel()`, kept from a call to the next so
 /// that a call allocates nothing once the network has stopped growing
 struct PreflowWork
 {
  std::vector< long long > ex;   ///< the excesses, 0 between the calls
  std::vector< int > d;          ///< the labels
  std::vector< int > cur;        ///< the current arc of each node
  std::vector< int > aFirst ,     ///< the active nodes by label, as
    aNext;                       ///< stacks
  std::vector< int > bFirst ,     ///< all the nodes by label, as
    bNext , bPrev;                ///< doubly linked lists
  std::vector< int > Q;          ///< the queue of the labelings
  std::vector< char > queued ,    ///< whether a node is on its stack
    inGame;                      ///< whether it is in the phase
  std::vector< int > S;          ///< the stack of the warm visit
  std::vector< unsigned > seen;  ///< its marks, the number of the visit
  unsigned visit = 0;            ///< the number of the last visit
  };
 PreflowWork f_pr;  ///< the work arrays of the push-relabel

 };  // end( class FlowNetwork )

/// an edge \f$ ( u , v ) \f$ with lower and upper bounds on its flow
struct BoundedEdge
{
 int u ,          ///< the tail
   v;            ///< the head
 long long low ,  ///< the least flow on the edge
   high;         ///< the largest flow on the edge
 };

/// whether the edges admit a circulation, a flow conserved at every node with
/// \f$ \mathit{low} \le f( e ) \le \mathit{high} \f$; then the flows in
/// `*flows`, if given
///
/// In pseudocode (the reduction to a maximum flow): sending the lower bounds
/// first leaves each node an excess, positive or negative, which a flow from a
/// new source s to a new sink t must balance within the capacities high - low.
/// \f[
/// \class{pseudocode}{\begin{array}{r@{\quad}l}
/// 1 & \textbf{function}\ \mathrm{feasibleCirculation}( n , E ) \cr
/// 2 & \quad N \gets \text{a network of the nodes } 0 , \ldots , n + 1;\ s
///     \gets n;\ t \gets n + 1 \cr
/// 3 & \quad \textbf{foreach}\ ( u , v , \mathit{low} , \mathit{high} ) \in E
///     \ \textbf{do} \cr
/// 4 & \qquad \textbf{if}\ \mathit{low} > \mathit{high}\ \textbf{then return
///     false} \cr
/// 5 & \qquad \text{add } ( u , v ) \text{ to } N \text{ with capacity }
///     \mathit{high} - \mathit{low} \cr
/// 6 & \qquad e[ v ] \gets e[ v ] + \mathit{low};\ e[ u ] \gets e[ u ] -
///     \mathit{low} \cr
/// 7 & \quad \textbf{foreach}\ v\ \textbf{with}\ e[ v ] > 0\ \textbf{do}
///     \ \text{add } ( s , v ) \text{ with capacity } e[ v ] \cr
/// 8 & \quad \textbf{foreach}\ v\ \textbf{with}\ e[ v ] < 0\ \textbf{do}
///     \ \text{add } ( v , t ) \text{ with capacity } -e[ v ] \cr
/// 9 & \quad \textbf{return}\ N.\mathrm{maxFlow}( s , t ) = \sum_{e[ v ] > 0}
///     e[ v ]\quad \triangleright\ \text{the flow of each edge is then }
///     \mathit{low} + f
/// \end{array}}
/// \f]
/// \pre \f$ n \ge 0 \f$, the ends of the edges in \f$ [ 0 , n ) \f$, and
///      no overflow of a `long long` in \f$ \mathit{high} - \mathit{low}
///      \f$, in the sums of the lower bounds into and out of each node, and
///      in the total of the excesses
/// \post the flows given are within the bounds and conserved (audit)
ADS_LEVEL_TAG inline bool
feasibleCirculation( int n , const std::vector< BoundedEdge > & E ,
		     std::vector< long long > * flows = nullptr );

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/graph/impl/MaxFlow.tpp"

/*--------------------------------------------------------------------------*/
/*--------------------- THE ENGINEERED PUSH-RELABEL ------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/graph/PushRelabel.h"

/*--------------------------------------------------------------------------*/

#endif /* MaxFlow.h included */

/*--------------------------------------------------------------------------*/
/*--------------------------- End File MaxFlow.h ---------------------------*/
/*--------------------------------------------------------------------------*/
