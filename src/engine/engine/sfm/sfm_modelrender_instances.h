#pragma once
#include <cstddef>
#include <cstdint>

// Standalone stock-behavior adapter, not a binary-compatible engine interface.
// Address words represent 32-bit target addresses or caller-defined tokens.
namespace sfm_modelrender {
struct InstanceRecord {
    std::uint32_t renderable;
    std::uint32_t model;
    std::uint32_t decals;
    std::uint8_t unknown_0c[0xee];
    std::uint16_t flags;
    std::uint32_t light_cache;
    std::uint8_t unknown_100[8];
};
static_assert(offsetof(InstanceRecord, flags) == 0xfa, "flags offset");
static_assert(offsetof(InstanceRecord, light_cache) == 0xfc, "light cache offset");
static_assert(sizeof(InstanceRecord) == 0x108, "instance stride");

struct InstanceChangeHost {
    void *context;
    std::uint32_t (*get_model)(void *, std::uint32_t renderable);
    void (*remove_shadows)(void *, std::uint16_t handle);
    void (*different_models)(void *); // optional diagnostic equivalent to DevMsg
};
// Non-invalid handles must index existing records. The host owns all storage,
// preserves the selected record's address across callbacks, and supplies both
// mandatory callbacks. Neither function checks record liveness or bounds.
void SetStaticLighting(InstanceRecord *records, std::uint16_t handle,
                       const std::uint32_t *cache);
std::uint32_t GetStaticLighting(const InstanceRecord *records, std::uint16_t handle);
bool ChangeInstance(InstanceRecord *records, std::uint16_t handle,
                    std::uint32_t renderable, const InstanceChangeHost &host);
} // namespace sfm_modelrender
