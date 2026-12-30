/*--------------------------------------------------------------------------*/
/*--------------------- File ObservedFlatHashTable.tpp ---------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The hash table of FlatHashTable.h that tells its changes through a
 * subject policy [see Modification.h], on the table with no observers,
 * whose operations it calls. Modification.h includes this file at its end,
 * since the table needs the subjects while they need the table with no
 * observers.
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

#ifndef __ADS_ObservedFlatHashTable
 #define __ADS_ObservedFlatHashTable
/* self-identification: #endif constant */

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------- CLASS FlatHashTable WITH OBSERVERS -------------------*/
/*--------------------------------------------------------------------------*/

/// the hash table that tells its changes through `Policy`, on the table
/// with no observers, whose code its operations call: `Inserted( k , k ,
/// v )` by `insert()` and `try_emplace()` of a new key, `Assigned( k , a ,
/// b )` by `insert()` of a key that is there, `Erased( k , k , v )` by
/// `remove()` and `erase()`, `Cleared` by `clear()` and `Rebuilt` by
/// `swap()` (and by the rule of `mod::SubjectMember` for an assignment and
/// the source of a move), each after its change, `prepare()` of the
/// observers before it (after the value is built, for `try_emplace()`); a
/// value is changed through `insert()` alone, `find()` and `forEach()`
/// giving constant values, so that no change goes untold. The table with
/// no observers is a protected base, so that its operations cannot be
/// called on the table that tells its changes
template< class K , class V , class H , class Eq , class A , class Policy >
class FlatHashTable
    : protected FlatHashTable< K , V , H , Eq , A , NoObservers > ,
      public mod::Observed< FlatHashTable< K , V , H , Eq , A , Policy > >
{
 /// the table with no observers
 using Base = FlatHashTable< K , V , H , Eq , A , NoObservers >;

/*--------------------------------------------------------------------------*/
 public:
 /// a key inserted, with its value (the key its handle)
 using Inserted = mod::Inserted< K , K , V >;
 /// a key erased, with its value
 using Erased = mod::Erased< K , K , V >;
 /// the value of a key changed
 using Assigned = mod::Assigned< K , V >;
 /// the events
 using modifications =
   mod::list< Inserted , Erased , Assigned , mod::Cleared , mod::Rebuilt >;
 /// the subject
 using Subject =
   typename Policy::template bind< modifications , FlatHashTable >;

 using typename Base::Key;
 using typename Base::Value;
 using typename Base::value_type;
 using typename Base::key_type;
 using typename Base::mapped_type;
 using typename Base::size_type;
 using typename Base::difference_type;
 using typename Base::reference;
 using typename Base::const_reference;
 using typename Base::const_iterator;
 using typename Base::iterator;
 using typename Base::allocator_type;

 /// the empty table, room for \f$ n \f$ pairs, with no observer
 explicit FlatHashTable( std::size_t n = 0 , H h = H() , Eq eq = Eq() )
     : Base( n , std::move( h ) , std::move( eq ) ) { }

 /// the empty table, its memory from `alloc`, with no observer
 FlatHashTable( std::size_t n , H h , Eq eq , const A & alloc )
     : Base( n , std::move( h ) , std::move( eq ) , alloc ) { }

 /// the empty table, its memory from `alloc`, with no observer
 explicit FlatHashTable( const A & alloc ) : Base( alloc ) { }

 /// the empty table with the static observers `o...`
 template< class... O >
  requires( ( sizeof...( O ) > 0 ) &&
	    ( ! std::is_convertible_v< O & , std::size_t > && ... ) &&
	    ( ! std::is_convertible_v< O & , const A & > && ... ) &&
	    ( ! std::is_base_of_v< Base , std::remove_cv_t< O > > && ... ) )
 explicit FlatHashTable( O &... o ) : Base() , f_sub( o... ) { }

 /// the empty table, room for \f$ n \f$ pairs, its memory from `alloc`,
 /// with the static observers `o...`
 template< class... O >
  requires( sizeof...( O ) > 0 )
 FlatHashTable( std::size_t n , H h , Eq eq , const A & alloc , O &... o )
     : Base( n , std::move( h ) , std::move( eq ) , alloc ) , f_sub( o... ) { }

 /// a copy of the pairs of o, its memory from `alloc`, with no observer
 FlatHashTable( const FlatHashTable & o , const A & alloc )
     : Base( o , alloc ) { }

 /// the pairs of o, its memory from `alloc`, with no observer; those of o
 /// told `Rebuilt` if it may have been emptied
 FlatHashTable( FlatHashTable && o , const A & alloc )
     : Base( std::move( o ) , alloc ) {
  o.tellRebuilt();
  }

 // the copies, the moves and the assignments: those of the table with no
 // observers, then the rule of mod::SubjectMember

/*--------------------------------------------------------------------------*/

 using Base::lookup;
 using Base::contains;
 using Base::size;
 using Base::empty;
 using Base::capacity;
 using Base::load;
 using Base::deleted;
 using Base::reserve;
 using Base::get_allocator;
 using Base::begin;
 using Base::end;
 using Base::cbegin;
 using Base::cend;
 using Base::max_size;
 using Base::count;
 using Base::bucket_count;
 using Base::load_factor;
 using Base::max_load_factor;
 using Base::rehash;
 using Base::TRANSPARENT;

 /// the value of \f$ k \f$, constant, or nullptr
 [[nodiscard]] const V * find( const K & k ) const {
  return( Base::find( k ) );
  }

 /// the value of \f$ q \f$, a key of another type, constant, or nullptr
 /// (since 0.2.0)
 template< class Q >
  requires( TRANSPARENT )
 [[nodiscard]] const V * find( const Q & q ) const {
  return( Base::find( q ) );
  }

 /// as `insert( k , v )`, the value built from \f$ v \f$ of any type: the
 /// value, constant, and true if \f$ k \f$ is new (since 0.2.0)
 template< class M >
 std::pair< const V * , bool > insert_or_assign( const K & k , M && v ) {
  const V w( std::forward< M >( v ) );
  const bool fresh = insert( k , w );
  return( std::pair< const V * , bool >( Base::find( k ) , fresh ) );
  }

 /// the pair built from `a` inserted if its key is not there, as
 /// `try_emplace()`: `Inserted` (since 0.2.0)
 template< class... Args >
 std::pair< V * , bool > emplace( Args &&... a ) {
  std::pair< K , V > kv( std::forward< Args >( a )... );
  return( try_emplace( std::move( kv.first ) , std::move( kv.second ) ) );
  }

 /// removes \f$ k \f$ as `remove( k )`: 1 if it was there, 0 otherwise
 /// (since 0.2.0)
 size_type erase( const K & k ) { return( remove( k ) ? 1 : 0 ); }

 /// \f$ f( k , v ) \f$ for each pair, with a constant value
 template< class F >
 void forEach( F && f ) const {
  Base::forEach( std::forward< F >( f ) );
  }

 /// inserts \f$ ( k , v ) \f$, or gives \f$ k \f$ the value \f$ v \f$
 /// if it is there, and tells whether \f$ k \f$ is new: `Inserted` or
 /// `Assigned` after the change
 ADS_FLAT_INLINE bool insert( const K & k , const V & v ) {
  if constexpr( Subject::template listened< Inserted > ||
		Subject::template listened< Assigned > )
   if( f_sub.template live< Inserted >() || f_sub.template live< Assigned >() )
     [[unlikely]]
    return( insertTold( k , v ) );
  return( Base::insert( k , v ) );
  }

 /// `insert()` that moves the key and the value when nobody listens
 ADS_FLAT_INLINE bool insert( K && k , V && v ) {
  if constexpr( Subject::template listened< Inserted > ||
		Subject::template listened< Assigned > )
   if( f_sub.template live< Inserted >() || f_sub.template live< Assigned >() )
     [[unlikely]]
    return( insertTold( k , v ) );
  return( Base::insert( std::move( k ) , std::move( v ) ) );
  }

 /// the value of \f$ k \f$ built from `a...` if \f$ k \f$ is not there,
 /// and whether it was built: `Inserted` with the value built
 template< class... Args >
 ADS_FLAT_INLINE std::pair< V * , bool > try_emplace( const K & k ,
						     Args &&... a ) {
  if constexpr( Subject::template listened< Inserted > )
   if( f_sub.template live< Inserted >() ) [[unlikely]]
    return(
      emplaceTold( k ,
		   Base::try_emplace( k , std::forward< Args >( a )... ) ) );
  return( Base::try_emplace( k , std::forward< Args >( a )... ) );
  }

 /// `try_emplace()` that moves the key when nobody listens
 template< class... Args >
 ADS_FLAT_INLINE std::pair< V * , bool > try_emplace( K && k , Args &&... a ) {
  if constexpr( Subject::template listened< Inserted > )
   if( f_sub.template live< Inserted >() ) [[unlikely]] {
    const K c = k;
    return( emplaceTold(
      c ,
      Base::try_emplace( std::move( k ) , std::forward< Args >( a )... ) ) );
    }
  return( Base::try_emplace( std::move( k ) , std::forward< Args >( a )... ) );
  }

 /// removes \f$ k \f$, if there, and tells whether it was: `Erased` with
 /// its value after the removal
 ADS_FLAT_INLINE bool remove( const K & k ) {
  if constexpr( Subject::template listened< Erased > )
   if( f_sub.template live< Erased >() ) [[unlikely]]
    return( removeTold( k ) );
  return( Base::remove( k ) );
  }

 /// removes the pair at `it`, and gives the next one: `Erased`
 ADS_FLAT_INLINE const_iterator erase( const_iterator it ) {
  if constexpr( Subject::template listened< Erased > )
   if( f_sub.template live< Erased >() ) [[unlikely]] {
    const Erased e{ ( *it ).first , ( *it ).first , ( *it ).second };
    f_sub.prepare( e );
    const_iterator r = Base::erase( it );
    f_sub.emit( e );
    f_sub.audit( *this );
    return( r );
    }
  return( Base::erase( it ) );
  }

 /// empties the table: `Cleared`
 void clear( void ) {
  Base::clear();
  if constexpr( Subject::template listened< mod::Cleared > )
   if( f_sub.template live< mod::Cleared >() )
    f_sub.emit( mod::Cleared{} );
  }

 /// exchanges the pairs with o: `Rebuilt` to the observers of both
 void swap( FlatHashTable & o ) noexcept( detail::swapNoexcept< A > ) {
  Base::swap( o );
  tellRebuilt();
  o.tellRebuilt();
  }

/*--------------------------------------------------------------------------*/
 private:
 friend class mod::Observed< FlatHashTable >;

 /// `insert()` with someone listening
 bool insertTold( const K & k , const V & v ) {
  if( V * s = Base::find( k ) ) {  // an assignment, in place
   const Assigned e{ k , *s , v };
   f_sub.prepare( e );
   *s = v;
   f_sub.emit( e , [ & ]() noexcept { *s = e.from; } );
   f_sub.audit( *this );
   return( false );
   }
  const Inserted e{ k , k , v };
  f_sub.prepare( e );
  Base::insert( k , v );
  f_sub.emit( e , [ & ]() noexcept { Base::remove( e.h ); } );
  f_sub.audit( *this );
  return( true );
  }

 /// `try_emplace()` of \f$ k \f$ with someone listening, \f$ r \f$ what
 /// the table with no observers gave: a refusal undoes the insertion
 std::pair< V * , bool > emplaceTold( const K & k ,
				      std::pair< V * , bool > r ) {
  if( ! r.second )
   return( r );
  const Inserted e{ k , k , *r.first };
  try {
   f_sub.prepare( e );
   }
  catch( ... ) {
   Base::remove( k );
   throw;
   }
  f_sub.emit( e , [ & ]() noexcept { Base::remove( e.h ); } );
  f_sub.audit( *this );
  return( r );
  }

 /// `remove()` with someone listening
 bool removeTold( const K & k ) {
  const V * s = Base::find( k );
  if( s == nullptr )
   return( false );
  const Erased e{ k , k , *s };
  f_sub.prepare( e );
  Base::remove( k );
  f_sub.emit( e );
  f_sub.audit( *this );
  return( true );
  }

 /// `Rebuilt` to the observers that want it
 void tellRebuilt( void ) noexcept {
  if constexpr( Subject::template listened< mod::Rebuilt > )
   if( f_sub.template live< mod::Rebuilt >() )
    f_sub.emit( mod::Rebuilt{} );
  }

 ADS_NO_UNIQUE_ADDRESS
 mod::SubjectMember< Policy , modifications , FlatHashTable >
   f_sub;  ///< the observers

 };  // end( class FlatHashTable )

/*--------------------------------------------------------------------------*/

}  // end( namespace ADS )

#endif /* ObservedFlatHashTable.tpp included */

/*--------------------------------------------------------------------------*/
/*-------------------- End File ObservedFlatHashTable.tpp ------------------*/
/*--------------------------------------------------------------------------*/
