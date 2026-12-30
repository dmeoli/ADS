/*--------------------------------------------------------------------------*/
/*------------------------- File Modification.tpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The operations of the subjects [see Modification.h], the coalescing of
 * the batches and the rollback of UndoLog, with their contracts.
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

#include <optional>

namespace ADS::mod
{

/// \cond
namespace detail
{

/*--------------------------------------------------------------------------*/
/*------------------------------- THE KINDS --------------------------------*/
/*--------------------------------------------------------------------------*/

template< class L , class F >
void visitKind( std::size_t k , F && f )
{
 [ & ]< class... E >( list< E... > * ) {
  std::size_t i = 0;
  ( ( ( i++ == k ) ? ( f.template operator()< E >() , void() ) : void() ) ,
    ... );
  }( static_cast< L * >( nullptr ) );
 }

template< class L , class Var >
void byRole( std::span< const Var > C , std::vector< Var > & out , bool up )
{
 // 0 an erasure, 1 a change, 2 an insertion, 3 a global event (a boundary);
 // a run also ends before an event that does not commute with one in it
 auto rank = []( const Var & x ) {
  return( std::visit(
    []( const auto & e ) {
     constexpr Role r = role_of< std::decay_t< decltype( e ) > >;
     return( ( r == Role::Erase ) || ( r == Role::BulkErase )     ? 0
	      : ( r == Role::Change )                              ? 1
	      : ( r == Role::Insert ) || ( r == Role::BulkInsert ) ? 2
								   : 3 );
     } ,
    x ) );
  };
 out.clear();
 out.reserve( C.size() );
 std::size_t i = 0;
 while( i < C.size() ) {
  if( rank( C[ i ] ) == 3 ) {
   out.push_back( C[ i++ ] );
   continue;
   }
  std::size_t j = i;
  std::uint64_t kinds = 0;  // the kinds of the run
  while( ( j < C.size() ) && ( rank( C[ j ] ) != 3 ) &&
	 ( ( noncommuting< L >[ C[ j ].index() ] & kinds ) == 0 ) )
   kinds |= std::uint64_t( 1 ) << C[ j++ ].index();
  for( int q = 0 ; q < 3 ; ++q ) {
   const int r = up ? 2 - q : q;
   for( std::size_t k = i ; k < j ; ++k )
    if( rank( C[ k ] ) == r )
     out.push_back( C[ k ] );
   }
  i = j;
  }
 }

template< class A , class O , class E , class Var >
void giveRun( O & o , std::span< const Var > R , bool & leave )
{
 if constexpr( calls_span< A , O , E > ) {
  std::vector< E > v;
  v.reserve( R.size() );
  for( const auto & x : R )
   v.push_back( std::get< E >( x ) );
  A::many( o , std::span< const E >( v ) );
  }
 else
  for( const auto & x : R ) {
   if constexpr( calls_keep< A , O , E > ) {
    if( A::one( o , std::get< E >( x ) ) == Keep::Detach )
     leave = true;
    }
   else
    A::one( o , std::get< E >( x ) );
   }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------- CLASS Slots ------------------------------*/
/*--------------------------------------------------------------------------*/

template< class L , class Obs >
template< class A , class D >
int Slots< L , Obs >::attach( D & o )
{
 check< A , D , L >();
 checkTiming< Obs , D >();
 Slot s;
 s.o = &o;
 s.mask = kinds_of< A , D , L >::value;
 if constexpr( calls_mask< A , D > )
  s.mask &= A::mask( o );
 [ & ]< std::size_t... I >( std::index_sequence< I... > ) {
  ( fill< A , D , I >( s ) , ... );
  }( std::make_index_sequence< K >() );
 if constexpr( calls_span< A , D , Var > )
  s.all = []( void * p , std::span< const Var > C ) {
   A::many( *static_cast< D * >( p ) , C );
   };
 if constexpr( calls_group< A , D > ) {
  s.begin = []( void * p , const Group & g ) {
   A::begin( *static_cast< D * >( p ) , g );
   };
  s.end = []( void * p ) { A::end( *static_cast< D * >( p ) ); };
  }
 s.byRole = erasing_first< D >;
 if constexpr( calls_policy< A , D > ) {
  s.early = []( void * p , std::size_t k , const Group & g ) -> bool {
   return( A::early( *static_cast< D * >( p ) , k , g ) );
   };
  s.rebuilt = []( void * p ) { A::rebuilt( *static_cast< D * >( p ) ); };
  }
 if constexpr( ! std::is_void_v< Obs > ) {
  if constexpr( calls_audit< A , D , Obs > )
   s.audit = []( const void * p , const void * x ) -> bool {
    return( A::audit( *static_cast< const D * >( p ) ,
		       *static_cast< const Obs * >( x ) ) );
    };
  }
 // the number of a detached observer, again, else a new slot; the free
 // list can take every slot, so that prune() allocates nothing
 const bool fresh = f_free.empty();
 const std::uint32_t id = fresh ? std::uint32_t( f_s.size() ) : f_free.back();
 if( fresh && ( f_free.capacity() <= f_s.size() ) )
  f_free.reserve( 2 * f_s.size() + 1 );
 f_on.push_back( id );
 if( fresh )
  try {
   f_s.push_back( s );
   }
  catch( ... ) {
   f_on.pop_back();
   throw;
   }
 else {
  f_free.pop_back();
  f_s[ id ] = s;
  }
 f_mask |= s.mask;
 return( int( id ) );
 }

template< class L , class Obs >
template< class A , class D , std::size_t I >
void Slots< L , Obs >::fill( Slot & s )
{
 using E = std::variant_alternative_t< I , Var >;
 if constexpr( calls< A , D , E > ) {
  s.one[ I ] = []( void * p , const void * e ,
		   std::exception_ptr & f ) noexcept -> Told {
   D & d = *static_cast< D * >( p );
   const E & x = *static_cast< const E * >( e );
   try {
    if constexpr( calls_keep< A , D , E > )
     return( A::one( d , x ) == Keep::Detach ? Told::Detach : Told::Yes );
    else {
     A::one( d , x );
     return( Told::Yes );
     }
    }
   catch( ... ) {
    if( ! f )
     f = std::current_exception();
    return( Told::Threw );
    }
   };
  s.run[ I ] = []( void * p , std::span< const Var > R , bool & leave ) {
   giveRun< A , D , E >( *static_cast< D * >( p ) , R , leave );
   };
  }
 if constexpr( calls_prepare< A , D , E > )
  s.prep[ I ] = []( const void * p , const void * e ) -> bool {
   return( A::prepare( *static_cast< const D * >( p ) ,
			*static_cast< const E * >( e ) ) );
   };
 }

template< class L , class Obs >
void Slots< L , Obs >::detach( int id , bool now )
{
 f_s[ std::size_t( id ) ].o = nullptr;
 f_gone = true;
 if( now )
  prune();
 }

template< class L , class Obs >
void Slots< L , Obs >::remask( void )
{
 f_mask = 0;
 for( const auto i : f_on )
  f_mask |= f_s[ i ].mask;
 }

template< class L , class Obs >
void Slots< L , Obs >::prune( void )
{
 std::size_t w = 0;
 for( const auto i : f_on ) {
  Slot & s = f_s[ i ];
  if( s.o != nullptr )
   f_on[ w++ ] = i;
  else if( s.as > 0 ) {
   // gone under a guard: parked, not given to another observer, which
   // the release of the guard would reach, until the last guard ends
   --f_kept;
   s.mask = s.held = 0;
   s.parked = true;
   }
  else {
   s = Slot();
   f_free.push_back( i );
   }
  }
 f_on.resize( w );
 f_gone = false;
 remask();
 }

template< class L , class Obs >
template< class E , bool T >
void Slots< L , Obs >::deliver( const E & e , Trail & t )
{
 // the observers attached when it starts, by position, the slot read
 // again after the call (an observer may attach another one, against the
 // precondition of the subject), those gone freed by the subject later
 constexpr std::size_t k = index_v< E , L >;
 const std::size_t n = f_on.size();
 for( std::size_t p = 0 ; p < n ; ++p ) {
  const std::uint32_t id = f_on[ p ];
  Slot & s = f_s[ id ];
  if( ( s.o == nullptr ) || ( ( ( s.mask >> k ) & 1u ) == 0 ) )
   continue;
  if constexpr( ADS_CONTRACTS >= 3 ) {
   ++s.counts.events;
   if constexpr( std::is_same_v< E , Rebuilt > )
    ++s.counts.rebuilds;
   }
  if constexpr( T )
   t.dy = p;
  const Told r = s.one[ k ]( s.o , &e , f_fault );
  if( r != Told::Yes ) [[unlikely]] {
   if( r == Told::Detach ) {
    f_s[ id ].o = nullptr;
    f_gone = t.gone = true;
    }
   else if constexpr( T )  // the strong guarantee: it goes on at once
    std::rethrow_exception( std::exchange( f_fault , nullptr ) );
   else {
    f_s[ id ].missed = true;  // the next observers are told all the same
    t.failed = true;
    }
   }
  }
 if constexpr( T )
  t.dy = n;
 }

template< class L , class Obs >
template< class E , class Inv >
void Slots< L , Obs >::undo( [[maybe_unused]] const Inv & inv ,
			    const Trail & t ) noexcept
{
 // one told that has no on() for the inverse, or an event with no inverse
 // in the list, is marked as missed, and gets Rebuilt [see heal()]
 constexpr std::size_t k = index_v< E , L >;
 constexpr std::size_t j = index_v< Inv , L >;
 for( std::size_t p = std::min( t.dy , f_on.size() ) ; p-- > 0 ; ) {
  const std::uint32_t id = f_on[ p ];
  Slot & s = f_s[ id ];
  if( ( s.o == nullptr ) || ( ( ( s.mask >> k ) & 1u ) == 0 ) )
   continue;
  if constexpr( j < K )
   if( s.one[ j ] != nullptr ) {
    std::exception_ptr x;  // the first exception wins
    const Told r = s.one[ j ]( s.o , &inv , x );
    if( r == Told::Detach ) {
     f_s[ id ].o = nullptr;  // honored after the rollback
     f_gone = true;
     }
    else if( r == Told::Threw )
     f_s[ id ].missed = true;
    continue;
    }
  s.missed = true;
  }
 // those gone at the event, before the one that threw, and at the
 // inverse are freed by the subject after the rollback
 }

template< class L , class Obs >
template< class E >
bool Slots< L , Obs >::prepare( const E & e ) const
{
 constexpr std::size_t k = index_v< E , L >;
 for( const auto i : f_on ) {
  const Slot & s = f_s[ i ];
  if( s.o && ( ( s.mask >> k ) & 1u ) && s.prep[ k ] &&
      ! s.prep[ k ]( s.o , &e ) )
   return( false );
  }
 return( true );
 }

template< class L , class Obs >
template< class S >
bool Slots< L , Obs >::audit( [[maybe_unused]] const S & x ) const
{
 if constexpr( std::is_same_v< S , Obs > ) {
  for( const auto i : f_on ) {
   const Slot & s = f_s[ i ];
   if( s.o && ( s.as == 0 ) && ! s.missed && s.audit && ! s.audit( s.o , &x ) )
    return( false );  // one kept from hearing, or missed, is behind
   }
  }
 return( true );
 }

template< class L , class Obs >
void Slots< L , Obs >::inhibit( int id , bool on )
{
 Slot & s = f_s[ std::size_t( id ) ];
 if( s.parked ) {  // the guard of an observer gone, the slot freed last
  ADS_PRE( ! on && ( s.as > 0 ) );
  if( --s.as == 0 ) {
   s = Slot();
   f_free.push_back( std::uint32_t( id ) );
   }
  return;
  }
 if( on ) {
  if( s.as++ == 0 ) {
   s.held = s.mask;
   s.mask = 0;
   ++f_kept;
   }
  }
 else {
  ADS_PRE( s.as > 0 );
  if( --s.as == 0 ) {
   s.mask = s.held;
   --f_kept;
   }
  }
 remask();
 }

template< class L , class Obs >
bool Slots< L , Obs >::groupSlot( std::uint32_t id , std::uint64_t m ,
				 std::span< const Var > C0 ,
				 std::vector< Var > & ord ,
				 std::uint64_t kinds ,
				 const Group & g , std::vector< Var > & tmp )
{
 // the functions of the slot and its observer copied, since a call may
 // attach an observer and move the slots; the slot itself read again
 const Slot & s = f_s[ id ];
 void * const o = s.o;
 std::span< const Var > C = C0;
 if( s.byRole ) {
  if( ord.empty() )
   byRole< L >( C0 , ord );
  C = std::span< const Var >( ord );
  }
 if( ( o == nullptr ) || ( ( m & kinds ) == 0 ) )
  return( false );
 if constexpr( ADS_CONTRACTS >= 3 )
  ++f_s[ id ].counts.groups;
 const auto begin = s.begin;
 const auto end = s.end;
 const auto all = s.all;
 const auto run = s.run;
 const auto rebuilt = s.rebuilt;
 if( s.early && s.early( o , eventsFor( C , m , ( kinds & ~m ) == 0 ) , g ) ) {
  if constexpr( ADS_CONTRACTS >= 3 )
   ++f_s[ id ].counts.rebuilds;  // Rebuilt instead of the events
  bool ends = true;
  if( begin )
   ends = beginGroup( o , end , [ & ]( void ) { begin( o , g ); } );
  {
   const EndOnThrow closing( ends ? end : nullptr , o );
   rebuilt( o );
   closing.dismiss();
   }
  if( end && ends )
   end( o );
  return( false );
  }
 bool ends = true;
 if( begin )
  ends = beginGroup( o , end , [ & ]( void ) { begin( o , g ); } );
 bool leave = false;
 // group_end() also when an on() throws, outside a channel
 const EndOnThrow closing( ends ? end : nullptr , o );
 if( all ) {
  if( ( kinds & ~m ) == 0 )
   all( o , C );
  else {
   tmp.clear();
   for( const auto & e : C )
    if( ( m >> e.index() ) & 1u )
     tmp.push_back( e );
   all( o , std::span< const Var >( tmp ) );
   }
  }
 else {
  std::size_t a = 0;
  try {
   while( a < C.size() ) {
    const std::size_t k = C[ a ].index();
    std::size_t b = a + 1;
    while( ( b < C.size() ) && ( C[ b ].index() == k ) )
     ++b;
    if( ( ( m >> k ) & 1u ) && run[ k ] )
     run[ k ]( o , C.subspan( a , b - a ) , leave );
    a = b;
    }
   }
  catch( ... ) {
   if( leave ) {  // it asked to leave before it threw: it is gone
    f_s[ id ].o = nullptr;
    f_gone = true;
    }
   throw;
   }
  }
 closing.dismiss();
 if( end && ends )
  end( o );
 if( leave ) {
  f_s[ id ].o = nullptr;
  f_gone = true;
  }
 return( leave );
 }

template< class L , class Obs >
void Slots< L , Obs >::deliverGroup( std::span< const Var > C0 ,
				    std::uint64_t kinds , const Group & g ,
				    std::vector< Var > & tmp ,
				    std::vector< Var > & ord , Trail & t )
{
 ord.clear();                        // the erasures first, made once if asked
 const std::size_t n = f_on.size();  // those attached when it starts
 for( std::size_t p = 0 ; p < n ; ++p ) {
  const std::uint32_t id = f_on[ p ];
  try {
   if( groupSlot( id , f_s[ id ].mask , C0 , ord , kinds , g , tmp ) )
    t.gone = true;
   }
  catch( ... ) {
   // the next observers are told all the same; one that left is gone
   if( f_s[ id ].o == nullptr )
    t.gone = true;
   else
    f_s[ id ].missed = true;
   noteFault( f_fault , t );
   }
  }
 }

template< class L , class Obs >
void Slots< L , Obs >::deliverGroupTo( int id , std::span< const Var > C ,
				      std::uint64_t kinds , const Group & g ,
				      std::vector< Var > & tmp , Trail & t )
{
 std::vector< Var > ord;
 try {
  // if it left, its guards give back a mask that nobody reads
  if( groupSlot( std::uint32_t( id ) , wantedOf( id ) , C , ord , kinds , g ,
		 tmp ) )
   t.gone = true;
  }
 catch( ... ) {
  if( f_s[ std::size_t( id ) ].o == nullptr )
   t.gone = true;  // it left before it threw
  else
   f_s[ std::size_t( id ) ].missed = true;
  noteFault( f_fault , t );
  }
 }

template< class L , class Obs >
bool Slots< L , Obs >::heal( void ) noexcept
{
 bool gone = false;
 if constexpr( contains_v< Rebuilt , L > ) {
  constexpr std::size_t k = index_v< Rebuilt , L >;
  const std::size_t n = f_on.size();
  for( std::size_t p = 0 ; p < n ; ++p ) {
   const std::uint32_t id = f_on[ p ];
   Slot & s = f_s[ id ];
   if( ! s.missed || ( s.o == nullptr ) || ( ( ( s.mask >> k ) & 1u ) == 0 ) )
    continue;  // one kept from hearing stays missed
   if constexpr( ADS_CONTRACTS >= 3 ) {
    ++s.counts.events;
    ++s.counts.rebuilds;
    }
   const Rebuilt e;
   std::exception_ptr x;
   const Told r = s.one[ k ]( s.o , &e , x );
   Slot & z = f_s[ id ];  // read again: a call may move the slots
   if( r == Told::Detach ) {
    z.o = nullptr;
    gone = f_gone = true;
    }
   z.missed = ( r == Told::Threw );  // if it throws again, still missed
   }
  }
 return( gone );
 }

/// the effects of the event \f$ e \f$ [see `mod::effects()`]
template< class E >
unsigned effectsOf( const E & e )
{
 return( mod::effects( e ) );
 }

/// the union of the effects of the events \f$ C \f$ and their counts per
/// effect, in \f$ g \f$: one visit per run of events of one kind, and
/// the four counts of an event added at once, as fields of 16 bits of one
/// word, which goes to the counts every \f$ 2^{16} - 1 \f$ events
template< class Var >
void summarize( std::span< const Var > C , Group & g )
{
 // the fields of the effects of each mask of four effects
 static constexpr auto spread = [] {
  std::array< std::uint64_t , 16 > w{};
  for( unsigned f = 0 ; f < 16 ; ++f )
   for( unsigned b = 0 ; b < 4 ; ++b )
    if( ( f >> b ) & 1u )
     w[ f ] |= std::uint64_t( 1 ) << ( 16 * b );
  return( w );
  }();
 g.effects = 0;
 g.byEffect = {};
 std::uint64_t acc = 0;
 const auto out = [ & ]( void ) {
  for( unsigned b = 0 ; b < 4 ; ++b )
   g.byEffect[ b ] += std::size_t( ( acc >> ( 16 * b ) ) & 0xFFFFu );
  acc = 0;
  };
 std::size_t i = 0;
 while( i < C.size() ) {
  const std::size_t stop = std::min( C.size() , i + 0xFFFFu );
  while( i < stop )
   std::visit(
     [ & ]( const auto & first ) {
      using E = std::decay_t< decltype( first ) >;
      const std::size_t k = C[ i ].index();
      do {
       const unsigned f = effectsOf( *std::get_if< E >( &C[ i ] ) );
       g.effects |= f;
       acc += spread[ f & 15u ];
       } while( ( ++i < stop ) && ( C[ i ].index() == k ) );
      } ,
     C[ i ] );
  out();
  }
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- CLASS BlockSlots ----------------------------*/
/*--------------------------------------------------------------------------*/

template< class L , class Obs >
void BlockSlots< L , Obs >::deliverGroup( std::span< const variant_t< L > > C ,
					 const Group & g , Trail & t )
{
 // the runs of the events of one block, each to the slots of that block
 std::size_t i = 0;
 while( i < C.size() ) {
  const auto key = blockOf( C[ i ] );
  std::size_t j = i + 1;
  while( ( j < C.size() ) && ( blockOf( C[ j ] ) == key ) )
   ++j;
  if( key.first == Tags::size ) {  // the structure itself
   if constexpr( contains_v< Rebuilt , L > )
    for( std::size_t k = i ; k < j ; ++k )
     if( std::holds_alternative< Rebuilt >( C[ k ] ) ) {
      rebuilt( t );  // every block may have changed
      break;
      }
   }
  else
   visitKind< Tags >( key.first , [ & ]< class T >() {
    auto & tab = std::get< index_v< T , Tags > >( f_t );
    const auto it = tab.find( key.second );
    if( it == tab.end() )
     return;
    using V = variant_t< BL< T > >;
    std::vector< V > X;
    X.reserve( j - i );
    std::uint64_t kinds = 0;
    for( std::size_t k = i ; k < j ; ++k )
     std::visit(
       [ & ]( const auto & e ) {
	using E = std::decay_t< decltype( e ) >;
	if constexpr( inner_v< E > )
	 if constexpr( std::is_same_v< typename E::tag , T > ) {
	  X.emplace_back( e.e );
	  kinds |= std::uint64_t( 1 ) << X.back().index();
	  }
        } ,
       C[ k ] );
    Group h = g;  // the versions of the batch, the effects of the block
    h.size = X.size();
    summarize( std::span< const V >( X ) , h );
    std::vector< V > tmp , ord;
    it->second.deliverGroup( std::span< const V >( X ) , kinds , h , tmp ,
			     ord ,
			     t );
    } );
  i = j;
  }
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ CLASS Subject -----------------------------*/
/*--------------------------------------------------------------------------*/

template< class L , class Obs , class St , class Dy >
template< class E , class U >
void Subject< L , Obs , St , Dy >::emit( const E & e , U && undo )
{
 static_assert( contains_v< E , L > ,
		"ADS: an event that the structure does not declare" );
 ++f_built;
 if( ( f_hold | f_quiet ) != 0 ) {
  if( live< E >() )
   defer( e );  // nobody is told before the close, or the delivery ends
  return;
  }
 if( ! live< E >() )
  return;
 ++f_rev[ index_v< E , L > ];
 ++f_ver;
 Trail t , u;  // u for the observers of the blocks
 try {
  const Telling telling( *this );
  f_st.template deliver< E , true >( e , t );
  if constexpr( dynamic ) {
   f_dy.template deliver< E , true >( e , t );
   if constexpr( blocks )
    f_bl.template deliver< E , true >( e , u );
   }
  }
 catch( ... ) {
  // the structure as it was, then the inverse to those already told, in
  // reverse order, each event after its change; those told that cannot
  // hear it (none, or no on() for it) are marked as missed
  undo();
  {
   const auto inv = inverseOf( e );
   const Telling telling( *this );
   if constexpr( dynamic ) {
    if constexpr( blocks )
     f_bl.template undo< E >( e , inv , u );
    f_dy.template undo< E >( inv , t );
    }
   f_st.template undo< E >( inv , t );
   }
  heal();  // Rebuilt to those missed, on the structure as it was
  // the slots of those gone, and the changes made by the observers
  // meanwhile, which the structure keeps: the exception of the change
  // goes on
  if constexpr( dynamic )
   gone();
  if( f_hold == leftover )
   try {
    finish();
    }
   catch( ... ) {
    }
  throw;
  }
 if( ( f_hold != 0 ) | t.gone | u.gone ) [[unlikely]] {
  Trail v;
  v.gone = t.gone || u.gone;
  after( v );
  }
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::heal( void ) noexcept
{
 const Telling telling( *this );
 f_st.heal();
 if constexpr( dynamic ) {
  bool gone = f_dy.heal();
  if constexpr( blocks )
   gone = f_bl.heal() || gone;
  if( gone )
   this->gone();
  }
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::raise( void )
{
 std::exception_ptr x = f_st.fault();
 if constexpr( dynamic ) {
  if( auto y = f_dy.fault(); y && ! x )
   x = std::move( y );
  if constexpr( blocks )
   if( auto y = f_bl.fault(); y && ! x )
    x = std::move( y );
  }
 if( x )
  std::rethrow_exception( x );
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::settle( void )
{
 heal();
 if( f_hold == leftover )
  finish();  // an exception of the events collected is the first too
 raise();
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::after( const Trail & t )
{
 if( t.gone )
  gone();
 if( f_hold == leftover )
  finish();  // the outermost delivery
 if( t.failed )
  settle();
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::finish( void )
{
 f_hold = 0;
 if constexpr( dynamic )
  if( std::exchange( f_gone , false ) ) {
   f_dy.tidy();
   if constexpr( blocks )
    f_bl.tidy();
   reword();
   }
 if( ! f_buf.empty() )
  flush();
 }

/// a copy of the span \f$ s \f$ of handles that a batch keeps: in the
/// arena \f$ a \f$ when the handles are trivially copyable, in a vector
/// held by \f$ \mathit{keep} \f$ otherwise
template< class H >
std::span< const H >
ownedSpan( std::span< const H > s ,
	   std::vector< std::shared_ptr< const void > > & keep ,
	   BulkArena & a )
{
 if constexpr( std::is_trivially_copyable_v< H > &&
	       std::is_trivially_destructible_v< H > )
  return( a.copy( s ) );
 else {
  auto c = std::make_shared< const std::vector< H > >( s.begin() , s.end() );
  const std::span< const H > x( *c );
  keep.push_back( std::move( c ) );
  return( x );
  }
 }

/// the event \f$ e \f$ whose spans (of a bulk event or of a permutation,
/// also inside the event of an inner block) point to copies kept in the
/// arena \f$ a \f$ or in \f$ \mathit{keep} \f$ [see `ownedSpan()`], so
/// that the caller may reuse its arrays
template< class E >
E owned( const E & e , std::vector< std::shared_ptr< const void > > & keep ,
	 BulkArena & a )
{
 if constexpr( inner_v< E > )
  return( E{ owned( e.e , keep , a ) , e.at } );
 else if constexpr( ( role_of< E > == Role::BulkInsert ) ||
		    ( role_of< E > == Role::BulkErase ) ) {
  using H = typename decltype( e.hs )::value_type;
  return( E{ ownedSpan( std::span< const H >( e.hs ) , keep , a ) } );
  }
 else if constexpr( role_of< E > == Role::Permute ) {
  using H = typename decltype( e.old_of_new )::value_type;
  return( E{ ownedSpan( std::span< const H >( e.old_of_new ) , keep , a ) } );
  }
 else
  return( e );
 }

template< class L , class Obs , class St , class Dy >
template< class E >
void Subject< L , Obs , St , Dy >::defer( const E & e )
{
 if( f_quiet > 0 )
  return;
 f_hold |= leftover;  // sent at the close, or after the delivery
 f_buf.emplace_back( owned( e , f_keep , f_arena ) );
 if constexpr( inhibits )
  if( ( f_kept.cur != 0 ) || ! f_kept.tag.empty() ) {
   f_kept.tag.resize( f_buf.size() - 1 , 0 );
   f_kept.tag.push_back( f_kept.cur );
   }
 }

template< class L , class Obs , class St , class Dy >
template< class S >
void Subject< L , Obs , St , Dy >::close( const S & s )
{
 ADS_PRE( f_depth > 0 );
 --f_hold;
 if( --f_depth > 0 )
  return;
 if( ( f_hold & ~leftover ) != 0 )  // inside a delivery: after it
  return;
 if( f_hold == leftover )
  finish();
 audit( s );
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::discard( std::size_t m )
{
 ADS_PRE( f_depth > 0 );
 if( m < f_buf.size() )
  f_buf.erase( f_buf.begin() + std::ptrdiff_t( m ) , f_buf.end() );
 if constexpr( inhibits )
  if( m < f_kept.tag.size() )
   f_kept.tag.resize( m );
 --f_hold;
 if( --f_depth > 0 )
  return;
 if( ( f_hold & ~leftover ) != 0 )  // the events before it stay
  return;
 f_buf.clear();
 if( ! f_sending ) {
  f_keep.clear();
  f_arena.reset();
  }
 untag();
 if( f_hold == leftover )
  finish();  // the slots of the observers gone
 }

template< class L , class Obs , class St , class Dy >
template< class P >
void Subject< L , Obs , St , Dy >::discard( std::size_t m , P && drop )
{
 ADS_PRE( f_depth > 0 );
 std::size_t w = m;
 for( std::size_t i = m ; i < f_buf.size() ; ++i )
  if( ! std::visit( [ & ]( const auto & x ) -> bool { return( drop( x ) ); } ,
		    f_buf[ i ] ) ) {
   if( w != i ) {
    f_buf[ w ] = std::move( f_buf[ i ] );
    if constexpr( inhibits )
     if( i < f_kept.tag.size() )
      f_kept.tag[ w ] = f_kept.tag[ i ];
    }
   ++w;
   }
 if( w < f_buf.size() )
  f_buf.erase( f_buf.begin() + std::ptrdiff_t( w ) , f_buf.end() );
 if constexpr( inhibits )
  if( w < f_kept.tag.size() )
   f_kept.tag.resize( w );
 --f_hold;
 if( --f_depth > 0 )
  return;
 if( f_hold == leftover )  // else none, or inside a delivery: after it
  finish();                // the events of the other blocks
 }

template< class L , class Obs , class St , class Dy >
auto Subject< L , Obs , St , Dy >::net( std::span< const Event > B ) const
  -> std::vector< Event >
{
 if constexpr( blocks && requires { typename coalesce_traits< L >::primary; } )
  return( coalesceBlocks< L >( B , f_derived ) );
 else {
  std::vector< Event > C = coalesce_traits< L >::coalesce( B );
  constexpr Linearization linear = detail::linearization_of< Obs >();
  if constexpr( linear != Linearization::First ) {
   std::vector< Event > D;
   byRole< L >( std::span< const Event >( C ) , D ,
		linear == Linearization::InsertionsFirst );
   return( D );
   }
  else
   return( C );
  }
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::netInto( std::span< const Event > B )
{
 if constexpr( plain ) {
  coalescePlain< L >( B , f_net , f_run );
  // the order of the structure [see Linearization], net() has it
  constexpr Linearization linear = detail::linearization_of< Obs >();
  if constexpr( linear != Linearization::First ) {
   byRole< L >( std::span< const Event >( f_net ) , f_ord ,
		linear == Linearization::InsertionsFirst );
   f_net.swap( f_ord );
   }
  }
 else
  f_net = net( B );
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::flush( void )
{
 // the copies of the bulk handles, given back once no event refers to
 // them
 struct Hold
 {
  Subject & s;
  ~Hold() {
   if( s.f_buf.empty() ) {
    s.f_keep.clear();
    s.f_arena.reset();
    }
   }
  } hold{ *this };
 if( f_buf.empty() )
  return;
 // a round sends the events collected; those collected while it sends,
 // by observers that change the structure, are the next round
 bool failed = false;  // whether an observer threw while the others were
 do {                  // told
  Trail t;
  {
   const Telling telling( *this );
   bool kept = false;
   if constexpr( inhibits )
    kept = ! f_kept.tag.empty() || ( f_kept.cur != 0 );
   if( kept ) [[unlikely]]
    flushKept( t );
   else {
    Group g;
    netInto( std::span< const Event >( f_buf ) );
    f_buf.clear();
    struct Sending
    {
     bool & b;
     ~Sending() { b = false; }
     } sending{ f_sending };
    f_sending = true;
    send( std::span< const Event >( f_net ) , 0 , g , f_tmp , f_ord , t );
    }
   }
  failed = failed || t.failed;
  if( t.gone )
   gone();
  if( f_hold != leftover )
   break;  // nothing left, or a batch open collects them
  f_hold = 0;
  if constexpr( dynamic )
   if( std::exchange( f_gone , false ) ) {
    f_dy.tidy();
    if constexpr( blocks )
     f_bl.tidy();
    reword();
    }
  } while( ! f_buf.empty() );
 if( failed ) [[unlikely]]
  settle();
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::send( std::span< const Event > C ,
				      std::uint64_t rev , Group & g ,
				      std::vector< Event > & tmp ,
				      std::vector< Event > & ord , Trail & t )
{
 g.from = g.to = version();
 if( C.empty() )
  return;
 std::uint64_t kinds = 0;
 std::array< std::size_t , K > count{};
 for( const auto & e : C ) {
  kinds |= std::uint64_t( 1 ) << e.index();
  ++count[ e.index() ];
  }
 const std::uint64_t w = mask() & kinds;
 const std::uint64_t r = ( rev != 0 ? rev : w ) & kinds;
 for( std::size_t k = 0 ; k < K ; ++k )
  if( ( r >> k ) & 1u ) {
   f_rev[ k ] += count[ k ];
   f_ver += count[ k ];
   }
 g.to = version();
 if( w == 0 )
  return;
 g.size = C.size();
 summarize( C , g );
 f_st.deliverGroup( C , kinds , g , tmp , ord , t );
 if constexpr( dynamic ) {
  f_dy.deliverGroup( C , kinds , g , tmp , ord , t );
  if constexpr( blocks )
   f_bl.deliverGroup( C , g , t );
  }
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::retag( void )
{
 if constexpr( inhibits ) {
  Who w;
  if constexpr( St::may_inhibit )
   w.st = f_st.inhibited();
  if constexpr( dynamic )
   f_dy.inhibited( w.dy );
  if( w.empty() ) {
   f_kept.cur = 0;
   return;
   }
  // the room first, so that nothing changes if it throws
  auto & W = f_kept.who;
  W.reserve( ( f_hold == 0 ? 0 : W.size() ) + 2 );
  if( f_hold == 0 )
   W.clear();  // no event collected refers to a set
  if( W.empty() )
   W.emplace_back();  // the set of the events heard by everyone
  W.push_back( std::move( w ) );
  f_kept.cur = std::uint32_t( W.size() - 1 );
  }
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::flushKept( [[maybe_unused]] Trail & t )
{
 if constexpr( inhibits ) {
  struct Untag
  {
   Subject & s;
   ~Untag() { s.untag(); }
   } untag_at_end{ *this };
  auto & T = f_kept.tag;
  T.resize( f_buf.size() , 0 );
  // the observers kept from some event, or now
  Who all = f_kept.who[ f_kept.cur ];
  for( const auto t : T ) {
   all.st |= f_kept.who[ t ].st;
   for( const int id : f_kept.who[ t ].dy )
    if( ! all.has( id ) )
     all.dy.push_back( id );
   }
  // the net effect of the events that each of them may hear
  const auto mine = [ & ]( auto kept ) {
   std::vector< Event > B;
   for( std::size_t j = 0 ; j < f_buf.size() ; ++j )
    if( ! kept( f_kept.who[ T[ j ] ] ) )
     B.push_back( f_buf[ j ] );
   return( net( std::span< const Event >( B ) ) );
   };
  std::vector< std::pair< std::size_t , std::vector< Event > > > Cs;
  std::vector< std::pair< int , std::vector< Event > > > Cd;
  std::uint64_t rev = 0;  // the kinds wanted by someone, kept or not
  if constexpr( St::may_inhibit )
   for( std::size_t i = 0 ; i < St::count ; ++i )
    if( ( all.st >> i ) & 1u ) {
     Cs.emplace_back( i , mine( [ i ]( const Who & x ) {
		       return( ( ( x.st >> i ) & 1u ) != 0 );
		       } ) );
     rev |= f_st.wantedOf( i );
     }
  if constexpr( dynamic )
   for( const int id : all.dy ) {
    Cd.emplace_back(
      id , mine( [ id ]( const Who & x ) { return( x.has( id ) ); } ) );
    rev |= f_dy.wantedOf( id );
    }
  std::vector< Event > C = net( std::span< const Event >( f_buf ) );
  f_buf.clear();
  // everyone else, with all of them kept for the while
  std::uint64_t st0 = 0;
  std::vector< int > dy0;
  if constexpr( St::may_inhibit )
   st0 = f_st.inhibited();
  if constexpr( dynamic )
   f_dy.inhibited( dy0 );
  const auto keep = [ & ]( bool on ) {
   if constexpr( St::may_inhibit )
    for( std::size_t i = 0 ; i < St::count ; ++i )
     if( ( ( all.st & ~st0 ) >> i ) & 1u )
      f_st.inhibit( i , on );
   if constexpr( dynamic ) {
    for( const int id : all.dy )
     if( std::find( dy0.begin() , dy0.end() , id ) == dy0.end() )
      f_dy.inhibit( id , on );
    reword();
    }
   };
  keep( true );
  Group g;
  {
   struct Back
   {
    decltype( keep ) & k;
    ~Back() { k( false ); }
    } back{ keep };
   std::vector< Event > tmp0 , ord0;
   send( std::span< const Event >( C ) , rev | mask() , g , tmp0 , ord0 , t );
   }
  // then each of them alone, with its own net events
  std::vector< Event > tmp;
  const auto alone = [ & ]( std::span< const Event > D , auto && to ) {
   if( D.empty() )
    return;
   std::uint64_t kinds = 0;
   for( const auto & e : D )
    kinds |= std::uint64_t( 1 ) << e.index();
   Group h;
   h.from = g.from;
   h.to = g.to;
   h.size = D.size();
   summarize( D , h );
   to( kinds , h );
   };
  if constexpr( St::may_inhibit )
   for( auto & c : Cs ) {  // no structured binding: OpenMP cannot capture it
    const auto i = c.first;
    const std::span< const Event > D( c.second );
    alone( D , [ & ]( std::uint64_t kinds , const Group & h ) {
     f_st.deliverGroupTo( i , D , kinds , h , tmp , t );
     } );
    }
  if constexpr( dynamic )
   for( auto & c : Cd ) {
    const auto id = c.first;
    const std::span< const Event > D( c.second );
    alone( D , [ & ]( std::uint64_t kinds , const Group & h ) {
     f_dy.deliverGroupTo( id , D , kinds , h , tmp , t );
     } );
    }
  }
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::untag( void )
{
 if constexpr( inhibits ) {
  auto & T = f_kept.tag;
  if( f_buf.empty() )
   T.clear();
  else {
   // the events collected by a delivery keep their sets, renumbered
   std::vector< Who > W( 1 );
   std::vector< std::uint32_t > to( f_kept.who.size() , 0 );
   T.resize( std::min( T.size() , f_buf.size() ) );
   for( auto & x : T )
    if( x != 0 ) {
     if( to[ x ] == 0 ) {
      to[ x ] = std::uint32_t( W.size() );
      W.push_back( f_kept.who[ x ] );
      }
     x = to[ x ];
     }
   f_kept.who = std::move( W );
   }
  if( T.empty() )
   f_kept.who.clear();
  retag();
  }
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::rebuilt( void )
{
 if constexpr( contains_v< Rebuilt , L > ) {
  if( ! live< Rebuilt >() )
   return;
  ++f_rev[ index_v< Rebuilt , L > ];
  ++f_ver;
  const Rebuilt e;
  Trail t;
  {
   const Telling telling( *this );
   f_st.template deliver< Rebuilt , false >( e , t );
   if constexpr( dynamic ) {
    f_dy.template deliver< Rebuilt , false >( e , t );
    if constexpr( blocks )
     f_bl.rebuilt( t );
    }
   }
  if( t.gone )
   gone();
  if( f_hold == leftover )
   finish();
  if( t.failed ) [[unlikely]]
   raise();  // those that threw at Rebuilt stay missed
  }
 }

template< class L , class Obs , class St , class Dy >
void Subject< L , Obs , St , Dy >::mute( bool rebuild )
{
 if( f_quiet++ == 0 ) {
  f_rebuild = false;
  if constexpr( dynamic )
   f_live = 0;  // the hot paths take the plain store
  }
 f_rebuild = f_rebuild || rebuild;
 if( rebuild && ( f_hold != 0 ) )
  spoil();  // also the events collected by a delivery
 }

template< class L , class Obs , class St , class Dy >
template< class S >
void Subject< L , Obs , St , Dy >::unmute( const S & s )
{
 ADS_PRE( f_quiet > 0 );
 if( --f_quiet > 0 )
  return;
 reword();
 if constexpr( dynamic )
  f_live = f_word;
 const bool rebuild = std::exchange( f_rebuild , false );
 if( f_hold != 0 ) {
  // a batch or a delivery open: Rebuilt collected now, in place of the
  // events before, since one may have opened after the mute began, which
  // then spoiled nothing; the changes made after are collected after it
  if( rebuild )
   spoil();
  return;
  }
 if( rebuild )
  rebuilt();
 audit( s );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- THE COALESCING ------------------------------*/
/*--------------------------------------------------------------------------*/

template< class E >
struct isInserted : std::false_type
{ };
template< class H , class K , class V >
struct isInserted< Inserted< H , K , V > > : std::true_type
{ };

template< class E >
struct isErased : std::false_type
{ };
template< class H , class K , class V >
struct isErased< Erased< H , K , V > > : std::true_type
{ };

template< class E >
struct isChanged : std::false_type
{ };
template< class A , class H , class V , unsigned D >
struct isChanged< Changed< A , H , V , D > > : std::true_type
{ };

template< class E >
struct isShifted : std::false_type
{ };
template< class A , class D >
struct isShifted< Shifted< A , D > > : std::true_type
{ };

/// whether E is an event of one item, coalesced per handle
template< class E >
inline constexpr bool element =
  isInserted< E >::value || isErased< E >::value || isChanged< E >::value;

/// whether the handles of E can be hashed and compared
template< class E >
inline constexpr bool hashed = [] {
 if constexpr( element< E > )
  return( std::equality_comparable< typename E::handle_type > &&
	   requires( const typename E::handle_type & h ) {
	    {
	     std::hash< typename E::handle_type >{}( h )
	     } -> std::convertible_to< std::size_t >;
	    } );
 else
  return( false );
 }();

/// a == b, never if they cannot be compared
template< class X , class Y >
bool same( const X & a , const Y & b )
{
 if constexpr( std::equality_comparable_with< X , Y > )
  return( bool( a == b ) );
 else
  return( false );
 }

/// a == b, always if they cannot be compared
template< class X , class Y >
bool alike( const X & a , const Y & b )
{
 if constexpr( std::equality_comparable_with< X , Y > )
  return( bool( a == b ) );
 else
  return( true );
 }

/// the value after two changes of one attribute, the first leading to
/// `to` and the second being \f$ x \f$, by the reduction R
template< class R , class V , class E >
void reduceTo( V & to , const E & x )
{
 if constexpr( std::is_same_v< R , reduce::min > ) {
  if( x.to < to )
   to = x.to;
  }
 else if constexpr( std::is_same_v< R , reduce::max > ) {
  if( to < x.to )
   to = x.to;
  }
 else if constexpr( std::is_same_v< R , reduce::sum > )
  to = to + ( x.to - x.from );
 else
  to = x.to;
 }

/// the value of the erasure \f$ e \f$ set to \f$ v \f$
template< class E , class X >
void restoreValue( E & e , const X & v )
{
 e.value = v;
 }

/// the item \f$ k \f$ of the vector \f$ v \f$ removed, the items after it
/// moved back by one
template< class Net >
void eraseAt( Net & v , std::size_t k )
{
 for( std::size_t i = k + 1 ; i < v.size() ; ++i )
  v[ i - 1 ] = std::move( v[ i ] );
 v.pop_back();
 }

/// the change of the attribute `A` of the item \f$ h \f$ from `from` to
/// `to` as the list `L` tells it: `Raised` or `Lowered` by its direction,
/// when `L` has them, the change with both directions otherwise, and `F`
/// when `L` has neither
template< class L , class A , class H , class V , class F >
variant_t< L > netChange( const H & h , const V & from , const V & to )
{
 using U = Changed< A , H , V , effect::up >;
 using D = Changed< A , H , V , effect::down >;
 using B = Changed< A , H , V >;
 if constexpr( std::totally_ordered< V > ) {
  if constexpr( contains_v< U , L > )
   if( from < to )
    return( variant_t< L >( U{ h , from , to } ) );
  if constexpr( contains_v< D , L > )
   if( to < from )
    return( variant_t< L >( D{ h , from , to } ) );
  }
 if constexpr( contains_v< B , L > )
  return( variant_t< L >( B{ h , from , to } ) );
 else
  return( variant_t< L >( F{ h , from , to } ) );
 }

/// whether the list `L` can tell any change of the attribute `A` of an
/// item, by the change with both directions or by `Raised` and `Lowered`
template< class L , class A , class H , class V >
inline constexpr bool changes =
  contains_v< Changed< A , H , V > , L > ||
  ( std::totally_ordered< V > &&
    contains_v< Changed< A , H , V , effect::up > , L > &&
    contains_v< Changed< A , H , V , effect::down > , L > );

/// the change of `L` to fall back on in `netChange()`, for an attribute
/// that `changes` holds for
template< class L , class A , class H , class V >
using fallbackChange =
  std::conditional_t< contains_v< Changed< A , H , V > , L > ,
		      Changed< A , H , V > ,
		      Changed< A , H , V , effect::up > >;

/// the event \f$ e \f$ of one handle pushed on the net events \f$ N \f$ of
/// that handle (a vector of the variants of `L`), by the rule of
/// \ref theory_ADS_modifications; two changes of one attribute compose
/// whatever their directions, into the change of the net direction, and the
/// key of an insertion or of an erasure composes with the changes of the
/// attribute of the keys of its handle, `key_attribute_t< H >`
template< class L , class Net , class E >
void pushNet( Net & N , E e )
{
 if constexpr( isChanged< E >::value ) {
  using A = typename E::attribute;
  using H = typename E::handle_type;
  using V = typename E::value_type;
  if( same( e.from , e.to ) )
   return;  // a touch
  for( std::size_t k = N.size() ; k-- > 0 ; ) {
   // 1 composed, 4 composed with a change of this attribute into
   // from -> to, 0 commuted, 3 stopped
   std::optional< V > from , to;
   const int r = std::visit(
     [ & ]( auto & y ) -> int {
      using Y = std::decay_t< decltype( y ) >;
      if constexpr( isChanged< Y >::value ) {
       if constexpr( std::is_same_v< typename Y::attribute , A > &&
		     std::is_same_v< typename Y::handle_type , H > &&
		     std::is_same_v< typename Y::value_type , V > ) {
	V t = y.to;
	reduceTo< typename reduction_of< A >::type >( t , e );
	from.emplace( y.from );
	to.emplace( std::move( t ) );
	return( 4 );
        }
       else
	return( 0 );  // another attribute: they commute
       }
      else if constexpr( isInserted< Y >::value ) {
       if constexpr( std::is_same_v< A , key_attribute_t< H > > &&
		     std::is_same_v< typename Y::key_type , V > ) {
	y.key = e.to;
	return( 1 );
        }
       else if constexpr( std::is_same_v< A , Value > &&
			  std::is_same_v< typename Y::value_type , V > ) {
	y.value = e.to;
	return( 1 );
        }
       else
	return( 3 );
       }
      else
       return( 3 );
      } ,
     N[ k ] );
   if( r == 1 )
    return;
   if( r == 4 ) {
    if( same( *from , *to ) )
     eraseAt( N , k );  // composed into no change
    else
     N[ k ] = netChange< L , A , H , V , E >( e.h , *from , *to );
    return;
    }
   if( r == 3 )
    break;
   }
  N.emplace_back( std::move( e ) );
  }
 else if constexpr( isErased< E >::value ) {
  using H = typename E::handle_type;
  using K = typename E::key_type;
  using V = typename E::value_type;
  // the changes before it vanish, their first values restored in it
  while( ! N.empty() ) {
   const bool change = std::visit(
     [ & ]( const auto & y ) -> bool {
      using Y = std::decay_t< decltype( y ) >;
      if constexpr( isChanged< Y >::value ) {
       using A = typename Y::attribute;
       if constexpr( std::is_same_v< A , key_attribute_t< H > > &&
		     std::is_same_v< typename Y::value_type , K > )
	e.key = y.from;
       else if constexpr( std::is_same_v< A , Value > &&
			  std::is_same_v< typename Y::value_type , V > )
	restoreValue( e , y.from );
       return( true );
       }
      else
       return( false );
      } ,
     N.back() );
   if( ! change )
    break;
   N.pop_back();
   }
  // an insertion and an erasure cancel: among the insertions at the end,
  // the last one of the key and the value of the erasure, which is the
  // last one when the handle names one item, and the copy that the
  // erasure takes when it names several (a queue with no handles)
  if constexpr( contains_v< Inserted< H , K , V > , L > )
   for( std::size_t k = N.size() ; k-- > 0 ; ) {
    const auto * y = std::get_if< Inserted< H , K , V > >( &N[ k ] );
    if( y == nullptr )
     break;
    bool sv = true;
    if constexpr( ! std::is_void_v< V > )
     sv = alike( y->value , e.value );
    if( alike( y->key , e.key ) && sv ) {
     eraseAt( N , k );
     return;
     }
    }
  N.emplace_back( std::move( e ) );
  }
 else if constexpr( isInserted< E >::value ) {
  using H = typename E::handle_type;
  using K = typename E::key_type;
  using V = typename E::value_type;
  using Er = Erased< H , K , V >;
  if constexpr( contains_v< Er , L > ) {
   if( ! N.empty() && std::holds_alternative< Er >( N.back() ) ) {
    // an erasure and an insertion: the changes from one to the other
    const Er y = std::get< Er >( N.back() );
    const bool sk = same( y.key , e.key );
    bool sv = true;
    if constexpr( ! std::is_void_v< V > )
     sv = same( y.value , e.value );
    using KA = key_attribute_t< H >;  // the attribute of the key
    constexpr bool hasK = changes< L , KA , H , K >;
    constexpr bool hasV = [] {
     if constexpr( std::is_void_v< V > )
      return( true );
     else
      return( changes< L , Value , H , V > );
     }();
    if( ( sk || hasK ) && ( sv || hasV ) ) {
     N.pop_back();
     if constexpr( hasK )
      if( ! sk )
       N.push_back( netChange< L , KA , H , K ,
			       fallbackChange< L , KA , H , K > >(
	 e.h , y.key , e.key ) );
     if constexpr( ! std::is_void_v< V > ) {
      if constexpr( changes< L , Value , H , V > )
       if( ! sv )
	N.push_back(
	  netChange< L , Value , H , V , fallbackChange< L , Value , H , V > >(
	    e.h , y.value , e.value ) );
      }
     return;
     }
    }
   }
  N.emplace_back( std::move( e ) );
  }
 else
  N.emplace_back( std::move( e ) );
 }

/// an event that is not of one item appended to the net events \f$ C \f$:
/// consecutive shifts of one attribute add up, consecutive replacements of
/// one attribute are one
template< class L >
void pushGlobal( std::vector< variant_t< L > > & C ,
		 const variant_t< L > & x )
{
 if( ! C.empty() && ( C.back().index() == x.index() ) ) {
  const bool merged = std::visit(
    [ & ]( auto & y ) -> bool {
     using Y = std::decay_t< decltype( y ) >;
     if constexpr( isShifted< Y >::value ) {
      y.delta = y.delta + std::get< Y >( x ).delta;
      return( true );
      }
     else if constexpr( role_of< Y > == Role::Replace )
      return( true );
     else
      return( false );
     } ,
    C.back() );
  if( merged ) {
   const bool null = std::visit(
     []( const auto & y ) -> bool {
      using Y = std::decay_t< decltype( y ) >;
      if constexpr( isShifted< Y >::value )
       return( same( y.delta , decltype( y.delta )() ) );
      else
       return( false );
      } ,
     C.back() );
   if( null )
    C.pop_back();
   return;
   }
  }
 C.push_back( x );
 }

/// the key of an event of one item in the rule (1.15): the event itself,
/// compared with another by its handle (of the same type), so that the
/// engine keeps one chain per handle; it points into the history being
/// coalesced, which outlives the engine's slots
template< class L >
struct HandleOf
{
 const variant_t< L > * x;  ///< the event
 /// whether the two events have the same handle
 bool operator==( const HandleOf & o ) const {
  return( std::visit(
    []( const auto & p , const auto & q ) -> bool {
     using P = std::decay_t< decltype( p ) >;
     using Q = std::decay_t< decltype( q ) >;
     if constexpr( hashed< P > && hashed< Q > ) {
      if constexpr( std::is_same_v< typename P::handle_type ,
				    typename Q::handle_type > )
       return( p.h == q.h );
      else
       return( false );
      }
     else
      return( false );
     } ,
    *x , *o.x ) );
  }
 };

/// the key of an event in the rule (1.15): its handle, if the handle can be
/// hashed and compared, none otherwise (the event then has a chain of its
/// own)
template< class L >
struct HandleKey
{
 std::optional< HandleOf< L > > operator()( const variant_t< L > & x ) const {
  const bool h = std::visit(
    []( const auto & e ) {
     return( hashed< std::decay_t< decltype( e ) > > );
     } ,
    x );
  if( h )
   return( HandleOf< L >{ &x } );
  return( std::nullopt );
  }
 };

/// the hash of 64 bits of a handle (by `DefaultHash`, `FastHash` for the
/// integers and the pointers)
template< class L >
struct HandleHash
{
 std::uint64_t operator()( const HandleOf< L > & k ) const {
  return( std::visit(
    []( const auto & e ) -> std::uint64_t {
     using E = std::decay_t< decltype( e ) >;
     if constexpr( hashed< E > ) {
      using H = typename E::handle_type;
      static const DefaultHash< H > h;  // one hash for every call
      return( ADS::detail::hash64( h , e.h ) );
      }
     else
      return( 0 );  // never a key
     } ,
    *k.x ) );
  }
 };

/// the composition of the rule (1.15): an event pushed on the net events of
/// its handle by `pushNet()`
template< class L >
struct PushNet
{
 static constexpr bool chains = true;  ///< a chain of net events per key
 void operator()( Chain< L > & N , const variant_t< L > & x ) const {
  std::visit( [ & ]( const auto & e ) { pushNet< L >( N , e ); } , x );
  }
 };

/// whether the changes `E` of a list `L` of distinct handles commute in a
/// run of the rule (1.15), so that a run of them alone has no barrier
template< class L , class E >
inline constexpr bool self_commuting =
  std::same_as< run_commutation< L > , commute_all > ||
  ( ( ( noncommuting_by< L , run_commutation< L > >[ index_v< E , L > ] >>
	index_v< E , L > )&1u ) == 0 );

/// whether a run of the kind `E` alone is coalesced by `coalesceKind()`:
/// a change of an integer handle that commutes with those of the other
/// handles
template< class L , class E >
inline constexpr bool kind_run = [] {
 if constexpr( isChanged< E >::value )
  return( std::is_integral_v< typename E::handle_type > &&
	   self_commuting< L , E > );
 else
  return( false );
 }();

/// the net events of the run \f$ R \f$ of changes of the kind `E` alone,
/// of integer handles, appended to \f$ C \f$, as the engine of every run
/// gives them [see `pushNet()`]: one per handle, in the order of the first
/// events of the handles, with the value before its first change and that
/// after its last one, none if the two are the same, the first event of
/// the handle itself if it had no other; a handle is found by the table
/// \f$ T \f$, with \f$ S \f$ the state of each net event (0 one event,
/// 1 composed, 2 none), so that an event costs one probe and no visit.
/// False, with \f$ C \f$ as it was, if the handles meet too many places
/// of the table [see `RunTable::find()`]
template< class L , class E >
bool coalesceKind( std::span< const variant_t< L > > R ,
		   std::vector< variant_t< L > > & C , RunTable & T ,
		   std::vector< std::uint8_t > & S )
{
 using A = typename E::attribute;
 using H = typename E::handle_type;
 using V = typename E::value_type;
 using Red = typename reduction_of< A >::type;
 constexpr std::size_t I = index_v< E , L >;
 constexpr std::uint8_t ONE = 0 , COMPOSED = 1 , NONE = 2;
 const std::size_t base = C.size();
 T.open( R.size() );
 S.clear();
 C.reserve( base + R.size() );
 for( const auto & x : R ) {
  const E & e = *std::get_if< I >( &x );
  bool fresh = false;
  std::uint32_t * const at = T.find( std::uint64_t( e.h ) , fresh );
  if( at == nullptr ) [[unlikely]] {
   C.erase( C.begin() + std::ptrdiff_t( base ) , C.end() );
   return( false );
   }
  const bool touch = same( e.from , e.to );
  if( fresh ) {
   *at = std::uint32_t( S.size() );
   C.emplace_back( std::in_place_index< I > , e );
   S.push_back( touch ? NONE : ONE );
   continue;
   }
  if( touch )
   continue;
  E & y = *std::get_if< I >( &C[ base + *at ] );
  std::uint8_t & z = S[ *at ];
  if( z == NONE ) {
   y = e;
   z = ONE;
   continue;
   }
  V t = y.to;
  reduceTo< Red >( t , e );
  if( same( y.from , t ) )
   z = NONE;
  else {
   y.to = std::move( t );
   z = COMPOSED;
   }
  }
 // the composed changes as the list tells them, those that vanished out
 std::size_t w = base;
 for( std::size_t i = 0 ; i < S.size() ; ++i ) {
  if( S[ i ] == NONE )
   continue;
  if( S[ i ] == COMPOSED ) {
   const E & y = *std::get_if< I >( &C[ base + i ] );
   C[ w ] = netChange< L , A , H , V , E >( y.h , y.from , y.to );
   }
  else if( w != base + i )
   C[ w ] = std::move( C[ base + i ] );
  ++w;
  }
 C.erase( C.begin() + std::ptrdiff_t( w ) , C.end() );
 return( true );
 }

/// the net events of a run of events of items appended to \f$ C \f$ by the
/// engine \f$ P \f$: one chain of net events per handle, in the order of
/// their first events. A run of changes of one kind of integer handles
/// that commute is coalesced by `coalesceKind()`, with no visit of a
/// variant; the chains of the handles of the other runs are found by the
/// `FlatHashTable` of the engine from the hash of 64 bits of a handle to the
/// last chain of that hash, the chains of one hash linked through their
/// slots, so that an event costs one probe; a chain keeps up to two net
/// events inside itself, which covers the common case, and the engine
/// keeps its memory for the next run
template< class L >
void coalesceRun( std::span< const variant_t< L > > R ,
		  std::vector< variant_t< L > > & C , RunEngine< L > & P )
{
 if( ! R.empty() && ( R.size() < std::size_t( 0xFFFFFFFFu ) ) ) {
  const std::size_t k = R.front().index();
  const bool one = std::all_of( R.begin() , R.end() , [ k ]( const auto & x ) {
   return( x.index() == k );
   } );
  if( one && std::visit(
	       [ & ]( const auto & e ) -> bool {
		using E = std::decay_t< decltype( e ) >;
		if constexpr( kind_run< L , E > )
		 return( coalesceKind< L , E >( R , C , P.table , P.state ) );
		else
		 return( false );
	        } ,
	       R.front() ) )
   return;
  }
 P.pending.reserve( R.size() );
 for( const auto & x : R )
  P.pending.push( x );
 P.pending.take( C );
 }

/// the net events of a run of events of items appended to \f$ C \f$, by an
/// engine of its own
template< class L >
void coalesceRun( std::span< const variant_t< L > > R ,
		  std::vector< variant_t< L > > & C )
{
 RunEngine< L > P;
 coalesceRun< L >( R , C , P );
 }

/// the net effect of the events \f$ B \f$ of a list with no events of inner
/// blocks, by the rule of \ref theory_ADS_modifications, in place of the
/// events of \f$ C \f$, the runs of events of items by the engine \f$ P \f$
template< class L >
void coalescePlain( std::span< const variant_t< L > > B ,
		    std::vector< variant_t< L > > & C , RunEngine< L > & P )
{
 using Var = variant_t< L >;
 auto roleAt = []( const Var & x ) {
  return( std::visit(
    []( const auto & e ) {
     return( role_of< std::decay_t< decltype( e ) > > );
     } ,
    x ) );
  };
 auto itemAt = []( const Var & x ) {
  return( std::visit(
    []( const auto & e ) {
     return( detail::element< std::decay_t< decltype( e ) > > );
     } ,
    x ) );
  };
 // everything before the last Cleared or Rebuilt is dropped
 std::size_t i = 0;
 bool nuclear = false;
 for( std::size_t k = 0 ; k < B.size() ; ++k ) {
  const Role r = roleAt( B[ k ] );
  if( ( r == Role::Clear ) || ( r == Role::Rebuild ) ) {
   i = k;
   nuclear = true;
   }
  }
 C.clear();
 C.reserve( B.size() - i );
 if( nuclear )
  C.push_back( B[ i++ ] );
 // the runs of events of items, between the other events
 while( i < B.size() ) {
  if( ! itemAt( B[ i ] ) ) {
   detail::pushGlobal< L >( C , B[ i ] );
   ++i;
   continue;
   }
  std::size_t j = i + 1;
  while( ( j < B.size() ) && itemAt( B[ j ] ) )
   ++j;
  detail::coalesceRun< L >( B.subspan( i , j - i ) , C , P );
  i = j;
  }
 }

/// the net effect of the events \f$ B \f$ of a list with no events of inner
/// blocks, by the rule of \ref theory_ADS_modifications
template< class L >
std::vector< variant_t< L > >
coalescePlain( std::span< const variant_t< L > > B )
{
 std::vector< variant_t< L > > C;
 RunEngine< L > P;
 coalescePlain< L >( B , C , P );
 return( C );
 }

/// the position of the tag of the events of the structure itself
inline constexpr std::size_t SELF = 255;

/// the scratch vectors of the blocks of the tags `T...` of the list L,
/// one per tag, reused by the blocks of that tag
template< class L , class T >
struct scratch;

template< class L , class... T >
struct scratch< L , list< T... > >
{
 using type =
   std::tuple< std::vector< variant_t< typename block< T , L >::type > >... >;
 };

/// whether the event x of one item is a touch, a change to the same value,
/// which the rule of (1.15) drops
template< class X >
bool touch( const X & x )
{
 using O = origin_t< X >;
 if constexpr( requires( const O & o ) {
		o.from;
		o.to;
		typename O::attribute;
		typename O::handle_type;
	        } )
  return( same( mod::origin( x ).from , mod::origin( x ).to ) );
 else
  return( false );
 }

/// the tag (its position in the tags of the list `L`, `SELF` if none) and
/// the index of the block of the event \f$ x \f$
template< class L >
std::pair< std::size_t , std::size_t > blockWhere( const variant_t< L > & x )
{
 using Tags = typename tags< L >::type;
 using Where = std::pair< std::size_t , std::size_t >;
 return( std::visit(
   []( const auto & e ) -> Where {
    using E = std::decay_t< decltype( e ) >;
    if constexpr( inner_v< E > ) {
     std::size_t at = 0;
     if constexpr( indexed_v< typename E::tag > )
      at = e.at;
     return( Where( index_v< typename E::tag , Tags > , at ) );
     }
    else
     return( Where( SELF , 0 ) );
    } ,
   x ) );
 }

/// the key of the block of an event of a list with blocks: its index
/// (below \f$ 2^{56} \f$) and the position of its tag
template< class L >
struct BlockKey
{
 ADS_LEVEL_TAG std::optional< std::uint64_t >
 operator()( const variant_t< L > & x ) const {
  const auto [ t , at ] = blockWhere< L >( x );
  ADS_PRE( std::uint64_t( at ) < ( std::uint64_t( 1 ) << 56 ) );
  return( ( std::uint64_t( at ) << 8 ) | std::uint64_t( t ) );
  }
 };

/// the composition that groups the events of a list with blocks by their
/// block: each event appended to the chain of its block
template< class L >
struct Append
{
 static constexpr bool chains = true;  ///< a chain of events per block
 void operator()( Chain< L > & N , const variant_t< L > & x ) const {
  N.push_back( x );
  }
 };

/// the net effect of the events \f$ B \f$ of a list with events of inner
/// blocks: the events of the structure itself before its last `Cleared`
/// or `Rebuilt` dropped (those of the blocks kept), then the events of
/// the structure and those of each block (by its tag and its index)
/// coalesced apart, the first by coalescePlain(), the others by the
/// traits of the list of the block (by this function again when that list
/// has blocks and the traits are the default ones). The events are grouped
/// by their blocks by the engine of the consolidation, a `Pending` keyed by
/// the block whose composition appends each event to the chain of its
/// block, so that its `take()` gives the blocks in the order of their first
/// events, each with its events in their order; each block is then
/// unwrapped into a vector of its tag reused by the next blocks of the tag,
/// and a block of one event is copied as it is (dropped if a touch), with
/// no coalescing. The blocks follow the order of their first events, the
/// inner blocks before the structure itself when `heights` holds (the
/// sources before the events derived from them by a translator)
template< class L >
std::vector< variant_t< L > >
coalesceBlocks( std::span< const variant_t< L > > B , bool heights )
{
 using Var = variant_t< L >;
 using Tags = typename tags< L >::type;
 static_assert( Tags::size < SELF , "ADS: too many tags of inner blocks" );
 // the events of the structure before its last Cleared or Rebuilt dropped
 std::size_t cut = 0;
 for( std::size_t k = 0 ; k < B.size() ; ++k ) {
  const bool nuclear = std::visit(
    []( const auto & e ) {
     using E = std::decay_t< decltype( e ) >;
     return( ! inner_v< E > && ( ( role_of< E > == Role::Clear ) ||
				  ( role_of< E > == Role::Rebuild ) ) );
     } ,
    B[ k ] );
  if( nuclear )
   cut = k;
  }
 // the events by their blocks, the blocks in the order of their first
 // events, by the engine
 Pending< L , BlockKey< L > , Append< L > , DefaultHash< std::uint64_t > ,
	  commute_all >
   P;
 P.reserve( B.size() );
 for( std::size_t k = 0 ; k < B.size() ; ++k )
  if( ( k >= cut ) || ( blockWhere< L >( B[ k ] ).first != SELF ) )
   P.push( B[ k ] );
 std::vector< Var > G;
 P.take( G );
 // the blocks, the runs of G of one block
 struct Block
 {
  std::size_t tag;        ///< the position of the tag
  std::size_t at;         ///< the index
  std::size_t count = 0;  ///< its events
  std::size_t start = 0;  ///< where its events begin in G
  };
 std::vector< Block > blocks;
 for( std::size_t k = 0 ; k < G.size() ; ++k ) {
  const auto [ t , at ] = blockWhere< L >( G[ k ] );
  if( blocks.empty() || ( blocks.back().tag != t ) ||
      ( blocks.back().at != at ) )
   blocks.push_back( Block{ t , at , 0 , k } );
  ++blocks.back().count;
  }
 // the order of the blocks, the inner ones first if by heights
 std::vector< std::size_t > seq( blocks.size() );
 for( std::size_t b = 0 ; b < blocks.size() ; ++b )
  seq[ b ] = b;
 if( heights )
  std::stable_partition( seq.begin() , seq.end() , [ & ]( std::size_t b ) {
   return( blocks[ b ].tag != SELF );
   } );
 std::vector< Var > C;
 C.reserve( G.size() );
 typename scratch< L , Tags >::type X;
 for( const std::size_t bi : seq ) {
  const Block & b = blocks[ bi ];
  const auto items = std::span< const Var >( G ).subspan( b.start , b.count );
  if( b.tag == SELF ) {
   for( auto & y : coalescePlain< L >( items ) )
    C.push_back( std::move( y ) );
   continue;
   }
  visitKind< Tags >( b.tag , [ & ]< class T >() {
   using BL = typename block< T , L >::type;
   using BV = variant_t< BL >;
   constexpr bool primary =
     requires { typename coalesce_traits< BL >::primary; };
   if constexpr( primary )
    if( b.count == 1 ) {  // nothing to coalesce
     const Var & x = items[ 0 ];
     if( ! std::visit( []( const auto & e ) { return( touch( e ) ); } , x ) )
      C.push_back( x );
     return;
     }
   auto & Y = std::get< index_v< T , Tags > >( X );
   Y.clear();
   for( const Var & x : items )
    std::visit(
      [ & ]( const auto & e ) {
       using E = std::decay_t< decltype( e ) >;
       if constexpr( inner_v< E > )
	if constexpr( std::is_same_v< typename E::tag , T > )
	 Y.emplace_back( e.e );
       } ,
      x );
   std::vector< BV > Z;
   if constexpr( primary && nested< BL >::value )
    Z = coalesceBlocks< BL >( std::span< const BV >( Y ) , heights );
   else
    Z = coalesce_traits< BL >::coalesce( std::span< const BV >( Y ) );
   for( auto & y : Z )
    std::visit(
      [ & ]( auto & e ) {
       using E = std::decay_t< decltype( e ) >;
       Inner< T , E > z{ std::move( e ) };
       if constexpr( indexed_v< T > )
	z.at = b.at;
       C.emplace_back( std::move( z ) );
       } ,
      y );
   } );
  }
 return( C );
 }

}  // end( namespace detail )
/// \endcond

template< class L >
std::vector< variant_t< L > >
coalesce_traits< L >::coalesce( std::span< const variant_t< L > > B )
{
 if constexpr( detail::nested< L >::value )
  return( detail::coalesceBlocks< L >( B , false ) );
 else
  return( detail::coalescePlain< L >( B ) );
 }

template< class L , class KeyOf , class Compose , class Hash , class Commute >
 requires( ! commute_policy< Hash > ) && commute_policy< Commute >
std::vector< variant_t< L > >
coalesceByKey( std::span< const variant_t< L > > B , KeyOf && key ,
	       Compose && compose , const Hash & hash , Commute c )
{
 using Var = variant_t< L >;
 if constexpr( ! chain_composition< Compose , L > ) {
  using R = std::invoke_result_t< Compose & , const Var & , const Var & >;
  static_assert( std::is_convertible_v< R , std::optional< Var > > ,
		 "the composition of two events gives an event or nothing" );
  }
 // the fold of Pending on the whole history, the key and the composition
 // called through references
 using KO = std::reference_wrapper< std::remove_reference_t< KeyOf > >;
 using CO = std::reference_wrapper< std::remove_reference_t< Compose > >;
 Pending< L , KO , CO , Hash , Commute > p( KO( key ) , CO( compose ) , hash ,
					std::move( c ) );
 p.reserve( B.size() );
 for( const Var & x : B )
  p.push( x );
 std::vector< Var > C;
 p.take( C );
 return( C );
 }

template< class L , class KeyOf , class Compose , class Commute >
 requires commute_policy< Commute >
std::vector< variant_t< L > >
coalesceByKey( std::span< const variant_t< L > > B , KeyOf && key ,
	       Compose && compose , Commute c )
{
 using Hash = DefaultHash< detail::key_of_t< L , KeyOf > >;
 return( coalesceByKey< L >( B , std::forward< KeyOf >( key ) ,
			      std::forward< Compose >( compose ) , Hash() ,
			      std::move( c ) ) );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ CLASS Pending -----------------------------*/
/*--------------------------------------------------------------------------*/

template< class L , class KeyOf , class Compose , class Hash , class Commute ,
	  class Summary >
bool Pending< L , KeyOf , Compose , Hash , Commute , Summary >::joins(
  [[maybe_unused]] const Var & x , [[maybe_unused]] std::size_t c ) const
{
 if constexpr( detail::Barriers< L , Commute >::none )
  return( true );
 else if constexpr( ! detail::declares_commutation< L > ) {
  // no slot with no key after c, or the predicate on those there are
  if constexpr( detail::is_commute_by< Commute >::value )
   return( ( f_bar.wall <= c ) || crosses( x , c ) );
  else
   return( f_bar.wall <= c );
  }
 else {
  // a kind that x does not commute with, in a slot after c, unless the
  // predicate lets x cross every net event there
  for( std::uint64_t m = detail::noncommuting_by< L , Table >[ x.index() ] ;
       m != 0 ; m &= m - 1 ) {
   const auto j = std::size_t( std::countr_zero( m ) );
   if( ( f_bar.keyed[ j ] > c + 1 ) || ( f_bar.loose[ j ] > c + 1 ) ) {
    if constexpr( detail::is_commute_by< Commute >::value )
     return( crosses( x , c ) );
    else
     return( false );
    }
   }
  return( true );
  }
 }

template< class L , class KeyOf , class Compose , class Hash , class Commute ,
	  class Summary >
bool Pending< L , KeyOf , Compose , Hash , Commute , Summary >::crosses(
  const Var & x , std::size_t c ) const
 requires detail::is_commute_by< Commute >::value
{
 if constexpr( ! detail::declares_commutation< L > ) {
  // the slots with no key after c
  const auto & v = f_bar.at[ 0 ];
  for( auto i = std::upper_bound( v.begin() , v.end() , c ) ; i != v.end() ;
       ++i )
   if( ! passes( x , *i ) )
    return( false );
  }
 else {
  // the slots after c with a kind that x does not commute with, each once
  const std::uint64_t m = detail::noncommuting_by< L , Table >[ x.index() ];
  for( std::uint64_t r = m ; r != 0 ; r &= r - 1 ) {
   const auto j = std::size_t( std::countr_zero( r ) );
   const std::uint64_t before = m & ( ( std::uint64_t( 1 ) << j ) - 1 );
   const auto & v = f_bar.at[ j ];
   for( auto i = std::upper_bound( v.begin() , v.end() , c ) ; i != v.end() ;
	++i )
    if( ( ( f_bar.held[ *i ] & before ) == 0 ) && ! passes( x , *i ) )
     return( false );
   }
  }
 return( true );
 }

template< class L , class KeyOf , class Compose , class Hash , class Commute ,
	  class Summary >
bool Pending< L , KeyOf , Compose , Hash , Commute , Summary >::passes(
  const Var & x , std::size_t s ) const
{
 const Slot & t = f_slots[ s ];
 if constexpr( chained ) {
  for( const Var & y : t.net )
   if( ! commutesWith( x , y ) )
    return( false );
  return( true );
  }
 else
  return( t.cancelled || commutesWith( x , t.net ) );  // cancelled: none
 }

template< class L , class KeyOf , class Compose , class Hash , class Commute ,
	  class Summary >
bool Pending< L , KeyOf , Compose , Hash , Commute , Summary >::commutesWith(
  const Var & x , const Var & y ) const
{
 if constexpr( detail::declares_commutation< L > )
  if( ( ( detail::noncommuting_by< L , Table >[ x.index() ] >> y.index() ) &
	1u ) == 0 )
   return( true );
 return( f_bar.by.commutes( x , y ) );
 }

template< class L , class KeyOf , class Compose , class Hash , class Commute ,
	  class Summary >
void Pending< L , KeyOf , Compose , Hash , Commute , Summary >::placed(
  [[maybe_unused]] std::size_t k , [[maybe_unused]] std::size_t c ,
  [[maybe_unused]] bool keyed )
{
 if constexpr( detail::Barriers< L , Commute >::none )
  return;
 else if constexpr( ! detail::declares_commutation< L > ) {
  if( ! keyed ) {
   f_bar.wall = c + 1;
   if constexpr( detail::is_commute_by< Commute >::value )
    f_bar.note( 0 , c );
   }
  }
 else {
  if( ( ( detail::barred< L , Table > >> k ) & 1u ) == 0 )
   return;  // none waits for this kind
  std::size_t & w = keyed ? f_bar.keyed[ k ] : f_bar.loose[ k ];
  if( w < c + 1 )
   w = c + 1;
  if constexpr( detail::is_commute_by< Commute >::value )
   f_bar.note( k , c );
  }
 }

template< class L , class KeyOf , class Compose , class Hash , class Commute ,
	  class Summary >
void Pending< L , KeyOf , Compose , Hash , Commute , Summary >::into(
  Slot & s , const Var & x )
{
 if constexpr( chained ) {
  const std::size_t before = s.net.size();
  f_compose( s.net , x );
  f_live = f_live + s.net.size() - before;  // the chain may also shrink
  }
 else if( ! s.cancelled ) {
  std::optional< Var > y( f_compose( std::as_const( s.net ) , x ) );
  if( y )
   s.net = std::move( *y );
  else {
   s.cancelled = true;
   --f_live;  // the key vanishes until its next event
   }
  }
 else {
  s.net = x;
  s.cancelled = false;
  ++f_live;
  }
 }

template< class L , class KeyOf , class Compose , class Hash , class Commute ,
	  class Summary >
void Pending< L , KeyOf , Compose , Hash , Commute , Summary >::open(
  KeyHeld && k , bool keyed , std::size_t next , const Var & x )
{
 if constexpr( chained ) {
  f_slots.push_back( Slot{ std::move( k ) , next , Net() , keyed } );
  into( f_slots.back() , x );
  }
 else {
  f_slots.push_back( Slot{ std::move( k ) , next , x , keyed } );
  ++f_live;
  }
 }

template< class L , class KeyOf , class Compose , class Hash , class Commute ,
	  class Summary >
void Pending< L , KeyOf , Compose , Hash , Commute , Summary >::push(
  const Var & x )
{
 if constexpr( ! std::is_same_v< Summary , NoSummary > )
  std::visit( [ this ]( const auto & e ) { f_sum.add( e ); } , x );
 std::optional< K > k( f_key( x ) );
 if( ! k ) {
  open( KeyHeld() , false , NIL , x );
  placed( x.index() , f_slots.size() - 1 , false );
  return;
  }
 std::size_t * const head =
   f_at.try_emplace( ADS::detail::hash64( f_hash , *k ) , NIL ).first;
 for( std::size_t b = *head ; b != NIL ; b = f_slots[ b ].next )
  if( keyOf( f_slots[ b ] ) == *k ) {
   // the last slot of the key: joined unless a barrier follows it
   if( ! joins( x , b ) )
    break;
   into( f_slots[ b ] , x );
   placed( x.index() , b , true );
   return;
   }
 const std::size_t next = *head;
 if constexpr( std::is_same_v< KeyHeld , K > )
  open( std::move( *k ) , true , next , x );
 else
  open( std::move( k ) , true , next , x );
 *head = f_slots.size() - 1;
 placed( x.index() , *head , true );
 }

template< class L , class KeyOf , class Compose , class Hash , class Commute ,
	  class Summary >
void Pending< L , KeyOf , Compose , Hash , Commute , Summary >::take(
  std::vector< Var > & out , Order o )
{
 // the net events of a slot appended to out, in their order
 const auto give = [ & ]( Slot & s ) {
  if constexpr( chained )
   for( auto & y : s.net )
    out.push_back( std::move( y ) );
  else if( ! s.cancelled )
   out.push_back( std::move( s.net ) );
  };
 out.reserve( out.size() + f_live );
 if( o == Order::First ) {
  for( Slot & s : f_slots )
   give( s );
  }
 else {
  if constexpr( std::totally_ordered< K > ) {
   const auto held = []( const Slot & s ) -> bool {
    if constexpr( chained )
     return( ! s.net.empty() );
    else
     return( ! s.cancelled );
    };
   std::vector< std::size_t > I;
   I.reserve( f_slots.size() );
   for( std::size_t i = 0 ; i < f_slots.size() ; ++i )
    if( held( f_slots[ i ] ) )
     I.push_back( i );
   std::stable_sort(
     I.begin() , I.end() , [ & ]( std::size_t a , std::size_t b ) {
      const Slot & p = f_slots[ a ];
      const Slot & q = f_slots[ b ];
      return( p.keyed && ( ! q.keyed || ( keyOf( p ) < keyOf( q ) ) ) );
      } );
   for( const std::size_t i : I )
    give( f_slots[ i ] );
   }
  else
   ADS_PRE( false );
  }
 // the table emptied in time proportional to the slots of this run: key
 // by key when they are few against its places, which a run of one event
 // after a large one leaves, else by the clear() that zeroes them all
 if( 8 * f_slots.size() < f_at.capacity() ) {
  for( const Slot & s : f_slots )
   if( s.keyed )
    f_at.remove( ADS::detail::hash64( f_hash , keyOf( s ) ) );
  }
 else
  f_at.clear();
 f_slots.clear();
 f_bar.clear();
 f_sum.reset();
 f_live = 0;
 }

template< class L , class KeyOf , class Compose , class Hash , class Commute ,
	  class Summary >
std::span< const variant_t< L > >
Pending< L , KeyOf , Compose , Hash , Commute , Summary >::take( Order o )
{
 f_out.clear();
 take( f_out , o );
 return( std::span< const Var >( f_out ) );
 }

}  // end( namespace ADS::mod )

namespace ADS
{

/*--------------------------------------------------------------------------*/
/*------------------------------ CLASS UndoLog -----------------------------*/
/*--------------------------------------------------------------------------*/

template< class L >
template< class S >
void UndoLog< L >::rollback( S & s , std::size_t t )
{
 ADS_PRE( ( t >= f_floor ) && ( t <= checkpoint() ) );
 f_replay = true;
 struct Done
 {
  bool & b;
  ~Done() { b = false; }
  } done{ f_replay };
 auto b = ADS::batch( s );
 // the events not yet undone are the first k, left in the log until the
 // batch is past (apply() collects its events, which the log ignores)
 std::size_t k = f_log.size();
 try {
  while( f_base + k > t ) {
   std::visit(
     [ & ]( const auto & x ) {
      if constexpr( mod::invertible< std::decay_t< decltype( x ) > > )
       s.apply( inverse( x ) );
      } ,
     f_log[ k - 1 ] );
   --k;
   }
  }
 catch( ... ) {
  // the structure back to the open of the batch if it can, the log
  // whole; else the events undone leave the log
  if constexpr( undoable< S > )
   if( b.reverts() ) {
    b.rollback();
    throw;
    }
  forgetAfter( k );
  throw;
  }
 forgetAfter( k );
 b.close();
 }

}  // end( namespace ADS )

/*--------------------------------------------------------------------------*/
/*----------------------- End File Modification.tpp ------------------------*/
/*--------------------------------------------------------------------------*/
