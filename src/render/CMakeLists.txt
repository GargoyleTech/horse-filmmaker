# Render libraries and DLLs (bitmap, vtf, s3tc, materialsystem, shaderapidx9, stdshader_dx9, stdshader_dbg, studiorender)

# -----------------------------------------------------------------------------
# bitmap (static, /MT)
# -----------------------------------------------------------------------------
set(BM "${CMAKE_CURRENT_SOURCE_DIR}/bitmap")
add_library(bitmap STATIC
    "${BM}/ati_x64.cpp"
    "${BM}/bitmap.cpp"
    "${BM}/colorconversion.cpp"
    "${BM}/floatbitmap.cpp"
    "${BM}/floatbitmap2.cpp"
    "${BM}/floatbitmap3.cpp"
    "${BM}/floatbitmap4.cpp"
    "${BM}/floatbitmap_bilateralfilter.cpp"
    "${BM}/floatcubemap.cpp"
    "${BM}/imagebyteswap.cpp"
    "${BM}/imageformat.cpp"
    "${BM}/psd.cpp"
    "${BM}/psheet.cpp"
    "${BM}/resample.cpp"
    "${BM}/texturepacker.cpp"
    "${BM}/tgaloader.cpp"
    "${BM}/tgawriter.cpp"
)
sfm_configure_source_target(bitmap)
target_include_directories(bitmap PRIVATE "${BM}")
target_compile_definitions(bitmap PRIVATE _LIB)

# -----------------------------------------------------------------------------
# vtf (static, /MT)
# -----------------------------------------------------------------------------
set(VT "${CMAKE_CURRENT_SOURCE_DIR}/vtf")
add_library(vtf STATIC
    "${VT}/s3tc_decode.cpp"
    "${VT}/vtf.cpp"
)
sfm_configure_source_target(vtf)
target_include_directories(vtf PRIVATE "${VT}")
target_compile_definitions(vtf PRIVATE _LIB "fopen=dont_use_fopen")

# -----------------------------------------------------------------------------
# sfm_s3tc & s3tcencode (static, /MT)
# -----------------------------------------------------------------------------
add_library(sfm_s3tc STATIC "${CMAKE_CURRENT_SOURCE_DIR}/s3tc/s3tc_encode.cpp")
sfm_configure_source_target(sfm_s3tc STD 17)
target_compile_definitions(sfm_s3tc PRIVATE NOMINMAX)

add_library(s3tcencode STATIC "${CMAKE_CURRENT_SOURCE_DIR}/s3tc/s3tcencode.cpp")
sfm_configure_source_target(s3tcencode)
target_include_directories(s3tcencode PRIVATE "${CMAKE_SOURCE_DIR}/src/public/bitmap")
target_compile_definitions(s3tcencode PRIVATE _LIB IFM TOOLFRAMEWORK)

# -----------------------------------------------------------------------------
# shaderlib (static, /MT)
# -----------------------------------------------------------------------------
set(MS "${CMAKE_CURRENT_SOURCE_DIR}/materialsystem")
file(GLOB SHADERLIB_SOURCES "${MS}/shaderlib/*.cpp")
add_library(shaderlib STATIC ${SHADERLIB_SOURCES})
sfm_configure_source_target(shaderlib)
target_include_directories(shaderlib PRIVATE "${MS}" "${MS}/shaderlib" "${CMAKE_SOURCE_DIR}/src/public/materialsystem")
target_compile_definitions(shaderlib PRIVATE _LIB FAST_MATERIALVAR_ACCESS)

# -----------------------------------------------------------------------------
# materialsystem.dll
# -----------------------------------------------------------------------------
set(MAT_UNITS
    ccolorcorrection cmaterial cmaterial_queuefriendly cmaterialdict
    cmaterialsubrect cmaterialsystem cmaterialvar cmatlightmaps cmatnullrendercontext
    cmatpaintmaps cmatqueuedrendercontext cmatrendercontext colorspace ctexture
    imagepacker mat_stub materialsystem_global morph occlusionquerymgr
    pch_materialsystem shadersystem subdmgr texturemanager
)
list(TRANSFORM MAT_UNITS PREPEND "${MS}/")
list(TRANSFORM MAT_UNITS APPEND ".cpp")

add_library(materialsystem SHARED
    ${MAT_UNITS}
    "${CMAKE_SOURCE_DIR}/src/core/public_src/filesystem_helpers.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(materialsystem)
target_include_directories(materialsystem PRIVATE "${MS}" "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/src/public/materialsystem")
target_compile_definitions(materialsystem PRIVATE
    _USRDLL _WINDOWS _LIB
    USE_CONVARS PROTECTED_THINGS_ENABLE
    DEFINE_MATERIALSYSTEM_INTERFACE MATERIALSYSTEM_EXPORTS
    MEMOVERRIDE_MODULE=materialsystem DLLNAME=materialsystem
)
set_source_files_properties("${CMAKE_SOURCE_DIR}/src/core/public_src/filesystem_helpers.cpp" PROPERTIES
    COMPILE_OPTIONS "/FItier0/platform.h;/FItier0/threadtools.h"
)
target_link_options(materialsystem PRIVATE /OPT:REF /INCREMENTAL:NO)
target_link_libraries(materialsystem PRIVATE
    appframework shaderlib tier1 tier2 tier3 bitmap mathlib vtf jpeglib sfm_s3tc
    tier0 vstdlib
    user32 gdi32 advapi32 winmm shell32 ole32 uuid ws2_32
)

# -----------------------------------------------------------------------------
# shaderapidx9.dll
# -----------------------------------------------------------------------------
# Both backends share Source's material snapshots, shader combos and film ABI.
# Keep the D3D11 implementation independent of Source's legacy D3D headers.
add_library(sfm_dx11 STATIC
    dx11/device.cpp
    dx11/commands.cpp
    dx11/renderer.cpp
    dx11/targets.cpp
    dx11/resources.cpp
    dx11/pipeline.cpp
    dx11/shader.cpp
    dx11/film.cpp
)
set_target_properties(sfm_dx11 PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded")
target_compile_features(sfm_dx11 PRIVATE cxx_std_17)
target_compile_definitions(sfm_dx11 PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(sfm_dx11 PRIVATE d3d11 dxgi d3dcompiler)

set(SA "${CMAKE_CURRENT_SOURCE_DIR}/shaderapidx9")
set(SA_UNITS
    cmatrixstack colorformatdx8 cvballoctracker d3d_async hardwareconfig
    meshbase meshdx8 recording sfm_frame shaderapibase shaderapidx8
    shaderdevicebase shaderdevicedx8 shadershadowdx8 texturedx8
    transitiontable vertexdecl vertexshaderdx8 wmi
    utf_helpers filesystem_helpers
)
list(TRANSFORM SA_UNITS PREPEND "${SA}/")
list(TRANSFORM SA_UNITS APPEND ".cpp")

add_library(shaderapidx9 SHARED
    ${SA_UNITS}
    "${CMAKE_SOURCE_DIR}/src/engine/videocfg/videocfg.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(shaderapidx9)
target_include_directories(shaderapidx9 PRIVATE
    "${SA}"
    "${MS}"
    "${MS}/stdshaders"
    "${CMAKE_SOURCE_DIR}/src/public/videocfg"
)
target_compile_definitions(shaderapidx9 PRIVATE
    _USRDLL _WINDOWS
    SFM_NATIVE_FRAME SHADERAPIDX9 SHADER_DLL_EXPORT USE_ACTUAL_DX
    TIER1_STATIC_LIB
    MEMOVERRIDE_MODULE=shaderapidx9 DLLNAME=shaderapidx9
)
target_link_options(shaderapidx9 PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(shaderapidx9 PRIVATE
    sfm_dx11
    tier1 tier2 tier3 vtf bitmap mathlib bzip2 appframework sfm_s3tc
    tier0 vstdlib
    "${CMAKE_SOURCE_DIR}/thirdparty/dx9sdk/lib/x64/d3dx9.lib"
    d3d9 d3dcompiler dxgi dxguid ws2_32 winmm wbemuuid
    user32 shell32 advapi32 gdi32 comdlg32 ole32 oleaut32 uuid version
)

# -----------------------------------------------------------------------------
# stdshader_dx9.dll
# -----------------------------------------------------------------------------
set(STD "${MS}/stdshaders")
set(STD_DX9_UNITS
    accumbuff4sample accumbuff5sample aftershock aftershock_helper basevsshader
    bik_dx90 black blob_dx9 blob_helper bloom blurfilterx blurfiltery
    bufferclearobeystencil_dx9 cable_dx9 cloak cloak_blended_pass_helper
    cloak_dx9_helper colorcorrection debugmorphaccumulator_dx9 debugmrttexture
    debugtextureview decalmodulate_dx9 depthoffield_dx9 depthwrite downsample
    downsample_nohdr emissive_scroll_blended_pass_helper engine_post_dx9
    eye_refract eye_refract_helper eyeglint_dx9 eyes_dx8_dx9_helper eyes_dx9
    filmdust filmgrain flesh_interior_blended_pass_helper floatcombine
    floatcombine_autoexpose floattoscreen floattoscreen_vanilla gamecontrols
    hdrcombineto16bit hdrselectrange hsl_filmgrain_pass1 hsl_filmgrain_pass2 hsv
    icesurface_dx9 icesurface_helper introscreenspaceeffect
    lightmappedgeneric_dx9 lightmappedgeneric_dx9_helper
    lightmappedpaint_dx9_helper lightmappedreflective lightshafts
    lightshafts_helper modulate_dx9 monitorscreen_dx9 morphaccumulate_dx9
    morphweight_dx9 motion_blur_dx9 multiblend multiblend_dx9_helper
    object_motion_blur_dx9 occlusion_dx9 paintblob_dx9 paintblob_helper
    parallaxtest particlelitgeneric_dx9 particlelitgeneric_dx9_helper
    particlesphere_dx9 phong_dx9_helper portal portal_refract
    portal_refract_helper portalstaticoverlay projected projected_dx9_helper
    proto_ice proto_ice_helper prototype prototype_helper refract
    refract_dx9_helper sample4x4 sample4x4_blend screenspace_general
    sfm_ambientocclusion sfm_ao_blur sfm_blurfilterx sfm_blurfiltery
    sfm_downsample sfm_integercombine sfm_shape shadow shadowbuild_dx9
    shadowmodel_dx9 shatteredglass showz sky_hdr_dx9 solidenergy_dx9
    solidenergy_dx9_helper splinerope sprite_dx9 spritecard teeth treeleaf
    unlitgeneric_dx9 unlittwotexture_dx9 vertexlitgeneric_dx9
    vertexlitgeneric_dx9_helper volume_clouds volume_clouds_helper vortwarp_dx9
    water windowimposter_dx90 wireframe_dx9 worldimposter worldtwotextureblend
    worldvertextransition worldvertextransition_dx8_helper writestencil_dx9 writez_dx9
)
list(TRANSFORM STD_DX9_UNITS PREPEND "${STD}/")
list(TRANSFORM STD_DX9_UNITS APPEND ".cpp")

add_library(stdshader_dx9 SHARED
    ${STD_DX9_UNITS}
    "${MS}/shader_dll_verify.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(stdshader_dx9)
target_include_directories(stdshader_dx9 PRIVATE
    "${STD}" "${STD}/fxctmp9" "${STD}/vshtmp9" "${MS}/shaderlib" "${MS}"
)
target_compile_definitions(stdshader_dx9 PRIVATE
    _USRDLL _WINDOWS
    STDSHADER_DX9_DLL_EXPORT SFM_NATIVE_FLASHLIGHT_BLEND SFM_NATIVE_PROP_LIGHTMAPS
    FAST_MATERIALVAR_ACCESS USE_ACTUAL_DX PROTECTED_THINGS_ENABLE
)
target_compile_options(stdshader_dx9 PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FIcctype>)
target_link_options(stdshader_dx9 PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(stdshader_dx9 PRIVATE
    shaderlib tier1 tier2 tier3 mathlib tier0 vstdlib
    user32 advapi32 version winmm shell32 ole32
)

# -----------------------------------------------------------------------------
# stdshader_dbg.dll
# -----------------------------------------------------------------------------
set(STD_DBG_UNITS
    basevsshader debugdepth debugdrawenvmapmask debugluxel
    debugnormalmap debugtangentspace fillrate
)
list(TRANSFORM STD_DBG_UNITS PREPEND "${STD}/")
list(TRANSFORM STD_DBG_UNITS APPEND ".cpp")

add_library(stdshader_dbg SHARED
    ${STD_DBG_UNITS}
    "${MS}/shader_dll_verify.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(stdshader_dbg)
target_include_directories(stdshader_dbg PRIVATE
    "${STD}" "${STD}/fxctmp9" "${STD}/vshtmp9" "${MS}/shaderlib" "${MS}"
)
target_compile_definitions(stdshader_dbg PRIVATE
    _USRDLL _WINDOWS
    STDSHADER_DBG_DLL_EXPORT SFM_NATIVE_FLASHLIGHT_BLEND SFM_NATIVE_PROP_LIGHTMAPS
    FAST_MATERIALVAR_ACCESS USE_ACTUAL_DX PROTECTED_THINGS_ENABLE
)
target_compile_options(stdshader_dbg PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FIcctype>)
target_link_options(stdshader_dbg PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(stdshader_dbg PRIVATE
    shaderlib tier1 tier2 tier3 mathlib tier0 vstdlib
    user32 advapi32 version winmm shell32 ole32
)

# -----------------------------------------------------------------------------
# studiorender.dll
# -----------------------------------------------------------------------------
set(SR "${CMAKE_CURRENT_SOURCE_DIR}/studiorender")
set(SR_UNITS
    flexrenderdata r_studio r_studiodecal r_studiodraw
    r_studiodraw_computeflexedvertex r_studioflex r_studiogettriangles
    r_studiolight r_studiosubd r_studiosubd_patches studiorender
    studiorendercontext studio_interfaces
)
list(TRANSFORM SR_UNITS PREPEND "${SR}/")
list(TRANSFORM SR_UNITS APPEND ".cpp")

add_library(studiorender SHARED ${SR_UNITS})
sfm_configure_source_target(studiorender)
target_include_directories(studiorender PRIVATE
    "${SR}" "${CMAKE_SOURCE_DIR}/src/core/common/utils_common" "${CMAKE_SOURCE_DIR}/src/public/materialsystem"
)
target_compile_definitions(studiorender PRIVATE
    _USRDLL _WINDOWS
    STUDIORENDER_EXPORTS RAD_TELEMETRY_DISABLED
    DLLNAME=studiorender MEMOVERRIDE_MODULE=studiorender
)
target_compile_options(studiorender PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:/FItier0/platform.h /FItier0/threadtools.h /FItier1/utllinkedlist.h /FImathlib/ssemath.h /FIstudio.h>
)
target_link_options(studiorender PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO /EXPORT:CreateInterface)
target_link_libraries(studiorender PRIVATE
    tier3 tier2 tier1 mathlib bitmap vtf tier0 vstdlib
    user32 gdi32 winmm shell32 ws2_32 advapi32 ole32
)
