#pragma once
#include <cstddef>
#include <cstdint>

namespace sfm_engine_effects {
struct Vec3 { float x, y, z; };
struct ColorRGBExp32 { std::uint8_t r, g, b; std::int8_t exponent; };
struct DLight {
    std::int32_t flags; Vec3 origin; float radius; ColorRGBExp32 color;
    float die, decay, minlight; std::int32_t key, style;
    Vec3 direction; float inner_angle, outer_angle; std::uint32_t receiver_or_unknown;
};
static_assert(sizeof(DLight) == 0x44, "stock light stride");
static_assert(offsetof(DLight, radius) == 0x10 && offsetof(DLight, die) == 0x18 &&
              offsetof(DLight, key) == 0x24, "stock light offsets");

// Independent model: caller supplies current client time and the retirement setting.
// The callback models R_MarkDLightNotVisible; it may be null.
using MarkNotVisible = void (*)(int index, void *context);
class LightPools {
public:
    DLight dlights[32]{};
    DLight elights[64]{};
    std::uint32_t dlight_changed = 0, dlight_active = 0;
    bool active_dlights = false, active_elights = false;
    MarkNotVisible mark_not_visible = nullptr;
    void *callback_context = nullptr;
    DLight *alloc_dlight(int key, float time, bool retire_low_priority);
    DLight *alloc_elight(int key, float time, bool retire_low_priority);
    DLight *get_elight_by_key(int key, float time);
    int get_active_dlights(DLight **out);
    void clear();
    // Stock rebuilds the lists even when decay is disabled.
    void update(float time, float frame_time, bool decay);
};
}

