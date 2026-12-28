/*--------------------------------------------------------------------------*/
/*------------------------- File SelectDirectory.h -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Select with no rank on a static vector of bits \f$ B \f$ of \f$ m \f$
 * bits, the directory of the high part of Elias-Fano [see `EliasFano.h`],
 * whose `access()` and `nextGEQ()` select its 1s and its 0s and never ask a
 * rank: the inventories of the simple select of Vigna without the rank
 * directory of `RankSelect` [see `RankSelect.h`], which costs a quarter of
 * \f$ m \f$ bits.
 *
 * For each value \f$ b \f$ of the selects asked, the bits \f$ b \f$ are
 * cut in blocks of \f$ 2^{10} \f$ and the blocks in groups of \f$ 2^6 \f$;
 * a block keeps the place of its first bit \f$ b \f$ in a word and the
 * places of the first bits of its 16 groups relative to it in 16 fields of
 * 16 bits, the 5 words one after the other, so that a select reads one
 * entry; from the first bit of its group the \f$ k \f$-th bit \f$ b \f$ is
 * found by the sideways sums of the words that follow and `selectInWord()`
 * [see `BitVector.h`]. A block whose bits \f$ b \f$ span more than
 * \f$ 2^{16} \f$ places keeps instead the places of its groups in full, and
 * a group that spans more than \f$ 2^{16} \f$ places the places of all its
 * bits \f$ b \f$: \f$ 320 / 1024 = 0.3125 \f$ bits per bit \f$ b \f$,
 * and \f$ 64 \cdot 16 / 2^{16} \f$ more per place spanned by a sparse
 * block and \f$ 64 \cdot 64 / 2^{16} \f$ per place spanned by a sparse
 * group, at most \f$ 0.08 m \f$ bits for each value, and a select scans
 * fewer than \f$ 2^{10} \f$ words, about 2 at a density of 1/2 (the high
 * part of Elias-Fano has between \f$ 1 / 3 \f$ and \f$ 1 / 2 \f$ of 0s):
 * \f$ O( 1 ) \f$ time.
 * Against `RankSelect`, the directory of Elias-Fano goes from about 1.06 to
 * about 0.63 bits per item, at about the same instructions per query,
 * which `selectInWord()` dominates in both.
 *
 * The directory is a function of the bits: a file keeps the bits alone,
 * and the directory is built again when it is read.
 *
 * The contracts [see `Contract.h`]: \f$ 1 \le k \f$ up to the number of the
 * bits \f$ b \f$ for the select, of a value whose select was asked; the
 * postcondition is that the bit at \f$ \mathrm{select}_b( k ) \f$ is
 * \f$ b \f$. The functions are defined in `SelectDirectory.tpp`.
 *
 * \see S. Vigna, Broadword implementation of rank/select queries, Proc.
 *      WEA 2008, LNCS 5038, 154-168, 2008,
 *      doi:10.1007/978-3-540-68552-4_12
 * \see S. Vigna, Quasi-succinct indices, Proc. 6th WSDM, 83-92, 2013,
 *      doi:10.1145/2433396.2433409
 * \see D. Okanohara, K. Sadakane, Practical entropy-compressed rank/select
 *      dictionary, Proc. 9th ALENEX, 60-70, 2007,
 *      doi:10.1137/1.9781611972870.6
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

#ifndef __ADS_SelectDirectory
 #define __ADS_SelectDirectory
/* self-identification: #endif constant */

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/Contract.h"
#include "ADS/external/Persistence.h"
#include "ADS/parallel/Executor.h"
#include "ADS/succinct/BitVector.h"
#include "ADS/succinct/RankSelect.h"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

/*--------------------------------------------------------------------------*/
/*--------------------------- NAMESPACE ------------------------------------*/
/*--------------------------------------------------------------------------*/

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*-------------------------- CLASS SelectDirectory -------------------------*/
/*--------------------------------------------------------------------------*/

/// a static vector of bits with select in \f$ O( 1 ) \f$ time and no rank,
/// in about 0.31 bits per bit of each value selected
class SelectDirectory : public RankSelectOptions
{

/*--------------------------------------------------------------------------*/
 public:
 /// the directory of no bit
 SelectDirectory( void ) : SelectDirectory( BitVector() ) { }

 /// the directory of the bits \f$ b \f$, which it keeps, with the selects
 /// \f$ s \f$, in one scan of the words
 explicit SelectDirectory( BitVector b , Selects s = Selects::BOTH );

 /// the directory of `SelectDirectory( b , s )` above, built on the
 /// calling thread, since its scans cost less than the code of the items
 /// that a parallel caller builds [see `EliasFano.h`]
 template< Executor E >
 SelectDirectory( [[maybe_unused]] E & ex , BitVector b ,
		  Selects s = Selects::BOTH )
     : SelectDirectory( std::move( b ) , s ) { }

 /// the bits
 [[nodiscard]] const BitVector & bits( void ) const { return( f_b ); }

 /// the number of bits, \f$ m \f$
 [[nodiscard]] std::size_t size( void ) const { return( f_b.size() ); }

 /// the bit \f$ i \f$
 /// \pre \f$ i < \f$ `size()`
 [[nodiscard]] bool operator[]( std::size_t i ) const { return( f_b[ i ] ); }

 /// the number of 1s
 [[nodiscard]] std::size_t ones( void ) const { return( f_ones ); }

 /// the number of 0s
 [[nodiscard]] std::size_t zeros( void ) const {
  return( f_b.size() - f_ones );
  }

 /// whether `select1()` (if \f$ b \f$) or `select0()` is answered
 [[nodiscard]] bool selects( bool b ) const { return( f_has[ b ] ); }

 /// the place of the \f$ k \f$-th 1
 ///
 /// In pseudocode (the simple select of Vigna, beyond the book), for the
 /// bits \f$ b = 1 \f$ (the words complemented for the 0s), \f$ E \f$ the
 /// entries of the blocks of \f$ 2^{10} \f$ bits \f$ b \f$ and \f$ W \f$
 /// the words:
 /// \f[
 /// \class{pseudocode}{\begin{array}{r@{\quad}l}
 /// 1 & \textbf{function}\ \mathrm{select}( k ) \cr
 /// 2 & \quad r \gets k - 1;\ ( P , o_0 , \ldots , o_{15} ) \gets E[
 ///     \lfloor r / 2^{10} \rfloor ] \cr
 /// 3 & \quad p \gets P + o_{\lfloor r / 2^6 \rfloor \bmod 16};\ t \gets r
 ///     \bmod 2^6\quad \triangleright\ \text{in full in a sparse block} \cr
 /// 4 & \quad w \gets \lfloor p / 64 \rfloor;\ x \gets W[ w ] \text{ from }
 ///     \text{the bit } p \bmod 64 \cr
 /// 5 & \quad \textbf{while}\ \mathrm{popcount}( x ) \le t\ \textbf{do}
 ///     \ t \gets t - \mathrm{popcount}( x );\ w \gets w + 1;\ x \gets
 ///     W[ w ] \cr
 /// 6 & \quad \textbf{return}\ 64 w + \mathrm{selectInWord}( x , t )
 /// \end{array}}
 /// \f]
 /// \pre \f$ 1 \le k \le \f$ `ones()` and `selects( true )`
 /// \post the bit there is 1
 ADS_LEVEL_TAG [[nodiscard]] std::size_t select1( std::size_t k ) const;

 /// the place of the \f$ k \f$-th 0, by the select of `select1()` above on
 /// the complemented words
 /// \pre \f$ 1 \le k \le \f$ `zeros()` and `selects( false )`
 /// \post the bit there is 0
 ADS_LEVEL_TAG [[nodiscard]] std::size_t select0( std::size_t k ) const;

 /// the bits of the directory, beyond those of the vector
 [[nodiscard]] std::size_t directoryBits( void ) const;

/*----------------------------- THE PERSISTENCE ----------------------------*/

 /// the name of the structure in a file [see `Persistence.h`]
 static constexpr std::string_view persistName = "SelectDirectory";

 /// the members written to, or read from, the archive \f$ a \f$ [see
 /// `Persistence.h`]: the bits and the selects asked, the directory built
 /// again when they are read
 template< class A >
 void persist( A & a );

 /// whether the bits meet their invariant [see `BitVector.h`], the
 /// directory being built from them, the audit of a file not trusted [see
 /// `persistAudit()` of `Persistence.h`]
 [[nodiscard]] bool persistAudit( void ) const;

/*------------------------- THE STANDARD INTERFACE -------------------------*/

 /// the type of an item
 using value_type = bool;
 /// the type of a size
 using size_type = std::size_t;
 /// the type of the distance of two places
 using difference_type = std::ptrdiff_t;
 /// an item, returned by value
 using reference = bool;
 /// an item, returned by value
 using const_reference = bool;
 /// the constant iterator, random access
 using const_iterator = SubscriptIterator< SelectDirectory , bool >;
 /// the same as `const_iterator`
 using iterator = const_iterator;

 /// the iterator on the first bit
 [[nodiscard]] const_iterator begin( void ) const {
  return( const_iterator( this , 0 ) );
  }
 /// the iterator past the last bit
 [[nodiscard]] const_iterator end( void ) const {
  return( const_iterator( this , size() ) );
  }

/*--------------------------------------------------------------------------*/
 private:
 static constexpr int kBlockLog = 10;      ///< log of the bits b of a block
 static constexpr int kGroupLog = 6;       ///< log of the bits b of a group
 static constexpr int kSpanLog = 16;       ///< log of the span of 16 bits
 static constexpr std::size_t kEntry = 5;  ///< the words of an entry
 static constexpr Word kFlag = Word( 1 ) << 63;  ///< a sparse block or group

 /// the directory of the bits b: an entry of kEntry words per block, the
 /// places of the groups of the sparse blocks, and those of the bits b of
 /// the sparse groups
 struct Inventory
 {
  std::vector< Word > entry;  ///< the place of a block and 16 offsets
  std::vector< Word > group;  ///< 16 places per sparse block
  std::vector< Word > exact;  ///< 64 places per sparse group
  };

 /// the 1s and the inventories of the selects asked, in one pass on the
 /// words
 void build( void );

 /// the inventory of the bits b from g, the places of the first bit b of
 /// each group and one past the last bit b, total bits b
 void layout( bool b , const std::vector< std::size_t > & g ,
	      std::size_t total );

 /// the place of the bit b of rank r, from 0
 template< bool B >
 [[nodiscard]] std::size_t select( std::size_t r ) const;

 BitVector f_b;
 std::size_t f_ones = 0;
 bool f_has[ 2 ] = { false , false };  ///< the selects asked
 Inventory f_inv[ 2 ];                ///< of the 0s and of the 1s

 };  // end( class SelectDirectory )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*-------------------------- IMPLEMENTATION --------------------------------*/
/*--------------------------------------------------------------------------*/

#include "ADS/succinct/impl/SelectDirectory.tpp"

/*--------------------------------------------------------------------------*/

#endif /* SelectDirectory.h included */

/*--------------------------------------------------------------------------*/
/*----------------------- End File SelectDirectory.h -----------------------*/
/*--------------------------------------------------------------------------*/
