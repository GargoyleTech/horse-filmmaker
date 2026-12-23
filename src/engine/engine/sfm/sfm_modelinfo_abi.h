#pragma once
// Stock SFM Win32 model-info subset. See engine-modelinfo-continuation.md.
#include <cstddef>
#include <cstdint>

namespace sfm_modelinfo {
constexpr const char *client_version = "VModelInfoClient004";
constexpr const char *server_version = "VModelInfoServer002";
constexpr std::size_t slot_count = 47;
struct Vector { float x, y, z; };
// Stock-sized storage view. Fields outside the verified accesses stay opaque.
struct ModelProjection {
    std::uint8_t unknown[0x110];
    std::int32_t type;
    std::uint32_t flags;
    Vector mins, maxs;
    float radius;
    union {
        struct {
            std::int32_t frames, width, height;
            std::uint32_t object_address;
        } sprite;
        struct {
            std::uint32_t world_brush_address;
            std::int32_t first_surface, surface_count;
            std::uint16_t render_handle, first_node;
        } brush;
        std::uint16_t studio_handle;
        std::uint8_t raw[0x10];
    } data;
};
static_assert(sizeof(ModelProjection) == 0x144, "stock model allocation size");
static_assert(offsetof(ModelProjection, type) == 0x110, "type offset");
static_assert(offsetof(ModelProjection, flags) == 0x114, "flags offset");
static_assert(offsetof(ModelProjection, mins) == 0x118, "mins offset");
static_assert(offsetof(ModelProjection, maxs) == 0x124, "maxs offset");
static_assert(offsetof(ModelProjection, radius) == 0x130, "radius offset");
static_assert(offsetof(ModelProjection, data.studio_handle) == 0x134, "studio handle offset");
static_assert(offsetof(ModelProjection, data.sprite.width) == 0x138, "width offset");
static_assert(offsetof(ModelProjection, data.sprite.height) == 0x13c, "height offset");
static_assert(offsetof(ModelProjection, data.sprite.object_address) == 0x140, "sprite object offset");
static_assert(offsetof(ModelProjection, data.brush.render_handle) == 0x140, "brush render handle offset");
static_assert(offsetof(ModelProjection, data.brush.first_node) == 0x142, "brush first node offset");
int model_type(const ModelProjection *model);
void model_bounds(const ModelProjection *model, Vector &mins, Vector &maxs);
int sprite_width(const ModelProjection *model);
int sprite_height(const ModelProjection *model);
float model_radius(const ModelProjection *model);
bool has_material_proxy(const ModelProjection *model);
bool is_translucent(const ModelProjection *model);
bool is_translucent_two_pass(const ModelProjection *model);
bool is_vertex_lit(const ModelProjection *model);
bool uses_env_cubemap(const ModelProjection *model);
struct StudioHeader;
struct VirtualModelProjection {
    std::uint8_t unknown[0x58];
    std::uint32_t groups_address;
    std::uint8_t unknown_after_groups[8];
    std::int32_t group_count;
};
static_assert(offsetof(VirtualModelProjection, groups_address) == 0x58, "virtual group array offset");
static_assert(offsetof(VirtualModelProjection, group_count) == 0x64, "virtual group count offset");
using FetchAnimBlock = unsigned char *(*)(void *, std::uint16_t, int);
using FetchStudioHeader = const StudioHeader *(*)(void *, std::uint16_t);
struct KeyValueBufferServices {
    void *context;
    FetchStudioHeader fetch_header;
    const VirtualModelProjection *(*fetch_virtual_model)(void *, const StudioHeader *);
    void (*put_string)(void *, const char *);
};
// The caller supplies a stock studio header and the already bound cache fetch.
unsigned char *get_anim_block(const StudioHeader *, int block, void *cache, FetchAnimBlock);
// The returned text borrows storage from the live studio header.
const char *model_keyvalue_text(const ModelProjection *, void *cache, FetchStudioHeader);
// Bind put_string to the legacy buffer operation, including its null-string behavior.
bool model_keyvalues_to_buffer(const ModelProjection *, const KeyValueBufferServices &);
struct Interface { void **vtable; };
#if defined(_MSC_VER) && defined(_M_IX86)
using GetAnimBlock = unsigned char *(__thiscall *)(const Interface *, const StudioHeader *, int);
using GetModelType = int (__thiscall *)(const Interface *, const ModelProjection *);
using GetModelBounds = void (__thiscall *)(const Interface *, const ModelProjection *, Vector &, Vector &);
using GetSpriteDimension = int (__thiscall *)(const Interface *, const ModelProjection *);
using GetModelRadius = float (__thiscall *)(Interface *, const ModelProjection *);
using ModelFlagQuery = bool (__thiscall *)(const Interface *, const ModelProjection *);
#endif
constexpr std::size_t bounds_slot = 6, type_slot = 9, proxy_slot = 11, translucent_slot = 12;
constexpr std::size_t two_pass_slot = 13, vertex_lit_slot = 18, radius_slot = 21;
constexpr std::size_t anim_block_slot = 25;
constexpr std::size_t sprite_width_slot = 30, sprite_height_slot = 31, env_cubemap_slot = 45;
}
