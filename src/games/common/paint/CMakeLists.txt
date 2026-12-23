# TF2 War Paint compositor: recipe evaluation (proto_defs.vpd), compositing and the baked texture
# cache. Linked into every client DLL by sfm_add_game_dll, so a recorded finish renders the same in
# tf2, tf_movies, portal2 and hl2. The client glue is the common unit
# client/game/client/sfm_weapon_paint.cpp. Needs the Source SDK 2013 protobuf runtime.
if(NOT SFM_TF_SDK_ROOT)
    message(STATUS "War Paint rendering off (configure SFM_TF_SDK_ROOT for the protobuf runtime)")
    return()
endif()

add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/recipe.pb.cc" "${CMAKE_CURRENT_BINARY_DIR}/recipe.pb.h"
    COMMAND "${SFM_SDK_PROTOC_DIR}/protoc.exe" "--cpp_out=${CMAKE_CURRENT_BINARY_DIR}" recipe.proto
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/recipe.proto" "${SFM_SDK_PROTOC_DIR}/protoc.exe"
    VERBATIM
)
add_library(sfm_paint STATIC composite.cpp recipe.cpp texture_cache.cpp "${CMAKE_CURRENT_BINARY_DIR}/recipe.pb.cc")
sfm_configure_source_target(sfm_paint STD 17)
target_compile_options(sfm_paint PRIVATE /EHsc)
target_include_directories(sfm_paint PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${SFM_SDK_PROTOBUF_DIR}/src")
# Consumers include "paint/<header>.h".
target_include_directories(sfm_paint INTERFACE "${SFM_GAMES_COMMON}")
target_link_libraries(sfm_paint PRIVATE "${SFM_SDK_PROTOC_DIR}/libprotobuf.lib" crypt32 tier1 tier0 vstdlib mathlib)
message(STATUS "War Paint rendering enabled for every client DLL")
