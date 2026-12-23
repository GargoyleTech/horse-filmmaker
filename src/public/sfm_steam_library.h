// Steam install detection shared by the engine (src/engine/filesystem/retail_content.cpp) and the
// launcher (src/launcher/launcher_ui.cpp), so both pick the same library, manifest and install
// folder for every app. Header-only: each binary compiles its own copy (the engine with the static
// CRT, the launcher with Qt's dynamic one), which keeps the build graph unchanged.
//
// Qt-free and Tier0-free; every probe is a registry read, a small text file read or a stat of a
// known path, never a directory scan, so it is cheap enough to run on every launch.
//   roots:     SFM_STEAM_ROOT (tests / portable setups; exclusive) or HKCU SteamPath, HKLM InstallPath
//              (WOW6432Node and native views) and Steam under %ProgramFiles(x86)%, %ProgramW6432%, %ProgramFiles%.
//   libraries: each root plus every path in <root>/steamapps/libraryfolders.vdf (both the current
//              "N" { "path" ... } layout and the old "N" "path" layout).
//   apps:      <library>/steamapps/appmanifest_<id>.acf; "StateFlags" bit 4 = fully installed.
//
// The includer must include <windows.h> first (with its own WIN32_LEAN_AND_MEAN / NOMINMAX choice).
// Needs C++17 and exceptions enabled (std::filesystem).
#ifndef SFM_STEAM_LIBRARY_H
#define SFM_STEAM_LIBRARY_H
#pragma once

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace sfm_steam {
namespace fs = std::filesystem;

// Steam app ids and the content folder inside each install that proves it is usable.
inline constexpr unsigned kAppTf2 = 440;          // tf
inline constexpr unsigned kAppPortal2 = 620;      // portal2
inline constexpr unsigned kAppHl2 = 220;          // hl2
inline constexpr unsigned kAppHl2Ep1 = 380;       // episodic
inline constexpr unsigned kAppHl2Ep2 = 420;       // ep2
inline constexpr unsigned kAppSfm = 1840;         // game

inline constexpr unsigned kStateFullyInstalled = 4;
inline constexpr std::uintmax_t kMaxTextFile = 16u << 20;

inline std::wstring envVar(const wchar_t *key) {
    const DWORD need = GetEnvironmentVariableW(key, nullptr, 0);
    if (need <= 1) {
        return {};
    }
    std::wstring value(need, L'\0');
    const DWORD got = GetEnvironmentVariableW(key, value.data(), need);
    if (got == 0 || got >= need) {
        return {};
    }
    value.resize(got);
    return value;
}

// Steam writes VDF files as UTF-8. Fall back to the ANSI code page for files some other tool wrote.
inline std::wstring widen(const std::string &s) {
    if (s.empty() || s.size() > 0x7fffffffu) {
        return {};
    }
    const int len = static_cast<int>(s.size());
    for (UINT cp : {static_cast<UINT>(CP_UTF8), static_cast<UINT>(CP_ACP)}) {
        const DWORD flags = cp == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0;
        const int n = MultiByteToWideChar(cp, flags, s.data(), len, nullptr, 0);
        if (n <= 0) {
            continue;
        }
        std::wstring out(static_cast<size_t>(n), L'\0');
        if (MultiByteToWideChar(cp, flags, s.data(), len, out.data(), n) == n) {
            return out;
        }
    }
    return {};
}

inline bool isDir(const fs::path &p) {
    std::error_code ec;
    return !p.empty() && fs::is_directory(p, ec);
}

inline bool isFile(const fs::path &p) {
    std::error_code ec;
    return !p.empty() && fs::is_regular_file(p, ec);
}

inline bool readSmallFile(const fs::path &p, std::string &out) {
    std::error_code ec;
    const std::uintmax_t size = fs::file_size(p, ec);
    if (ec || size > kMaxTextFile) {
        return false;
    }
    std::ifstream in(p, std::ios::binary);
    if (!in) {
        return false;
    }
    out.assign(static_cast<size_t>(size), '\0');
    in.read(out.data(), static_cast<std::streamsize>(out.size()));
    out.resize(static_cast<size_t>(in.gcount()));
    if (out.size() >= 3 && std::memcmp(out.data(), "\xEF\xBB\xBF", 3) == 0) {
        out.erase(0, 3);
    }
    return true;
}

// Minimal KeyValues text reader. Malformed input (unterminated strings or sections, stray braces,
// dangling keys) yields whatever parsed cleanly before the damage; it never throws.
struct KvNode {
    std::string key;
    std::string value;
    bool section = false;
    std::vector<KvNode> children;

    const KvNode *find(const char *name) const {
        for (const KvNode &c : children) {
            if (!_stricmp(c.key.c_str(), name)) {
                return &c;
            }
        }
        return nullptr;
    }
    std::string text(const char *name) const {
        const KvNode *c = find(name);
        return (c && !c->section) ? c->value : std::string();
    }
};

class KvParser {
public:
    explicit KvParser(const std::string &text) : m_s(text) {}

    KvNode parse() {
        KvNode root;
        root.section = true;
        parseBody(root.children, 0);
        return root;
    }

private:
    enum class Tok { End, Open, Close, Str };
    static constexpr int kMaxDepth = 32;

    Tok next(std::string &out) {
        for (;;) {
            while (m_i < m_s.size() && static_cast<unsigned char>(m_s[m_i]) <= ' ') {
                ++m_i;
            }
            if (m_i >= m_s.size()) {
                return Tok::End;
            }
            if (m_s.compare(m_i, 2, "//") == 0) {
                while (m_i < m_s.size() && m_s[m_i] != '\n') {
                    ++m_i;
                }
                continue;
            }
            const char c = m_s[m_i];
            if (c == '{') {
                ++m_i;
                return Tok::Open;
            }
            if (c == '}') {
                ++m_i;
                return Tok::Close;
            }
            out.clear();
            if (c == '"') {
                // Steam escapes only backslashes and quotes in paths; keep any other backslash.
                for (++m_i; m_i < m_s.size() && m_s[m_i] != '"'; ++m_i) {
                    char ch = m_s[m_i];
                    if (ch == '\\' && m_i + 1 < m_s.size() && (m_s[m_i + 1] == '\\' || m_s[m_i + 1] == '"')) {
                        ch = m_s[++m_i];
                    }
                    out += ch;
                }
                if (m_i < m_s.size()) {
                    ++m_i;
                }
                return Tok::Str;
            }
            const size_t start = m_i;
            while (m_i < m_s.size() && static_cast<unsigned char>(m_s[m_i]) > ' ' && m_s[m_i] != '{' &&
                   m_s[m_i] != '}' && m_s[m_i] != '"') {
                ++m_i;
            }
            out.assign(m_s, start, m_i - start);
            if (out.size() >= 2 && out.front() == '[' && out.back() == ']') {
                continue;  // platform conditional such as [$WIN32]
            }
            return Tok::Str;
        }
    }

    void parseBody(std::vector<KvNode> &out, int depth) {
        if (depth > kMaxDepth) {
            m_i = m_s.size();
            return;
        }
        std::string key;
        for (;;) {
            const Tok t = next(key);
            if (t == Tok::End || t == Tok::Close) {
                return;
            }
            if (t == Tok::Open) {
                std::vector<KvNode> stray;
                parseBody(stray, depth + 1);
                continue;
            }
            KvNode node;
            node.key = key;
            const Tok v = next(node.value);
            if (v == Tok::Str) {
                out.push_back(std::move(node));
                continue;
            }
            if (v != Tok::Open) {
                return;
            }
            node.section = true;
            node.value.clear();
            parseBody(node.children, depth + 1);
            out.push_back(std::move(node));
        }
    }

    const std::string &m_s;
    size_t m_i = 0;
};

inline std::wstring pathKey(fs::path p) {
    p.make_preferred();
    std::wstring s = p.lexically_normal().wstring();
    while (s.size() > 3 && s.back() == L'\\') {
        s.pop_back();
    }
    return s;
}

inline bool samePath(const fs::path &a, const fs::path &b) {
    const std::wstring x = pathKey(a), y = pathKey(b);
    return x.size() < 0x7fffffffu && y.size() < 0x7fffffffu &&
           CompareStringOrdinal(x.c_str(), static_cast<int>(x.size()), y.c_str(), static_cast<int>(y.size()), TRUE) == CSTR_EQUAL;
}

inline void addDir(std::vector<fs::path> &list, fs::path p) {
    if (p.empty() || !p.is_absolute() || !isDir(p)) {
        return;
    }
    for (const fs::path &q : list) {
        if (samePath(q, p)) {
            return;
        }
    }
    p.make_preferred();
    list.push_back(p.lexically_normal());
}

inline std::wstring regString(HKEY hive, const wchar_t *subkey, const wchar_t *name) {
    DWORD bytes = 0;
    if (RegGetValueW(hive, subkey, name, RRF_RT_REG_SZ, nullptr, nullptr, &bytes) != ERROR_SUCCESS ||
        bytes < sizeof(wchar_t) || bytes > 64 * 1024) {
        return {};
    }
    std::wstring value(bytes / sizeof(wchar_t), L'\0');
    if (RegGetValueW(hive, subkey, name, RRF_RT_REG_SZ, nullptr, value.data(), &bytes) != ERROR_SUCCESS) {
        return {};
    }
    value.resize(wcsnlen(value.c_str(), value.size()));
    return value;
}

struct Install {
    std::wstring source;  // L"SFM_STEAM_ROOT" or L"registry"
    std::vector<fs::path> roots;
    std::vector<fs::path> libraries;
};

inline Install detectInstall() {
    Install in;
    const std::wstring custom = envVar(L"SFM_STEAM_ROOT");
    if (!custom.empty()) {
        // Exclusive, so tests and portable setups never see the machine's real Steam libraries.
        in.source = L"SFM_STEAM_ROOT";
        addDir(in.roots, fs::path(custom));
    } else {
        in.source = L"registry";
        addDir(in.roots, fs::path(regString(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath")));
        addDir(in.roots, fs::path(regString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath")));
        addDir(in.roots, fs::path(regString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath")));
        // Steam's default install folders, for machines whose registry entries are missing.
        for (const wchar_t *var : {L"ProgramFiles(x86)", L"ProgramW6432", L"ProgramFiles"}) {
            const std::wstring pf = envVar(var);
            if (!pf.empty()) {
                addDir(in.roots, fs::path(pf) / L"Steam");
            }
        }
    }
    for (const fs::path &root : in.roots) {
        addDir(in.libraries, root);
        std::string text;
        if (!readSmallFile(root / L"steamapps" / L"libraryfolders.vdf", text)) {
            continue;
        }
        const KvNode doc = KvParser(text).parse();
        const KvNode *folders = doc.find("libraryfolders");
        if (!folders || !folders->section) {
            continue;
        }
        for (const KvNode &entry : folders->children) {
            std::string value;
            if (entry.section) {
                value = entry.text("path");
            } else if (!entry.key.empty() && entry.key.find_first_not_of("0123456789") == std::string::npos) {
                value = entry.value;
            }
            const std::wstring wide = widen(value);
            if (!wide.empty()) {
                addDir(in.libraries, fs::path(wide));
            }
        }
    }
    return in;
}

struct App {
    bool manifestFound = false;  // a manifest whose appid matches and names a safe installdir
    bool fullyInstalled = false; // StateFlags bit 4
    unsigned stateFlags = 0;
    fs::path library;
    fs::path installDir;         // <library>/steamapps/common/<installdir>; may not exist
};

inline unsigned parseFlags(const std::string &s) {
    if (s.empty() || s.size() > 10 || s.find_first_not_of("0123456789") != std::string::npos) {
        return 0;
    }
    const unsigned long long v = std::strtoull(s.c_str(), nullptr, 10);
    return v > 0xffffffffull ? 0u : static_cast<unsigned>(v);
}

inline bool safeFolderName(const std::wstring &n) {
    return !n.empty() && n != L"." && n != L".." && n.find_first_of(L"\\/:*?\"<>|") == std::wstring::npos;
}

// A stale manifest can linger in one library after a move; prefer the copy that is fully
// installed and present on disk (with <contentSub> inside it when one is named), else report the
// first manifest found. The engine and the launcher both pick installs through this one rule.
inline App findApp(const Install &in, unsigned appId, const wchar_t *contentSub = nullptr) {
    App best;
    const std::string id = std::to_string(appId);
    const std::wstring file = L"appmanifest_" + std::to_wstring(appId) + L".acf";
    for (const fs::path &lib : in.libraries) {
        std::string text;
        if (!readSmallFile(lib / L"steamapps" / file, text)) {
            continue;
        }
        const KvNode doc = KvParser(text).parse();
        const KvNode *state = doc.find("AppState");
        if (!state || !state->section || state->text("appid") != id) {
            continue;
        }
        const std::wstring folder = widen(state->text("installdir"));
        if (!safeFolderName(folder)) {
            continue;
        }
        App app;
        app.manifestFound = true;
        app.stateFlags = parseFlags(state->text("StateFlags"));
        app.fullyInstalled = (app.stateFlags & kStateFullyInstalled) != 0;
        app.library = lib;
        app.installDir = lib / L"steamapps" / L"common" / folder;
        if (app.fullyInstalled && isDir(app.installDir) && (!contentSub || isDir(app.installDir / contentSub))) {
            return app;
        }
        if (!best.manifestFound) {
            best = app;
        }
    }
    return best;
}

}  // namespace sfm_steam

#endif  // SFM_STEAM_LIBRARY_H
