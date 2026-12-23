#pragma once

#include <cstddef>
#include <cstdint>

// Decision and copy steps of stock Mod_LoadLeafMinDistToWater (0x100e4cf0).
// This adapter does not own map state or allocate memory.
namespace sfm_leaf_water_distance {

enum class Decision {
    discard,       // Store null in the map; no allocation is needed.
    invalid_size,  // Issue the stock funny-lump-size Host_Error.
    copy           // Allocate size bytes and copy the entire lump.
};

// The stock loader scans floor(size / 2) little-endian 16-bit values before
// validating alignment. Consequently an odd length is only an error if a
// non-0xffff complete entry exists and hardware_config_present is true.
// input must point to at least size bytes when size is nonzero.
Decision inspect(const std::uint8_t *input, std::uint32_t size,
                 bool hardware_config_present);

// Call only after inspect returns copy, with a writable, non-overlapping
// destination of at least size bytes.
void copy_lump(const std::uint8_t *input, std::uint32_t size,
               std::uint8_t *destination);
}
