/*--------------------------------------------------------------------------*/
/*------------------------------ File Abi.h --------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The options that change the code of the hash tables, and the rules by
 * which the translation units of one program may differ in them and in the
 * other macros of ADS. A class keeps one layout and one name whatever the
 * configuration, so that units built with different flags share it,
 * unless its layout changes: then the configuration is in its name, so
 * that two such units get two distinct classes in place of two definitions
 * of one class, which the linker would merge without a word (a violation of
 * the one-definition rule, whose outcome is the layout of a unit applied to
 * the objects of the other), and a function of one unit that takes such a
 * class from the other fails to link instead of running on the wrong
 * layout.
 *
 * The options are the matching of the control bytes of the hash tables
 * (`ADS_FLAT_SIMD`: 0 broadword, 1 by the vectors of Highway, by default
 * the second whenever Highway is there), which changes no layout and no
 * result, the groups, the control bytes and the masks being the same; the
 * compare-and-swap of 16 bytes of `ConcurrentFlatTable` (`ADS_FLAT_CAS16`,
 * that of Boost.Atomic, which `-mcx16` and `-march=x86-64-v2` or later make
 * free of locks on x86-64), which changes the places of its pairs, so that
 * the class is in the inline namespace `cfg_flat_cas16< c >` [see
 * `Namespace.h`]; and the pairs of `boost::unordered_flat_map` in
 * `FlatHashTable` (`ADS_FLATHASH_BOOST`, 0 by default), which make it the
 * table of the policy `BoostPlaces`, whose name carries it. The other
 * backends that change a layout are in the names in the same way
 * (`PointerTable`, `Xoshiro256T` and the public `SmallVector` on Boost),
 * while a class of ADS holds only members of one layout, e.g.,
 * `detail::InlineVector` and `detail::NativeFlatHashTable`, so that its
 * own layout and name never change.
 *
 * Three other differences change code and no layout, and the units of a
 * program may have them, each call running the code of one of the units:
 * the set of vector instructions at which a unit is compiled (a unit built
 * for a wider set than the machine is the responsibility of the program,
 * as with `-march` in any C++ program); the kernels of `Simd.h` compiled
 * for that set or for all of them and chosen when the program runs
 * (`ADS_SIMD_DISPATCH`), with the same results; and the level of the
 * contracts (`ADS_CONTRACTS`, and `ADS_RUN_WITNESS_MS`), as with the modes
 * of hardening of libc++. Where the compiler has `gnu::abi_tag` (GCC and
 * Clang), each inline function whose body makes a check of a contract
 * carries the level in its name, `ADS_LEVEL_TAG` [see `Contract.h`], so
 * that each unit links its own checks; elsewhere (MSVC) a call makes the
 * checks of the level of one of the units, the one whose copy the linker
 * kept. The witness of the runs [see `Executor.h`] takes the level as a
 * template argument of its arrival, so that it is its own on every
 * compiler.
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

#ifndef __ADS_Abi
 #define __ADS_Abi
/* self-identification: #endif constant */

// ADS_SIMD, 1 when the vector branches are compiled, and with them the
// dispatch of the kernels, before hwy/highway.h, which it includes
#include "ADS/Simd.h"

// the inline namespaces of the configurations
#include "ADS/Namespace.h"

/// the matching of the 15 control bytes of a group of the hash tables: 1
/// by the vectors of Highway [see SimdInline.h], 0 by broadword
/// operations; by default ADS_SIMD [see Simd.h], i.e., 1 with
/// ADS_WITH_HIGHWAY and 0 without it or with ADS_SIMD_SCALAR
#ifndef ADS_FLAT_SIMD
 #define ADS_FLAT_SIMD ADS_SIMD
#endif
#if ADS_FLAT_SIMD && ! ADS_SIMD
 #error "ADS_FLAT_SIMD = 1 needs ADS_WITH_HIGHWAY and no ADS_SIMD_SCALAR"
#endif

/// the compare-and-swap of 16 bytes of Boost.Atomic, with ADS_WITH_BOOST,
/// where Boost finds it free of locks (e.g., cmpxchg16b on x86-64 with
/// -mcx16, the pairs of AArch64), unless turned off
#ifndef ADS_FLAT_CAS16
 #if defined( ADS_WITH_BOOST )
  #include <boost/atomic/capabilities.hpp>
 #endif
 #if defined( BOOST_ATOMIC_INT128_LOCK_FREE ) &&                              \
   ( BOOST_ATOMIC_INT128_LOCK_FREE == 2 )
  #define ADS_FLAT_CAS16 1
 #else
  #define ADS_FLAT_CAS16 0
 #endif
#endif

/// the pairs of boost::unordered_flat_map in FlatHashTable, only when asked
/// (the code of ADS is on a par with them), and then with ADS_WITH_BOOST
#ifndef ADS_FLATHASH_BOOST
 #define ADS_FLATHASH_BOOST 0
#endif

/*--------------------------------------------------------------------------*/

#endif /* Abi.h included */

/*--------------------------------------------------------------------------*/
/*--------------------------- End File Abi.h -------------------------------*/
/*--------------------------------------------------------------------------*/
