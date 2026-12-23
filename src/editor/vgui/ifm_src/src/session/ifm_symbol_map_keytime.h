#pragma once
#include <cstddef>
#include <cstdint>
// Safe, independent equivalent of the observed GetKeyTime indexed read for
// valid indices. Reject invalid inputs without changing out; never calls stock.
namespace ifm_symbol_map_keytime {
inline bool Read(const std::int32_t* ticks, std::size_t count, std::size_t index, std::int32_t& out) {
 if (!ticks || index >= count) return false;
 out = ticks[index]; return true;
}
}
