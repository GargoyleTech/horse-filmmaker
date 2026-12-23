#pragma once
#include <cstdint>

namespace sfm_engine_mdlcache {
// Pure arithmetic from stock ComputeModelFlags. The caller owns provider
// dispatch, nullable material handling, call ordering and model storage.
std::uint32_t begin_model_flags(std::uint32_t previous, std::uint32_t studio_flags);
std::uint32_t add_material_flags(std::uint32_t current, std::uint32_t studio_flags,
                                 bool vertex_lit, bool translucent,
                                 bool has_proxy, bool needs_power_of_two_framebuffer);
}
