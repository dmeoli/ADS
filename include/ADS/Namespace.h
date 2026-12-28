/*--------------------------------------------------------------------------*/
/*---------------------------- File Namespace.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The inline namespaces of the configurations of the backends: a class
 * whose layout changes with a backend is declared in `inline namespace
 * cfg_<tag><b>` of `ADS`, opened by `ADS_CONFIG_BEGIN( tag , b )` and closed
 * by `ADS_CONFIG_END`, where \f$ b \f$ is 0 or 1, the macro that chooses its
 * code (e.g., `cfg_pointertable_boost1` for the `PointerTable` on the places
 * of Boost). The names stay those of `ADS`, since the members of an inline
 * namespace are found as members of the namespace around it, while the
 * names that the compiler gives the linker change with the backend. Two
 * translation units of a program built on different backends, e.g., a
 * library on `ADS::core` and another on `ADS::ADS`, then get two distinct
 * classes in place of two definitions of one class, which the linker would
 * merge without a word, and a function of one unit that takes such a class
 * from the other fails to link instead of running on the wrong layout.
 *
 * All the other classes keep one layout whatever the backends, and are the
 * same class in both units, which may share them (e.g., a `ThreadPool`, the
 * executors, the containers): a backend changes only the code of some of
 * their operations, with the same results. A class of ADS that holds a
 * vector or a hash table holds the one of ADS whatever the backends
 * (`detail::InlineVector`, `detail::NativeFlatHashTable`), so that it is
 * one of them; the flags of the compiler change no layout but that of
 * `ConcurrentFlatTable` (`cfg_flat_cas16`), as `Abi.h` says.
 *
 * The place of the state of the threads of the runtime, in the headers or
 * in the shared library `ADS::runtime` (`ADS_SHARED_RUNTIME`), changes the
 * code of the classes that reach it (the pool of threads, the executors,
 * the marks of the calls of a run, the groups of tasks, the pools of size
 * classes, the hazard pointers): they are in `cfg_shared_runtime< b >`, so
 * that a unit of each mode never shares them (since 0.2.0) [see
 * `Runtime.h`].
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

#ifndef __ADS_Namespace
 #define __ADS_Namespace
/* self-identification: #endif constant */

/// the name `cfg_< T >< B >`, its arguments not expanded [see
/// ADS_CONFIG_SPELL]
#define ADS_CONFIG_PASTE( T, B ) cfg_##T##B
/// the name `cfg_< T >< B >` of the inline namespace of a configuration,
/// the macro \f$ B \f$ expanded to its value
#define ADS_CONFIG_SPELL( T, B ) ADS_CONFIG_PASTE( T, B )

/// opens the inline namespace `cfg_< tag ><b>` of a configuration, \f$ b \f$
/// a macro that is 0 or 1
#define ADS_CONFIG_BEGIN( tag, b )                                            \
 inline namespace ADS_CONFIG_SPELL( tag, b )                                  \
 {

/// closes the inline namespace of a configuration
#define ADS_CONFIG_END }

/*--------------------------------------------------------------------------*/

#endif /* Namespace.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File Namespace.h ----------------------------*/
/*--------------------------------------------------------------------------*/
