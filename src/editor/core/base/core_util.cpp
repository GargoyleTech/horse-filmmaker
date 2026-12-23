#include "core_util.h"
#include <windows.h>
#include <objbase.h>
#include <bcrypt.h>
#include <algorithm>
#include <cstdio>
#include <cstring>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "bcrypt.lib")

namespace sfm_core {

std::wstring utf8ToWide(std::string_view s) {
    if (s.empty()) return {};
    const int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(size_t(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), out.data(), needed);
    return out;
}

std::string wideToUtf8(std::wstring_view w) {
    if (w.empty()) return {};
    const int needed = WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(size_t(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), out.data(), needed, nullptr, nullptr);
    return out;
}

std::string bytesToHex(const uint8_t *data, size_t size) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.resize(size * 2);
    for (size_t i = 0; i < size; ++i) {
        out[i * 2] = kHex[(data[i] >> 4) & 0xF];
        out[i * 2 + 1] = kHex[data[i] & 0xF];
    }
    return out;
}

static int hexNibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool hexToBytes(std::string_view hex, std::vector<uint8_t> &out) {
    out.clear();
    if (hex.size() % 2 != 0) return false;
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i < hex.size(); i += 2) {
        const int hi = hexNibble(hex[i]);
        const int lo = hexNibble(hex[i + 1]);
        if (hi < 0 || lo < 0) {
            out.clear();
            return false;
        }
        out.push_back(uint8_t((hi << 4) | lo));
    }
    return true;
}

void generateUuid16(uint8_t out[16]) {
    GUID g{};
    if (FAILED(CoCreateGuid(&g))) {
        std::memset(out, 0, 16);
        return;
    }
    // RFC-4122 big-endian layout matching QUuid::toRfc4122().
    out[0] = uint8_t((g.Data1 >> 24) & 0xFF);
    out[1] = uint8_t((g.Data1 >> 16) & 0xFF);
    out[2] = uint8_t((g.Data1 >> 8) & 0xFF);
    out[3] = uint8_t(g.Data1 & 0xFF);
    out[4] = uint8_t((g.Data2 >> 8) & 0xFF);
    out[5] = uint8_t(g.Data2 & 0xFF);
    out[6] = uint8_t((g.Data3 >> 8) & 0xFF);
    out[7] = uint8_t(g.Data3 & 0xFF);
    std::memcpy(out + 8, g.Data4, 8);
}

std::vector<uint8_t> sha256Bytes(const uint8_t *data, size_t size) {
    std::vector<uint8_t> digest;
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) {
        return digest;
    }
    DWORD hashObjSize = 0, cbData = 0, hashLen = 0;
    if (BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&hashObjSize),
                          sizeof(hashObjSize), &cbData, 0) >= 0 &&
        BCryptGetProperty(alg, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&hashLen),
                          sizeof(hashLen), &cbData, 0) >= 0) {
        std::vector<uint8_t> hashObj(hashObjSize);
        if (BCryptCreateHash(alg, &hash, hashObj.data(), hashObjSize, nullptr, 0, 0) >= 0) {
            if (!size || BCryptHashData(hash, const_cast<PUCHAR>(data), ULONG(size), 0) >= 0) {
                digest.resize(hashLen);
                if (BCryptFinishHash(hash, digest.data(), hashLen, 0) < 0) {
                    digest.clear();
                }
            }
            BCryptDestroyHash(hash);
        }
    }
    BCryptCloseAlgorithmProvider(alg, 0);
    return digest;
}

static char asciiLower(char c) {
    return (c >= 'A' && c <= 'Z') ? char(c + ('a' - 'A')) : c;
}

std::string toLowerAscii(std::string_view s) {
    std::string out(s);
    for (char &c : out) c = asciiLower(c);
    return out;
}

std::string trimAscii(std::string_view s) {
    size_t a = 0, b = s.size();
    while (a < b && (unsigned char)s[a] <= ' ') ++a;
    while (b > a && (unsigned char)s[b - 1] <= ' ') --b;
    return std::string(s.substr(a, b - a));
}

bool startsWithIgnoreCase(std::string_view s, std::string_view prefix) {
    if (prefix.size() > s.size()) return false;
    for (size_t i = 0; i < prefix.size(); ++i) {
        if (asciiLower(s[i]) != asciiLower(prefix[i])) return false;
    }
    return true;
}

bool endsWithIgnoreCase(std::string_view s, std::string_view suffix) {
    if (suffix.size() > s.size()) return false;
    const size_t off = s.size() - suffix.size();
    for (size_t i = 0; i < suffix.size(); ++i) {
        if (asciiLower(s[off + i]) != asciiLower(suffix[i])) return false;
    }
    return true;
}

std::string normalizeSlashes(std::string_view s) {
    std::string out(s);
    std::replace(out.begin(), out.end(), '\\', '/');
    return out;
}

std::wstring toNativePath(std::string_view utf8Path) {
    std::wstring w = utf8ToWide(utf8Path);
    std::replace(w.begin(), w.end(), L'/', L'\\');
    return w;
}

static std::string winErrorText(DWORD code) {
    char buf[256]{};
    DWORD n = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                             nullptr, code, 0, buf, sizeof(buf) - 1, nullptr);
    if (!n) {
        std::snprintf(buf, sizeof(buf), "Windows error %lu", code);
        return buf;
    }
    return trimAscii(std::string_view(buf, n));
}

bool readAllBytes(const std::wstring &path, std::vector<uint8_t> &out, std::string *err) {
    out.clear();
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        if (err) *err = winErrorText(GetLastError());
        return false;
    }
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(h, &size) || size.QuadPart < 0) {
        if (err) *err = winErrorText(GetLastError());
        CloseHandle(h);
        return false;
    }
    out.resize(size_t(size.QuadPart));
    size_t pos = 0;
    while (pos < out.size()) {
        const DWORD chunk = DWORD(std::min<size_t>(out.size() - pos, 16u * 1024u * 1024u));
        DWORD read = 0;
        if (!ReadFile(h, out.data() + pos, chunk, &read, nullptr) || read == 0) {
            if (err) *err = read == 0 ? "Unexpected end of file." : winErrorText(GetLastError());
            out.clear();
            CloseHandle(h);
            return false;
        }
        pos += read;
    }
    CloseHandle(h);
    return true;
}

bool writeAllBytesAtomic(const std::wstring &destPath, const uint8_t *data, size_t size,
                         bool allowOverwrite, std::string *err) {
    if (!allowOverwrite && GetFileAttributesW(destPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
        if (err) *err = "Choose a new name. A file already exists there.";
        return false;
    }
    static uint64_t seq = 0;
    std::wstring tmpPath;
    HANDLE h = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 32; ++attempt) {
        wchar_t suffix[64]{};
        std::swprintf(suffix, 64, L".%lu.%llu.%d.tmp", GetCurrentProcessId(),
                      static_cast<unsigned long long>(++seq), attempt);
        tmpPath = destPath + suffix;
        h = CreateFileW(tmpPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) break;
    }
    if (h == INVALID_HANDLE_VALUE) {
        if (err) *err = winErrorText(GetLastError());
        return false;
    }
    size_t pos = 0;
    while (pos < size) {
        const DWORD chunk = DWORD(std::min<size_t>(size - pos, 16u * 1024u * 1024u));
        DWORD written = 0;
        if (!WriteFile(h, data + pos, chunk, &written, nullptr) || written != chunk) {
            if (err) *err = winErrorText(GetLastError());
            CloseHandle(h);
            DeleteFileW(tmpPath.c_str());
            return false;
        }
        pos += written;
    }
    if (!FlushFileBuffers(h)) {
        if (err) *err = winErrorText(GetLastError());
        CloseHandle(h);
        DeleteFileW(tmpPath.c_str());
        return false;
    }
    CloseHandle(h);

    const DWORD flags = allowOverwrite ? MOVEFILE_REPLACE_EXISTING : 0;
    if (!MoveFileExW(tmpPath.c_str(), destPath.c_str(), flags)) {
        if (err) *err = winErrorText(GetLastError());
        DeleteFileW(tmpPath.c_str());
        return false;
    }
    return true;
}

} // namespace sfm_core
