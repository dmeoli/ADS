<!-- Design note, not part of the manual: the competitive recompute policy
     of the observers (Modification.h, graph/Reoptimization.h). Section
     14.13.4 of the manual holds the lemmas; appendix B.7 the measures. -->

# The recompute policy: one unit of work, a competitive abandon, saturating
batches

## 1. What was there

An observer that keeps a solution (`ShortestPathsObserver`,
`SpanningForestObserver`, `MaxFlowObserver`, `AssignmentObserver`) asks its
policy, a model of `ReoptPolicy`, `scratch( s )` before a repair,
`abandon( s , w )` while the repair runs and `record( c , w )` after it.
The default `RatioPolicy` computes from scratch when the net events exceed
`rho` = 1/4 of the size, and abandons a repair whose work exceeds `alpha`
= 1/2 of the work `l` of a scratch. Three defects, found by the counts of
the reoptimization benchmark:

- the shortest paths set the work of the repair once, to the damage |A|
  (the nodes whose distance is lost), and polled `abandon()` at the
  reinsertions only, with that same value: with `beta` = 0 a repair that
  grows never stopped, whatever its work;
- the threshold `alpha l` with `alpha` = 1/2 costs 3 times the oracle
  min(r, l) on a repair of `l / 2 + 1` units, while 2 is possible;
- at large batches every event is coalesced by the queue and then thrown
  away by a scratch, and the forest rebuilt its tree of the edges off F by
  one insertion per edge (26% of a round at k = 16384).

## 2. Structure

- `ReoptStats::running` (new): set by an observer for the polls made while
  the repair runs.
- `detail::metered< P >`: true if `P::metered` is; an observer polls a
  metered policy at each unit of the work of a repair (each node added to
  the damage A, each extraction) with the work so far, and any other policy
  where the fixed thresholds were (after A, and at the reinsertions with
  the work at the start), so that `RatioPolicy`, the default, and the
  policies of the users keep their answers, their counts and their cost
  (Lemma 14.67 still holds).
- `RatioPolicy` (unchanged answers): new member `saturate` (false) and
  `saturation( n )`.
- `CompetitivePolicy : RatioPolicy` (new): `metered`, `alpha` = 1,
  `saturate` = true, `rho` = 1/4 as `RatioPolicy` (a first version with
  `rho` = 1 repaired the large batches that a scratch serves better, and
  paid 2 times the oracle there); `seed` (0: deterministic), `lambda` (0: no
  prediction), `decay` (weight of the last repair in the learned mean);
  `threshold( s )` drawn once per query, at its first poll, and reset by
  `record()`; `perEvent()` and `learnedRatio( l , n )` give what it
  learned.
- `EventQueue` (the base of the observers): `work()` and `totalWork()`, the
  work of the last solve and of all of them (that of an abandoned repair
  included); the saturation of the queue (`saturated()`, `freshCause()`).
- `ShortestPathsObserver`: one unit per node of the damage and per node
  extracted; a metered policy polled at each, so that the threshold is
  passed by one unit at most (a first version polled the damage in one
  block, and overshot the threshold by up to |A|).
- `AssignmentObserver`: the policy of its `Assignment` copied back after
  each solve, so that what it learns and its draws are kept.

## 3. Invariants

- The unit: one node handled (lost, extracted, extracted again) for the
  shortest paths; a scratch settles at most n of them, `l` = n.
- A query costs r (the repair ends) or w + l (abandoned at w), and w is at
  most the threshold plus one unit.
- `f_theta` of `CompetitivePolicy` is negative between two queries and
  fixed within one: every poll of a query compares the same threshold.
- A saturated queue is stale: it takes no event until the next query,
  which computes from scratch with the cause `SCRATCH_BY_SIZE`; the
  threshold of saturation is that of the last query (the size of then).
  Only the observers whose scratch reads the graph alone saturate (the
  shortest paths, the assignment: `tooMany( k , m , true )`); the forest
  and the maximum flow keep a copy of the graph, which a scratch after
  `Rebuilt` builds again from the graph, at more cost than the events of
  a large batch applied to it (the forest saturating cost 24% more
  instructions per round at k = m = 40000, the same as `RatioPolicy` once
  it stopped).
- A policy that is not metered is polled at the points and with the values
  of before (the tests of the causes are unchanged, and the counts of the
  causes of the benchmark are equal on the base and on the branch).

## 4. The competitive ratio

Ski rental (Karlin, Manasse, Rudolph and Sleator 1988; Karlin, Manasse,
McGeoch and Owicki 1994): renting costs 1 per day, buying costs l, the
number of days r is unknown. Here renting is repairing (one unit of work at
a time) and buying is the scratch.

- Deterministic, threshold `alpha l`: if r <= alpha l the cost is r = OPT;
  otherwise the cost is alpha l + l (plus one unit) and OPT = min(r, l) >=
  min(alpha l, l). Hence the ratio is (1 + alpha) / alpha for alpha <= 1
  and 1 + alpha for alpha >= 1, least at alpha = 1, where it is 2; no
  deterministic rule does better (the adversary stops the repair one unit
  after the threshold).
- Randomized, threshold x l with x of density e^x / (e - 1) on [0, 1]
  (drawn by the inverse of its distribution, x = ln(1 + u (e - 1))): for r
  >= l, E[cost] = l * int_0^1 (1 + x) e^x / (e - 1) dx = e l / (e - 1); for
  r = rho l < l, E[cost] = l (rho e^rho + rho (e - e^rho)) / (e - 1) = e r /
  (e - 1). Hence e / (e - 1) ~ 1.582 times OPT in expectation against an
  oblivious adversary (one that does not know the seed); the seed makes the
  runs reproducible.
- With a prediction y of r and a trust lambda in (0, 1) (Purohit, Svitkina
  and Kumar, NeurIPS 2018, deterministic algorithm): threshold lambda l if
  y >= l, l / lambda otherwise; the ratio is at most min{(1 + lambda) /
  lambda, (1 + lambda) + eta / ((1 - lambda) OPT)}, eta = |y - r|. The
  prediction is k w̄, k the events and w̄ the mean work per event of the
  repairs that ended (an exponential mean with weight `decay`); its
  inverse, rho* = l / (n w̄), is the ratio of the events to the size at
  which a repair is predicted to cost a scratch.

The bounds leave out the O(k) tests of the k events against the
certificate, which every policy pays, and hold up to one unit (the
granularity of the polls).

## 5. API

```cpp
struct ReoptStats { ... bool running = false; };
struct RatioPolicy { ... bool saturate = false;
  std::size_t saturation( std::size_t n ) const; };
struct CompetitivePolicy : RatioPolicy {
  std::uint64_t seed = 0; double lambda = 0; double decay = 0.25;
  CompetitivePolicy( void );
  bool scratch( const ReoptStats & s );
  bool abandon( const ReoptStats & s , double w );
  void record( int c , double w );
  double threshold( const ReoptStats & s );
  double perEvent( void ) const;
  double learnedRatio( double l , std::size_t n ) const; };
// EventQueue, hence every observer
double work( void ) const; double totalWork( void ) const;
```

The cost of the competitive threshold on a given sequence: on the
shortest paths of G(10^4, 4 10^4) with batches of 10^4 random weights,
every repair loses about 0.7 n nodes and is abandoned; `RatioPolicy`
abandons at the damage (work about 1.7 n), the threshold `l` only after `l`
units (2 n), hence 29% more instructions per round, more than the work since
an extraction of the repair costs more than a node settled by the scratch.
This is the price of the bound 2 against 3 on the worst case, not overhead
of the generic layer (1% to 3% of a round with the default policy). The
prediction does not help there, since it learns only from the repairs that
end, and none does.

The default policy of the observers stays `RatioPolicy` with its values:
switching it to `CompetitivePolicy` changes the counts of the causes (the
lemma of the fixed thresholds) and is left to a separate decision.

## 6. Left out

- Thresholds per observer written by `bench/summary.py --crossover` and
  read from a file.
- The metering of the warm runs of the maximum flow and of the minimum cost
  flow. Their work is done inside the engine (`f_engine.warm()`, an
  engine of ADS or of the bridge to LEMON, and the warm start of the
  minimum cost flow of the bridge), so a unit and a poll per unit need a
  counter and a hook in the loop of each engine, and a scratch whose work
  is known in the same unit; the observer now records the arcs changed as
  the work of a warm run, which no metered policy can compare with `l`.
  This is a change of the engines, larger than the policy, and is left to
  a work package of its own.
- The classification of the events by their damage before the decision
  (U35): a policy with `rho` = 1 repairs the large batches and pays 2 times
  the oracle there, so the scratch by size stays; the learned ratio rho*
  of `learnedRatio()` is the input of a later decision by the prediction.
- The rebuild in bulk of the auxiliaries at a scratch (U277, second half):
  the set of the edges off F built from the edges sorted cost more
  instructions than one insertion per edge (the allocations of the nodes
  dominate), so it awaits a sorted vector or a B-tree in place of the
  `std::set`.
