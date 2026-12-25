/*--------------------------------------------------------------------------*/
/*------------------------ File ParallelNumeric.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The parallel products of ParallelNumeric.h.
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
ADS_CONFIG_BEGIN

namespace detail
{

/// the first i in [ 0 , m ] with i + start[ i ] >= t, start non-decreasing
template< class P >
std::size_t pathRow( const P * start , std::size_t m , std::size_t t )
{
 std::size_t lo = 0 , hi = m;
 while( lo < hi ) {
  const std::size_t mid = lo + ( hi - lo ) / 2;
  if( mid + std::size_t( start[ mid ] ) < t )
   lo = mid + 1;
  else
   hi = mid;
  }
 return( lo );
 }

/// the point ( i , d - i ) of the diagonal d of the merge path of the m
/// ends of the rows, start[ 1 .. m ], with the nnz nonzeros: the largest i
/// in [ max( 0 , d - nnz ) , min( d , m ) ] with start[ i ] <= d - i, i.e.,
/// the rows ended and the nonzeros taken by the first d steps, the end of
/// a row before a nonzero of the next one
template< class P >
std::size_t pathPoint( const P * start , std::size_t m , std::size_t nnz ,
		       std::size_t d )
{
 std::size_t lo = d > nnz ? d - nnz : 0 , hi = std::min( d , m );
 while( lo < hi ) {
  const std::size_t mid = lo + ( hi - lo ) / 2;
  if( std::size_t( start[ mid + 1 ] ) <= d - mid - 1 )
   lo = mid + 1;
  else
   hi = mid;
  }
 return( lo );
 }

}  // end( namespace detail )

/*--------------------------------------------------------------------------*/

template< Executor E , class T , std::integral I , std::integral P >
void multiply( E & ex , const BasicCsrMatrix< T , I , P > & A , const T * x ,
	       T * y ,
	       SpmvSplit how )
{
 const std::size_t m = A.rows() , nnz = A.nonzeros() , p = ex.concurrency();
 if( ( p == 1 ) || ( m + nnz < ( std::size_t( 1 ) << 15 ) ) ) {
  A.multiply( x , y );
  return;
  }
 const P * start = A.rowStart();
 const I * col = A.columns();
 const T * val = A.values();
 if( how == SpmvSplit::merge ) {
  // equal shares of the path, the partial sum of the row where a share
  // stops carried to the fix-up after all the threads
  const std::size_t L = m + nnz , B = std::min( 4 * p , L );
  std::vector< std::size_t > row( B );
  std::vector< T > carry( B );
  ex.bulk( B , [ & ]( std::size_t q ) {
   const std::size_t d0 = q * L / B , d1 = ( q + 1 ) * L / B ,
		     i1 = detail::pathPoint( start , m , nnz , d1 );
   std::size_t i = detail::pathPoint( start , m , nnz , d0 ) , k = d0 - i;
   for( ; i < i1 ; ++i ) {
    T s = T( 0 );
    for( const auto e = std::size_t( start[ i + 1 ] ) ; k < e ; ++k )
     s = detail::mulAdd( val[ k ] , x[ col[ k ] ] , s );
    y[ i ] = s;
    }
   T s = T( 0 );
   for( const std::size_t e = d1 - i1 ; k < e ; ++k )
    s = detail::mulAdd( val[ k ] , x[ col[ k ] ] , s );
   row[ q ] = i1;
   carry[ q ] = s;
   } );
  for( std::size_t q = 0 ; q < B ; ++q )
   if( row[ q ] < m )
    y[ row[ q ] ] += carry[ q ];
  return;
  }
 const std::size_t B = std::min( 4 * p , m );
 ex.bulk( B , [ & ]( std::size_t q ) {
  const std::size_t r0 = detail::pathRow( start , m , q * ( m + nnz ) / B ) ,
		    r1 =
		      detail::pathRow( start , m ,
				       ( q + 1 ) * ( m + nnz ) / B );
  for( std::size_t i = r0 , k = std::size_t( start[ r0 ] ) ; i < r1 ; ++i ) {
   T s = T( 0 );  // the loop of the sequential product
   for( const auto e = std::size_t( start[ i + 1 ] ) ; k < e ; ++k )
    s = detail::mulAdd( val[ k ] , x[ col[ k ] ] , s );
   y[ i ] = s;
   }
  } );
 }

template< Executor E , class T , std::integral I , std::integral P >
std::vector< T > multiply( E & ex , const BasicCsrMatrix< T , I , P > & A ,
			   const std::vector< T > & x , SpmvSplit how )
{
 ADS_PRE( x.size() == A.cols() );
 std::vector< T > y( A.rows() );
 multiply( ex , A , x.data() , y.data() , how );
 return( y );
 }

/*--------------------------------------------------------------------------*/

template< Executor E , std::size_t C >
void multiply( E & ex , const SellMatrix< C > & A , const double * x ,
	       double * y ,
	       SpmvSplit how )
{
 const std::size_t c = A.chunks() , p = ex.concurrency() ,
		   places = A.chunkStart( c );
 if( ( p == 1 ) || ( places + c < ( std::size_t( 1 ) << 15 ) ) ) {
  A.multiply( x , y );
  return;
  }
 if( how == SpmvSplit::merge ) {
  // the path of the ends of the chunks and of their columns of C places,
  // in equal shares; a carry is the C sums of the chunk where a share stops
  const std::size_t S = places / C , L = c + S , B = std::min( 4 * p , L ) ,
		    m = A.rows();
  auto point = [ & ]( std::size_t d ) {  // the chunks ended by d steps
   std::size_t lo = d > S ? d - S : 0 , hi = std::min( d , c );
   while( lo < hi ) {
    const std::size_t mid = lo + ( hi - lo ) / 2;
    if( A.chunkStart( mid + 1 ) / C <= d - mid - 1 )
     lo = mid + 1;
    else
     hi = mid;
    }
   return( lo );
   };
  std::vector< std::size_t > chunk( B );
  std::vector< double > carry( B * C );
  ex.bulk( B , [ & ]( std::size_t q ) {
   const std::size_t d0 = q * L / B , d1 = ( q + 1 ) * L / B ,
   c1 = point( d1 );
   std::size_t h = point( d0 ) , k = d0 - h;  // a chunk, a column
   for( ; h < c1 ; ++h ) {
    double s[ C ] = {};
    const std::size_t e = A.chunkStart( h + 1 ) / C;
    A.addLanes( x , k * C , e * C , s );
    for( std::size_t l = 0 ; l < C ; ++l )
     if( const std::size_t r = A.slotRow( h * C + l ); r < m )
      y[ r ] = s[ l ];
    k = e;
    }
   double * s = carry.data() + q * C;
   A.addLanes( x , k * C , ( d1 - c1 ) * C , s );
   chunk[ q ] = c1;
   } );
  for( std::size_t q = 0 ; q < B ; ++q )
   if( chunk[ q ] < c )
    for( std::size_t l = 0 ; l < C ; ++l )
     if( const std::size_t r = A.slotRow( chunk[ q ] * C + l ); r < m )
      y[ r ] += carry[ q * C + l ];
  return;
  }
 const std::size_t B = std::min( 4 * p , c );
 auto bound = [ & ]( std::size_t t ) {  // the first chunk at t or past
  std::size_t lo = 0 , hi = c;
  while( lo < hi ) {
   const std::size_t mid = lo + ( hi - lo ) / 2;
   if( mid + A.chunkStart( mid ) < t )
    lo = mid + 1;
   else
    hi = mid;
   }
  return( lo );
  };
 ex.bulk( B , [ & ]( std::size_t q ) {
  A.multiply( x , y , bound( q * ( places + c ) / B ) ,
	      bound( ( q + 1 ) * ( places + c ) / B ) );
  } );
 }

template< Executor E , std::size_t C >
std::vector< double > multiply( E & ex , const SellMatrix< C > & A ,
				const std::vector< double > & x ,
				SpmvSplit how )
{
 ADS_PRE( x.size() == A.cols() );
 std::vector< double > y( A.rows() );
 multiply( ex , A , x.data() , y.data() , how );
 return( y );
 }

/*--------------------------------------------------------------------------*/

template< Executor E , class T >
void gemm( E & ex , std::size_t m , std::size_t n , std::size_t k , T alpha ,
	   const T * A , std::size_t lda , const T * B , std::size_t ldb ,
	   T beta ,
	   T * C , std::size_t ldc )
{
 if( detail::gemmDone( m , n , k , alpha , A , lda , B , ldb , beta , C ,
		       ldc ) )
  return;  // empty, or by the CBLAS [see DenseMatrix.h]
 // a range of rows of C per thread, as evenly as they go
 const std::size_t t = std::min( ex.concurrency() , m );
 ex.bulk( t , [ & ]( std::size_t u ) {
  const std::size_t r0 = m * u / t , r1 = m * ( u + 1 ) / t;
  if( r1 > r0 )
   detail::gemmBlocked( r1 - r0 , n , k , alpha , A + r0 * lda , lda , B ,
			ldb , beta ,
			C + r0 * ldc , ldc );
  } );
 }

template< Executor E , class T >
DenseMatrix< T > multiply( E & ex , const DenseMatrix< T > & A ,
			   const DenseMatrix< T > & B )
{
 ADS_PRE( A.cols() == B.rows() );
 auto C = DenseMatrix< T >::uninitialized( A.rows() , B.cols() );
 gemm( ex , A.rows() , B.cols() , A.cols() , T( 1 ) , A.data() , A.cols() ,
       B.data() ,
       B.cols() , T( 0 ) , C.data() , C.cols() );
 return( C );
 }

/*--------------------------------------------------------------------------*/

ADS_CONFIG_END
}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File ParallelNumeric.tpp ---------------------*/
/*--------------------------------------------------------------------------*/
