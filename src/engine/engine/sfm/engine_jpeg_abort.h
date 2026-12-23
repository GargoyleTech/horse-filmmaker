#pragma once

#include <cstddef>
#include <cstdint>

// Stock engine.dll's 32-bit IJG object prefix, only through fields used here.
// This is not a declaration of the complete JPEG ABI.
namespace sfm_engine_jpeg {
struct Common;
using AllocSmall = void *(*)(Common *, int, std::size_t);
using FreePool = void (*)(Common *, int);
using SelfDestruct = void (*)(Common *);

struct MemoryManagerPrefix {
    AllocSmall alloc_small;
    void *preceding_callbacks[8];
    FreePool free_pool;
    SelfDestruct self_destruct;
};
struct Common {
    void *error_manager;
    MemoryManagerPrefix *memory_manager;
    void *progress_manager;
    void *client_data;
    std::uint8_t is_decompressor_low_byte;
    std::uint8_t is_decompressor_remaining_bytes[3];
    std::int32_t global_state;
};
struct DecompressorPrefix {
    Common common;
    std::uint8_t unmodelled[0x10c - sizeof(Common)];
    void *marker_list;
};

struct ErrorManagerPrefix {
    void (*error_exit)(Common *);
    void *other_callbacks[4];
    std::int32_t message_code;
};

// Only the observed allocation layout and initialized byte are modeled.
struct QuantTable {
    std::uint16_t values[64];
    std::uint8_t sent_table;
    std::uint8_t padding;
};
struct HuffTable {
    std::uint8_t bits[17];
    std::uint8_t values[256];
    std::uint8_t sent_table;
};
static_assert(sizeof(QuantTable) == 0x82, "stock quantization allocation size");
static_assert(offsetof(QuantTable, sent_table) == 0x80, "stock initialized byte");
static_assert(sizeof(HuffTable) == 0x112, "stock Huffman allocation size");
static_assert(offsetof(HuffTable, sent_table) == 0x111, "stock initialized byte");

#if UINTPTR_MAX == UINT32_MAX
static_assert(offsetof(ErrorManagerPrefix, message_code) == 0x14, "Win32 JPEG layout");
static_assert(offsetof(Common, memory_manager) == 0x04, "Win32 JPEG layout");
static_assert(offsetof(Common, is_decompressor_low_byte) == 0x10, "Win32 JPEG layout");
static_assert(offsetof(Common, global_state) == 0x14, "Win32 JPEG layout");
static_assert(offsetof(MemoryManagerPrefix, free_pool) == 0x24, "Win32 JPEG layout");
static_assert(offsetof(MemoryManagerPrefix, self_destruct) == 0x28, "Win32 JPEG layout");
static_assert(offsetof(DecompressorPrefix, marker_list) == 0x10c, "Win32 JPEG layout");
#endif

void abort(Common *cinfo);
void destroy(Common *cinfo);
QuantTable *alloc_quant_table(Common *cinfo);
HuffTable *alloc_huff_table(Common *cinfo);
std::int32_t memory_available(Common *cinfo, std::int32_t minimum,
                              std::int32_t maximum, std::int32_t allocated);
void open_backing_store(Common *cinfo, void *info, std::int32_t bytes);
void copy_sample_rows(std::uint8_t *const *input, int source_row,
                      std::uint8_t *const *output, int destination_row,
                      int row_count, std::uint32_t column_count);
void zero_far(void *target, std::uint32_t byte_count);
} // namespace sfm_engine_jpeg
