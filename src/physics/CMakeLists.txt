# vphysics.dll (x64 bridge to vphysics_tf.dll)
set(VP "${CMAKE_CURRENT_SOURCE_DIR}/vphysics")
add_library(vphysics SHARED
    "${VP}/physics.cpp"
    "${VP}/packed_tokens.cpp"
    "${VP}/slots.asm"
)
sfm_configure_source_target(vphysics STD 17)
target_include_directories(vphysics PRIVATE "${VP}")
target_compile_definitions(vphysics PRIVATE _USRDLL _WINDOWS SFM_OBJECT_BRIDGE)
target_compile_options(vphysics PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/EHsc /W3>)
target_link_options(vphysics PRIVATE /OPT:REF /OPT:ICF /INCREMENTAL:NO)
