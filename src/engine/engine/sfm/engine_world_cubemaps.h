#pragma once
#include <cstdint>
namespace sfm_world_cubemaps {
struct Lump { const std::uint8_t *data; std::uint32_t size; void *handle; };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t);
    void (*error_bad_size)(void *); // Host_Error, nonreturning
    void (*error_required)(void *); // Sys_Error, nonreturning
    std::uint8_t *(*allocate)(void *, std::uint32_t bytes);
    void (*publish)(void *, std::uint8_t *, std::uint32_t count);
    bool (*hdr_enabled)(void *);
    std::uint32_t (*find_texture)(void *, const char *name);
    bool (*is_error_texture)(void *, std::uint32_t texture);
    void (*warn_hdr_retry)(void *, const char *hdr, const char *non_hdr);
    void (*warn_default)(void *, std::uint32_t texture);
    void (*retain_texture)(void *, std::uint32_t texture);
    void (*begin_render_context)(void *);
    void (*bind_local_cubemap)(void *, std::uint32_t texture);
    void (*end_render_context)(void *);
    void (*close_lump)(void *, void *);
    const char *stripped_load_name; // stock load name after strip-extension
    bool require_cubemaps;
};
// The resolved name and final engine default texture must be valid. Inputs and
// allocation must be valid and nonoverlapping. Host uses IEEE-754 floats.
bool load(const Dependencies &deps);
}
