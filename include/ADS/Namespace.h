/*--------------------------------------------------------------------------*/
/*---------------------------- File Namespace.h ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * The name of the configuration of the backends, an inline namespace: every
 * header declares its names in `inline namespace ADS_CONFIG_NAME` of `ADS`,
 * opened by `ADS_CONFIG_BEGIN` and closed by `ADS_CONFIG_END`, whose name
 * spells the backends on which the headers are compiled, one bit each: GMP
 * (`ADS_WITH_GMP`), a CBLAS (`ADS_WITH_BLAS`), Boost (`ADS_WITH_BOOST`),
 * hwloc (`ADS_WITH_HWLOC`), Highway (`ADS_WITH_HIGHWAY`), Hurchalla
 * (`ADS_WITH_HURCHALLA`) and libsais (`ADS_WITH_LIBSAIS`), e.g.,
 * `cfg_g0b1o1h1y0r0s0` for a CBLAS, Boost and hwloc. Through `ADS::core`,
 * which has no backend, it is `cfg_g0b0o0h0y0r0s0`.
 *
 * The names stay those of `ADS`, since the members of an inline namespace
 * are found as members of the namespace around it, while the names that
 * the compiler gives the linker change with the backends. Two translation
 * units of a program built on different backends, e.g., a library on
 * `ADS::core` and another on `ADS::ADS`, then get two distinct classes
 * (e.g., a `SmallVector` of ADS and one on Boost, whose layouts differ) in
 * place of two definitions of one class, which the linker would merge
 * without a word, and a function of one unit that takes such a class from
 * the other fails to link instead of running on the wrong layout. The
 * values that outlive a program do not change with the backends: a hash of
 * `FastHash` and a file of `store()` [see `Persistence.h`] written on one
 * are the same on the other (the test `config-units`). The layouts that
 * change with the flags of the compiler have the inline namespace of
 * `Abi.h`, inside this one.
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

// one bit per backend, 1 when the headers are compiled on it
#if defined( ADS_WITH_GMP )
 #define ADS_CONFIG_GMP 1
#else
 #define ADS_CONFIG_GMP 0
#endif
#if defined( ADS_WITH_BLAS )
 #define ADS_CONFIG_BLAS 1
#else
 #define ADS_CONFIG_BLAS 0
#endif
#if defined( ADS_WITH_BOOST )
 #define ADS_CONFIG_BOOST 1
#else
 #define ADS_CONFIG_BOOST 0
#endif
#if defined( ADS_WITH_HWLOC )
 #define ADS_CONFIG_HWLOC 1
#else
 #define ADS_CONFIG_HWLOC 0
#endif
#if defined( ADS_WITH_HIGHWAY )
 #define ADS_CONFIG_HIGHWAY 1
#else
 #define ADS_CONFIG_HIGHWAY 0
#endif
#if defined( ADS_WITH_HURCHALLA )
 #define ADS_CONFIG_HURCHALLA 1
#else
 #define ADS_CONFIG_HURCHALLA 0
#endif
#if defined( ADS_WITH_LIBSAIS )
 #define ADS_CONFIG_LIBSAIS 1
#else
 #define ADS_CONFIG_LIBSAIS 0
#endif

#define ADS_CONFIG_PASTE( G, B, O, H, Y, R, S )                               \
 cfg_g##G##b##B##o##O##h##H##y##Y##r##R##s##S
#define ADS_CONFIG_SPELL( G, B, O, H, Y, R, S )                               \
 ADS_CONFIG_PASTE( G, B, O, H, Y, R, S )

/// the inline namespace of the backends, e.g., `cfg_g0b1o1h1y0r0s0`
#define ADS_CONFIG_NAME                                                       \
 ADS_CONFIG_SPELL( ADS_CONFIG_GMP, ADS_CONFIG_BLAS, ADS_CONFIG_BOOST,         \
		   ADS_CONFIG_HWLOC, ADS_CONFIG_HIGHWAY,                      \
		   ADS_CONFIG_HURCHALLA, ADS_CONFIG_LIBSAIS )

/// opens the inline namespace of the backends
#define ADS_CONFIG_BEGIN                                                      \
 inline namespace ADS_CONFIG_NAME                                             \
 {

/// closes the inline namespace of the backends
#define ADS_CONFIG_END }

/*--------------------------------------------------------------------------*/

#endif /* Namespace.h included */

/*--------------------------------------------------------------------------*/
/*------------------------ End File Namespace.h ----------------------------*/
/*--------------------------------------------------------------------------*/
