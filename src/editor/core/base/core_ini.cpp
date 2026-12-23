#include "core_ini.h"
#include "core_util.h"
#include <cstdlib>
#include <sstream>
#include <vector>

namespace sfm_core {

std::pair<std::string, std::string> CoreIni::splitKey(std::string_view fullKey) {
    const size_t slash = fullKey.find('/');
    if (slash == std::string_view::npos) {
        return {"General", std::string(fullKey)};
    }
    return {std::string(fullKey.substr(0, slash)), std::string(fullKey.substr(slash + 1))};
}

bool CoreIni::loadFile(const std::wstring &path) {
    m_sections.clear();
    std::vector<uint8_t> bytes;
    if (!readAllBytes(path, bytes)) return false;

    std::string text(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    // Strip optional UTF-8 BOM.
    if (text.size() >= 3 && (unsigned char)text[0] == 0xEF &&
        (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) {
        text.erase(0, 3);
    }

    std::string currentSection = "General";
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string trimmed = trimAscii(line);
        if (!trimmed.empty() && trimmed[0] != ';' && trimmed[0] != '#') {
            if (trimmed.front() == '[' && trimmed.back() == ']' && trimmed.size() >= 2) {
                currentSection = trimAscii(std::string_view(trimmed).substr(1, trimmed.size() - 2));
            } else {
                const size_t eq = line.find('=');
                if (eq != std::string::npos) {
                    std::string key = trimAscii(std::string_view(line).substr(0, eq));
                    std::string val = std::string(std::string_view(line).substr(eq + 1));
                    // Normalize Qt backslash subkeys to forward slashes.
                    for (char &c : key) {
                        if (c == '\\') c = '/';
                    }
                    m_sections[currentSection][key] = val;
                }
            }
        }
        if (end == text.size()) break;
        pos = end + 1;
    }
    return true;
}

bool CoreIni::saveFile(const std::wstring &path) const {
    std::ostringstream out;
    bool first = true;
    for (const auto &secPair : m_sections) {
        if (secPair.second.empty()) continue;
        if (!first) out << "\r\n";
        first = false;
        out << "[" << secPair.first << "]\r\n";
        for (const auto &kv : secPair.second) {
            std::string key = kv.first;
            for (char &c : key) {
                if (c == '/') c = '\\';
            }
            out << key << "=" << kv.second << "\r\n";
        }
    }
    const std::string data = out.str();
    return writeAllBytesAtomic(path, reinterpret_cast<const uint8_t *>(data.data()), data.size(), true);
}

bool CoreIni::contains(std::string_view fullKey) const {
    auto [sec, key] = splitKey(fullKey);
    auto sit = m_sections.find(sec);
    if (sit == m_sections.end()) return false;
    return sit->second.find(key) != sit->second.end();
}

std::string CoreIni::getString(std::string_view fullKey, std::string_view fallback) const {
    auto [sec, key] = splitKey(fullKey);
    auto sit = m_sections.find(sec);
    if (sit == m_sections.end()) return std::string(fallback);
    auto kit = sit->second.find(key);
    return kit == sit->second.end() ? std::string(fallback) : kit->second;
}

int CoreIni::getInt(std::string_view fullKey, int fallback) const {
    if (!contains(fullKey)) return fallback;
    const std::string s = getString(fullKey);
    char *end = nullptr;
    const long v = std::strtol(s.c_str(), &end, 10);
    return (end != s.c_str()) ? int(v) : fallback;
}

double CoreIni::getDouble(std::string_view fullKey, double fallback) const {
    if (!contains(fullKey)) return fallback;
    const std::string s = getString(fullKey);
    char *end = nullptr;
    const double v = std::strtod(s.c_str(), &end);
    return (end != s.c_str()) ? v : fallback;
}

bool CoreIni::getBool(std::string_view fullKey, bool fallback) const {
    if (!contains(fullKey)) return fallback;
    const std::string s = toLowerAscii(trimAscii(getString(fullKey)));
    if (s == "true" || s == "1" || s == "yes") return true;
    if (s == "false" || s == "0" || s == "no") return false;
    return fallback;
}

void CoreIni::setString(std::string_view fullKey, std::string_view value) {
    auto [sec, key] = splitKey(fullKey);
    m_sections[sec][key] = std::string(value);
}

void CoreIni::setInt(std::string_view fullKey, int value) {
    setString(fullKey, std::to_string(value));
}

void CoreIni::setDouble(std::string_view fullKey, double value) {
    std::ostringstream oss;
    oss << value;
    setString(fullKey, oss.str());
}

void CoreIni::setBool(std::string_view fullKey, bool value) {
    setString(fullKey, value ? "true" : "false");
}

void CoreIni::remove(std::string_view fullKey) {
    auto [sec, key] = splitKey(fullKey);
    auto sit = m_sections.find(sec);
    if (sit == m_sections.end()) return;
    sit->second.erase(key);
}

void CoreIni::clear() {
    m_sections.clear();
}

} // namespace sfm_core
