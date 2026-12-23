#pragma once
#include <map>
#include <string>
#include <string_view>

namespace sfm_core {

// Lightweight UTF-8 INI store compatible with QSettings::IniFormat sections.
class CoreIni {
public:
    bool loadFile(const std::wstring &path);
    bool saveFile(const std::wstring &path) const;

    bool contains(std::string_view fullKey) const;
    std::string getString(std::string_view fullKey, std::string_view fallback = {}) const;
    int getInt(std::string_view fullKey, int fallback = 0) const;
    double getDouble(std::string_view fullKey, double fallback = 0.0) const;
    bool getBool(std::string_view fullKey, bool fallback = false) const;

    void setString(std::string_view fullKey, std::string_view value);
    void setInt(std::string_view fullKey, int value);
    void setDouble(std::string_view fullKey, double value);
    void setBool(std::string_view fullKey, bool value);

    void remove(std::string_view fullKey);
    void clear();

private:
    static std::pair<std::string, std::string> splitKey(std::string_view fullKey);
    std::map<std::string, std::map<std::string, std::string>> m_sections;
};

} // namespace sfm_core
