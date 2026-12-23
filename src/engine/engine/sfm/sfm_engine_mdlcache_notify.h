#pragma once
#include <cstddef>
#include <cstdint>

namespace sfm_engine_mdlcache {
struct Vec3 { float x, y, z; };
struct ModelBoundsView {
    std::uint8_t unknown[0x114];
    std::uint32_t flags;
    Vec3 mins, maxs;
    float radius;
};
struct StudioBoundsView {
    std::uint8_t unknown[0x68];
    Vec3 hull_min, hull_max;
    std::uint8_t unknown_after_hull[0x18];
    std::uint32_t flags;
};
static_assert(offsetof(ModelBoundsView, flags) == 0x114, "stock model flags");
static_assert(offsetof(StudioBoundsView, flags) == 0x98, "stock studio flags");
static_assert(offsetof(ModelBoundsView, mins) == 0x118, "stock model mins");
static_assert(offsetof(ModelBoundsView, maxs) == 0x124, "stock model maxs");
static_assert(offsetof(ModelBoundsView, radius) == 0x130, "stock model radius");
static_assert(offsetof(StudioBoundsView, hull_min) == 0x68, "stock studio hull min");
static_assert(offsetof(StudioBoundsView, hull_max) == 0x74, "stock studio hull max");

// CollisionView splits stock's nullable vcollide pointer from solids[0], which
// may itself be null. The adapter must obtain the first solid without adding a
// stock-inconsistent solid-count/null check. No stock objects are constructed.
struct CollisionView { bool present; const void *first_solid; };
// Synthetic adapter, not a stock vtable. get_materials must return 0..128;
// it owns the model-type-specific enumeration and any extra header lookup.
// Each query is called separately so observable ordering and writes match stock.
struct HardwareServices {
    int (*get_materials)(void *, ModelBoundsView *, int capacity, void **out);
    bool (*is_vertex_lit)(void *, void *material);
    bool (*is_translucent)(void *, void *material);
    bool (*has_proxy)(void *, void *material);
    bool (*needs_power_of_two_framebuffer)(void *, void *material, bool current_frame);
};
struct Services {
    void *context;
    ModelBoundsView *(*get_user_data)(void *, std::uint16_t);
    const StudioBoundsView *(*get_studio_header)(void *, std::uint16_t);
    CollisionView (*get_collision)(void *, std::uint16_t);
    void (*collide_get_aabb)(void *, Vec3 *mins, Vec3 *maxs, const void *solid,
                             const Vec3 &origin, const Vec3 &angles);
    const HardwareServices *hardware = nullptr;
};
enum class Result { no_model, handled, hardware_requires_separate_dispatch, ignored_type };
// Models stock slot 0 through explicit services. Without hardware services,
// type 1 returns the existing boundary after the user-data lookup.
Result on_data_loaded(const Services &, int type, std::uint16_t handle);
// Stock slot 1 is an unconditional return.
inline void on_data_unloaded(int, std::uint16_t) {}
}
