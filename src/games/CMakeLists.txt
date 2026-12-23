# Game DLLs (TF2, Portal 2 and HL2 client/server)
#
# Every game builds from two layers: its own tree (src/games/<game>), which holds only Game Mode
# code (player classes, weapons, rules, HUD, game-specific entities), and src/games/common, the
# single shared implementation of everything the editor, recording and playback depend on.
# A relative path may exist in only one layer of a chain: common code is never overridden per
# game, so recorded sessions see the same implementation whichever game DLL is loaded.

set(SFM_GAMES_COMMON "${CMAKE_CURRENT_SOURCE_DIR}/common")

# Source SDK 2013 checkout. Its protobuf runtime builds the War Paint compositor (common/paint,
# linked into every client DLL) and the TF live inventory transport (tf2/inventory). An empty cache
# entry builds without both: no client then renders War Paint, whichever game it is.
set(_tf_sdk "$ENV{SFM_TF_SDK_ROOT}")
if(NOT _tf_sdk AND EXISTS "${CMAKE_SOURCE_DIR}/../../SFM decomp/SDKs/source-sdk-2013/src/public/steam/steam_api.h")
    get_filename_component(_tf_sdk "${CMAKE_SOURCE_DIR}/../../SFM decomp/SDKs/source-sdk-2013" ABSOLUTE)
endif()
set(SFM_TF_SDK_ROOT "${_tf_sdk}" CACHE PATH "Source SDK 2013 checkout with TF2 mod support")
set(SFM_SDK_SRC "${SFM_TF_SDK_ROOT}/src")
set(SFM_SDK_PROTOBUF_DIR "${SFM_SDK_SRC}/thirdparty/protobuf-2.6.1")
set(SFM_SDK_PROTOC_DIR "${SFM_SDK_PROTOBUF_DIR}/bin/win64/2015/staticcrt/release")
if(SFM_TF_SDK_ROOT)
    if(NOT EXISTS "${SFM_SDK_PROTOC_DIR}/protoc.exe" OR NOT EXISTS "${SFM_SDK_SRC}/public/steam/steam_api.h")
        message(FATAL_ERROR "Set SFM_TF_SDK_ROOT to the TF2 Source SDK 2013 checkout or leave it empty for offline builds")
    endif()
endif()

# Resolve unit <rel> of <side> (client or server) in the layers of <game>. A layer keeps a unit
# compiled into both DLLs once, under <layer>/shared/<rel> (Valve's game/shared code); one only a
# single side builds lives under <layer>/<side>/<rel>. Exactly one location may exist per game, so
# neither a game nor one side can silently fork a shared implementation.
function(sfm_game_resolve out game side rel)
    set(_hits "")
    foreach(_l "${CMAKE_CURRENT_SOURCE_DIR}/${game}" "${SFM_GAMES_COMMON}")
        foreach(_sub "${side}" shared)
            if(EXISTS "${_l}/${_sub}/${rel}")
                list(APPEND _hits "${_l}/${_sub}/${rel}")
            endif()
        endforeach()
    endforeach()
    list(LENGTH _hits _n)
    if(_n EQUAL 0)
        message(FATAL_ERROR "${game} ${side}: ${rel} is in no layer")
    elseif(_n GREATER 1)
        message(FATAL_ERROR "${game} ${side}: ${rel} has ${_n} implementations (${_hits}); keep one")
    endif()
    set(${out} "${_hits}" PARENT_SCOPE)
endfunction()

function(sfm_add_game_dll target game side)
    set(profile "${game}")
    if(ARGC GREATER 3)
        set(profile "${ARGV3}")
    endif()
    set(G_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/${game}")
    set(G_LAYERS "${G_ROOT}" "${SFM_GAMES_COMMON}")
    file(STRINGS "${G_ROOT}/${side}_units.txt" RAW_UNITS)

    set(UNITS "")
    foreach(_u IN LISTS RAW_UNITS)
        if(_u STREQUAL "public/tier0/memoverride.cpp")
            continue()
        endif()
        sfm_game_resolve(_p ${game} ${side} "${_u}")
        list(APPEND UNITS "${_p}")
    endforeach()

    if(side STREQUAL "server")
        foreach(_l IN LISTS G_LAYERS)
            file(GLOB AUX_SRCS "${_l}/server_aux/*.cpp")
            list(APPEND UNITS ${AUX_SRCS})
        endforeach()
    else()
        list(APPEND UNITS "${CMAKE_SOURCE_DIR}/src/ui/vgui_controls/buildgroup.cpp" $<TARGET_OBJECTS:vgui_localize_controls>)
    endif()

    add_library(${target} SHARED
        ${UNITS}
        $<TARGET_OBJECTS:sfm_interfaces>
        "${CMAKE_SOURCE_DIR}/src/engine/videocfg/videocfg.cpp"
    )

    sfm_configure_source_target(${target})
    sfm_enable_memoverride(${target} ${side})
    set_target_properties(${target} PROPERTIES
        SFM_GAME_SIDE "${side}"
        OUTPUT_NAME "${side}"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/games/${profile}"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/games/${profile}"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/games/${profile}"
    )

    # Include order BEFORE src/public. Every header directory is searched in the game layer, then
    # in common; one-implementation-per-path keeps the order from choosing between versions.
    if(game STREQUAL "tf2")
        if(profile STREQUAL "tf_movies")
            target_compile_definitions(${target} PRIVATE SFM_TF_MOVIES)
        else()
            target_compile_definitions(${target} PRIVATE SFM_TF_GAME)
        endif()
    endif()
    # Game Mode header directories first (a game's own header wins a same-name lookup), then the
    # shared base set every game sees.
    set(H_DIRS "" "game/${side}")
    if(game STREQUAL "tf2")
        list(APPEND H_DIRS "game/${side}/tf" "game/${side}/tf/vgui" "game/shared/tf" "game/shared/olditems")
    elseif(game STREQUAL "portal2")
        list(APPEND H_DIRS "game/${side}/portal" "game/${side}/portal2" "game/${side}/portal2/gameui"
            "game/shared/portal" "game/shared/portal2" "blobulator" "common/blobulator")
    endif()
    # game/<side>/portal: portal rendering (portalrender.h, portalrenderable_flatbasic.h, ...) lives
    # in common/headers/game/client/portal and is compiled into every client, so common units such
    # as cdll_client_int.cpp and viewrender.cpp find it in every game, not only through the unit
    # directories of the game/client/portal/*.cpp units a game happens to list.
    list(APPEND H_DIRS
        "game/${side}/portal"
        "game/${side}/nextbot" "game/${side}/hl2" "game/${side}/hl2/elements"
        "game/${side}/episodic" "game/${side}/game_controls"
        "game/shared" "game/shared/hl2" "game/shared/episodic" "game/shared/multiplayer"
        "game/statemachine" "statemachine" "utils/common" "common" "public/meshutils"
    )
    foreach(_u IN LISTS RAW_UNITS)
        get_filename_component(_udir "${_u}" DIRECTORY)
        if(_udir)
            list(APPEND H_DIRS "${_udir}")
        endif()
    endforeach()

    set(G_INC "")
    foreach(_l IN LISTS G_LAYERS)
        if(IS_DIRECTORY "${_l}/include")
            list(APPEND G_INC "${_l}/include")
        endif()
    endforeach()
    foreach(_l IN LISTS G_LAYERS)
        if(side STREQUAL "client")
            set(_gen "${_l}/generated_client")
        else()
            set(_gen "${_l}/generated_server" "${_l}/server_aux")
        endif()
        foreach(_d IN LISTS _gen)
            if(IS_DIRECTORY "${_d}")
                list(APPEND G_INC "${_d}")
            endif()
        endforeach()
    endforeach()
    foreach(_s IN LISTS H_DIRS)
        foreach(_l IN LISTS G_LAYERS)
            if(_s STREQUAL "")
                set(_d "${_l}/headers")
            else()
                set(_d "${_l}/headers/${_s}")
            endif()
            if(IS_DIRECTORY "${_d}")
                list(APPEND G_INC "${_d}")
            endif()
        endforeach()
    endforeach()
    list(APPEND G_INC "${CMAKE_SOURCE_DIR}/src/public/tools" "${CMAKE_SOURCE_DIR}/src/public/keyframe")
    list(REMOVE_DUPLICATES G_INC)
    target_include_directories(${target} BEFORE PRIVATE ${G_INC})
    target_include_directories(${target} PRIVATE
        "${CMAKE_SOURCE_DIR}/src/public/materialsystem"
        "${CMAKE_SOURCE_DIR}/src/public/videocfg"
    )

    target_compile_definitions(${target} PRIVATE
        _USRDLL _WINDOWS VECTOR VERSION_SAFE_STEAM_API_INTERFACES PROTECTED_THINGS_ENABLE
        NO_STEAM_GAMECOORDINATOR
    )
    if(game STREQUAL "tf2")
        target_compile_definitions(${target} PRIVATE USES_PERSISTENT_ITEMS)
        if(side STREQUAL "client")
            target_compile_definitions(${target} PRIVATE NO_STRING_T CLIENT_DLL TF_CLIENT_DLL ENABLE_HTMLWINDOW)
        else()
            target_compile_definitions(${target} PRIVATE GAME_DLL TF_DLL)
        endif()
    elseif(game STREQUAL "hl2")
        target_compile_definitions(${target} PRIVATE HL2_EPISODIC)
        if(side STREQUAL "client")
            target_compile_definitions(${target} PRIVATE NO_STRING_T CLIENT_DLL HL2_CLIENT_DLL ENABLE_HTMLWINDOW)
        else()
            target_compile_definitions(${target} PRIVATE GAME_DLL HL2_DLL USES_SAVERESTORE)
        endif()
    else()
        target_compile_definitions(${target} PRIVATE PORTAL PORTAL2 BLOBULATOR_LIB)
        if(side STREQUAL "client")
            target_compile_definitions(${target} PRIVATE NO_STRING_T CLIENT_DLL ENABLE_HTMLWINDOW)
        else()
            target_compile_definitions(${target} PRIVATE GAME_DLL USES_SAVERESTORE)
        endif()
    endif()
    # Movie playback is engine-side and identical in every game (the engine is built with the same
    # three), so every client binds IAvi/IBik in CHLClient::Init: BIK/AVI sprite materials,
    # vgui_movie_display and HUD video then work whichever game DLL is loaded.
    if(side STREQUAL "client")
        target_compile_definitions(${target} PRIVATE BINK_VIDEO AVI_VIDEO WMV_VIDEO)
    endif()

    target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/FItier0/memalloc.h>)

    # Source properties are directory-scoped: a common unit must get identical properties from
    # every game, so nothing below depends on the game for a file in common.
    sfm_game_resolve(_phys ${game} ${side} "game/${side}/physics.cpp")
    set_source_files_properties("${_phys}" PROPERTIES
        INCLUDE_DIRECTORIES "${SFM_GAMES_COMMON}/unit_overlays/${side}/game/${side}/physics"
    )
    # (tf_player.cpp no longer gets a unit overlay: tf2/headers/game/server/tf/tf_player.h is the
    # only declaration of CTFPlayer, so every unit sees the same class layout.)

    if(side STREQUAL "client")
        foreach(_u IN LISTS RAW_UNITS)
            set(_opts "")
            if(_u MATCHES "^game/" AND NOT _u MATCHES "(cdll_client_int|soundemittersystem|client_trace)\\.cpp$")
                set(_opts "/FItier0/memalloc.h;/FIcbase.h;/FIclass_alias.h")
            endif()
            if(_opts)
                # Source properties are per file, not per target: a game/shared unit is also
                # compiled by the server, so the client force-includes apply only to client targets.
                sfm_game_resolve(_p ${game} client "${_u}")
                set_source_files_properties("${_p}" PROPERTIES COMPILE_OPTIONS
                    "$<$<STREQUAL:$<TARGET_PROPERTY:SFM_GAME_SIDE>,client>:${_opts}>")
            endif()
        endforeach()
    endif()

    # War Paint rendering is common: every client that links the compositor resolves recorded
    # finishes (ISfmWeaponPaint) and draws live ones its Game Mode supplies. Gated on the library.
    if(side STREQUAL "client" AND TARGET sfm_paint)
        target_compile_definitions(${target} PRIVATE SFM_WEAPON_PAINT)
        target_link_libraries(${target} PRIVATE sfm_paint)
    endif()

    target_link_options(${target} PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
    if(game STREQUAL "tf2" AND side STREQUAL "server")
        target_link_options(${target} PRIVATE "/alternatename:?GetObjectA@CTFTeam@@QEAAPEAVCBaseObject@@H@Z=?GetObject@CTFTeam@@QEAAPEAVCBaseObject@@H@Z")
    endif()

    target_link_libraries(${target} PRIVATE
        appframework tier1 tier1extra choreoobjects raytrace tier2 tier3
        bitmap bonesetup mathlib matsys_controls particles vgui_controls vtf
        bzip2 jpeglib s3tcencode dmxloader
        tier0 vstdlib "${SFM_STEAM_DEPS_DIR}/steam_api64.lib"
        dxguid winmm ws2_32 rpcrt4
        iphlpapi shell32 user32 advapi32 gdi32 comdlg32 ole32 oleaut32 uuid
    )
endfunction()

add_subdirectory(common/paint)
add_subdirectory(tf2/inventory)
sfm_add_game_dll(tf2_client tf2 client)
sfm_add_game_dll(tf2_server tf2 server)
if(TARGET sfm_paint)
    # TF Game Mode paint: the equipped finish as the live source, and the backpack preview.
    target_sources(tf2_client PRIVATE tf2/modern/paint/live.cpp tf2/modern/paint/preview.cpp)
    target_compile_definitions(tf2_client PRIVATE SFM_TF_PAINT)
endif()
# The movie DLLs keep the original weapon classes and network tables.
target_sources(tf2_client PRIVATE
    tf2/inventory/backpack.cpp
    tf2/inventory/weapon_attachment.cpp
    tf2/inventory/item_materials.cpp
    tf2/modern/death_effects_client.cpp
    tf2/modern/weapon_hud_client.cpp
    tf2/modern/weapon_materials_client.cpp
    tf2/modern/weapon_notices_client.cpp
)
target_sources(tf2_server PRIVATE
    tf2/inventory/server_equipment.cpp
    tf2/modern/action_server.cpp
    tf2/modern/archery_server.cpp
    tf2/modern/covert_medic_server.cpp
    tf2/modern/covert_sapper_server.cpp
    tf2/modern/covert_server.cpp
    tf2/modern/death_effects_server.cpp
    tf2/modern/engineer_projectiles_server.cpp
    tf2/modern/engineer_server.cpp
    tf2/modern/flames_projectiles_server.cpp
    tf2/modern/flames_server.cpp
    tf2/modern/flames_stream_server.cpp
    tf2/modern/hauling_server.cpp
    tf2/modern/marksman_server.cpp
    tf2/modern/melee_server.cpp
    tf2/modern/ordnance_server.cpp
    tf2/modern/scene_equipment_server.cpp
    tf2/modern/support_server.cpp
    tf2/modern/taunts_server.cpp
    tf2/modern/throwables_effects_server.cpp
    tf2/modern/throwables_server.cpp
    tf2/modern/weapon_notices_server.cpp
)
foreach(tf_target IN ITEMS tf2_client tf2_server)
    target_include_directories(${tf_target} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/tf2/inventory" "${CMAKE_CURRENT_SOURCE_DIR}/tf2/modern")
    target_sources(${tf_target} PRIVATE
        tf2/modern/archery.cpp
        tf2/modern/covert.cpp
        tf2/modern/engineer.cpp
        tf2/modern/flames.cpp
        tf2/modern/marksman.cpp
        tf2/modern/melee.cpp
        tf2/modern/ordnance.cpp
        tf2/modern/support.cpp
        tf2/modern/syringe.cpp
        tf2/modern/throwables.cpp
        tf2/modern/weapon_activities.cpp
        tf2/modern/weapon_inspect.cpp
        tf2/modern/weapon_runtime.cpp
        tf2/modern/weapon_scenes.cpp
        tf2/modern/weapon_sounds.cpp
    )
    target_link_libraries(${tf_target} PRIVATE sfm_tf_inventory)
endforeach()
sfm_add_game_dll(tf_movies_client tf2 client tf_movies)
sfm_add_game_dll(tf_movies_server tf2 server tf_movies)

if(SFM_BUILD_PORTAL2)
    sfm_add_game_dll(portal2_client portal2 client)
    sfm_add_game_dll(portal2_server portal2 server)
endif()

if(SFM_BUILD_HL2)
    sfm_add_game_dll(hl2_client hl2 client)
    sfm_add_game_dll(hl2_server hl2 server)
endif()
