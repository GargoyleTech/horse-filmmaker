# UI static libraries and DLLs (vgui_controls, matsys_controls, vgui_engine, vgui2, vguimatsurface, gameui)

set(UI_INC
    "${CMAKE_CURRENT_SOURCE_DIR}/vgui2/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/vgui2/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/vguimatsurface"
    "${CMAKE_CURRENT_SOURCE_DIR}/vgui2/vgui_surfacelib"
    "${CMAKE_SOURCE_DIR}/src/public/materialsystem"
)

# -----------------------------------------------------------------------------
# vgui_controls (static, /MT)
# -----------------------------------------------------------------------------
set(VC "${CMAKE_CURRENT_SOURCE_DIR}/vgui_controls")
set(VC_UNITS
    analogbar animatingimagepanel animationcontroller bitmapimagepanel
    buildfactoryhelper buildgroup buildmodedialog button checkbutton
    checkbuttonlist circularprogressbar combobox consoledialog controllermap
    controls cvartogglecheckbutton directoryselectdialog divider editablepanel
    expandbutton fileopendialog fileopenstatemachine
    focusnavgroup frame graphpanel html image imagelist
    imagepanel inputdialog keybindinghelpdialog keyboardeditordialog label
    listpanel listviewpanel menu menubar menubutton menuitem messagebox
    messagedialog panel panellistpanel operationfilelistframe
    progressbar progressbox propertydialog propertypage
    propertysheet querybox radiobutton richtext rotatingprogressbar
    savedocumentquery scalableimagepanel scrollableeditablepanel scrollbar
    scrollbarslider sectionedlistpanel slider splitter subrectimage textentry
    textimage tgaimagepanel togglebutton tooltip toolwindow treeview
    treeviewlistcontrol urllabel wizardpanel wizardsubpanel
)
list(TRANSFORM VC_UNITS PREPEND "${VC}/")
list(TRANSFORM VC_UNITS APPEND ".cpp")

add_library(vgui_controls STATIC ${VC_UNITS})
sfm_configure_source_target(vgui_controls)
target_include_directories(vgui_controls PRIVATE "${VC}" ${UI_INC})
target_compile_definitions(vgui_controls PRIVATE _LIB)
target_compile_options(vgui_controls PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/platform.h /FItier0/basetypes.h /FIvgui/VGUI.h /FItier0/threadtools.h>)

# -----------------------------------------------------------------------------
# matsys_controls (static, /MT)
# -----------------------------------------------------------------------------
set(MC "${CMAKE_CURRENT_SOURCE_DIR}/matsys_controls")
set(MC_UNITS
    assetpicker baseassetpicker colorpickerpanel curveeditorpanel
    gamefiletreeview manipulator matsyscontrols mdlpanel mdlpicker
    mdlsequencepicker particlepicker picker potterywheelpanel
    proceduraltexturepanel qcgenerator sequencepicker sheetsequencepanel
    tgapicker tgapreviewpanel vmtpicker vmtpreviewpanel vtfpicker
    vtfpreviewpanel vmtpanel
)
list(TRANSFORM MC_UNITS PREPEND "${MC}/")
list(TRANSFORM MC_UNITS APPEND ".cpp")

add_library(matsys_controls STATIC ${MC_UNITS})
sfm_configure_source_target(matsys_controls)
target_include_directories(matsys_controls PRIVATE "${MC}" ${UI_INC})
target_compile_definitions(matsys_controls PRIVATE _LIB)
target_compile_options(matsys_controls PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/platform.h /FItier0/basetypes.h /FIvgui/VGUI.h /FItier0/threadtools.h /FImathlib/ssemath.h /FIstudio.h>)

# -----------------------------------------------------------------------------
# vgui_engine (static subset used by engine.dll, /MT)
# -----------------------------------------------------------------------------
set(VE_UNITS
    panel label imagepanel buildgroup listpanel panellistpanel
    directoryselectdialog listviewpanel menu treeview
)
list(TRANSFORM VE_UNITS PREPEND "${VC}/")
list(TRANSFORM VE_UNITS APPEND ".cpp")

add_library(vgui_engine STATIC ${VE_UNITS})
sfm_configure_source_target(vgui_engine)
target_include_directories(vgui_engine PRIVATE "${VC}" ${UI_INC})
target_compile_definitions(vgui_engine PRIVATE _LIB)
target_compile_options(vgui_engine PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/platform.h /FItier0/basetypes.h /FIvgui/VGUI.h /FItier0/threadtools.h>)

# -----------------------------------------------------------------------------
# vgui2.dll
# -----------------------------------------------------------------------------
set(V2 "${CMAKE_CURRENT_SOURCE_DIR}/vgui2/src")
set(SL "${CMAKE_CURRENT_SOURCE_DIR}/vgui2/vgui_surfacelib")
set(V2_CORE
    bitmap border scalableimageborder imageborder fileimage htmlwindow
    inputwin32 memorybitmap messagelistener scheme surface system vgui
    vgui_internal vpanel vpanelwrapper keyrepeat vgui_key_translation
)
list(TRANSFORM V2_CORE PREPEND "${V2}/")
list(TRANSFORM V2_CORE APPEND ".cpp")
set(V2_FONTS bitmapfont fontamalgam fonteffects fontmanager win32font)
list(TRANSFORM V2_FONTS PREPEND "${SL}/")
list(TRANSFORM V2_FONTS APPEND ".cpp")

add_library(vgui2 SHARED
    ${V2_CORE}
    ${V2_FONTS}
    "${CMAKE_SOURCE_DIR}/src/core/public_src/filesystem_helpers.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/UnicodeFileHelpers.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
)
sfm_configure_source_target(vgui2)
sfm_enable_memoverride(vgui2 vgui2)
target_include_directories(vgui2 PRIVATE ${UI_INC})
target_compile_definitions(vgui2 PRIVATE _USRDLL _WINDOWS TIER1_STATIC_LIB DONT_PROTECT_FILEIO_FUNCTIONS)
target_compile_options(vgui2 PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/threadtools.h>)
target_link_options(vgui2 PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(vgui2 PRIVATE
    tier1 tier2 tier3 appframework mathlib bitmap vtf tier1extra
    tier0 vstdlib
    shell32 user32 gdi32 advapi32 ole32 oleaut32 imm32 shlwapi winmm ws2_32 uuid comctl32 winspool version
)

# -----------------------------------------------------------------------------
# vguimatsurface.dll
# -----------------------------------------------------------------------------
set(VMS "${CMAKE_CURRENT_SOURCE_DIR}/vguimatsurface")
set(VMS_UNITS clip2d cursor input matsystemsurface memorybitmap)
list(TRANSFORM VMS_UNITS PREPEND "${VMS}/")
list(TRANSFORM VMS_UNITS APPEND ".cpp")
set(VMS_FONTS bitmapfont fontamalgam fonteffects fontmanager win32font fonttexturecache texturedictionary)
list(TRANSFORM VMS_FONTS PREPEND "${SL}/")
list(TRANSFORM VMS_FONTS APPEND ".cpp")

add_library(vguimatsurface SHARED
    ${VMS_UNITS}
    ${VMS_FONTS}
    "${V2}/vgui_key_translation.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/filesystem_helpers.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/vgui_controls/vgui_controls.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
)
sfm_configure_source_target(vguimatsurface)
sfm_enable_memoverride(vguimatsurface vguimatsurface)
target_include_directories(vguimatsurface PRIVATE ${UI_INC})
target_compile_definitions(vguimatsurface PRIVATE
    _USRDLL _WINDOWS TIER1_STATIC_LIB DONT_PROTECT_FILEIO_FUNCTIONS
    BENCHMARK VGUIMATSURFACE_DLL_EXPORT GAMEUI_EXPORTS
)
target_compile_options(vguimatsurface PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/threadtools.h>)
target_link_options(vguimatsurface PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(vguimatsurface PRIVATE
    tier1 tier2 tier3 appframework mathlib bitmap vtf vgui_controls dmxloader sfm_s3tc tier1extra
    tier0 vstdlib
    rpcrt4 shell32 user32 gdi32 advapi32 ole32 oleaut32 imm32 shlwapi winmm ws2_32 uuid comctl32 winspool version
)

# -----------------------------------------------------------------------------
# vgui_localize_controls (OBJECT lib matching x64 localize.dll ABI for client/IFM)
# -----------------------------------------------------------------------------
set(VLC_UNITS buildmodedialog combobox frame label listpanel progressbar richtext textimage)
list(TRANSFORM VLC_UNITS PREPEND "${VC}/")
list(TRANSFORM VLC_UNITS APPEND ".cpp")

add_library(vgui_localize_controls OBJECT ${VLC_UNITS})
sfm_configure_source_target(vgui_localize_controls)
target_include_directories(vgui_localize_controls BEFORE PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/localize_compat")
target_include_directories(vgui_localize_controls PRIVATE "${VC}" ${UI_INC})
target_compile_options(vgui_localize_controls PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/platform.h /FItier0/basetypes.h /FIvgui/VGUI.h /FItier0/threadtools.h>)

# -----------------------------------------------------------------------------
# gameui.dll
# -----------------------------------------------------------------------------
add_library(gameui SHARED "${CMAKE_CURRENT_SOURCE_DIR}/gameui/gameui.cpp")
sfm_configure_source_target(gameui)
target_compile_definitions(gameui PRIVATE _USRDLL _WINDOWS)
target_link_options(gameui PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
