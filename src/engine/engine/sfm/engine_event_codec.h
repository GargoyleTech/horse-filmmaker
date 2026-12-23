#pragma once
#include <cstddef>
#include <cstdint>

// Offline, schema-ordered field codec; no KeyValues, events or networking.
// Buffers have exactly bit_capacity usable bits; bit_position advances on
// success. A failure can leave earlier fields and bits already processed.
namespace sfm_event_codec {
enum class FieldType : unsigned char { Local=0, String=1, Float=2, Long=3, Short=4, Byte=5, Bool=6, Uint64=7 };
struct BitWriter { std::uint8_t *data; std::size_t bit_capacity; std::size_t bit_position; };
struct BitReader { const std::uint8_t *data; std::size_t bit_capacity; std::size_t bit_position; };
// The caller selects the member required by type. Strings are null-terminated
// bytes. Decode writes into caller-owned storage, including the terminator.
struct Field {
    FieldType type;
    std::int32_t integer;
    std::uint64_t uint64_value;
    float float_value;
    const char *string_value;
    char *string_output;
    std::size_t string_capacity;
};
// Valid stock inputs: event ID 0..511; Short -32768..32767; Byte 0..255;
// Bool is zero or nonzero. Decode accepts strings up to 1023 bytes, excluding
// terminator, matching the stock reader's 1024-byte temporary buffer.
bool write_event_id(BitWriter &writer, unsigned int event_id);
bool read_event_id(BitReader &reader, unsigned int &event_id);
bool write_field(BitWriter &writer, const Field &field);
bool read_field(BitReader &reader, Field &field);
} // namespace sfm_event_codec
