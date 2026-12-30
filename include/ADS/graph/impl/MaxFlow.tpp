/*--------------------------------------------------------------------------*/
/*---------------------------- File MaxFlow.tpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of FlowNetwork and feasibleCirculation() [see MaxFlow.h],
 * with their contracts.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Università di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*--------------------------- CLASS FlowNetwork ----------------------------*/
/*--------------------------------------------------------------------------*/

inline FlowNetwork::FlowNetwork( int n )
{
 ADS_PRE( n >= 0 );
 f_adj.resize( std::size_t( n ) );
 }

inline int FlowNetwork::addEdge( int u , int v , long long c )
{
 ADS_PRE( ( u >= 0 ) && ( u < n() ) && ( v >= 0 ) && ( v < n() ) &&
	  ( c >= 0 ) );
 // the edge and its twin numbered by int
 ADS_PRE( f_to.size() + 2 <=
	  std::size_t( std::numeric_limits< int >::max() ) );
 const int e = int( f_to.size() );
 f_to.push_back( v );
 f_cap.push_back( c );
 f_res.push_back( c );
 f_adj[ u ].push_back( { e , v } );
 f_to.push_back( u );  // the residual twin
 f_cap.push_back( 0 );
 f_res.push_back( 0 );
 f_adj[ v ].push_back( { e + 1 , u } );
 if( u != v ) {
  roomChanged( u , c );
  if( ( f_cs >= 0 ) && ( c > 0 ) )
   arcEntered( u , v );
  }
 ADS_INVARIANT( skewSymmetric() );
 return( e );
 }

inline int FlowNetwork::addNode( void )
{
 f_adj.emplace_back();
 if( ! f_imb.empty() )
  f_imb.push_back( 0 );
 if( f_haveS )              // a node with no edge, on
  f_cS.push_back( false );  // neither side
 if( f_haveT )
  f_cT.push_back( false );
 return( n() - 1 );
 }

inline void FlowNetwork::setCapacity( int e , long long c )
{
 ADS_PRE( ( e >= 0 ) && ( e < int( f_to.size() ) ) && ( e % 2 == 0 ) &&
	  ( c >= 0 ) );
 const int a = f_to[ e ^ 1 ] , b = f_to[ e ];
 const long long r0 = f_res[ e ];
 if( c < flow( e ) ) {                // the flow cut to c: the
  const long long d = flow( e ) - c;  // tail keeps the excess,
  push( e , -d );                      // the head the deficit
  account( b , a , d );
  if( f_imb.empty() )
   f_imb.assign( n() , 0 );
  f_imb[ f_to[ e ^ 1 ] ] += d;
  f_imb[ f_to[ e ] ] -= d;
  f_imbNodes.push_back( f_to[ e ^ 1 ] );
  f_imbNodes.push_back( f_to[ e ] );
  f_unbalanced = true;
  uncertify();  // f may grow again
  f_ps = f_pt = -1;
  }
 const long long r = c - flow( e );
 if( a != b )
  roomChanged( a , r - f_res[ e ] );
 f_res[ e ] = r;
 f_cap[ e ] = c;
 // the certificate: an arc that enters the residual network is tested,
 // one that leaves it keeps the sides closed, though S may no longer be
 // the nodes reached, and a path known may lose it
 if( ( a != b ) && ( r0 == 0 ) && ( r > 0 ) && ( f_cs >= 0 ) )
  arcEntered( a , b );
 else if( ( a != b ) && ( r0 > 0 ) && ( r == 0 ) ) {
  f_exactS = f_exactS && ! ( f_haveS && f_cS[ a ] );
  f_exactT = f_exactT && ! ( f_haveT && f_cT[ b ] );
  f_ps = f_pt = -1;
  }
 ADS_INVARIANT( skewSymmetric() );
 }

inline void FlowNetwork::account( int a , int b , long long d )
{
 if( a == b )  // a loop, nothing changes
  return;
 if( f_vt == b )
  f_vin += d;
 else if( f_vt == a )
  f_vin -= d;
 if( f_rs == a )
  f_room -= d;
 else if( f_rs == b )
  roomChanged( b , d );
 }

inline void FlowNetwork::roomChanged( int u , long long d )
{
 if( f_rs != u )
  return;
 if( ( d > 0 ) && ( f_room > INF - d ) )
  f_rs = -1;  // beyond a long long: the sum again at the next need
 else
  f_room += d;
 }

inline long long FlowNetwork::inflow( int t )
{
 if( f_vt == t )
  return( f_vin );
 long long f = 0;
 for( const Incidence & a : f_adj[ t ] )
  f -= f_cap[ a.e ] - f_res[ a.e ];  // the twins of those in
 f_vt = t;
 f_vin = f;
 return( f );
 }

inline long long FlowNetwork::room( int s )
{
 if( f_rs == s )
  return( f_room );
 long long r = 0;
 for( const auto & [ e , v ] : f_adj[ std::size_t( s ) ] )
  if( v != s ) {
   const long long x = f_res[ std::size_t( e ) ];
   if( x > INF - r )
    return( -1 );  // not kept: it does not fit
   r += x;
   }
 f_rs = s;
 f_room = r;
 return( r );
 }

inline bool FlowNetwork::countersHold( void ) const
{
 if( f_vt >= 0 ) {
  long long f = 0;
  for( const Incidence & a : f_adj[ f_vt ] )
   f -= f_cap[ a.e ] - f_res[ a.e ];
  if( f != f_vin )
   return( false );
  }
 if( f_rs >= 0 ) {
  long long r = 0;
  for( const auto & [ e , v ] : f_adj[ std::size_t( f_rs ) ] )
   if( v != f_rs )
    r += f_res[ std::size_t( e ) ];
  if( r != f_room )
   return( false );
  }
 return( true );
 }

inline long long FlowNetwork::flow( int e ) const
{
 ADS_PRE( ( e >= 0 ) && ( e < int( f_to.size() ) ) );
 return( f_cap[ e ] - f_res[ e ] );
 }

inline long long FlowNetwork::capacity( int e ) const
{
 ADS_PRE( ( e >= 0 ) && ( e < int( f_to.size() ) ) );
 return( f_cap[ e ] );
 }

inline void FlowNetwork::assignFlow( const std::vector< long long > & F )
{
 ADS_PRE( 2 * F.size() == f_to.size() );
 for( std::size_t k = 0 ; k < F.size() ; ++k ) {
  ADS_PRE( ( F[ k ] >= 0 ) && ( F[ k ] <= f_cap[ 2 * k ] ) );
  f_res[ 2 * k ] = f_cap[ 2 * k ] - F[ k ];
  f_res[ 2 * k + 1 ] = F[ k ];
  }
 std::fill( f_imb.begin() , f_imb.end() , 0 );
 f_imbNodes.clear();
 f_unbalanced = false;
 f_vt = f_rs = -1;  // the sums again at the next need
 f_ends = false;    // conserved who knows where
 uncertify();
 f_ps = f_pt = -1;
 ADS_INVARIANT( skewSymmetric() );
 }

inline void FlowNetwork::clearFlow( void )
{
 std::copy( f_cap.begin() , f_cap.end() , f_res.begin() );
 std::fill( f_imb.begin() , f_imb.end() , 0 );
 f_imbNodes.clear();
 f_unbalanced = false;
 f_vin = 0;         // no flow into any node
 f_rs = -1;         // the capacities out of s, summed at the next need
 f_es = f_et = -1;  // a flow between any two nodes
 f_ends = true;
 uncertify();
 f_ps = f_pt = -1;
 ADS_INVARIANT( skewSymmetric() );
 }

inline void FlowNetwork::adopt( int s , int t )
{
 if( f_imb.size() != std::size_t( n() ) )
  f_imb.assign( n() , 0 );
 else
  std::fill( f_imb.begin() , f_imb.end() , 0 );
 for( std::size_t e = 0 ; e < f_to.size() ; e += 2 )
  if( const long long f = f_cap[ e ] - f_res[ e ]; f != 0 ) {
   f_imb[ f_to[ e ] ] += f;      // into the head
   f_imb[ f_to[ e ^ 1 ] ] -= f;  // out of the tail
   }
 f_imb[ s ] = f_imb[ t ] = 0;
 f_imbNodes.clear();
 for( int x = 0 ; x < n() ; ++x )
  if( f_imb[ x ] != 0 )
   f_imbNodes.push_back( x );
 f_unbalanced = ! f_imbNodes.empty();
 }

inline bool FlowNetwork::preflowFits( int s )
{
 const long long r0 = room( s );
 if( r0 < 0 )
  return( false );
 long long left = INF - r0;
 auto take = [ & ]( long long r ) {
  if( r > left )
   return( false );
  left -= r;
  return( true );
  };
 if( f_unbalanced )
  for( const int x : f_imbNodes )
   if( ( x != s ) && ( f_imb[ std::size_t( x ) ] > 0 ) &&
       ! take( f_imb[ std::size_t( x ) ] ) )
    return( false );
 return( true );
 }

inline long long FlowNetwork::maxFlow( int s , int t , Augment how ,
				       long long * paths )
{
 ADS_PRE( ( s >= 0 ) && ( s < n() ) && ( t >= 0 ) && ( t < n() ) &&
	  ( s != t ) );
 if( certified( s , t ) ) {  // no change since that may raise it
  ADS_AUDIT( ! minCut( s )[ t ] );
  return( 0 );
  }
 uncertify();
 // a flow for other ends, or of assignFlow(), conserved at every node but
 // s and t only once the net flows into the others are routed
 if( ! f_ends || ( ( f_es >= 0 ) && ( ( f_es != s ) || ( f_et != t ) ) ) )
  adopt( s , t );
 f_es = s;
 f_et = t;
 f_ends = true;
 // the value before the cuts of setCapacity(), whose excess or deficit
 // at t is the flow that they took from it or gave it
 const long long before = inflow( t ) - ( f_unbalanced ? f_imb[ t ] : 0 );
 // the excesses of a preflow sum to more than the flow: beyond LLONG_MAX,
 // the blocking flows of DINIC, whose sums stay within the flow
 if( ( how == Augment::PUSH_RELABEL ) && ! preflowFits( s ) )
  how = Augment::DINIC;
 if( f_unbalanced )  // the push-relabel takes the
  rebalance( s , t , how != Augment::PUSH_RELABEL );  // excesses itself
 if( how == Augment::PUSH_RELABEL )
  pushRelabel( s , t );
 else
  for( ; ; ) {
   long long d = 0;
   if( how == Augment::DINIC ) {
    if( ! levels( s , t ) ) {  // the last visit: the nodes reached
     f_cS.assign( std::size_t( n() ) , false );
     for( const int v : f_lq )
      f_cS[ std::size_t( v ) ] = true;
     f_haveS = f_exactS = true;
     break;
     }
    // the cursors of the nodes leveled, the only ones that blocking()
    // reads
    if( f_next.size() != std::size_t( n() ) )
     f_next.assign( n() , 0 );
    for( const int v : f_lq )
     f_next[ v ] = 0;
    while( ( d = blocking( s , t , INF ) ) > 0 ) {
     account( s , t , d );
     if( paths )
      ++*paths;
     }
    continue;
    }
   d = how == Augment::EDMONDS_KARP ? bfsAugment( s , t ) : dfsAugment( s ,
									t );
   if( d == 0 )
    break;
   account( s , t , d );
   if( paths )
    ++*paths;
   }
 ADS_AUDIT( ! minCut( s )[ t ] );
 ADS_AUDIT( countersHold() );
 ADS_INVARIANT( skewSymmetric() );
 // the flow maximum: certified, its sides at their first need (S already
 // there after DINIC)
 f_cs = s;
 f_ct = t;
 f_ps = f_pt = -1;
 return( inflow( t ) - before );
 }

inline std::vector< bool > FlowNetwork::minCut( int s ) const
{
 ADS_PRE( ( s >= 0 ) && ( s < n() ) );
 if( ( f_cs == s ) && f_haveS && f_exactS )  // the side kept: a copy
  return( f_cS );
 std::vector< bool > S( n() , false );
 std::vector< int > Q = { s };
 S[ s ] = true;
 for( std::size_t i = 0 ; i < Q.size() ; ++i )
  for( const auto & [ e , v ] : f_adj[ Q[ i ] ] )
   if( ! S[ v ] && ( residual( e ) > 0 ) ) {
    S[ v ] = true;
    Q.push_back( v );
    }
 return( S );
 }

inline void FlowNetwork::certify( int s , int t )
{
 ADS_PRE( ( s >= 0 ) && ( s < n() ) && ( t >= 0 ) && ( t < n() ) &&
	  ( s != t ) && ! f_unbalanced );
 ADS_AUDIT( ! minCut( s )[ t ] );
 if( certified( s , t ) )
  return;
 uncertify();
 f_es = f_cs = s;
 f_et = f_ct = t;
 f_ends = true;
 f_ps = f_pt = -1;
 }

inline const std::vector< bool > & FlowNetwork::sourceSide( void )
{
 ADS_PRE( f_cs >= 0 );
 if( ! f_haveS ) {
  [[maybe_unused]] const bool ok = sides();
  ADS_INVARIANT( ok );  // the flow is maximum
  }
 return( f_cS );
 }

inline const std::vector< bool > & FlowNetwork::sinkSide( void )
{
 ADS_PRE( f_cs >= 0 );
 if( ! f_haveT ) {
  [[maybe_unused]] const bool ok = sides();
  ADS_INVARIANT( ok );
  }
 return( f_cT );
 }

inline void FlowNetwork::uncertify( void )
{
 f_cs = f_ct = -1;
 f_haveS = f_haveT = f_exactS = f_exactT = false;
 }

inline bool FlowNetwork::sides( void )
{
 const int s = f_cs , t = f_ct;
 if( ! f_haveS ) {
  f_cS.assign( std::size_t( n() ) , false );
  grow( true , s );
  f_haveS = f_exactS = true;
  }
 if( ! f_haveT ) {
  f_cT.assign( std::size_t( n() ) , false );
  grow( false , t );
  f_haveT = f_exactT = true;
  }
 if( f_cS[ std::size_t( t ) ] || f_cT[ std::size_t( s ) ] ) {
  uncertify();  // an augmenting path
  return( false );
  }
 return( true );
 }

inline void FlowNetwork::grow( bool forward , int x )
{
 // forwards along the arcs e of positive residual capacity, backwards
 // along the twins of the arcs into a node, which are its incidences
 std::vector< bool > & X = forward ? f_cS : f_cT;
 std::vector< int > & Q = f_cQ;
 const long long * const R = f_res.data();
 const int flip = forward ? 0 : 1;
 Q.assign( 1 , x );
 X[ std::size_t( x ) ] = true;
 std::size_t scans = 0;
 while( ! Q.empty() ) {
  const int u = Q.back();
  Q.pop_back();
  scans += f_adj[ std::size_t( u ) ].size();
  for( const auto & [ e , v ] : f_adj[ std::size_t( u ) ] )
   if( ! X[ std::size_t( v ) ] && ( R[ e ^ flip ] > 0 ) ) {
    X[ std::size_t( v ) ] = true;
    Q.push_back( v );
    }
  }
 f_certScans += scans;
 }

inline void FlowNetwork::arcEntered( int a , int b )
{
 // the sides not kept are computed on the network there is, with the
 // arc, and then those of the arc are tested as those kept: a side
 // computed now is closed, and holds b if it holds a
 const int s = f_cs , t = f_ct;
 if( ( ! f_haveS || ! f_haveT ) && ! sides() ) {
  f_ps = s;  // through the arc
  f_pt = t;
  return;
  }
 if( f_cS[ std::size_t( a ) ] && f_cT[ std::size_t( b ) ] ) {
  // a path through the arc if the sides are the nodes reached and those
  // reaching, and maybe none if an arc left them
  const bool path = f_exactS && f_exactT;
  uncertify();
  if( path ) {
   f_ps = s;
   f_pt = t;
   }
  }
 else if( f_cS[ std::size_t( a ) ] && ! f_cS[ std::size_t( b ) ] ) {
  grow( true , b );  // nothing of T, closed backwards, is reached
  ADS_INVARIANT( ! f_cS[ std::size_t( t ) ] );
  }
 else if( f_cT[ std::size_t( b ) ] && ! f_cT[ std::size_t( a ) ] ) {
  grow( false , a );
  ADS_INVARIANT( ! f_cT[ std::size_t( s ) ] );
  }
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- AUGMENTATION -------------------------------*/
/*--------------------------------------------------------------------------*/

inline long long FlowNetwork::residual( int e ) const
{
 return( f_res[ e ] );
 }

inline void FlowNetwork::push( int e , long long d )
{
 f_res[ e ] -= d;
 f_res[ e ^ 1 ] += d;  // opposite symmetry
 }

inline long long FlowNetwork::bfsAugment( int s , int t )
{
 std::vector< int > via( n() , -1 );
 std::vector< int > Q = { s };
 std::vector< bool > seen( n() , false );
 seen[ s ] = true;
 for( std::size_t i = 0 ; ( i < Q.size() ) && ! seen[ t ] ; ++i )
  for( const auto & [ e , v ] : f_adj[ Q[ i ] ] )
   if( ! seen[ v ] && ( residual( e ) > 0 ) ) {
    seen[ v ] = true;
    via[ v ] = e;
    Q.push_back( v );
    }
 if( ! seen[ t ] )
  return( 0 );
 long long d = INF;
 for( int v = t ; v != s ; v = f_to[ via[ v ] ^ 1 ] )
  d = std::min( d , residual( via[ v ] ) );
 for( int v = t ; v != s ; v = f_to[ via[ v ] ^ 1 ] )
  push( via[ v ] , d );
 return( d );
 }

inline long long FlowNetwork::dfsAugment( int s , int t )
{
 std::vector< int > via( n() , -1 );
 std::vector< bool > seen( n() , false );
 std::vector< int > S = { s };
 seen[ s ] = true;
 while( ! S.empty() && ! seen[ t ] ) {
  const int u = S.back();
  S.pop_back();
  for( const auto & [ e , v ] : f_adj[ u ] )
   if( ! seen[ v ] && ( residual( e ) > 0 ) ) {
    seen[ v ] = true;
    via[ v ] = e;
    S.push_back( v );
    }
  }
 if( ! seen[ t ] )
  return( 0 );
 long long d = INF;
 for( int v = t ; v != s ; v = f_to[ via[ v ] ^ 1 ] )
  d = std::min( d , residual( via[ v ] ) );
 for( int v = t ; v != s ; v = f_to[ via[ v ] ^ 1 ] )
  push( via[ v ] , d );
 return( d );
 }

inline bool FlowNetwork::levels( int s , int t )
{
 // only the nodes of the last visit lose their levels, so that a visit
 // costs the side of s that it explores and not the nodes
 std::vector< int > & Q = f_lq;
 if( f_level.size() != std::size_t( n() ) )
  f_level.assign( n() , -1 );
 else
  for( const int v : Q )
   f_level[ v ] = -1;
 Q.assign( 1 , s );
 f_level[ s ] = 0;
 for( std::size_t i = 0 ; i < Q.size() ; ++i )
  for( const auto & [ e , v ] : f_adj[ Q[ i ] ] )
   if( ( f_level[ v ] < 0 ) && ( residual( e ) > 0 ) ) {
    f_level[ v ] = f_level[ Q[ i ] ] + 1;
    Q.push_back( v );
    }
 return( f_level[ t ] >= 0 );
 }

inline long long FlowNetwork::blocking( int u , int t , long long d )
{
 // iterative, the levels may be as deep as n: the edges of the path go
 // on a stack, and an edge into a dead end is passed by f_next[ tail ]
 std::vector< int > path;
 while( u != t ) {
  if( f_next[ u ] < f_adj[ u ].size() ) {
   const auto [ e , v ] = f_adj[ u ][ f_next[ u ] ];
   if( ( residual( e ) > 0 ) && ( f_level[ v ] == f_level[ u ] + 1 ) ) {
    path.push_back( e );  // forward along e
    u = v;
    }
   else
    ++f_next[ u ];
   continue;
   }
  if( path.empty() )  // no path left from u
   return( 0 );
  u = f_to[ path.back() ^ 1 ];  // back to the tail
  path.pop_back();
  ++f_next[ u ];
  }
 for( int e : path )
  d = std::min( d , residual( e ) );
 for( int e : path )
  push( e , d );
 return( d );
 }

inline void FlowNetwork::rebalance( int s , int t , bool excesses )
{
 // the excesses to s, to t or to a deficit, then the deficits from s, t
 // or an excess, each as a maximum flow from a source joined to the nodes
 // to route to a sink joined from the ends that take them (s and t
 // without bound): first a shortest path from a node to route per visit
 // in breadth, stopped at the first end, up to 4 visits per node listed,
 // which on a few changes is all that is needed, then the phases of
 // Dinic, a visit in breadth from all the nodes to route at once, stopped
 // at the level of the first end that it meets, and a blocking flow on
 // its levels; only the nodes that setCapacity() touched are looked at,
 // and the visits mark the nodes with their number instead of clearing
 const int N = n();
 std::vector< int > seen( N , -1 ) , via( N ) , lvl , Q , path;
 std::vector< std::size_t > cur;  // lvl and cur only for the phases
 int visit = 0;
 for( int dir = excesses ? 0 : 1 ; dir < 2 ; ++dir ) {
  // dir 0: forward from the excesses; dir 1: backward from the deficits
  auto left = [ & ]( int x ) {  // what x has still to route
   if( ( x == s ) || ( x == t ) )
    return( 0LL );
   return( std::max( dir == 0 ? f_imb[ x ] : -f_imb[ x ] , 0LL ) );
   };
  auto takes = [ & ]( int v ) {  // what v can still take
   if( ( v == s ) || ( v == t ) )
    return( INF );
   return( std::max( dir == 0 ? -f_imb[ v ] : f_imb[ v ] , 0LL ) );
   };
  // the shortest paths, one per visit, while the visits are fewer than
  // 4 per node listed
  std::size_t budget = 4 * f_imbNodes.size();
  for( const int x : f_imbNodes )
   while( ( budget > 0 ) && ( left( x ) > 0 ) ) {
    --budget;
    ++visit;
    ++f_visits;
    Q.assign( 1 , x );
    seen[ x ] = visit;
    int y = -1;
    for( std::size_t i = 0 ; ( i < Q.size() ) && ( y < 0 ) ; ++i )
     for( const auto & [ e , v ] : f_adj[ Q[ i ] ] ) {
      const int a = dir == 0 ? e : e ^ 1;  // the arc that is pushed
      if( ( seen[ v ] == visit ) || ( residual( a ) <= 0 ) )
       continue;
      seen[ v ] = visit;
      via[ v ] = a;
      Q.push_back( v );
      if( takes( v ) > 0 ) {
       y = v;
       break;
       }
      }
    ADS_INVARIANT( y >= 0 );  // one is always there
    if( y < 0 )
     return;
    long long d = std::min( left( x ) , takes( y ) );
    for( int v = y ; v != x ; ) {
     const int a = via[ v ];
     d = std::min( d , residual( a ) );
     v = dir == 0 ? f_to[ a ^ 1 ] : f_to[ a ];
     }
    for( int v = y ; v != x ; ) {
     const int a = via[ v ];
     push( a , d );
     v = dir == 0 ? f_to[ a ^ 1 ] : f_to[ a ];
     }
    if( dir == 0 )  // d units from x to y, or from y to x
     account( x , y , d );
    else
     account( y , x , d );
    f_imb[ x ] += dir == 0 ? -d : d;
    if( ( y != s ) && ( y != t ) )
     f_imb[ y ] += dir == 0 ? d : -d;
    }
  for( ; ; ) {  // a phase of Dinic
   ++visit;
   Q.clear();
   for( const int x : f_imbNodes )
    if( ( seen[ x ] != visit ) && ( left( x ) > 0 ) ) {
     seen[ x ] = visit;
     Q.push_back( x );
     }
   if( Q.empty() )
    break;
   if( lvl.empty() ) {
    lvl.resize( N );
    cur.resize( N );
    }
   for( const int x : Q ) {
    lvl[ x ] = 0;
    cur[ x ] = 0;
    }
   ++f_visits;
   const std::size_t sources = Q.size();
   int top = -1;  // the level of the ends, that of the first one met
   for( std::size_t i = 0 ; i < Q.size() ; ++i ) {
    const int u = Q[ i ];
    if( ( top >= 0 ) && ( lvl[ u ] >= top ) )
     break;
    for( const auto & [ e , v ] : f_adj[ u ] ) {
     const int a = dir == 0 ? e : e ^ 1;  // the arc that is pushed
     if( ( seen[ v ] == visit ) || ( residual( a ) <= 0 ) )
      continue;
     seen[ v ] = visit;
     lvl[ v ] = lvl[ u ] + 1;
     cur[ v ] = 0;
     Q.push_back( v );
     if( ( top < 0 ) && ( takes( v ) > 0 ) )
      top = lvl[ v ];
     }
    }
   ADS_INVARIANT( top > 0 );  // one is always there
   if( top < 0 )
    return;
   // the blocking flow: paths from each source along the levels to an
   // end of level top, the arcs of a dead end passed by cur[]
   for( std::size_t i = 0 ; i < sources ; ++i ) {
    const int x = Q[ i ];
    while( left( x ) > 0 ) {
     int u = x;
     path.clear();
     while( ( lvl[ u ] < top ) || ( takes( u ) <= 0 ) ) {
      if( cur[ u ] < f_adj[ u ].size() ) {
       const auto [ e , v ] = f_adj[ u ][ cur[ u ] ];
       const int a = dir == 0 ? e : e ^ 1;
       if( ( seen[ v ] == visit ) && ( lvl[ v ] == lvl[ u ] + 1 ) &&
	   ( residual( a ) > 0 ) &&
	   ( ( lvl[ v ] < top ) || ( takes( v ) > 0 ) ) ) {
	path.push_back( a );
	u = v;
        }
       else
	++cur[ u ];
       continue;
       }
      if( path.empty() )  // x blocked
       break;
      u = dir == 0 ? f_to[ path.back() ^ 1 ] : f_to[ path.back() ];
      path.pop_back();
      ++cur[ u ];
      }
     if( path.empty() )
      break;
     const int y = u;
     long long d = std::min( left( x ) , takes( y ) );
     for( const int a : path )
      d = std::min( d , residual( a ) );
     for( const int a : path )
      push( a , d );
     if( dir == 0 )  // d units from x to y, or from y to x
      account( x , y , d );
     else
      account( y , x , d );
     f_imb[ x ] += dir == 0 ? -d : d;
     if( ( y != s ) && ( y != t ) )
      f_imb[ y ] += dir == 0 ? d : -d;
     }
    }
   }
  }
 f_imb[ s ] = f_imb[ t ] = 0;
 if( excesses ) {  // nothing left anywhere
  f_imbNodes.clear();
  f_unbalanced = false;
  }
 }

inline bool FlowNetwork::skewSymmetric( void ) const
{
 for( std::size_t e = 0 ; e < f_to.size() ; ++e )
  if( ( f_res[ e ] < 0 ) ||
      ( f_cap[ e ] - f_res[ e ] != f_res[ e ^ 1 ] - f_cap[ e ^ 1 ] ) )
   return( false );
 return( true );
 }

/*--------------------------------------------------------------------------*/
/*----------------------------- CIRCULATIONS -------------------------------*/
/*--------------------------------------------------------------------------*/

namespace detail
{

/// the flows are within the bounds of their edges and conserved at every
/// node
inline bool circulates( int n , const std::vector< BoundedEdge > & E ,
			const std::vector< long long > & f )
{
 if( f.size() != E.size() )
  return( false );
 std::vector< long long > net( n , 0 );
 for( std::size_t i = 0 ; i < E.size() ; ++i ) {
  if( ( f[ i ] < E[ i ].low ) || ( f[ i ] > E[ i ].high ) )
   return( false );
  net[ E[ i ].u ] -= f[ i ];
  net[ E[ i ].v ] += f[ i ];
  }
 return( std::all_of( net.begin() , net.end() ,
		       []( long long x ) { return( x == 0 ); } ) );
 }

}  // end( namespace detail )

inline bool feasibleCirculation( int n , const std::vector< BoundedEdge > & E ,
				 std::vector< long long > * flows )
{
 ADS_PRE( n >= 0 );
 ADS_PRE( std::all_of( E.begin() , E.end() , [ & ]( const auto & e ) {
  return( ( e.u >= 0 ) && ( e.u < n ) && ( e.v >= 0 ) && ( e.v < n ) );
  } ) );
 constexpr long long MAX = std::numeric_limits< long long >::max() ,
		     MIN = std::numeric_limits< long long >::min();
 // a + b within a long long
 auto sumFits = []( long long a , long long b ) {
  return( b >= 0 ? a <= MAX - b : a >= MIN - b );
  };
 FlowNetwork N( n + 2 );  // n the source, n + 1 the sink
 std::vector< long long > excess( n , 0 );
 std::vector< int > id;
 for( const auto & e : E ) {
  if( e.low > e.high )
   return( false );
  ADS_PRE( ( e.low >= 0 ) || ( e.high <= MAX + e.low ) );  // high - low
  ADS_PRE( sumFits( excess[ e.v ] , e.low ) );
  ADS_PRE( ( e.low > MIN ) && sumFits( excess[ e.u ] , -e.low ) );
  id.push_back( N.addEdge( e.u , e.v , e.high - e.low ) );
  excess[ e.v ] += e.low;
  excess[ e.u ] -= e.low;
  }
 long long need = 0;
 for( int v = 0 ; v < n ; ++v )
  if( excess[ v ] > 0 ) {
   N.addEdge( n , v , excess[ v ] );
   ADS_PRE( need <= MAX - excess[ v ] );  // the total of the excesses
   need += excess[ v ];
   }
  else if( excess[ v ] < 0 ) {
   ADS_PRE( excess[ v ] > MIN );
   N.addEdge( v , n + 1 , -excess[ v ] );
   }
 if( N.maxFlow( n , n + 1 ) != need )
  return( false );
 if( flows ) {
  flows->clear();
  for( std::size_t i = 0 ; i < E.size() ; ++i )
   flows->push_back( E[ i ].low + N.flow( id[ i ] ) );
  }
 ADS_AUDIT( ! flows || detail::circulates( n , E , *flows ) );
 return( true );
 }

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- End File MaxFlow.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
