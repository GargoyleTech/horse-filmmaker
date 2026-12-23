# Custom x64 Qt6 Portable SFM Launcher

# Steam library / app manifest detection (base-game availability) comes from the header-only
# src/public/sfm_steam_library.h, which the engine's retail_content.cpp includes too.
add_library(sfm_launcher_ui SHARED
    launcher_ui.cpp
)
sfm_configure_qt_target(sfm_launcher_ui)
target_link_libraries(sfm_launcher_ui PRIVATE shell32 advapi32)
set_target_properties(sfm_launcher_ui PROPERTIES OUTPUT_NAME sfm_launcher_ui)

add_executable(sfm_launcher WIN32 launcher_main.cpp)
sfm_configure_source_target(sfm_launcher STD 17)
target_link_libraries(sfm_launcher PRIVATE shell32 user32)
set_target_properties(sfm_launcher PROPERTIES OUTPUT_NAME "SFM Launcher")
