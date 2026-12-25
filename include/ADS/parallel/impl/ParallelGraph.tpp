/*--------------------------------------------------------------------------*/
/*------------------------- File ParallelGraph.tpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The parallel visit in breadth and the connected components of
 * ParallelGraph.h.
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

#include <bit>
#include <numeric>
#include <random>
#include <span>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace ADS
{
ADS_CONFIG_BEGIN

namespace detail
{

/// the concatenation of the vectors that f( b ) gives for the blocks
/// b = 0 , ... , B - 1, in their order
template< class E , class F >
auto gatherBlocks( E & ex , std::size_t B , F && f )
{
 using V = std::invoke_result_t< F & , std::size_t >;
 std::vector< V > L( B );
 parallelFor( ex , 0 , B , [ & ]( std::size_t b ) { L[ b ] = f( b ); } , 1 );
 return( flatten( ex , L ) );
 }

inline int atomicLoad( int & x )
{
 return( std::atomic_ref< int >( x ).load( std::memory_order_relaxed ) );
 }

/// a vector whose growth leaves its items uninitialized, so that the
/// threads of the parallel loop that writes them first also place its
/// pages [see `UninitAllocator`]
template< class T >
using RawVector = std::vector< T , UninitAllocator< T > >;

/// a vector of \f$ n \f$ items not initialized
template< class T >
RawVector< T > rawVector( std::size_t n )
{
 RawVector< T > A;
 A.resize( n );
 return( A );
 }

/// a vector of \f$ n \f$ copies of \f$ x \f$, written in parallel
template< class E , class T >
RawVector< T > filledVector( E & ex , std::size_t n , const T & x )
{
 RawVector< T > A = rawVector< T >( n );
 parallelForBlocks(
   ex , 0 , n ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    std::fill( A.data() + lo , A.data() + hi , x );
    } ,
   4096 );
 return( A );
 }

/// a counter of the threads, on a line of its own
struct alignas( 64 ) SharedCount
{
 std::atomic< std::size_t > v{ 0 };  ///< the count
 };

/// the nodes that a block of a parallel loop appends to an array shared by
/// the blocks, staged in a buffer of the block and moved to the end of the
/// array, claimed by one fetch-and-add on its length, each time the buffer
/// fills and at the end of the block (the queue buffers of the visit of
/// Beamer, Asanovic and Patterson)
class QueueBuffer
{
 public:
 static constexpr std::size_t K = 512;  ///< the nodes of a buffer

 /// a buffer that appends to \f$ Q \f$, of length \f$ \mathit{end} \f$
 QueueBuffer( int * Q , SharedCount & end ) noexcept
     : f_Q( Q ) , f_end( end ) { }

 QueueBuffer( const QueueBuffer & ) = delete;
 QueueBuffer & operator=( const QueueBuffer & ) = delete;

 /// appends \f$ v \f$
 void push( int v ) {
  f_b[ f_k++ ] = v;
  if( f_k == K )
   flush();
  }

 /// moves the nodes staged to the end of \f$ Q \f$
 void flush( void ) {
  if( f_k == 0 )
   return;
  const std::size_t at = f_end.v.fetch_add( f_k , std::memory_order_relaxed );
  std::copy( f_b , f_b + f_k , f_Q + at );
  f_k = 0;
  }

 private:
 int * f_Q;            ///< the array shared
 SharedCount & f_end;  ///< its length
 std::size_t f_k = 0;  ///< the nodes staged
 int f_b[ K ];         ///< the nodes staged
 };

/// the blocks of the loops on the nodes of a frontier (64 nodes) and on
/// the words of a bitmap (16 words, 1024 nodes), and their most number,
/// so that the dynamic schedule balances the uneven degrees of the nodes
inline constexpr std::size_t kFrontierGrain = 64 , kWordGrain = 16 ,
			     kVisitBlocks = 4096;

/// the visit of `bfsDistances()` from \f$ s \f$ into the \f$ n \f$
/// distances \f$ d \f$, the arcs into the nodes read from `in` (none:
/// from the top down only)
template< class E , class W , ArcLayout AL >
void bfsVisit( E & ex , const StaticGraph< W , AL > & g , int s ,
	       const StaticGraph< W , AL > * in , int * d )
{
 constexpr auto mo = std::memory_order_relaxed;
 const std::size_t n = std::size_t( g.n() ) , words = ( n + 63 ) / 64;
 const int * off = g.offsets();
 const auto hd = g.arcHeads();
 // a node not reached holds -1 minus its degree, so that the thread that
 // claims it reads its degree from the word it claims (as the parents of
 // Beamer, Asanovic and Patterson)
 parallelForBlocks(
   ex , 0 , n ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    for( std::size_t v = lo ; v < hi ; ++v )
     d[ v ] = off[ v ] - off[ v + 1 ] - 1;
    } ,
   4096 );
 d[ s ] = 0;
 // the room, kept between the calls [see Scratch.h]: two bitmaps of the
 // frontiers, and the queue Q of the frontiers, which each node enters
 // once at most, the current one Q[ qb , qe )
 ScratchBuffer< std::uint64_t > room( 2 * words + ( n + 1 ) / 2 );
 std::uint64_t *cur = room.data() , *nxt = cur + words;
 int * Q = reinterpret_cast< int * >( cur + 2 * words );
 SharedCount end;
 Q[ 0 ] = s;
 end.v.store( 1 , mo );
 std::size_t qb = 0 , qe = 1;
 std::int64_t toCheck = g.arcs() , scout = g.degree( s );
 int level = 0;
 for( ; ; ) {
  if( ( in != nullptr ) && ( scout > toCheck / 15 ) ) {
   // from the bottom up while the frontier is large: the frontier as a
   // bitmap
   parallelForBlocks(
     ex , 0 , words ,
     [ & ]( std::size_t lo , std::size_t hi ) {
      std::fill( cur + lo , cur + hi , std::uint64_t( 0 ) );
      } ,
     1024 );
   parallelFor(
     ex , qb , qe ,
     [ & ]( std::size_t i ) {
      const int u = Q[ i ];
      std::atomic_ref< std::uint64_t >( cur[ std::size_t( u ) >> 6 ] )
	.fetch_or( std::uint64_t( 1 ) << ( u & 63 ) , mo );
      } ,
     1024 );
   const int * ioff = in->offsets();
   const auto ihd = in->arcHeads();
   std::size_t awake = qe - qb , old;
   do {
    old = awake;
    SharedCount found;
    // each block of words writes its words of the next bitmap whole
    parallelForBlocks(
      ex , 0 , words ,
      [ & ]( std::size_t w0 , std::size_t w1 ) {
       std::size_t c = 0;
       for( std::size_t w = w0 ; w < w1 ; ++w ) {
	std::uint64_t bits = 0;
	const std::size_t v1 = std::min( n , ( w + 1 ) * 64 );
	for( std::size_t v = w * 64 ; v < v1 ; ++v ) {
	 if( d[ v ] >= 0 )
	  continue;
	 for( int k = ioff[ v ] ; k < ioff[ v + 1 ] ; ++k ) {
	  const int u = ihd[ k ];
	  if( ( cur[ std::size_t( u ) >> 6 ] >> ( u & 63 ) ) & 1 ) {
	   d[ v ] = level + 1;
	   bits |= std::uint64_t( 1 ) << ( v & 63 );
	   ++c;
	   break;
	   }
	  }
	 }
	nxt[ w ] = bits;
        }
       if( c > 0 )
	found.v.fetch_add( c , mo );
       } ,
      kWordGrain , kVisitBlocks );
    awake = found.v.load( mo );
    ++level;
    std::swap( cur , nxt );
    } while( ( awake > 0 ) && ( ( awake >= old ) || ( awake > n / 18 ) ) );
   if( awake == 0 )
    break;
   // back from the top down: the frontier from the bitmap
   qb = end.v.load( mo );
   parallelForBlocks(
     ex , 0 , words ,
     [ & ]( std::size_t w0 , std::size_t w1 ) {
      QueueBuffer L( Q , end );
      for( std::size_t w = w0 ; w < w1 ; ++w )
       for( std::uint64_t x = cur[ w ] ; x ; x &= x - 1 )
	L.push( int( w * 64 ) + std::countr_zero( x ) );
      L.flush();
      } ,
     kWordGrain , kVisitBlocks );
   qe = end.v.load( mo );
   scout = 1;
   continue;
   }
  // from the top down: each node of the frontier claims its neighbors
  toCheck -= scout;
  SharedCount arcs;
  parallelForBlocks(
    ex , qb , qe ,
    [ & ]( std::size_t i0 , std::size_t i1 ) {
     QueueBuffer L( Q , end );
     std::size_t sc = 0;
     for( std::size_t i = i0 ; i < i1 ; ++i ) {
      const int u = Q[ i ];
      for( int k = off[ u ] ; k < off[ u + 1 ] ; ++k ) {
       std::atomic_ref< int > x( d[ hd[ k ] ] );
       int e = x.load( mo );
       if( ( e < 0 ) && x.compare_exchange_strong( e , level + 1 , mo ) ) {
	L.push( hd[ k ] );
	sc += std::size_t( -1 - e );
        }
       }
      }
     L.flush();
     if( sc > 0 )
      arcs.v.fetch_add( sc , mo );
     } ,
    kFrontierGrain , kVisitBlocks );
  scout = std::int64_t( arcs.v.load( mo ) );
  ++level;
  qb = qe;
  qe = end.v.load( mo );
  if( qb == qe )
   break;
  }
 // the nodes not reached back to -1
 parallelForBlocks(
   ex , 0 , n ,
   [ & ]( std::size_t lo , std::size_t hi ) {
    for( std::size_t v = lo ; v < hi ; ++v )
     d[ v ] = std::max( d[ v ] , -1 );
    } ,
   4096 );
 }

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/

template< Executor E , class W , ArcLayout AL >
std::vector< int > bfsDistances( E & ex , const StaticGraph< W , AL > & g ,
				 int s ,
				 const StaticGraph< W , AL > * gt )
{
 ADS_PRE( g.hasNode( s ) );
 ADS_PRE( ( gt == nullptr ) || ( gt->n() == g.n() ) );
 std::vector< int > dist( std::size_t( g.n() ) );
 detail::bfsVisit( ex , g , s , g.directed() ? gt : &g , dist.data() );
 return( dist );
 }

/*--------------------------------------------------------------------------*/

template< Executor E , class W , ArcLayout AL >
std::size_t bfsInsertArcs( E & ex , const StaticGraph< W , AL > & g ,
			   std::span< const std::pair< int , int > > added ,
			   std::vector< int > & dist )
{
 constexpr auto mo = std::memory_order_relaxed;
 const std::size_t n = std::size_t( g.n() );
 ADS_PRE( dist.size() == n );
 for( const auto & [ u , v ] : added )
  ADS_PRE( g.hasNode( u ) && g.hasNode( v ) );
 const int * off = g.offsets();
 const auto hd = g.arcHeads();
 int * d = dist.data();
 // lowers d[ v ] to l if it is larger, or -1; whether it did
 auto lower = [ & ]( int v , int l ) {
  std::atomic_ref< int > x( d[ v ] );
  int e = x.load( mo );
  while( ( e < 0 ) || ( e > l ) )
   if( x.compare_exchange_weak( e , l , mo ) )
    return( true );
  return( false );
  };
 // the seeds: the heads lowered by the arcs added, with their levels, by
 // increasing level
 const bool both = ! g.directed();
 const auto cut = blocksOf( 0 , added.size() , 1024 );
 std::vector< std::pair< int , int > > S =
   detail::gatherBlocks( ex , cut.first , [ & ]( std::size_t b ) {
    std::vector< std::pair< int , int > > L;
    const std::size_t i1 = std::min( added.size() , ( b + 1 ) * cut.second );
    for( std::size_t i = b * cut.second ; i < i1 ; ++i )
     for( int r = 0 ; r < ( both ? 2 : 1 ) ; ++r ) {
      const int u = r ? added[ i ].second : added[ i ].first ,
		v = r ? added[ i ].first : added[ i ].second;
      const int l = detail::atomicLoad( d[ u ] );
      if( ( l >= 0 ) && lower( v , l + 1 ) )
       L.emplace_back( l + 1 , v );
      }
    return( L );
    } );
 integerSort(
   ex , S ,
   []( const std::pair< int , int > & x ) {
    return( std::uint64_t( x.first ) );
    } ,
   int( std::bit_width( n ) ) );
 std::size_t lowered = S.size() , i = 0 , nf = 0;
 // the frontiers, each node at most once in each
 detail::ScratchBuffer< int > room( 2 * n );
 int *F = room.data() , *Fn = F + n;
 int level = 0;
 while( ( i < S.size() ) || ( nf > 0 ) ) {
  if( nf == 0 )
   level = S[ i ].first;
  // the seeds of the level still there
  for( ; ( i < S.size() ) && ( S[ i ].first == level ) ; ++i )
   if( d[ S[ i ].second ] == level )
    F[ nf++ ] = S[ i ].second;
  detail::SharedCount end;
  parallelForBlocks(
    ex , 0 , nf ,
    [ & ]( std::size_t i0 , std::size_t i1 ) {
     detail::QueueBuffer L( Fn , end );
     for( std::size_t j = i0 ; j < i1 ; ++j ) {
      const int u = F[ j ];
      for( int k = off[ u ] ; k < off[ u + 1 ] ; ++k )
       if( lower( hd[ k ] , level + 1 ) )
	L.push( hd[ k ] );
      }
     L.flush();
     } ,
    detail::kFrontierGrain , detail::kVisitBlocks );
  nf = end.v.load( mo );
  lowered += nf;
  std::swap( F , Fn );
  ++level;
  }
 ADS_AUDIT( [ & ] {
  const auto z = std::find( dist.begin() , dist.end() , 0 );
  return( ( z == dist.end() ) ||
	   ( dist == bfsDistances( ex , g , int( z - dist.begin() ) ) ) );
  }() );
 return( lowered );
 }

/*--------------------------------------------------------------------------*/

namespace detail
{

/// the union-find of the \f$ n \f$ singletons, its parents written by
/// the threads of `ex`
template< class E >
ConcurrentUnionFind singletons( E & ex , std::size_t n )
{
 return( ConcurrentUnionFind( n , [ & ]( std::size_t m , auto && body ) {
  parallelForBlocks( ex , 0 , m , body , 4096 );
  } ) );
 }

/// the links of Afforest on the union-find uf, over the n nodes of the
/// compressed rows A [see Graph.h]: the arcs that keep( v , k ) keeps, those
/// of the nodes in the largest set of a sample skipped if sample (keep
/// must then keep an arc and its reverse alike), and the arcs ( v , u )
/// whose links joined two sets, a spanning forest of the arcs kept,
/// appended to *forest if it is not null
template< class E , class R , class K >
void afforest( E & ex , int n , const R & A , bool sample ,
	       ConcurrentUnionFind & uf , K && keep ,
	       RawVector< std::pair< int , int > > * forest )
{
 using Arcs = std::vector< std::pair< int , int > >;
 std::vector< Arcs > taken;
 // the calls body( v , t ) on the nodes, in the blocks of a parallel loop
 // of the grain g, each block appending to t, its own list, the arcs whose
 // links joined two sets, if the forest is asked for
 auto over = [ & ]( std::size_t g , auto && body ) {
  const auto cut = blocksOf( 0 , std::size_t( n ) , g , kVisitBlocks );
  const std::size_t s = cut.second , at = taken.size();
  if( forest != nullptr )
   taken.resize( at + cut.first );
  parallelFor(
    ex , 0 , cut.first ,
    [ & ]( std::size_t b ) {
     Arcs none;
     Arcs & L = ( forest != nullptr ) ? taken[ at + b ] : none;
     const int v1 = int( std::min( std::size_t( n ) , ( b + 1 ) * s ) );
     for( int v = int( b * s ) ; v < v1 ; ++v )
      body( v , L );
     } ,
    1 , kVisitBlocks );
  };
 auto link = [ & ]( int v , std::size_t k , Arcs & L ) {
  const int u = A.head( k );
  if( keep( v , k ) && uf.unite( v , u ) && ( forest != nullptr ) )
   L.emplace_back( v , u );
  };
 // each node points to its root
 auto compress = [ & ] {
  parallelFor(
    ex , 0 , std::size_t( n ) ,
    [ & ]( std::size_t v ) { uf.compress( std::int32_t( v ) ); } , 4096 );
  };
 constexpr std::size_t rounds = 2;
 for( std::size_t r = 0 ; r < rounds ; ++r ) {
  over( 4096 , [ & ]( int v , Arcs & L ) {
   if( A.first( v ) + r < A.last( v ) )
    link( v , A.first( v ) + r , L );
   } );
  compress();
  }
 // the largest component, from a sample; skipped only if unoriented
 int c = -1;
 if( ( n > 0 ) && sample ) {
  std::mt19937 rng( 0x5EED );
  std::unordered_map< int , int > count;
  int best = 0;
  for( int k = 0 ; k < 1024 ; ++k ) {
   const int x =
     uf.parent( std::int32_t( uniformIndex( rng , unsigned( n ) ) ) );
   if( ++count[ x ] > best ) {
    best = count[ x ];
    c = x;
    }
   }
  }
 over( 1024 , [ & ]( int v , Arcs & L ) {
  if( uf.parent( v ) == c )
   return;
  for( std::size_t k = A.first( v ) + rounds ; k < A.last( v ) ; ++k )
   link( v , k , L );
  } );
 if( forest == nullptr )
  return;
 // the lists of the blocks one after the other, each copied by a thread
 const std::size_t m = taken.size();
 std::vector< std::size_t > at( m + 1 );
 at[ 0 ] = forest->size();
 for( std::size_t k = 0 ; k < m ; ++k )
  at[ k + 1 ] = at[ k ] + taken[ k ].size();
 forest->resize( at[ m ] );
 parallelFor(
   ex , 0 , m ,
   [ & ]( std::size_t k ) {
    std::copy( taken[ k ].begin() , taken[ k ].end() ,
	       forest->begin() + std::ptrdiff_t( at[ k ] ) );
    } ,
   1 , kVisitBlocks );
 }

}  // end( namespace detail )

template< Executor E , class W , ArcLayout AL >
std::vector< int > connectedComponents( E & ex ,
					const StaticGraph< W , AL > & g )
{
 const int n = g.n();
 const detail::Rows< StaticGraph< W , AL > > A( g );
 ConcurrentUnionFind uf = detail::singletons( ex , std::size_t( n ) );
 detail::afforest(
   ex , n , A , ! g.directed() , uf ,
   []( int , std::size_t ) { return( true ); } ,
   nullptr );
 std::vector< int > comp( static_cast< std::size_t >( n ) );
 parallelFor(
   ex , 0 , std::size_t( n ) ,
   [ & ]( std::size_t v ) { comp[ v ] = uf.find( std::int32_t( v ) ); } ,
   4096 );
 return( comp );
 }

/*--------------------------------------------------------------------------*/

ADS_CONFIG_END
}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*------------------------ End File ParallelGraph.tpp ----------------------*/
/*--------------------------------------------------------------------------*/
