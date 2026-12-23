# Shared MSVC x64 target configuration helpers for Source Filmmaker 64

set(SFM_PUBLIC_INC
    "${CMAKE_SOURCE_DIR}/src/public"
    "${CMAKE_SOURCE_DIR}/src/public/tier0"
    "${CMAKE_SOURCE_DIR}/src/public/tier1"
    "${CMAKE_SOURCE_DIR}/src/public/tier2"
    "${CMAKE_SOURCE_DIR}/src/public/tier3"
    "${CMAKE_SOURCE_DIR}/src/public/mathlib"
    "${CMAKE_SOURCE_DIR}/src/core/common"
    "${CMAKE_SOURCE_DIR}/thirdparty/dx9sdk/include"
)

function(sfm_configure_source_target target)
    cmake_parse_arguments(ARG "" "STD" "" ${ARGN})
    if(NOT ARG_STD)
        set(ARG_STD 14)
    endif()

    set_target_properties(${target} PROPERTIES
        MSVC_RUNTIME_LIBRARY "MultiThreaded"
        CXX_STANDARD ${ARG_STD}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )

    target_include_directories(${target} PRIVATE ${SFM_PUBLIC_INC})

    target_compile_definitions(${target} PRIVATE
        WIN32
        _WIN32
        WIN64
        X64BITS
        PLATFORM_64BITS
        COMPILER_MSVC
        COMPILER_MSVC64
        OLD_SPINRWLOCK
        NDEBUG
        _CRT_SECURE_NO_DEPRECATE
        _CRT_NONSTDC_NO_DEPRECATE
        _CRT_SECURE_NO_WARNINGS
        _DLL_EXT=.dll
        _MBCS
        VPCGAME=ifm
        VPC
    )

    target_compile_options(${target} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:/O2 /Oi /GF /Gy /GR /fp:fast /W0 /EHs-c- /Zc:strictStrings- /bigobj>
        $<$<COMPILE_LANGUAGE:C>:/O2 /Oi /GF /Gy /W0>
    )
endfunction()

function(sfm_configure_qt_target target)
    set_target_properties(${target} PROPERTIES
        MSVC_RUNTIME_LIBRARY "MultiThreadedDLL"
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )

    target_include_directories(${target} PRIVATE
        "${SFM_QT6_DIR}/include"
        "${SFM_QT6_DIR}/include/QtCore"
        "${SFM_QT6_DIR}/include/QtGui"
        "${SFM_QT6_DIR}/include/QtWidgets"
        "${SFM_QT6_DIR}/include/QtCore5Compat"
        "${SFM_QT6_CORE_PRIVATE_INC}"
    )

    target_compile_definitions(${target} PRIVATE
        WIN32
        WIN64
        QT_DLL
        QT_NO_DEBUG
        NOMINMAX
        _CRT_SECURE_NO_WARNINGS
    )

    target_compile_options(${target} PRIVATE
        /O2 /EHsc /Zc:__cplusplus /permissive- /utf-8 /bigobj
    )

    target_link_directories(${target} PRIVATE "${SFM_QT6_DIR}/lib")
    target_link_libraries(${target} PRIVATE
        Qt6Core Qt6Gui Qt6Widgets Qt6Core5Compat
    )
endfunction()

function(sfm_enable_memoverride target dllname)
    set(_mo "${target}_memoverride")
    add_library(${_mo} OBJECT "${CMAKE_SOURCE_DIR}/src/core/interfaces/memoverride.cpp")
    sfm_configure_source_target(${_mo})
    target_compile_definitions(${_mo} PRIVATE
        _USRDLL
        _WINDOWS
        "MEMOVERRIDE_MODULE=${dllname}"
        "DLLNAME=${dllname}"
    )
    target_sources(${target} PRIVATE $<TARGET_OBJECTS:${_mo}>)
endfunction()
