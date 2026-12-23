#pragma once
// 32-bit Windows VEngineModel016 subset; see analysis/matches/engine-modelrender-continuation.md.
#include <cstddef>
#include <cstdint>

namespace sfm_modelrender {
constexpr const char *interface_version = "VEngineModel016";
constexpr std::size_t draw_model_setup_slot = 18;
constexpr std::size_t draw_model_execute_slot = 19;
constexpr std::size_t get_model_decal_handles_slot = 27;
constexpr std::size_t instance_is_static_prop_slot = 30;
constexpr std::uint16_t invalid_instance = 0xffff;

// Pointer fields are 32-bit target addresses, not host pointers. Field names other
// than model, flags and instance are branch-layout matches, not all independently
// established by this target's instructions. No ownership is implied.
struct ModelRenderInfo {
    float origin[3];
    float angles[3];
    std::uint32_t renderable, model, model_to_world, lighting_offset, lighting_origin;
    std::int32_t flags, entity_index, skin, body, hitbox_set;
    std::uint16_t instance;
    std::uint16_t tail_padding;
};
static_assert(offsetof(ModelRenderInfo, model) == 0x1c, "model offset");
static_assert(offsetof(ModelRenderInfo, flags) == 0x2c, "flags offset");
static_assert(offsetof(ModelRenderInfo, instance) == 0x40, "instance offset");
static_assert(sizeof(ModelRenderInfo) == 0x44, "32-bit record size");
void copy_model_decal_handles(const unsigned char *instances, void *output, int output_stride,
                              int count, const std::uint16_t *handles);
struct DrawModelState;
struct Matrix3x4;
struct Interface { void **vtable; };
#if defined(_MSC_VER) && defined(_M_IX86)
using DrawModelSetup = bool (__thiscall *)(Interface *, ModelRenderInfo &, DrawModelState *, Matrix3x4 **);
using DrawModelExecute = void (__thiscall *)(Interface *, const DrawModelState &, const ModelRenderInfo &, Matrix3x4 *);
using GetModelDecalHandles = void (__thiscall *)(Interface *, void *, int, int, const std::uint16_t *);
// Behavioral name; original SFM source identifier is unknown.
using InstanceIsStaticProp = bool (__thiscall *)(Interface *, std::uint16_t);
inline void draw_model_execute(Interface *self, const DrawModelState &state,
                               const ModelRenderInfo &info, Matrix3x4 *bones) {
    reinterpret_cast<DrawModelExecute>(self->vtable[draw_model_execute_slot])(self, state, info, bones);
}
#endif
} // namespace sfm_modelrender

