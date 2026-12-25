# --------------------------------------------------------------------------- #
#    packaging/test/core_libraries.cmake                                      #
#                                                                             #
#    The shared libraries of the program PROGRAM, listed by LDD (ldd, or      #
#    otool -L): none may be one of the backends of ADS (GMP, a BLAS or        #
#    Accelerate, Boost, hwloc, Highway, libsais), which ADS::core does not    #
#    link.                                                                    #
#                                                                             #
#      cmake -DLDD=<ldd> -DPROGRAM=<program> -P core_libraries.cmake          #
# --------------------------------------------------------------------------- #

get_filename_component(_tool "${LDD}" NAME_WE)
if (_tool STREQUAL "otool")
    set(_args -L)
endif ()
execute_process(COMMAND ${LDD} ${_args} ${PROGRAM}
                OUTPUT_VARIABLE _out RESULT_VARIABLE _res)
if (NOT _res EQUAL 0)
    message(FATAL_ERROR "${LDD} ${PROGRAM} failed: ${_res}")
endif ()
string(TOLOWER "${_out}" _out)
string(REGEX MATCHALL
       "lib[a-z0-9_+-]*(gmp|blas|boost|hwloc|hwy|sais)|accelerate[.]framework"
       _bad "${_out}")
if (_bad)
    message(FATAL_ERROR "${PROGRAM} links ${_bad}")
endif ()
message(STATUS "${PROGRAM}: no library of a backend")

# --------------------------------------------------------------------------- #
