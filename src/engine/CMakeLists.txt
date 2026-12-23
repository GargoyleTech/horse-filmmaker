# Engine executables and runtime service DLLs

# -----------------------------------------------------------------------------
# sfm.exe (bootstrap)
# -----------------------------------------------------------------------------
add_executable(sfm WIN32 "${CMAKE_CURRENT_SOURCE_DIR}/bootstrap/bootstrap.cpp")
sfm_configure_source_target(sfm STD 17)
target_compile_options(sfm PRIVATE /EHsc)
target_link_libraries(sfm PRIVATE user32)

# -----------------------------------------------------------------------------
# launcher.dll
# -----------------------------------------------------------------------------
set(LN "${CMAKE_CURRENT_SOURCE_DIR}/launcher_dll")
add_library(launcher SHARED
    "${LN}/launcher.cpp"
    "${LN}/reslistgenerator.cpp"
    "${LN}/debug_dll_check.cpp"
    "${LN}/appsystemgroup.cpp"
    "${LN}/winapp.cpp"
    "${LN}/trace.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
)
sfm_configure_source_target(launcher)
sfm_enable_memoverride(launcher launcher)
target_include_directories(launcher PRIVATE "${LN}/private" "${LN}" "${LN}/appframework")
target_compile_definitions(launcher PRIVATE
    _USRDLL _WINDOWS LAUNCHERONLY TIER1_STATIC_LIB
)
set_source_files_properties("${LN}/reslistgenerator.cpp" PROPERTIES
    COMPILE_OPTIONS "/FItier0/platform.h;/FItier0/threadtools.h"
)
target_link_options(launcher PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(launcher PRIVATE
    appframework tier1 tier2 tier3 mathlib tier1extra
    tier0 vstdlib "${SFM_STEAM_DEPS_DIR}/steam_api64.lib"
    user32 gdi32 shell32 shlwapi ole32 advapi32 winmm ws2_32 uuid
)

# -----------------------------------------------------------------------------
# filesystem_stdio.dll
# -----------------------------------------------------------------------------
set(FS "${CMAKE_CURRENT_SOURCE_DIR}/filesystem")
add_library(filesystem_stdio SHARED
    "${FS}/basefilesystem.cpp"
    "${FS}/basefilesystemasync.cpp"
    "${FS}/filetracker.cpp"
    "${FS}/filesystemasync.cpp"
    "${FS}/filesystem_stdio.cpp"
    "${FS}/queuedloader.cpp"
    "${FS}/tf2_assets.cpp"
    "${FS}/retail_content.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/kevvaluescompiler.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/zip_utils.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/vpklib/packedstore.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(filesystem_stdio)
target_include_directories(filesystem_stdio PRIVATE "${FS}" "${CMAKE_CURRENT_SOURCE_DIR}/vpklib")
target_compile_definitions(filesystem_stdio PRIVATE
    _USRDLL _WINDOWS PROTECTED_THINGS_ENABLE
    FILESYSTEM_STDIO_EXPORTS DONT_PROTECT_FILEIO_FUNCTIONS VERSION_SAFE_STEAM_API_INTERFACES
)
set_source_files_properties("${FS}/retail_content.cpp" PROPERTIES
    COMPILE_OPTIONS "/EHsc;/std:c++17;/W3"
)
set_source_files_properties("${FS}/tf2_assets.cpp" PROPERTIES
    COMPILE_OPTIONS "/EHsc;/W3"
)
target_link_options(filesystem_stdio PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO /EXPORT:CreateInterface)
target_link_libraries(filesystem_stdio PRIVATE
    tier1 tier2 mathlib appframework bzip2
    tier0 vstdlib
    user32 advapi32 shell32 winmm ole32 ws2_32
)

# -----------------------------------------------------------------------------
# datacache.dll
# -----------------------------------------------------------------------------
set(DC "${CMAKE_CURRENT_SOURCE_DIR}/datacache")
add_library(datacache SHARED
    "${DC}/datacache.cpp"
    "${DC}/mdlcache.cpp"
    "${DC}/precachesystem.cpp"
    "${DC}/resourceaccesscontrol.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/studio.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/studio_virtualmodel.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/common/studiobyteswap.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/common/datalinker.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
)
sfm_configure_source_target(datacache)
sfm_enable_memoverride(datacache datacache)
target_include_directories(datacache BEFORE PRIVATE "${DC}/abi")
target_include_directories(datacache PRIVATE
    "${DC}" "${CMAKE_SOURCE_DIR}/src/core/common/utils_common" "${CMAKE_SOURCE_DIR}/src/public/materialsystem"
)
target_compile_definitions(datacache PRIVATE _USRDLL _WINDOWS MDLCACHE_DLL_EXPORT)
set_source_files_properties(
    "${DC}/datacache.cpp" "${DC}/mdlcache.cpp" "${DC}/precachesystem.cpp" "${DC}/resourceaccesscontrol.cpp"
    PROPERTIES COMPILE_OPTIONS "/FItier1/utllinkedlist.h;/FItier1/utlhash.h"
)
target_link_options(datacache PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(datacache PRIVATE
    tier1 tier2 tier3 mathlib bitmap vtf appframework
    tier0 vstdlib
    advapi32 winmm user32 shell32 ole32 ws2_32
)

# -----------------------------------------------------------------------------
# scenefilecache.dll
# -----------------------------------------------------------------------------
add_library(scenefilecache SHARED
    "${CMAKE_CURRENT_SOURCE_DIR}/scenefilecache/scenefilecache.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(scenefilecache)
target_include_directories(scenefilecache PRIVATE "${CMAKE_SOURCE_DIR}/src/games/common/headers/game/shared")
target_compile_definitions(scenefilecache PRIVATE _USRDLL _WINDOWS PROTECTED_THINGS_ENABLE DLLNAME=scenefilecache)
target_link_options(scenefilecache PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(scenefilecache PRIVATE
    tier1 mathlib tier0 vstdlib
    advapi32 winmm user32 shell32 ole32 ws2_32
)

# -----------------------------------------------------------------------------
# networksystem.dll, localize.dll, inputsystem.dll
# -----------------------------------------------------------------------------
set(SVC "${CMAKE_CURRENT_SOURCE_DIR}/services")

add_library(networksystem SHARED
    "${SVC}/networksystem/offline.cpp"
    "${SVC}/networksystem/local_channel.cpp"
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(networksystem)
target_include_directories(networksystem PRIVATE "${SVC}/networksystem")
target_compile_definitions(networksystem PRIVATE _USRDLL _WINDOWS NO_STEAM TIER1_STATIC_LIB)
target_compile_options(networksystem PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /FItier0/memalloc.h>)
target_link_options(networksystem PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(networksystem PRIVATE
    tier1 tier2 mathlib tier0 vstdlib
    kernel32 user32 winmm advapi32 gdi32 shell32 ole32 ws2_32
)

add_library(localize SHARED
    "${SVC}/localize/localize.cpp"
    "${SVC}/localize/unicode.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/registry.cpp"
    "${CMAKE_SOURCE_DIR}/src/core/public_src/UnicodeFileHelpers.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(localize)
target_compile_definitions(localize PRIVATE _USRDLL _WINDOWS NO_STEAM TIER1_STATIC_LIB)
target_compile_options(localize PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /FItier0/memalloc.h /FItier0/threadtools.h>)
target_link_options(localize PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(localize PRIVATE
    tier1 tier2 mathlib tier0 vstdlib
    kernel32 user32 winmm advapi32 gdi32 shell32 ole32 ws2_32
)

add_library(inputsystem SHARED
    "${SVC}/inputsystem/inputsystem.cpp"
    "${SVC}/inputsystem/inputstacksystem.cpp"
    "${SVC}/inputsystem/joystick.cpp"
    "${SVC}/inputsystem/key_translation.cpp"
    "${SVC}/inputsystem/xcontroller.cpp"
    "${SVC}/inputsystem/no_steam.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(inputsystem)
target_include_directories(inputsystem PRIVATE "${SVC}/inputsystem")
target_compile_definitions(inputsystem PRIVATE
    _USRDLL _WINDOWS NO_STEAM TIER1_STATIC_LIB NO_STRING_T VERSION_SAFE_STEAM_API_INTERFACES PROTECTED_THINGS_ENABLE
)
target_compile_options(inputsystem PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /FItier0/memalloc.h>)
target_link_options(inputsystem PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(inputsystem PRIVATE
    tier1 tier2 mathlib tier0 vstdlib
    kernel32 user32 winmm advapi32 gdi32 shell32 ole32 ws2_32
)

# -----------------------------------------------------------------------------
# vscript.dll
# -----------------------------------------------------------------------------
set(VS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vscript")
set(SQUIRREL_SRCS
    sqapi sqbaselib sqclass sqcompiler sqdebug sqfuncstate sqlexer sqmem sqobject sqstate sqtable sqvm
)
list(TRANSFORM SQUIRREL_SRCS PREPEND "${VS_DIR}/languages/squirrel/squirrel/")
list(TRANSFORM SQUIRREL_SRCS APPEND ".cpp")
set(SQDBG_SRCS sqrdbg sqdbgserver)
list(TRANSFORM SQDBG_SRCS PREPEND "${VS_DIR}/languages/squirrel/sqdbg/")
list(TRANSFORM SQDBG_SRCS APPEND ".cpp")
set(SQSTD_SRCS sqstdaux sqstdblob sqstdmath sqstdrex sqstdstream sqstdstring)
list(TRANSFORM SQSTD_SRCS PREPEND "${VS_DIR}/languages/squirrel/sqstdlib/")
list(TRANSFORM SQSTD_SRCS APPEND ".cpp")
set(SQPLUS_SRCS SqPlus SquirrelBindingsUtils SquirrelBindingsUtilsWin32 SquirrelObject SquirrelVM)
list(TRANSFORM SQPLUS_SRCS PREPEND "${VS_DIR}/languages/squirrel/sqplus/")
list(TRANSFORM SQPLUS_SRCS APPEND ".cpp")
set(LUA_SRCS
    lapi lauxlib lbaselib lcode ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem
    loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lundump lvm lzio print
)
list(TRANSFORM LUA_SRCS PREPEND "${VS_DIR}/languages/lua/lua-5.1.4/src/")
list(TRANSFORM LUA_SRCS APPEND ".c")

add_library(vscript SHARED
    "${VS_DIR}/vscript.cpp"
    "${VS_DIR}/languages/squirrel/vsquirrel/vsquirrel.cpp"
    "${VS_DIR}/languages/lua/vlua/vlua.cpp"
    "${VS_DIR}/languages/lua/vlua/vec3.cpp"
    ${SQUIRREL_SRCS} ${SQDBG_SRCS} ${SQSTD_SRCS} ${SQPLUS_SRCS} ${LUA_SRCS}
    $<TARGET_OBJECTS:sfm_interfaces>
)
sfm_configure_source_target(vscript)
sfm_enable_memoverride(vscript vscript)
target_include_directories(vscript PRIVATE
    "${VS_DIR}"
    "${VS_DIR}/languages/squirrel/include"
    "${VS_DIR}/languages/squirrel/sqplus"
    "${VS_DIR}/languages/lua/lua-5.1.4/src"
)
target_compile_definitions(vscript PRIVATE
    _USRDLL _WINDOWS DONT_PROTECT_FILEIO_FUNCTIONS TIER1_STATIC_LIB
    VSCRIPT_DLL_EXPORT LUA_MOD_CASE_INSENSITIVE
)
target_compile_options(vscript PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc>)
target_link_options(vscript PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO /EXPORT:CreateInterface)
target_link_libraries(vscript PRIVATE
    tier1 mathlib tier0 vstdlib
    shell32 user32 advapi32 gdi32 ole32 ws2_32 winmm
)

# -----------------------------------------------------------------------------
# soundemittersystem.dll, valve_avi.dll, video_services.dll
# -----------------------------------------------------------------------------
set(SE "${CMAKE_CURRENT_SOURCE_DIR}/soundemittersystem")
add_library(soundemittersystem SHARED
    "${SE}/soundemittersystembase.cpp"
    "${SE}/SoundParametersInternal.cpp"
    "${SE}/utf8.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(soundemittersystem)
target_include_directories(soundemittersystem BEFORE PRIVATE "${SE}/abi")
target_include_directories(soundemittersystem PRIVATE "${SE}")
target_compile_definitions(soundemittersystem PRIVATE
    _USRDLL _WINDOWS PROTECTED_THINGS_ENABLE DONT_PROTECT_FILEIO_FUNCTIONS VERSION_SAFE_STEAM_API_INTERFACES
)
target_compile_options(soundemittersystem PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/threadtools.h>)
target_link_options(soundemittersystem PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO /EXPORT:CreateInterface)
target_link_libraries(soundemittersystem PRIVATE
    tier1 tier2 tier3 mathlib appframework bitmap vtf jpeglib
    tier0 vstdlib "${SFM_STEAM_DEPS_DIR}/steam_api64.lib"
    gdi32 user32 advapi32 shell32 winmm ole32 ws2_32
)

add_library(valve_avi SHARED
    "${CMAKE_CURRENT_SOURCE_DIR}/avi/avi.cpp"
    "${SE}/utf8.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(valve_avi)
target_include_directories(valve_avi PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/avi")
target_compile_definitions(valve_avi PRIVATE
    _USRDLL _WINDOWS PROTECTED_THINGS_ENABLE DONT_PROTECT_FILEIO_FUNCTIONS VERSION_SAFE_STEAM_API_INTERFACES
)
target_compile_options(valve_avi PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/threadtools.h>)
target_link_options(valve_avi PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO /EXPORT:CreateInterface)
target_link_libraries(valve_avi PRIVATE
    tier1 tier2 tier3 mathlib appframework bitmap vtf jpeglib
    tier0 vstdlib "${SFM_STEAM_DEPS_DIR}/steam_api64.lib"
    vfw32 gdi32 user32 advapi32 shell32 winmm ole32 ws2_32
)

add_library(video_services SHARED
    "${CMAKE_CURRENT_SOURCE_DIR}/video_services/videoservices.cpp"
    "${SE}/utf8.cpp"
    $<TARGET_OBJECTS:sfm_interfaces>
    $<TARGET_OBJECTS:vstdlib_heap>
)
sfm_configure_source_target(video_services)
target_include_directories(video_services PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/video_services"
)
target_compile_definitions(video_services PRIVATE
    _USRDLL _WINDOWS PROTECTED_THINGS_ENABLE DONT_PROTECT_FILEIO_FUNCTIONS VERSION_SAFE_STEAM_API_INTERFACES
)
target_compile_options(video_services PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/threadtools.h>)
target_link_options(video_services PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO /EXPORT:CreateInterface)
target_link_libraries(video_services PRIVATE
    tier1 tier2 tier3 mathlib appframework bitmap vtf jpeglib
    tier0 vstdlib "${SFM_STEAM_DEPS_DIR}/steam_api64.lib"
    gdi32 user32 advapi32 shell32 winmm ole32 ws2_32
)

# -----------------------------------------------------------------------------
# engine.dll
# -----------------------------------------------------------------------------
set(ENG "${CMAKE_CURRENT_SOURCE_DIR}/engine")
set(PUB "${CMAKE_SOURCE_DIR}/src/core/public_src")
set(COM "${CMAKE_SOURCE_DIR}/src/core/common")

set(ENG_UNITS
    audio/private/snd_op_sys/soundoperators_sfm baseautocompletefilelist baseclient baseclientstate baseserver
    bitbuf_errorhandler blackbox brushbatchrender bugreporter buildcubemaps
    buildmodelforworld buildnum cbenchmark cdll_engine_int changeframelist cheatcodes
    checksum_engine cl_bounded_cvars cl_demo cl_demoaction cl_demoaction_types
    cl_demoactioneditors cl_demoactionmanager cl_demoeditorpanel cl_demosmootherpanel
    cl_demouipanel cl_entityreport cl_ents_parse cl_foguipanel cl_localnetworkbackdoor
    cl_main cl_null cl_parse_event cl_pluginhelpers cl_pred cl_rcon cl_splitscreen
    cl_steamauth cl_texturelistpanel cl_txviewpanel client client_pch clientframe
    clockdriftmgr cmd cmodel cmodel_bsp cmodel_disp colorcorrectionpanel common
    console cvar debug_leafvis debugoverlay decal_clip decals demobuffer demofile
    devshotgenerator disp disp_defs disp_helpers disp_interface disp_mapload download
    downloadlistgenerator downloadthread dt dt_common_eng dt_encode dt_instrumentation
    dt_instrumentation_server dt_localtransfer dt_recv_decoder dt_recv_eng
    dt_send_eng dt_stack dt_test enginesingleuserfilter enginesoundclient
    enginesoundserver enginestats enginethreads enginetool enginetrace engsoundservice
    filesystem_engine filetransfermgr gameeventmanager gameeventmanagerold
    gameeventtransmitter gametrace_engine gl_draw gl_drawlights gl_lightmap
    gl_matsysiface gl_rlight gl_rmain gl_rmisc gl_rsurf gl_screen gl_shader gl_warp
    hltvclient hltvclientstate hltvdemo hltvserver hltvtest host host_cmd host_listmaps
    host_phonehome host_saverestore host_state imagepacker info initmathlib ipc_console
    keys l_studio lightcache loadscreenupdate localnetworkbackdoor mapreslistgenerator
    materialproxyfactory matsys_interface mem mem_fgets mod_vis modelinfo modelloader
    net_steamsocketmgr net_synctags netconsole
    networkstringtable networkstringtableclient networkstringtableitem
    networkstringtableserver occlusionsystem overlay packed_entity perfuipanel pr_edict
    precache pure_server quakedef r_areaportal r_decal r_efx r_linefile randomstream
    render_pch replay replayclient replaydemo replayhistorymanager replayserver
    rpt_engine saverestore_filesystem saverestore_filesystem_passthrough server_pch
    servermsghandler shadowmgr singleplayersharedmemory snd_io sound_shared
    spatialpartition staticpropmgr sv_client sv_ents_write sv_filter sv_framesnapshot
    sv_ipratelimit sv_log sv_main sv_master sv_master_legacy sv_packedentities
    sv_plugin sv_precache sv_rcon sv_redirect sv_remoteaccess sv_steamauth
    sv_uploaddata sv_uploadgamestats sys_dll sys_dll2 sys_engine sys_getmodes
    sys_mainwind testscriptmgr tmessage toolframework traceinit vengineserver_impl
    vgui_askconnectpanel vgui_basepanel vgui_baseui_interface vgui_budgetpanel
    vgui_debugsystempanel vgui_drawtreepanel vgui_helpers vgui_texturebudgetpanel
    vgui_vprofgraphpanel vgui_vprofpanel vgui_watermark view voiceserver_impl
    vprof_engine vprof_record world xboxsystem zone
    port_support paint
    audio/audio_pch
    audio/private/mpafile audio/private/mpaheader audio/private/snd_dev_common
    audio/private/snd_dev_direct audio/private/snd_dev_wave audio/private/snd_dma
    audio/private/snd_dsp audio/private/snd_mix audio/private/snd_mixgroups
    audio/private/snd_mp3_source audio/private/snd_sentence_mixer
    audio/private/snd_wave_data
    audio/private/snd_wave_mixer audio/private/snd_wave_mixer_adpcm
    audio/private/snd_wave_mixer_mp3 audio/private/snd_wave_source
    audio/private/snd_wave_temp audio/private/snd_win audio/private/vbrheader
    audio/private/voice audio/private/voice_gain audio/private/voice_mixer_controls
    audio/private/voice_record_dsound audio/private/voice_sound_engine_interface
    audio/private/voice_wavefile audio/private/vox
    audio/private/snd_op_sys/sos_entry_match_system audio/private/snd_op_sys/sos_op
    audio/private/snd_op_sys/sos_op_block_entry audio/private/snd_op_sys/sos_op_convar
    audio/private/snd_op_sys/sos_op_dashboard audio/private/snd_op_sys/sos_op_delta
    audio/private/snd_op_sys/sos_op_distant_dsp audio/private/snd_op_sys/sos_op_entity_info
    audio/private/snd_op_sys/sos_op_entry_time audio/private/snd_op_sys/sos_op_falloff
    audio/private/snd_op_sys/sos_op_filters audio/private/snd_op_sys/sos_op_iterate_merge_speakers
    audio/private/snd_op_sys/sos_op_map_name audio/private/snd_op_sys/sos_op_math
    audio/private/snd_op_sys/sos_op_mixer audio/private/snd_op_sys/sos_op_mixlayer
    audio/private/snd_op_sys/sos_op_occlusion audio/private/snd_op_sys/sos_op_opvar
    audio/private/snd_op_sys/sos_op_output audio/private/snd_op_sys/sos_op_platform
    audio/private/snd_op_sys/sos_op_player_info audio/private/snd_op_sys/sos_op_pos_vec8
    audio/private/snd_op_sys/sos_op_source_info audio/private/snd_op_sys/sos_op_spatialize
    audio/private/snd_op_sys/sos_op_start_entry audio/private/snd_op_sys/sos_op_stop_entry
    audio/private/snd_op_sys/sos_op_sys_time audio/private/snd_op_sys/sos_op_tracks
    audio/private/snd_op_sys/sos_op_util audio/private/snd_op_sys/sos_system
)
list(TRANSFORM ENG_UNITS PREPEND "${ENG}/")
list(TRANSFORM ENG_UNITS APPEND ".cpp")

set(ENG_SHARED
    "${ENG}/shared/panel.cpp"
    "${ENG}/shared/netadr.cpp"
    "${ENG}/shared/memstack.cpp"
    "${COM}/netmessages.cpp"
    "${COM}/vgui/vgui_basebudgetpanel.cpp"
    "${COM}/vgui/vgui_budgethistorypanel.cpp"
    "${COM}/vgui/vgui_budgetbargraphpanel.cpp"
    "${COM}/vgui/vgui_budgetpanelshared.cpp"
    "${COM}/language.cpp"
    "${COM}/steamid.cpp"
    "${COM}/randoverride.cpp"
    "${COM}/sourceappinfo.cpp"
    "${PUB}/collisionutils.cpp"
    "${PUB}/blockingudpsocket.cpp"
    "${PUB}/bsptreedata.cpp"
    "${PUB}/builddisp.cpp"
    "${PUB}/disp_common.cpp"
    "${PUB}/disp_powerinfo.cpp"
    "${PUB}/dispcoll_common.cpp"
    "${PUB}/dt_recv.cpp"
    "${PUB}/dt_send.cpp"
    "${PUB}/dt_utlvector_common.cpp"
    "${PUB}/dt_utlvector_recv.cpp"
    "${PUB}/dt_utlvector_send.cpp"
    "${PUB}/filesystem_helpers.cpp"
    "${PUB}/filesystem_init.cpp"
    "${PUB}/lumpfiles.cpp"
    "${PUB}/networkvar.cpp"
    "${PUB}/registry.cpp"
    "${PUB}/sentence.cpp"
    "${PUB}/studio.cpp"
    "${PUB}/vallocator.cpp"
    "${PUB}/xzip.cpp"
    "${PUB}/xunzip.cpp"
    "${PUB}/editor_sendcommand.cpp"
    "${PUB}/scratchpad3d.cpp"
    "${PUB}/phonemeconverter.cpp"
    "${PUB}/vgui_controls/vgui_controls.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/videocfg/videocfg.cpp"
)

add_library(engine_win_audio OBJECT "${ENG}/audio/private/windows_audio.cpp")
set_target_properties(engine_win_audio PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded"
    CXX_STANDARD 14
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_compile_definitions(engine_win_audio PRIVATE WIN32 _WIN32 WIN64 X64BITS NDEBUG)

add_library(engine SHARED
    ${ENG_UNITS}
    ${ENG_SHARED}
    $<TARGET_OBJECTS:engine_win_audio>
    $<TARGET_OBJECTS:sfm_interfaces>
)
sfm_configure_source_target(engine)
sfm_enable_memoverride(engine engine)
target_include_directories(engine PRIVATE
    "${ENG}" "${ENG}/audio" "${ENG}/audio/public" "${ENG}/audio/private" "${ENG}/audio/private/snd_op_sys"
    "${CMAKE_SOURCE_DIR}/src/public/videocfg"
    "${CMAKE_SOURCE_DIR}/src/games/common/headers/game/shared"
    "${CMAKE_SOURCE_DIR}/thirdparty/bzip2"
)
target_compile_definitions(engine PRIVATE
    _USRDLL _WINDOWS ENGINE_DLL USE_CONVARS TIER1_STATIC_LIB
    VERSION_SAFE_STEAM_API_INTERFACES PROTECTED_THINGS_ENABLE USE_BREAKPAD_HANDLER
    VOICE_OVER_IP BUMPMAP
    BINK_VIDEO AVI_VIDEO WMV_VIDEO
    "fopen=dont_use_fopen"
)
target_compile_options(engine PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/memalloc.h>)

# Per-file ABI forced includes matching modules/engine/x64/build.py
set_source_files_properties("${ENG}/l_studio.cpp" PROPERTIES
    COMPILE_OPTIONS "/FItier0/platform.h;/FItier0/threadtools.h;/FI${ENG}/abi/color_mesh_cache64.h"
)
set_source_files_properties("${ENG}/spatialpartition.cpp" PROPERTIES
    COMPILE_OPTIONS "/FItier0/platform.h;/FItier0/threadtools.h;/FI${ENG}/abi/voxel_hash64.h"
)
set_source_files_properties("${ENG}/modelloader.cpp" PROPERTIES
    COMPILE_OPTIONS "/FI${ENG}/abi/mdlcache_abi.h"
)
set_source_files_properties("${ENG}/host.cpp" PROPERTIES
    COMPILE_OPTIONS "/FItier0/memalloc.h;/FI${ENG}/abi/network_abi.h"
)
set_source_files_properties("${ENG}/enginesoundserver.cpp" PROPERTIES
    COMPILE_OPTIONS "/FI${ENG}/abi/enginesoundserver_abi.h"
)
set_source_files_properties("${ENG}/enginesoundclient.cpp" PROPERTIES
    COMPILE_OPTIONS "/FI${ENG}/abi/enginesoundclient_abi.h"
)
set_source_files_properties("${ENG}/snd_wave_data.cpp" PROPERTIES
    COMPILE_OPTIONS "/FItier1/strtools.h;/FItier1/utlqueue.h"
)
foreach(_tu devshotgenerator dt_instrumentation_server dt_localtransfer mapreslistgenerator modelinfo snd_io sv_uploadgamestats testscriptmgr audio/private/mpafile audio/private/mpaheader)
    set_source_files_properties("${ENG}/${_tu}.cpp" PROPERTIES
        COMPILE_OPTIONS "/FItier0/platform.h;/FItier0/threadtools.h"
    )
endforeach()
set_source_files_properties("${PUB}/filesystem_helpers.cpp" "${PUB}/filesystem_init.cpp" PROPERTIES
    COMPILE_OPTIONS "/FItier0/platform.h;/FItier0/threadtools.h;/Ufopen"
)
set_source_files_properties("${ENG}/bugreporter.cpp" PROPERTIES
    COMPILE_OPTIONS "/Ufopen"
)
foreach(_tu gl_lightmap gl_screen host_saverestore r_decal shadowmgr sv_main sv_packedentities audio/private/snd_dma)
    set_source_files_properties("${ENG}/${_tu}.cpp" PROPERTIES
        COMPILE_OPTIONS "/FItier1/functors.h"
    )
endforeach()

target_link_options(engine PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
target_link_libraries(engine PRIVATE
    appframework bzip2 jpeglib tier3 vgui_engine vtf tier1 tier2 mathlib bitmap
    matsys_controls vgui_controls dmxloader sfm_s3tc sfm_version
    tier0 vstdlib "${SFM_STEAM_DEPS_DIR}/steam_api64.lib"
    dsound dxguid winmm ws2_32 wininet rpcrt4 iphlpapi
    shell32 user32 advapi32 gdi32 comdlg32 ole32 oleaut32 uuid
)

# tests/test_sound_info.py: SoundInfo_t (src/public/soundinfo.h) decodes the legacy wire layout of
# demos recorded before DEMO_PROTOCOL_SOUND_SCRIPTHANDLES and round-trips the current one.
add_executable(sound_info_checks "${CMAKE_SOURCE_DIR}/tests/sound_info.cpp")
sfm_configure_source_target(sound_info_checks)
target_link_libraries(sound_info_checks PRIVATE tier1 mathlib tier0 vstdlib)
