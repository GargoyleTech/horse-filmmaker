# Core Source runtime and static libraries

# -----------------------------------------------------------------------------
# interfaces & memoverride (OBJECT libraries reused cleanly across Source DLLs)
# -----------------------------------------------------------------------------
add_library(sfm_interfaces OBJECT "${CMAKE_CURRENT_SOURCE_DIR}/interfaces/interfaces.cpp")
sfm_configure_source_target(sfm_interfaces)

# -----------------------------------------------------------------------------
# tier0.dll
# -----------------------------------------------------------------------------
set(T0 "${CMAKE_CURRENT_SOURCE_DIR}/tier0")
file(GLOB T0_EXTENSIONS "${T0}/extensions/*.cpp")
add_library(tier0 SHARED
    "${T0}/assert_dialog.cpp"
    "${T0}/commandline.cpp"
    "${T0}/cpu.cpp"
    "${T0}/cputopology.cpp"
    "${T0}/dbg.cpp"
    "${T0}/dynfunction.cpp"
    "${T0}/etwprof.cpp"
    "${T0}/fasttimer.cpp"
    "${T0}/logging.cpp"
    "${T0}/mem.cpp"
    "${T0}/mem_helpers.cpp"
    "${T0}/memdbg.cpp"
    "${T0}/memprocessheap.cpp"
    "${T0}/memstd.cpp"
    "${T0}/memvalidate.cpp"
    "${T0}/memvirt.cpp"
    "${T0}/miniprofiler.cpp"
    "${T0}/platform.cpp"
    "${T0}/platform_independent.cpp"
    "${T0}/platwindow.cpp"
    "${T0}/pme.cpp"
    "${T0}/pmelib.cpp"
    "${T0}/progressbar.cpp"
    "${T0}/security.cpp"
    "${T0}/stackstats.cpp"
    "${T0}/stacktools.cpp"
    "${T0}/systeminformation.cpp"
    "${T0}/threadtools.cpp"
    "${T0}/tier0_strtools.cpp"
    "${T0}/tslist.cpp"
    "${T0}/unitlib.cpp"
    "${T0}/vatoms.cpp"
    "${T0}/vprof.cpp"
    "${T0}/win32consoleio.cpp"
    "${T0}/legacy_exports.cpp"
    "${T0}/minidump.cpp"
    "${T0}/dlmalloc/malloc.cpp"
    ${T0_EXTENSIONS}
    "${T0}/cpuid.cpp"
    "${T0}/donor_mutex.cpp"
    "${T0}/assert_dialog.rc"
)
sfm_configure_source_target(tier0)
target_include_directories(tier0 PRIVATE "${T0}")
target_compile_definitions(tier0 PRIVATE
    _USRDLL
    _WINDOWS
    TIER0_DLL_EXPORT
    CROSS_PLATFORM_VERSION=1
    _HAS_AUTO_PTR_ETC=1
)
target_compile_options(tier0 PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:/EHa /FImemory>
)
target_link_options(tier0 PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(tier0 PRIVATE kernel32 user32 ws2_32)

# -----------------------------------------------------------------------------
# tier1, tier1extra, tier2, tier3, appframework, mathlib (static, /MT)
# -----------------------------------------------------------------------------
set(T1 "${CMAKE_CURRENT_SOURCE_DIR}/tier1")
add_library(tier1 STATIC
    "${T1}/appinstance.cpp"
    "${T1}/bitbuf.cpp"
    "${T1}/newbitbuf.cpp"
    "${T1}/byteswap.cpp"
    "${T1}/characterset.cpp"
    "${T1}/checksum_crc.cpp"
    "${T1}/checksum_md5.cpp"
    "${T1}/checksum_sha1.cpp"
    "${T1}/circularbuffer.cpp"
    "${T1}/commandbuffer.cpp"
    "${T1}/convar.cpp"
    "${T1}/datamanager.cpp"
    "${T1}/diff.cpp"
    "${T1}/exprevaluator.cpp"
    "${T1}/generichash.cpp"
    "${T1}/interface.cpp"
    "${T1}/keyvalues.cpp"
    "${T1}/kvpacker.cpp"
    "${T1}/lzmadecoder.cpp"
    "${T1}/lzss.cpp"
    "${T1}/mempool.cpp"
    "${T1}/memstack.cpp"
    "${T1}/netadr.cpp"
    "${T1}/processor_detect.cpp"
    "${T1}/rangecheckedvar.cpp"
    "${T1}/splitstring.cpp"
    "${T1}/stringpool.cpp"
    "${T1}/strtools.cpp"
    "${T1}/tier1.cpp"
    "${T1}/tier1_logging.cpp"
    "${T1}/timeutils.cpp"
    "${T1}/uniqueid.cpp"
    "${T1}/utlbuffer.cpp"
    "${T1}/utlbufferutil.cpp"
    "${T1}/utlsoacontainer.cpp"
    "${T1}/utlstring.cpp"
    "${T1}/utlstringtoken.cpp"
    "${T1}/utlsymbol.cpp"
    "${T1}/miniprofiler_hash.cpp"
    "${T1}/memoverride_dummy.cpp"
)
sfm_configure_source_target(tier1)
target_include_directories(tier1 PRIVATE "${T1}" "${CMAKE_SOURCE_DIR}/src/public/materialsystem")
target_compile_definitions(tier1 PRIVATE _LIB TIER1_STATIC_LIB)
target_compile_options(tier1 PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/threadtools.h>)
target_link_libraries(tier1 PUBLIC tier1extra)

add_library(tier1extra STATIC "${T1}/tier1extra.cpp")
sfm_configure_source_target(tier1extra)
target_compile_definitions(tier1extra PRIVATE _LIB TIER1_STATIC_LIB)
target_compile_options(tier1extra PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/threadtools.h>)

set(T2 "${CMAKE_CURRENT_SOURCE_DIR}/tier2")
set(PUBSRC "${CMAKE_CURRENT_SOURCE_DIR}/public_src")
add_library(tier2 STATIC
    "${T2}/beamsegdraw.cpp"
    "${T2}/defaultfilesystem.cpp"
    "${T2}/fileutils.cpp"
    "${T2}/interval.cpp"
    "${T2}/keybindings.cpp"
    "${PUBSRC}/map_utils.cpp"
    "${PUBSRC}/materialsystem/materialsystemutil.cpp"
    "${T2}/meshutils.cpp"
    "${T2}/renderutils.cpp"
    "${T2}/resourceprecacher.cpp"
    "${T2}/riff.cpp"
    "${T2}/schemaclassbinding.cpp"
    "${T2}/socketcreator.cpp"
    "${T2}/soundutils.cpp"
    "${T2}/tier2.cpp"
    "${T2}/tier2_logging.cpp"
    "${T2}/tokenreader.cpp"
    "${T2}/util_init.cpp"
    "${T2}/utlstreambuffer.cpp"
    "${T2}/vconfig.cpp"
)
sfm_configure_source_target(tier2)
target_include_directories(tier2 PRIVATE "${T2}" "${CMAKE_SOURCE_DIR}/src/public/materialsystem")
target_compile_definitions(tier2 PRIVATE _LIB)
target_compile_options(tier2 PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/threadtools.h>)

set(T3 "${CMAKE_CURRENT_SOURCE_DIR}/tier3")
add_library(tier3 STATIC
    "${T3}/tier3.cpp"
    "${T3}/mdlutils.cpp"
    "${T3}/choreoutils.cpp"
    "${T3}/scenetokenprocessor.cpp"
    "${T3}/studiohdrstub.cpp"
)
sfm_configure_source_target(tier3)
target_include_directories(tier3 PRIVATE "${T3}" "${CMAKE_SOURCE_DIR}/src/public/materialsystem" "${CMAKE_SOURCE_DIR}/src/games/common/headers" "${CMAKE_SOURCE_DIR}/src/games/common/headers/game/shared")
target_compile_definitions(tier3 PRIVATE _LIB)
target_compile_options(tier3 PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/threadtools.h>)
set_source_files_properties("${T3}/studiohdrstub.cpp" "${T3}/mdlutils.cpp" PROPERTIES
    COMPILE_OPTIONS "/FImathlib/ssemath.h"
)

set(AF "${CMAKE_CURRENT_SOURCE_DIR}/appframework")
add_library(appframework STATIC
    "${AF}/appsystemgroup.cpp"
    "${PUBSRC}/filesystem_init.cpp"
    "${AF}/vguimatsysapp.cpp"
    "${AF}/matsysapp.cpp"
    "${AF}/winapp.cpp"
)
sfm_configure_source_target(appframework)
target_include_directories(appframework PRIVATE "${AF}" "${CMAKE_SOURCE_DIR}/src/public/materialsystem")
target_compile_definitions(appframework PRIVATE _LIB)
target_compile_options(appframework PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/threadtools.h>)

set(ML "${CMAKE_CURRENT_SOURCE_DIR}/mathlib")
add_library(mathlib STATIC
    "${ML}/almostequal.cpp"
    "${ML}/anorms.cpp"
    "${ML}/box_buoyancy.cpp"
    "${ML}/bumpvects.cpp"
    "${ML}/camera.cpp"
    "${ML}/cholesky.cpp"
    "${ML}/color_conversion.cpp"
    "${ML}/eigen.cpp"
    "${ML}/expressioncalculator.cpp"
    "${ML}/halton.cpp"
    "${ML}/icekey.cpp"
    "${ML}/imagequant.cpp"
    "${ML}/kdop.cpp"
    "${ML}/lightdesc.cpp"
    "${ML}/mathlib_base.cpp"
    "${ML}/planefit.cpp"
    "${ML}/polygon.cpp"
    "${ML}/polyhedron.cpp"
    "${ML}/powsse.cpp"
    "${ML}/quantize.cpp"
    "${ML}/randsse.cpp"
    "${ML}/simdvectormatrix.cpp"
    "${ML}/simplex.cpp"
    "${ML}/sparse_convolution_noise.cpp"
    "${ML}/spherical.cpp"
    "${ML}/sse.cpp"
    "${ML}/sseconst.cpp"
    "${ML}/ssenoise.cpp"
    "${ML}/vmatrix.cpp"
)
sfm_configure_source_target(mathlib)
target_include_directories(mathlib PRIVATE "${ML}")
target_compile_definitions(mathlib PRIVATE _LIB MATHLIB_LIB)

# -----------------------------------------------------------------------------
# vstdlib.dll + vstdlib_heap OBJECT
# -----------------------------------------------------------------------------
set(VS "${CMAKE_CURRENT_SOURCE_DIR}/vstdlib")
add_library(vstdlib_heap OBJECT "${VS}/heap.cpp")
sfm_configure_source_target(vstdlib_heap)
target_include_directories(vstdlib_heap PRIVATE "${VS}")
target_compile_definitions(vstdlib_heap PRIVATE VSTDLIB_DLL_EXPORT)

add_library(vstdlib SHARED
    "${VS}/coroutine.cpp"
    "${VS}/cvar.cpp"
    "${VS}/eventsystem.cpp"
    "${VS}/jobthread.cpp"
    "${VS}/keyvaluessystem.cpp"
    "${VS}/processutils.cpp"
    "${VS}/random.cpp"
    "${VS}/vcover.cpp"
    "${VS}/vstrtools.cpp"
    "${VS}/getstack.asm"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(vstdlib)
target_include_directories(vstdlib PRIVATE "${VS}")
target_compile_definitions(vstdlib PRIVATE _USRDLL _WINDOWS VSTDLIB_DLL_EXPORT)
target_link_options(vstdlib PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(vstdlib PRIVATE tier0 tier1 kernel32 user32 ws2_32 advapi32)
