#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace sfm_core {

std::wstring utf8ToWide(std::string_view s);
std::string wideToUtf8(std::wstring_view w);

std::string bytesToHex(const uint8_t *data, size_t size);
bool hexToBytes(std::string_view hex, std::vector<uint8_t> &out);

// RFC-4122 16-byte layout matching QUuid::createUuid().toRfc4122().
void generateUuid16(uint8_t out[16]);

std::vector<uint8_t> sha256Bytes(const uint8_t *data, size_t size);

std::string toLowerAscii(std::string_view s);
std::string trimAscii(std::string_view s);
bool startsWithIgnoreCase(std::string_view s, std::string_view prefix);
bool endsWithIgnoreCase(std::string_view s, std::string_view suffix);

std::string normalizeSlashes(std::string_view s);
std::wstring toNativePath(std::string_view utf8Path);

bool readAllBytes(const std::wstring &path, std::vector<uint8_t> &out, std::string *err = nullptr);
bool writeAllBytesAtomic(const std::wstring &destPath, const uint8_t *data, size_t size,
                         bool allowOverwrite, std::string *err = nullptr);

} // namespace sfm_core
