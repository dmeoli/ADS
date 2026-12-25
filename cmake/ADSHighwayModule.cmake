# --------------------------------------------------------------------------- #
#    ADSHighwayModule.cmake                                                   #
#                                                                             #
#    The private copies of the headers of Highway on which GCC compiles the   #
#    C++20 module ads [see ADS_BUILD_MODULE in CMakeLists.txt]: the           #
#    functions of Highway are static (HWY_API and the other helpers at the    #
#    scope of a namespace), thus local to a unit, and GCC rejects a module    #
#    whose names expose them (the inline code of ADS that calls them); in     #
#    the copies they are inline with no static, which Highway names as safe   #
#    for the modules. ads_hwy_module(<out> <inc> <ok>) writes into <out>/hwy  #
#    each header of <inc>/hwy that has such a static, with                    #
#      - "#define HWY_API static " written "#define HWY_API ";                #
#      - "static " dropped at the start of a line (the scope of a namespace,  #
#        which Highway does not indent);                                      #
#      - "static HWY_INLINE", "static HWY_API" and "static constexpr" without #
#        static in the lines of a macro (those that end in a backslash),      #
#        which define functions at the scope of a namespace.                  #
#    <ok> is TRUE if <inc>/hwy/base.h has the line of HWY_API, FALSE (and     #
#    nothing is written) otherwise. <out> goes on the include path of the     #
#    module before <inc>, and the headers that are not copied are found in    #
#    <inc>; the units that include the headers of ADS are compiled on those   #
#    of Highway as they are. CMakeLists.txt and ADSConfig.cmake include it.   #
# --------------------------------------------------------------------------- #

function(ads_hwy_module out inc ok)
    set(${ok} FALSE PARENT_SCOPE)
    if (NOT EXISTS ${inc}/hwy/base.h)
        return()
    endif ()
    file(READ ${inc}/hwy/base.h _text)
    if (NOT _text MATCHES "\n#define HWY_API static ")
        return()
    endif ()
    file(GLOB_RECURSE _hdrs RELATIVE ${inc} ${inc}/hwy/*.h)
    foreach (_hdr IN LISTS _hdrs)
        file(READ ${inc}/${_hdr} _text)
        set(_text "\n${_text}")
        set(_old "${_text}")
        string(REPLACE "\n#define HWY_API static " "\n#define HWY_API "
               _text "${_text}")
        string(REGEX REPLACE "\nstatic " "\n" _text "${_text}")
        # twice, as a match takes the end of its line, which is the start
        # of the next one
        foreach (_pass 1 2)
            string(REGEX REPLACE
                "\n( *)static (HWY_INLINE|HWY_API|constexpr)([^\n]*\\\\)\n"
                "\n\\1\\2\\3\n" _text "${_text}")
        endforeach ()
        if (NOT _text STREQUAL _old)
            string(SUBSTRING "${_text}" 1 -1 _text)
            file(WRITE ${out}/${_hdr} "${_text}")
        endif ()
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                     ${inc}/${_hdr})
    endforeach ()
    set(${ok} TRUE PARENT_SCOPE)
endfunction()

# --------------------------------------------------------------------------- #
