#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct SfmPackedToken {
    uint16_t kind, group, fieldIndex;
    uint32_t type, flags, offset, length;
    std::string name, text;
    int32_t integer;
    float vector[4];
    int16_t pair[2];
};
// Decodes the typed token stream without changing case or parsing semantics.
// Throws std::runtime_error on malformed input or unknown field types.
std::vector<SfmPackedToken> SfmDecodePacked(const void *data, size_t size);
