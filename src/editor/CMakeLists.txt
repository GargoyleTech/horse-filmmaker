# Editor targets: Qt 6 (ifm.dll + sfm_widgets.dll), VGUI fallback (ifm_vgui.dll), pet.dll, vp.pyd, valve_pyd.pyd

set(ED_HOST "${CMAKE_CURRENT_SOURCE_DIR}/host")
set(ED_ABI "${CMAKE_CURRENT_SOURCE_DIR}/abi")
set(ED_CORE "${CMAKE_CURRENT_SOURCE_DIR}/core")
set(ED_QT "${CMAKE_CURRENT_SOURCE_DIR}/qt")
set(ED_VGUI "${CMAKE_CURRENT_SOURCE_DIR}/vgui")
set(ED_VGUI_MOD "${CMAKE_CURRENT_SOURCE_DIR}/vgui_modern")
set(ED_PLUG "${CMAKE_CURRENT_SOURCE_DIR}/plugins")
set(ED_PY "${CMAKE_CURRENT_SOURCE_DIR}/python_ext")

set(MV_PRE "${CMAKE_SOURCE_DIR}/src/movie/movieobjects/pre.h")
set(ED_HOST_INC
    "${ED_HOST}"
    "${ED_HOST}/ops"
    "${ED_ABI}"
    "${ED_CORE}"
    "${ED_QT}"
    "${CMAKE_SOURCE_DIR}/src/movie/sfm_movie_host"
    "${CMAKE_SOURCE_DIR}/src/movie/session_convert"
    "${CMAKE_SOURCE_DIR}/src/public/materialsystem"
    "${CMAKE_SOURCE_DIR}/src/public/toolframework"
    "${CMAKE_SOURCE_DIR}/src/public/vgui_controls"
    "${CMAKE_SOURCE_DIR}/src/games/common/headers/game/shared"
    "${CMAKE_SOURCE_DIR}/src/games/common/headers/game/client"
)

# -----------------------------------------------------------------------------
# 1. Qt 6 MOC + script_api.inc generation
# -----------------------------------------------------------------------------
set(QT_GEN "${CMAKE_CURRENT_BINARY_DIR}/qt_gen")
file(MAKE_DIRECTORY "${QT_GEN}")
set(QT6_MOC "${SFM_QT6_DIR}/bin/moc.exe")

# script_api.inc
set(QT_SCRIPT_API "${QT_GEN}/script_api.inc")
file(GLOB QT_SCRIPT_PYS "${ED_QT}/script_*.py" "${ED_QT}/script_api.py")
add_custom_command(
    OUTPUT "${QT_SCRIPT_API}"
    COMMAND Python3::Interpreter -B "${CMAKE_SOURCE_DIR}/cmake/gen_qt_boundary.py" script-api
            --qt-dir "${ED_QT}" --out "${QT_SCRIPT_API}"
    DEPENDS ${QT_SCRIPT_PYS} "${CMAKE_SOURCE_DIR}/cmake/gen_qt_boundary.py"
    COMMENT "Generating script_api.inc"
)

# MOC files for Qt 6 editor
function(sfm_qt6_moc input_file output_name extra_args)
    set(out_moc "${QT_GEN}/${output_name}")
    add_custom_command(
        OUTPUT "${out_moc}"
        COMMAND "${QT6_MOC}" ${extra_args} "${input_file}" -o "${out_moc}"
        DEPENDS "${input_file}"
        COMMENT "MOC ${output_name}"
    )
    list(APPEND QT6_MOC_OUTPUTS "${out_moc}")
    set(QT6_MOC_OUTPUTS "${QT6_MOC_OUTPUTS}" PARENT_SCOPE)
endfunction()

sfm_qt6_moc("${ED_QT}/editor.cpp" "editor.moc" "")
foreach(_h console.h timeline.h viewport.h panels.h script_window.h)
    string(REPLACE ".h" ".moc" _moc "${_h}")
    sfm_qt6_moc("${ED_QT}/${_h}" "${_moc}" "-i")
endforeach()
foreach(_inl sequence.inl model_browser.inl gobo.inl tfitems.inl storyboard.inl)
    string(REPLACE ".inl" ".moc" _moc "${_inl}")
    sfm_qt6_moc("${ED_QT}/${_inl}" "${_moc}" "-i")
endforeach()
sfm_qt6_moc("${ED_QT}/qtwidgets/tabbedstyle.h" "tabbedstyle.moc" "")
sfm_qt6_moc("${ED_QT}/qtwidgets/tabbedwindow_tabbarstyle.h" "tabbedwindow_tabbarstyle.moc" "")

# -----------------------------------------------------------------------------
# 2. Pure C++17 sfm_editor_core (dual-CRT: /MD for Qt6, /MT for Modern VGUI)
# -----------------------------------------------------------------------------
set(SFM_EDITOR_CORE_SOURCES
    "${ED_CORE}/base/core_util.cpp"
    "${ED_CORE}/base/core_process.cpp"
    "${ED_CORE}/base/core_ini.cpp"
    "${ED_CORE}/base/wic_image.cpp"
    "${ED_CORE}/math/time_display.cpp"
    "${ED_CORE}/doc/session_upgrade.cpp"
    "${ED_CORE}/doc/dmx_writer.cpp"
    "${ED_CORE}/doc/options_core.cpp"
    "${ED_CORE}/doc/dmx_ops.cpp"
    "${ED_CORE}/doc/session_state.cpp"
    "${ED_CORE}/media/audio_mixer.cpp"
    "${ED_CORE}/media/video_export.cpp"
    "${ED_CORE}/anim/anim_engine.cpp"
    "${ED_CORE}/script/script_core.cpp"
    "${ED_CORE}/viewmodel/editor_controller.cpp"
    "${QT_SCRIPT_API}"
)

function(sfm_add_editor_core target_name runtime_lib)
    add_library(${target_name} STATIC ${SFM_EDITOR_CORE_SOURCES})
    set_target_properties(${target_name} PROPERTIES
        MSVC_RUNTIME_LIBRARY "${runtime_lib}"
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )
    target_include_directories(${target_name}
        PUBLIC "${ED_CORE}"
        PRIVATE
            "${ED_ABI}"
            "${QT_GEN}"
            "${CMAKE_SOURCE_DIR}/src/movie/session_convert"
            "${CMAKE_SOURCE_DIR}/thirdparty/python27/Include"
            "${CMAKE_SOURCE_DIR}/thirdparty/python27/PC"
    )
    target_compile_definitions(${target_name} PRIVATE
        WIN32 _WIN64 _WINDOWS NOMINMAX _CRT_SECURE_NO_WARNINGS NDEBUG
    )
    target_compile_options(${target_name} PRIVATE /O2 /EHsc /utf-8 /Z7)
endfunction()

sfm_add_editor_core(sfm_editor_core_md MultiThreadedDLL)
sfm_add_editor_core(sfm_editor_core_mt MultiThreaded)

# Object libraries for /MD sfm_widgets and /MT ifm (Qt 6)
add_library(sfm_widgets_objs OBJECT
    "${ED_QT}/editor.cpp"
    "${ED_QT}/qt_style.cpp"
    "${ED_QT}/script_runtime.cpp"
    ${QT6_MOC_OUTPUTS}
    "${QT_SCRIPT_API}"
)
sfm_configure_qt_target(sfm_widgets_objs)
target_compile_definitions(sfm_widgets_objs PRIVATE SFM_EDITOR_FRONTEND)
target_include_directories(sfm_widgets_objs PRIVATE
    "${QT_GEN}"
    "${ED_ABI}"
    "${ED_CORE}"
    "${ED_QT}"
    "${ED_HOST}"
    "${CMAKE_SOURCE_DIR}/src/movie/session_convert"
    "${CMAKE_SOURCE_DIR}/thirdparty/python27/Include"
    "${CMAKE_SOURCE_DIR}/thirdparty/python27/PC"
)

add_library(ifm_qt_objs OBJECT
    "${ED_HOST}/movie.cpp"
    "${ED_HOST}/frontend_loader.cpp"
    "${ED_HOST}/lights.cpp"
    "${ED_HOST}/models.cpp"
    "${ED_HOST}/overlays.cpp"
    "${ED_HOST}/puppet_constraints.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/jigglebones.cpp"
    "${CMAKE_SOURCE_DIR}/src/render/studiorender/studio_interfaces.cpp"
)
sfm_configure_source_target(ifm_qt_objs STD 17)
target_include_directories(ifm_qt_objs PRIVATE ${ED_HOST_INC})
target_compile_definitions(ifm_qt_objs PRIVATE SFM_QT_EDITOR SFM_EDITOR_HOST)
target_compile_options(ifm_qt_objs PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /FI${MV_PRE}>)
set_source_files_properties(
    "${ED_HOST}/models.cpp" "${ED_HOST}/puppet_constraints.cpp" "${CMAKE_SOURCE_DIR}/src/core/public_src/jigglebones.cpp"
    PROPERTIES COMPILE_OPTIONS "/EHsc;/FI${MV_PRE};/FIstudio.h"
)
set_source_files_properties("${CMAKE_SOURCE_DIR}/src/render/studiorender/studio_interfaces.cpp" PROPERTIES
    COMPILE_OPTIONS "/FItier0/platform.h;/FItier0/threadtools.h;/FItier1/utllinkedlist.h;/FImathlib/ssemath.h;/FIstudio.h"
)

# -----------------------------------------------------------------------------
# 3. Dynamic frontend DLLs (sfm_widgets.dll, sfm_vgui.dll) & host (ifm.dll)
# -----------------------------------------------------------------------------
add_library(sfm_widgets SHARED $<TARGET_OBJECTS:sfm_widgets_objs>)
set_target_properties(sfm_widgets PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreadedDLL"
    OUTPUT_NAME sfm_widgets
)
target_link_directories(sfm_widgets PRIVATE "${SFM_QT6_DIR}/lib")
target_link_options(sfm_widgets PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(sfm_widgets PRIVATE
    sfm_editor_core_md
    sfm_version
    python27
    Qt6Core Qt6Gui Qt6Widgets Qt6Core5Compat
    bcrypt windowscodecs
    user32 gdi32 shell32 winmm ole32 oleaut32 advapi32 comdlg32 uuid
)

set(VGUI_MOD_UI_SRCS
    "${ED_VGUI_MOD}/vgui_app.cpp"
    "${ED_VGUI_MOD}/vgui_workspace.cpp"
    "${ED_VGUI_MOD}/vgui_viewport.cpp"
    "${ED_VGUI_MOD}/vgui_timeline.cpp"
    "${ED_VGUI_MOD}/vgui_ase.cpp"
    "${ED_VGUI_MOD}/vgui_tools.cpp"
)
add_library(sfm_vgui SHARED
    "${ED_VGUI_MOD}/vgui_frontend_entry.cpp"
    "${ED_VGUI_MOD}/vgui_memoverride.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/filesystem_helpers.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/vgui_controls/vgui_controls.cpp"
    ${VGUI_MOD_UI_SRCS}
    $<TARGET_OBJECTS:vgui_localize_controls>
    $<TARGET_OBJECTS:sfm_interfaces>
)
sfm_configure_source_target(sfm_vgui STD 17)
set_target_properties(sfm_vgui PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded"
    OUTPUT_NAME sfm_vgui
)
target_include_directories(sfm_vgui PRIVATE
    "${ED_VGUI_MOD}"
    "${ED_ABI}"
    "${ED_CORE}"
    "${CMAKE_SOURCE_DIR}/src/movie/session_convert"
    "${CMAKE_SOURCE_DIR}/src/public/vgui_controls"
)
target_compile_definitions(sfm_vgui PRIVATE SFM_EDITOR_FRONTEND _USRDLL _WINDOWS TIER1_STATIC_LIB NOMINMAX NDEBUG)
target_compile_options(sfm_vgui PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /utf-8>)
set_source_files_properties(${VGUI_MOD_UI_SRCS} "${CMAKE_SOURCE_DIR}/src/core/public_src/vgui_controls/vgui_controls.cpp" PROPERTIES
    COMPILE_OPTIONS "/EHsc;/utf-8;/FItier0/platform.h;/FItier0/basetypes.h;/FIvgui/VGUI.h;/FItier0/threadtools.h"
)
target_link_options(sfm_vgui PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(sfm_vgui PRIVATE
    sfm_editor_core_mt
    vgui_controls
    dmxloader
    tier3 tier2 tier1 tier1extra mathlib
    tier0 vstdlib
    python27
    bcrypt windowscodecs winmm ole32 oleaut32 user32 gdi32 shell32 advapi32 uuid comdlg32 rpcrt4
)

add_library(ifm SHARED
    $<TARGET_OBJECTS:ifm_qt_objs>
    $<TARGET_OBJECTS:vstdlib_heap>
)
set_target_properties(ifm PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded"
    OUTPUT_NAME ifm
)
target_link_options(ifm PRIVATE /EXPORT:CreateInterface /OPT:REF /INCREMENTAL:NO)
target_link_libraries(ifm PRIVATE
    bonesetup s3tcencode sfm_movie_host sfmobjects movieobjects datamodel
    tier1 tier2 tier3 mathlib bitmap vtf appframework tier1extra
    tier0 vstdlib sfm_version
    user32 kernel32 gdi32 shell32 winmm ole32 oleaut32 advapi32 ws2_32 comdlg32 uuid rpcrt4
)

# -----------------------------------------------------------------------------
# 4. pet.dll (empty phoneme extractor plugin)
# -----------------------------------------------------------------------------
add_library(pet SHARED "${ED_PLUG}/empty_pet.cpp")
sfm_configure_source_target(pet)
target_link_options(pet PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)

# -----------------------------------------------------------------------------
# 5. Python 2.7 extensions (vp.pyd, valve_pyd.pyd)
# -----------------------------------------------------------------------------
add_library(vp SHARED "${ED_PY}/vp.c")
set_target_properties(vp PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreadedDLL"
    OUTPUT_NAME vp
    SUFFIX ".pyd"
)
target_include_directories(vp PRIVATE "${CMAKE_SOURCE_DIR}/thirdparty/python27/Include" "${CMAKE_SOURCE_DIR}/thirdparty/python27/PC")
target_compile_definitions(vp PRIVATE WIN32 _WIN64 NDEBUG)
target_compile_options(vp PRIVATE /O2 /W0)
target_link_libraries(vp PRIVATE python27)

add_library(valve_pyd SHARED
    "${ED_PY}/valve_pyd.cpp"
    "${ED_PY}/appframework_wrap.cpp"
    "${ED_PY}/mathlib_wrap.cpp"
    "${ED_PY}/misc_wrap.cpp"
    "${ED_PY}/tier1_wrap.cpp"
)
set_target_properties(valve_pyd PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreadedDLL"
    OUTPUT_NAME valve_pyd
    SUFFIX ".pyd"
)
target_include_directories(valve_pyd PRIVATE
    "${ED_PY}"
    "${CMAKE_SOURCE_DIR}/thirdparty/python27/Include"
    "${CMAKE_SOURCE_DIR}/thirdparty/python27/PC"
    "${CMAKE_SOURCE_DIR}/src/public"
    "${CMAKE_SOURCE_DIR}/src/public/tier0"
    "${CMAKE_SOURCE_DIR}/src/public/tier1"
    "${CMAKE_SOURCE_DIR}/src/public/mathlib"
)
target_compile_definitions(valve_pyd PRIVATE WIN32 _WIN64 _WINDOWS COMPILER_MSVC COMPILER_MSVC64 NDEBUG _CRT_SECURE_NO_WARNINGS)
target_compile_options(valve_pyd PRIVATE /O2 /EHsc /W0)
target_link_libraries(valve_pyd PRIVATE python27)

# -----------------------------------------------------------------------------
# 6. Legacy VGUI IFM fallback (ifm_vgui.dll)
# -----------------------------------------------------------------------------
if(SFM_BUILD_VGUI_FALLBACK)
    set(VGUI_SHARED_INC
        "${ED_VGUI}/doc_hdrs"
        "${ED_VGUI}/clip_hdrs"
        "${ED_VGUI}/compat"
        "${ED_VGUI}"
        "${CMAKE_SOURCE_DIR}/src/public/materialsystem"
        "${CMAKE_SOURCE_DIR}/src/public/toolframework"
        "${CMAKE_SOURCE_DIR}/src/public/vgui_controls"
        "${ED_VGUI}/ifm_src/document"
        "${ED_VGUI}/ifm_src"
        "${ED_VGUI}/ifm_src/include"
        "${CMAKE_SOURCE_DIR}/src/games/common/headers/game/shared"
        "${CMAKE_SOURCE_DIR}/src/games/common/headers/game/client"
        "${ED_VGUI}/dme_controls_hdrs"
        "${ED_VGUI}/toolutils_hdrs"
    )

    function(sfm_configure_ifm_vgui_lib target)
        sfm_configure_source_target(${target} STD 17)
        target_include_directories(${target} BEFORE PRIVATE
            "${ED_VGUI}/doc_hdrs"
            "${ED_VGUI}/clip_hdrs"
            "${ED_VGUI}/compat"
            "${ED_VGUI}"
            "${ED_VGUI}/ifm_src/document"
            "${ED_VGUI}/ifm_src"
        )
        target_include_directories(${target} PRIVATE ${VGUI_SHARED_INC})
        target_compile_definitions(${target} PRIVATE _LIB IFM TOOLFRAMEWORK)
        target_compile_options(${target} PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:/EHsc /Zc:twoPhase- /FI${ED_VGUI}/pre.h /FIstudio.h>
        )
    endfunction()

    # ifm_document.lib
    set(DOC_UNITS
        dmegameparticlesystem dmeparticlesystem dmegametempent dmehslgrainfxclip
        dmeenginepostfxclip dmecolorcorrectionfxclip dmegamecommand
        getmapfiledependencies_1f0d10 shared/getmapdependencies_1f1080
        movie_support r11_deps document/r11_particles
        shared/matrix_invert shared/matrix_uniform_scale session_model
        viewport/csfmsession/createcamera moviemaker
        document/session_init document/session_lifecycle moviedoc
        src/ifmtool/session_settings src/ifmtool/session_export_defaults
        src/ifmtool/session_render_settings src/ifmtool/session_time_selection
    )
    list(TRANSFORM DOC_UNITS PREPEND "${ED_VGUI}/document/")
    list(TRANSFORM DOC_UNITS APPEND ".cpp")
    add_library(ifm_document STATIC ${DOC_UNITS} "${ED_VGUI}/document/moviedoc_time_r6.cpp")
    sfm_configure_ifm_vgui_lib(ifm_document)

    # toolutils.lib
    set(TU_UNITS
        attributeelementchoicelist basepropertiescontainer basestatusbar basetoolsystem
        choice_bool choice_int choice_string consolepage dmecontrols miniviewport
        recentfilelist registry savewindowpositions scripteditorpanel
        tool_access tool_connect tool_create tool_globals tool_state
        tooleditmenubutton toolfilemenubutton toolhelpmenubutton toolmenubar
        toolmenubutton toolswitchmenubutton toolui vgui_controls vgui_tools
    )
    list(TRANSFORM TU_UNITS PREPEND "${ED_VGUI}/toolutils/")
    list(TRANSFORM TU_UNITS APPEND ".cpp")
    add_library(toolutils STATIC ${TU_UNITS})
    sfm_configure_ifm_vgui_lib(toolutils)

    # ifm_services.lib
    add_library(ifm_services STATIC
        "${ED_VGUI}/services/sentence.cpp"
        "${ED_VGUI}/services/phonemeconverter.cpp"
        "${ED_VGUI}/services/statusbarcolorpicker.cpp"
        "${ED_VGUI}/services/statusbar.cpp"
        "${ED_VGUI}/services/python_map.cpp"
        "${ED_VGUI}/services/python_services.cpp"
    )
    sfm_configure_ifm_vgui_lib(ifm_services)
    target_include_directories(ifm_services PRIVATE
        "${CMAKE_SOURCE_DIR}/thirdparty/python27/Include"
        "${CMAKE_SOURCE_DIR}/thirdparty/python27/PC"
    )

    # ifm_panels.lib
    set(PN_UNITS
        toolviewportpage toolviewportbase toolviewportfullscreenpage viewportarea
        infopage 3dcameratool 3dmovetransformtool base3dviewporttool dmetransformpath
        clipscrubber timecode clipplayer sfm_renderutils transformmanipulator
        mousedragoperation timeselectionops timeselectionuipanel dmearcballrenderable
    )
    list(TRANSFORM PN_UNITS PREPEND "${ED_VGUI}/panels/")
    list(TRANSFORM PN_UNITS APPEND ".cpp")
    add_library(ifm_panels STATIC ${PN_UNITS})
    sfm_configure_ifm_vgui_lib(ifm_panels)
    target_include_directories(ifm_panels BEFORE PRIVATE "${ED_VGUI}/compat_panels")

    # ifm_puppet.lib
    set(PP_UNITS dmepuppet dmepuppetcollide puppet_bones jigglebones viewport controls panel_settings)
    list(TRANSFORM PP_UNITS PREPEND "${ED_VGUI}/puppet/")
    list(TRANSFORM PP_UNITS APPEND ".cpp")
    add_library(ifm_puppet STATIC ${PP_UNITS})
    sfm_configure_ifm_vgui_lib(ifm_puppet)
    target_include_directories(ifm_puppet BEFORE PRIVATE "${ED_VGUI}/puppet" "${ED_VGUI}/compat_puppet")
    set_source_files_properties("${ED_VGUI}/puppet/panel_settings.cpp" PROPERTIES
        INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/src/public;${CMAKE_SOURCE_DIR}/src/public/tier0;${CMAKE_SOURCE_DIR}/src/public/tier1"
    )

    # ifm_clip.lib
    add_library(ifm_clip STATIC
        "${ED_VGUI}/clip/clip.cpp"
        "${ED_VGUI}/clip/support.cpp"
        "${ED_VGUI}/clip/document.cpp"
        "${ED_VGUI}/clip/attributeelementchoicelist.cpp"
    )
    sfm_configure_ifm_vgui_lib(ifm_clip)

    # ifm_dmx_ui.lib
    add_library(ifm_dmx_ui STATIC
        "${ED_VGUI}/dmx_ui/scripteditorpage.cpp"
        "${ED_VGUI}/dmx_ui/filelistmanager.cpp"
    )
    sfm_configure_ifm_vgui_lib(ifm_dmx_ui)

    # ifm_timeline_ui.lib
    set(TL_UNITS
        make_room ifm_edgethumb clipbrowserpage clipbrowserclientarea
        clipeditorbasepage clipeditorstoryboardpage clipeditortimelinepage
        cliptimeline trackgroupsplitter trackgroupvisibilitypanel
        grapheditorpanel animsettimelineoverlaypanel mousemessageforwardingpanel
        ifm_dragdrop ifm_mouseoperations ifm_inoutthumb rollstickhelper
        setsoundnamedialog filmstrippanel grapheditortoolbar dmelogeditpanel
        controller
    )
    list(TRANSFORM TL_UNITS PREPEND "${ED_VGUI}/timeline/")
    list(TRANSFORM TL_UNITS APPEND ".cpp")
    add_library(ifm_timeline_ui STATIC
        ${TL_UNITS}
        "${ED_VGUI}/timeline/events.cpp"
    )
    sfm_configure_ifm_vgui_lib(ifm_timeline_ui)
    target_include_directories(ifm_timeline_ui PRIVATE "${ED_VGUI}/timeline")

    # ifm_anim.lib
    set(AN_UNITS
        dmanimutils animationseteditorcontroller animationseteditor
        baseanimationseteditorcontroller baseanimationseteditor
        baseanimsetattributesliderpanel baseanimsetpresetfaderpanel
        baseanimsetcontrolgrouppanel dmepicker attributeslider presetpicker
        animsetpresetfaderpanel animationsetcreatedialog createsfmanimation
        animsetattributesliderpanel scenetokenprocessor callbacks
        dmepresetgroupeditorpanel dmechannel
    )
    list(TRANSFORM AN_UNITS PREPEND "${ED_VGUI}/anim/")
    list(TRANSFORM AN_UNITS APPEND ".cpp")
    add_library(ifm_anim STATIC ${AN_UNITS})
    sfm_configure_ifm_vgui_lib(ifm_anim)
    target_include_directories(ifm_anim PRIVATE "${ED_VGUI}/anim" "${ED_VGUI}/ifm_src/animset")

    # ifm_videocache.lib
    add_library(ifm_videocache STATIC
        "${ED_VGUI}/videocache/videocachectrl.cpp"
        "${ED_VGUI}/videocache/qtremotematerial.cpp"
        "${ED_VGUI}/videocache/socketlib.cpp"
        "${ED_VGUI}/videocache/appinstance.cpp"
    )
    sfm_configure_ifm_vgui_lib(ifm_videocache)
    target_include_directories(ifm_videocache PRIVATE "${ED_VGUI}/videocache/socketlib_hdrs")
    target_compile_definitions(ifm_videocache PRIVATE WIN32_LEAN_AND_MEAN _WINSOCK_DEPRECATED_NO_WARNINGS)

    # ifm_controls.lib
    set(IC_UNITS
        controls dmepanel dmepicker soundpicker elementpropertiestree presetpicker
        attributewidgetfactory baseattributepanel attributetextentry
        attributetextpanel attributebooleanpanel attributeelementpanel
        attributecolorpickerpanel baseattributechoicepanel
        attributeboolchoicepanel attributeintchoicepanel attributestringchoicepanel
    )
    list(TRANSFORM IC_UNITS PREPEND "${ED_VGUI}/controls/")
    list(TRANSFORM IC_UNITS APPEND ".cpp")
    add_library(ifm_controls STATIC ${IC_UNITS})
    sfm_configure_ifm_vgui_lib(ifm_controls)

    # ifm_vgui_localize (tooleditmenubutton & toolhelpmenubutton + localize controls)
    add_library(ifm_vgui_localize OBJECT
        "${ED_VGUI}/localize/buildmodedialog.cpp"
        "${ED_VGUI}/localize/combobox.cpp"
        "${ED_VGUI}/localize/frame.cpp"
        "${ED_VGUI}/localize/label.cpp"
        "${ED_VGUI}/localize/listpanel.cpp"
        "${ED_VGUI}/localize/progressbar.cpp"
        "${ED_VGUI}/localize/richtext.cpp"
        "${ED_VGUI}/localize/textimage.cpp"
        "${ED_VGUI}/toolutils/tooleditmenubutton.cpp"
        "${ED_VGUI}/toolutils/toolhelpmenubutton.cpp"
    )
    sfm_configure_ifm_vgui_lib(ifm_vgui_localize)
    target_include_directories(ifm_vgui_localize BEFORE PRIVATE "${ED_VGUI}/localize/compat")
    target_compile_options(ifm_vgui_localize PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FI${ED_VGUI}/localize/compat/vgui/ilocalize.h>)

    # ifm_vgui.dll
    add_library(ifm_vgui SHARED
        "${ED_VGUI}/ui_entry.cpp"
        "${ED_VGUI}/ui_memoverride.cpp"
        "${ED_VGUI}/toolutils/tool_main.cpp"
        "${ED_VGUI}/ifm_ui.cpp"
        "${ED_VGUI}/document/movielayoff.cpp"
        "${ED_VGUI}/document/document/posterlayoff.cpp"
        "${ED_VGUI}/setclipnamedialog.cpp"
        "${ED_VGUI}/setprogressiverefinementdialog.cpp"
        "${CMAKE_SOURCE_DIR}/src/core/public_src/filesystem_helpers.cpp"
        $<TARGET_OBJECTS:ifm_vgui_localize>
        $<TARGET_OBJECTS:sfm_interfaces>
    )
    sfm_configure_ifm_vgui_lib(ifm_vgui)
    set_target_properties(ifm_vgui PROPERTIES OUTPUT_NAME ifm_vgui)
    target_include_directories(ifm_vgui PRIVATE
        "${CMAKE_SOURCE_DIR}/thirdparty/python27/Include"
        "${CMAKE_SOURCE_DIR}/thirdparty/python27/PC"
    )
    target_link_options(ifm_vgui PRIVATE
        /OPT:REF /OPT:ICF /INCREMENTAL:NO
        /EXPORT:CreateInterface
        /EXPORT:IFM_LoadCommandLineSession
        /EXPORT:IFM_LoadSession
        /EXPORT:IFM_BeginCommandLineLayoff
    )
    target_link_libraries(ifm_vgui PRIVATE
        ifm_services ifm_panels ifm_dmx_ui ifm_controls particlequery
        ifm_document dmserializers movieobjects sfmobjects datamodel
        vgui_controls matsys_controls mathlib bitmap tier3 tier2 tier1 tier1extra
        appframework vtf jpeglib bzip2 dmxloader python27
        bonesetup particles s3tcencode ifm_puppet ifm_clip ifm_videocache
        ifm_anim ifm_timeline_ui toolutils
        tier0 vstdlib
        user32 gdi32 shell32 winmm advapi32 ole32 oleaut32 ws2_32 comdlg32 uuid rpcrt4
    )
endif()
