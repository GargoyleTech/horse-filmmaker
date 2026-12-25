cmake_minimum_required(VERSION 3.24)
project(SourceFilmmaker64 LANGUAGES C CXX ASM_MASM)

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Source Filmmaker 64 targets Win64 x64 MSVC. Configure with: cmake --preset release")
endif()

option(SFM_BUILD_VGUI_FALLBACK "Build legacy VGUI IFM fallback (ifm_vgui.dll)" ON)
option(SFM_BUILD_PORTAL2 "Build Portal 2 x64 client/server DLLs" ON)
option(SFM_BUILD_HL2 "Build HL2 (Episodic) x64 client/server DLLs (layer chain [hl2, common])" ON)

# scripts/check_game_unit.cmd compiles single game units from build/<preset>/compile_commands.json.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SFM_DEPS_DIR "${CMAKE_SOURCE_DIR}/build/deps" CACHE PATH "Provisioned dependencies root")
set(SFM_QT6_DIR "${SFM_DEPS_DIR}/qt6" CACHE PATH "Qt 6.8.3 MSVC x64 root")
set(SFM_STEAM_DEPS_DIR "${SFM_DEPS_DIR}/steam" CACHE PATH "Steam x64 runtime/import libs root")

if(NOT EXISTS "${SFM_QT6_DIR}/include/QtCore/qglobal.h")
    message(FATAL_ERROR "Qt6 not found at ${SFM_QT6_DIR}. Run: python scripts/setup_deps.py")
endif()
if(NOT EXISTS "${SFM_STEAM_DEPS_DIR}/steam_api64.lib")
    message(FATAL_ERROR "steam_api64.lib not found at ${SFM_STEAM_DEPS_DIR}. Run: python scripts/setup_deps.py")
endif()

file(GLOB _qt6_priv "${SFM_QT6_DIR}/include/QtCore/6.*/QtCore/private/qzipwriter_p.h")
if(NOT _qt6_priv)
    message(FATAL_ERROR "Qt6 private headers not found under ${SFM_QT6_DIR}/include/QtCore")
endif()
list(GET _qt6_priv 0 _qt6_priv_first)
get_filename_component(_qt6_priv_dir "${_qt6_priv_first}" DIRECTORY)
get_filename_component(_qt6_priv_dir "${_qt6_priv_dir}" DIRECTORY)
get_filename_component(SFM_QT6_CORE_PRIVATE_INC "${_qt6_priv_dir}" DIRECTORY)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

find_package(Python3 REQUIRED COMPONENTS Interpreter)

include("${CMAKE_SOURCE_DIR}/cmake/SfmTargets.cmake")

# Full debug symbols for every binary, without changing generated code.
# /Z7 keeps each object's debug info inside the .obj (no shared compile PDB
# to serialize parallel builds); the linker gathers it into <binary>.pdb.
# /DEBUG would otherwise switch the linker to /OPT:NOREF,NOICF and
# incremental linking, so the release optimizations are restated: the
# binaries match a build without symbols. /PDBALTPATH records only the PDB's
# file name, not this machine's build path.
option(SFM_DEBUG_SYMBOLS "Write a PDB beside every EXE/DLL (no runtime cost)" ON)
if(SFM_DEBUG_SYMBOLS)
    add_compile_options(
        $<$<COMPILE_LANGUAGE:C,CXX>:/Z7>
        $<$<COMPILE_LANGUAGE:ASM_MASM>:/Zi>
    )
    add_link_options(/DEBUG:FULL /OPT:REF /OPT:ICF /INCREMENTAL:NO "/PDBALTPATH:%_PDB%")
endif()

# Program version: <base>.<build> (<channel>), see cmake/SfmVersion.cmake.
# sfm_version is the only code that holds it. sfm_version_bump runs on every
# build and increments the build number kept in version_build.txt.
set(SFM_VERSION_BASE "0.10.1")
set(SFM_VERSION_CHANNEL "alpha")
set(_sfm_version_cpp "${CMAKE_BINARY_DIR}/generated/sfm_version.cpp")
set(_sfm_version_args
    "-DSOURCE_DIR=${CMAKE_SOURCE_DIR}" "-DOUT=${_sfm_version_cpp}"
    "-DBASE=${SFM_VERSION_BASE}" "-DCHANNEL=${SFM_VERSION_CHANNEL}")
execute_process(
    COMMAND "${CMAKE_COMMAND}" ${_sfm_version_args} -DBUMP=OFF -P "${CMAKE_SOURCE_DIR}/cmake/SfmVersion.cmake"
    COMMAND_ERROR_IS_FATAL ANY)
add_custom_target(sfm_version_bump
    COMMAND "${CMAKE_COMMAND}" ${_sfm_version_args} -DBUMP=ON -P "${CMAKE_SOURCE_DIR}/cmake/SfmVersion.cmake"
    BYPRODUCTS "${_sfm_version_cpp}"
    VERBATIM)
add_library(sfm_version STATIC "${_sfm_version_cpp}")
add_dependencies(sfm_version sfm_version_bump)
target_include_directories(sfm_version PRIVATE "${CMAKE_SOURCE_DIR}/src/public")
set_target_properties(sfm_version PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded")
# /Zl: no default CRT in the object, so /MT and /MD binaries can both link it.
target_compile_options(sfm_version PRIVATE /O2 /Zl)

add_subdirectory(thirdparty)
add_subdirectory(src/core)
add_subdirectory(src/physics)
add_subdirectory(src/render)
add_subdirectory(src/ui)
add_subdirectory(src/engine)
add_subdirectory(src/movie)
add_subdirectory(src/editor)
add_subdirectory(src/launcher)
add_subdirectory(src/games)
