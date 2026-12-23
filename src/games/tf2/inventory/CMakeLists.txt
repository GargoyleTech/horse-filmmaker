# SFM_TF_SDK_ROOT and the SDK paths are resolved in src/games/CMakeLists.txt (shared with the
# common War Paint compositor, src/games/common/paint).
set(_sdk "${SFM_SDK_SRC}")
set(_protobuf "${SFM_SDK_PROTOBUF_DIR}")
set(_tools "${SFM_SDK_PROTOC_DIR}")

add_library(tf_inventory_core STATIC catalog.cpp loadout.cpp)
sfm_configure_source_target(tf_inventory_core STD 17)
target_compile_options(tf_inventory_core PRIVATE /EHsc)
target_link_libraries(tf_inventory_core PUBLIC tier1 tier0 vstdlib mathlib)

add_library(sfm_tf_inventory SHARED inventory.cpp $<TARGET_OBJECTS:sfm_interfaces>)
sfm_configure_source_target(sfm_tf_inventory STD 17)
target_compile_options(sfm_tf_inventory PRIVATE /EHsc)
target_compile_definitions(sfm_tf_inventory PRIVATE SFM_INVENTORY_EXPORTS)
target_link_libraries(sfm_tf_inventory PRIVATE tf_inventory_core)
if(SFM_TF_SDK_ROOT)
    add_custom_command(
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/inventory.pb.cc" "${CMAKE_CURRENT_BINARY_DIR}/inventory.pb.h"
        COMMAND "${_tools}/protoc.exe" "--cpp_out=${CMAKE_CURRENT_BINARY_DIR}" inventory.proto
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        DEPENDS inventory.proto "${_tools}/protoc.exe"
        VERBATIM
    )
    add_library(tf_sdk_transport OBJECT steam_inventory.cpp)
    set_target_properties(tf_sdk_transport PROPERTIES MSVC_RUNTIME_LIBRARY MultiThreaded CXX_STANDARD 17)
    target_include_directories(tf_sdk_transport PRIVATE "${_sdk}/public/steam")
    target_compile_definitions(tf_sdk_transport PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_sources(sfm_tf_inventory PRIVATE $<TARGET_OBJECTS:tf_sdk_transport>)
    target_link_libraries(sfm_tf_inventory PRIVATE "${SFM_STEAM_DEPS_DIR}/steam_api64.lib")
    target_sources(tf_inventory_core PRIVATE inventory_response.cpp "${CMAKE_CURRENT_BINARY_DIR}/inventory.pb.cc"
        "${CMAKE_SOURCE_DIR}/src/core/tier1/keyvaluesjson.cpp")
    target_include_directories(tf_inventory_core PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${_protobuf}/src")
    target_link_libraries(tf_inventory_core PUBLIC "${_tools}/libprotobuf.lib" crypt32)
    target_compile_definitions(tf_inventory_core PUBLIC SFM_TF_SDK)

    add_executable(tf_inventory_checks EXCLUDE_FROM_ALL
        "${CMAKE_SOURCE_DIR}/tests/tf_inventory.cpp" $<TARGET_OBJECTS:sfm_interfaces>)
    sfm_configure_source_target(tf_inventory_checks STD 17)
    target_compile_options(tf_inventory_checks PRIVATE /EHsc)
    target_include_directories(tf_inventory_checks PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}" "${_protobuf}/src")
    target_link_libraries(tf_inventory_checks PRIVATE tf_inventory_core sfm_paint)
    message(STATUS "TF inventory enabled with Source SDK 2013 at ${SFM_TF_SDK_ROOT}")
else()
    message(STATUS "TF inventory offline (configure SFM_TF_SDK_ROOT for Steam access)")
endif()
