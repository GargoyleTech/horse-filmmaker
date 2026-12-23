# Movie, DMX, Bonesetup, Particles, Choreo, Raytrace, and Session Converter targets

set(MV_PRE "${CMAKE_CURRENT_SOURCE_DIR}/movieobjects/pre.h")
set(MV_PUB_INC
    "${CMAKE_SOURCE_DIR}/src/public/materialsystem"
    "${CMAKE_SOURCE_DIR}/src/public/toolframework"
    "${CMAKE_SOURCE_DIR}/src/public/vgui_controls"
)

# -----------------------------------------------------------------------------
# dmxloader (static, /MT)
# -----------------------------------------------------------------------------
set(DL "${CMAKE_CURRENT_SOURCE_DIR}/dmxloader")
add_library(dmxloader STATIC
    "${DL}/dmxattribute.cpp"
    "${DL}/dmxelement.cpp"
    "${DL}/dmxloader.cpp"
    "${DL}/dmxloadertext.cpp"
    "${DL}/dmxserializationdictionary.cpp"
    "${DL}/utlsoacontainer_serialization.cpp"
)
sfm_configure_source_target(dmxloader)
target_include_directories(dmxloader PRIVATE "${DL}")
target_compile_definitions(dmxloader PRIVATE _LIB DMXLOADER_LIB)

# -----------------------------------------------------------------------------
# datamodel (static, /MT)
# -----------------------------------------------------------------------------
set(DM "${CMAKE_CURRENT_SOURCE_DIR}/datamodel")
set(DM_UNITS
    clipboardmanager datamodel dependencygraph dmattribute dmconnect
    dmelement dmelementdictionary dmelementfactoryhelper dmelementframework
    dmserializerbinary dmserializerkeyvalues dmserializerkeyvalues2
    undomanager
)
list(TRANSFORM DM_UNITS PREPEND "${DM}/")
list(TRANSFORM DM_UNITS APPEND ".cpp")

add_library(datamodel STATIC ${DM_UNITS})
sfm_configure_source_target(datamodel)
target_include_directories(datamodel PRIVATE "${DM}")
target_compile_definitions(datamodel PRIVATE _LIB DATAMODEL_LIB)
target_compile_options(datamodel PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier1/utllinkedlist.h>)

# -----------------------------------------------------------------------------
# dmserializers (static, /MT)
# -----------------------------------------------------------------------------
set(DS "${CMAKE_CURRENT_SOURCE_DIR}/dmserializers")
set(DS_UNITS
    dmebaseimporter dmserializers importactbusy importcommentary
    importkeyvaluebase importmks importsfmv1 importsfmv2 importsfmv3
    importsfmv4 importsfmv5 importsfmv6 importsfmv7 importsfmv8
    importsfmv9 importtex importvmf importvmt
)
list(TRANSFORM DS_UNITS PREPEND "${DS}/")
list(TRANSFORM DS_UNITS APPEND ".cpp")

add_library(dmserializers STATIC ${DS_UNITS})
sfm_configure_source_target(dmserializers STD 17)
target_include_directories(dmserializers PRIVATE "${DS}" ${MV_PUB_INC})
target_compile_definitions(dmserializers PRIVATE _LIB IFM TOOLFRAMEWORK)
target_compile_options(dmserializers PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /FIvgui/VGUI.h /FItier0/threadtools.h>)

# -----------------------------------------------------------------------------
# movieobjects (static, /MT)
# -----------------------------------------------------------------------------
set(MO "${CMAKE_CURRENT_SOURCE_DIR}/movieobjects")
set(MO_UNITS
    dmeanimationlist dmeanimationset dmeattachment dmeattributereference
    dmebookmark dmecamera dmechannel dmeclip dmecombinationoperator
    dmeconnectionoperator dmecontrolgroup dmedag dmedccmakefile
    dmeeditortypedictionary dmeexpressionoperator dmefaceset dmeflexrules
    dmegamemodel dmeinput dmejoint dmekeyboardinput dmelight dmelog
    dmemakefile dmemakefileutils dmematerial dmematerialoverlayfxclip
    dmemdl dmemdlmakefile dmemesh dmemodel dmemorphoperator dmemouseinput
    dmeoperator dmeoverlay dmepackoperators dmeparticlesystemdefinition
    dmephonememapping dmerig dmerigconstraintoperators dmerighandle
    dmeselection dmeshape dmesound dmetimeframe dmetimeselection dmetrack
    dmetrackgroup dmetransform dmetransformcontrol dmetransforminput
    dmetransformlist dmetransformoperator dmeunpackoperators
    dmeusersettings dmevertexdata dmmeshcomp dmobjserializer
    dmedrawsettings exportfacialanimation movieobjects_interfaces
    log offset studio_support
    attributeboolchoicepanel attributeintchoicepanel attributestringchoicepanel
)
list(TRANSFORM MO_UNITS PREPEND "${MO}/")
list(TRANSFORM MO_UNITS APPEND ".cpp")

add_library(movieobjects STATIC
    ${MO_UNITS}
    "${CMAKE_SOURCE_DIR}/src/core/public_src/collisionutils.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/interpolatortypes.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/phonemeconverter.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/studio.cpp"
)
sfm_configure_source_target(movieobjects STD 17)
target_include_directories(movieobjects PRIVATE "${MO}" ${MV_PUB_INC})
target_compile_definitions(movieobjects PRIVATE _LIB MOVIEOBJECTS_LIB)
target_compile_options(movieobjects PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /FI${MV_PRE}>)
set_source_files_properties(
    "${MO}/studio_support.cpp" "${MO}/dmemdl.cpp" "${MO}/dmemdlmakefile.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/collisionutils.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/studio.cpp"
    PROPERTIES COMPILE_OPTIONS "/EHsc;/FI${MV_PRE};/FImathlib/ssemath.h"
)

# -----------------------------------------------------------------------------
# sfmobjects (static, /MT)
# -----------------------------------------------------------------------------
set(SO "${CMAKE_CURRENT_SOURCE_DIR}/sfmobjects")
set(SO_UNITS
    dmegrapheditorstate dmegrapheditorcurve dmeprojectedlight
    flexcontrolbuilder grapheditor grapheditorview loggraph
    sfmanimationsetutils sfmanimsetscriptcontext sfmphonemeextractor
    sfmrigutils sfmscriptcommands sfmscriptmgr
)
list(TRANSFORM SO_UNITS PREPEND "${SO}/")
list(TRANSFORM SO_UNITS APPEND ".cpp")

add_library(sfmobjects STATIC ${SO_UNITS})
sfm_configure_source_target(sfmobjects STD 17)
target_include_directories(sfmobjects PRIVATE
    "${SO}" "${CMAKE_SOURCE_DIR}/thirdparty/python27/Include" "${CMAKE_SOURCE_DIR}/thirdparty/python27/PC"
    ${MV_PUB_INC}
)
target_compile_definitions(sfmobjects PRIVATE _LIB SFMOBJECTS_LIB)
target_compile_options(sfmobjects PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /FI${MV_PRE}>)
set_source_files_properties("${SO}/flexcontrolbuilder.cpp" PROPERTIES
    COMPILE_OPTIONS "/EHsc;/FI${MV_PRE};/FImathlib/ssemath.h"
)

# -----------------------------------------------------------------------------
# bonesetup, particles, particlequery, choreoobjects, raytrace (static, /MT)
# -----------------------------------------------------------------------------
set(BS "${CMAKE_CURRENT_SOURCE_DIR}/bonesetup")
add_library(bonesetup STATIC
    "${BS}/bone_setup.cpp"
    "${BS}/bone_ik.cpp"
    "${BS}/bone_utils.cpp"
    "${BS}/bone_attachment.cpp"
    "${BS}/bone_decode.cpp"
    "${BS}/bone_constraint.cpp"
)
sfm_configure_source_target(bonesetup)
target_include_directories(bonesetup PRIVATE "${BS}" "${CMAKE_SOURCE_DIR}/src/public/materialsystem")
target_compile_definitions(bonesetup PRIVATE _LIB IFM TOOLFRAMEWORK)
target_compile_options(bonesetup PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FIstudio.h>)

set(PT "${CMAKE_CURRENT_SOURCE_DIR}/particles")
set(PT_UNITS
    particles addbuiltin_ops builtin_constraints builtin_initializers
    builtin_particle_emitters builtin_particle_forces builtin_particle_ops
    builtin_particle_render_ops particle_snapshot particle_sort
)
list(TRANSFORM PT_UNITS PREPEND "${PT}/")
list(TRANSFORM PT_UNITS APPEND ".cpp")

add_library(particles STATIC ${PT_UNITS})
sfm_configure_source_target(particles)
target_include_directories(particles PRIVATE "${PT}" "${CMAKE_SOURCE_DIR}/src/public/materialsystem")
target_compile_definitions(particles PRIVATE _LIB IFM TOOLFRAMEWORK)

add_library(particlequery STATIC "${CMAKE_CURRENT_SOURCE_DIR}/particlequery/particlesystemquery.cpp")
sfm_configure_source_target(particlequery STD 17)
target_include_directories(particlequery PRIVATE
    "${CMAKE_SOURCE_DIR}/src/editor/vgui/ifm_src"
    "${CMAKE_SOURCE_DIR}/src/editor/vgui/ifm_src/include"
    "${CMAKE_SOURCE_DIR}/src/editor/vgui/ifm_src/elements"
    "${CMAKE_SOURCE_DIR}/src/editor/vgui/ifm_src/document"
    "${CMAKE_SOURCE_DIR}/src/games/common/headers/game/shared"
    "${CMAKE_SOURCE_DIR}/src/games/common/headers/game/client"
    ${MV_PUB_INC}
)
target_compile_definitions(particlequery PRIVATE _LIB IFM TOOLFRAMEWORK)
target_compile_options(particlequery PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /FI${CMAKE_SOURCE_DIR}/src/editor/vgui/pre.h /FIstudio.h>)

set(CH "${CMAKE_CURRENT_SOURCE_DIR}/choreoobjects")
add_library(choreoobjects STATIC
    "${CH}/choreoactor.cpp"
    "${CH}/choreochannel.cpp"
    "${CH}/choreoevent.cpp"
    "${CH}/choreoscene.cpp"
    "${CH}/sceneimage.cpp"
)
sfm_configure_source_target(choreoobjects)
target_include_directories(choreoobjects PRIVATE "${CH}" "${CMAKE_SOURCE_DIR}/src/games/common/headers/game/shared" "${CMAKE_SOURCE_DIR}/src/core/common/utils_common")
target_compile_definitions(choreoobjects PRIVATE _LIB)

set(RT "${CMAKE_CURRENT_SOURCE_DIR}/raytrace")
add_library(raytrace STATIC "${RT}/raytrace.cpp" "${RT}/trace2.cpp" "${RT}/trace3.cpp")
sfm_configure_source_target(raytrace)
target_include_directories(raytrace PRIVATE "${RT}" "${CMAKE_SOURCE_DIR}/src/core/common/utils_common")
target_compile_definitions(raytrace PRIVATE _LIB)

# -----------------------------------------------------------------------------
# sfm_movie_host (static, /MT)
# -----------------------------------------------------------------------------
set(MH "${CMAKE_CURRENT_SOURCE_DIR}/sfm_movie_host")
add_library(sfm_movie_host STATIC "${MH}/movie_host.cpp")
sfm_configure_source_target(sfm_movie_host STD 17)
target_include_directories(sfm_movie_host PRIVATE
    "${MH}"
    "${CMAKE_SOURCE_DIR}/src/editor/host"
    "${CMAKE_CURRENT_SOURCE_DIR}"
    ${MV_PUB_INC}
)
target_compile_definitions(sfm_movie_host PRIVATE _LIB)
target_compile_options(sfm_movie_host PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /FI${MV_PRE}>)

# -----------------------------------------------------------------------------
# sfm_session_convert.exe (/MT)
# -----------------------------------------------------------------------------
add_executable(sfm_session_convert "${CMAKE_CURRENT_SOURCE_DIR}/session_convert/session_convert.cpp")
sfm_configure_source_target(sfm_session_convert STD 17)
target_include_directories(sfm_session_convert PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/session_convert"
    ${MV_PUB_INC}
)
target_compile_definitions(sfm_session_convert PRIVATE IFM TOOLFRAMEWORK)
target_compile_options(sfm_session_convert PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc>)
target_sources(sfm_session_convert PRIVATE $<TARGET_OBJECTS:sfm_interfaces> $<TARGET_OBJECTS:vstdlib_heap>)
target_link_options(sfm_session_convert PRIVATE /OPT:REF /INCREMENTAL:NO)
target_link_libraries(sfm_session_convert PRIVATE
    dmserializers datamodel tier1 tier2 tier3 mathlib bitmap appframework vtf bzip2 tier1extra
    dmxloader tier0 vstdlib
    shell32 user32 advapi32 ole32 winmm ws2_32 rpcrt4 gdi32 comdlg32 uuid
)
