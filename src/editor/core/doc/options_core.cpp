#include "options_core.h"
#include "base/core_ini.h"
#include "base/core_util.h"
#include <windows.h>
#include <shellapi.h>
#include <algorithm>
#include <cstdlib>

namespace sfm_core {

std::wstring optionsFilePath() {
    wchar_t buf[MAX_PATH * 2]{};
    const DWORD n = GetEnvironmentVariableW(L"SFM_QT_HDR_JOB", buf, MAX_PATH * 2);
    if (n > 0 && n < MAX_PATH * 2) {
        return std::wstring(buf, n) + L"\\options.ini";
    }
    return L"..\\sfm-options.ini";
}

static int sanitizeScale(int percent) {
    return (percent == 125 || percent == 150 || percent == 175 || percent == 200) ? percent : 100;
}

static std::string sanitizeStylesheet(std::string_view preset) {
    const std::string low = toLowerAscii(trimAscii(preset));
    if (low == "valve" || low == "small" || low == "none") return low;
    return "default";
}

static bool cliHasParm(const wchar_t *parm, std::wstring *value = nullptr) {
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return false;
    bool found = false;
    for (int i = 1; i < argc; ++i) {
        if (_wcsicmp(argv[i], parm) != 0) continue;
        if (value) {
            if (i + 1 < argc) *value = argv[i + 1];
            else value->clear();
        }
        found = true;
        break;
    }
    LocalFree(argv);
    return found;
}

static void migrateLegacyOptionsIfNeeded() {
    wchar_t buf[8]{};
    if (GetEnvironmentVariableW(L"SFM_QT_HDR_JOB", buf, 8) > 0) return;
    const std::wstring modern = L"..\\sfm-options.ini";
    const std::wstring legacy = L"..\\qt-options.ini";
    if (GetFileAttributesW(modern.c_str()) == INVALID_FILE_ATTRIBUTES &&
        GetFileAttributesW(legacy.c_str()) != INVALID_FILE_ATTRIBUTES) {
        CopyFileW(legacy.c_str(), modern.c_str(), TRUE);
    }
}

void loadOptions(OptionsRuntime &out) {
    migrateLegacyOptionsIfNeeded();
    CoreIni ini;
    ini.loadFile(optionsFilePath());

    out.invertPitch = ini.getBool("Mouse/InvertPitch", false);
    out.invertYaw = ini.getBool("Mouse/InvertYaw", false);
    out.invertWheelFov = ini.getBool("Mouse/InvertWheelFov", false);
    out.rotateSnapDegrees = float(std::clamp(ini.getDouble("Mouse/RotateSnapDegrees", 15.0), 1.0, 90.0));

    out.monitorVolume = float(std::clamp(ini.getDouble("Audio/MonitorVolume", 1.0), 0.0, 1.0));
    out.outputDevice = ini.getString("Audio/OutputDevice", "");

    out.interfaceScale = sanitizeScale(ini.getInt("Editor/InterfaceScale", 100));
    out.autoHideEngine = ini.getBool("Editor/AutoHideEngineWindow", true);
    out.stylesheetPreset = sanitizeStylesheet(ini.getString("Editor/StylesheetPreset", "default"));
    out.autosaveMinutes = ini.getInt("Editor/AutosaveMinutes", 5);
    out.autosaveRetention = std::clamp(ini.getInt("Editor/AutosaveRetention", 3), 1, 50);

    int radius = std::clamp(ini.getInt("Editor/BookmarkRadius", 6), 1, 24);
    std::wstring cliRadius;
    if (cliHasParm(L"-sfm_bookmark_radius", &cliRadius) && !cliRadius.empty()) {
        const long parsed = std::wcstol(cliRadius.c_str(), nullptr, 10);
        if (parsed >= 1 && parsed <= 24) radius = int(parsed);
    }
    out.bookmarkRadius = radius;
    out.skipStartupWizard = ini.getBool("Editor/SkipStartupWizard", false);
    out.disableStartupScripts = ini.getBool("Editor/DisableStartupScripts", false);

    out.exportTargetMb = std::clamp(ini.getInt("Performance/ExportTargetMb", -1), -1, 65536);
    out.imageWorkers = std::clamp(ini.getInt("Performance/ImageWorkers", 0), 0, 32);
    out.imageBudgetMb = std::clamp(ini.getInt("Performance/ImageBudgetMb", 512), 1, 16384);
    out.syncImages = ini.getBool("Performance/SyncImages", false);
    out.videoSlots = std::clamp(ini.getInt("Performance/VideoSlots", 4), 2, 8);
    out.videoBudgetMb = std::clamp(ini.getInt("Performance/VideoBudgetMb", 256), 32, 4096);
    out.syncVideo = ini.getBool("Performance/SyncVideo", false);
    out.noExportPreview = ini.getBool("Performance/NoExportPreview", false);
}

bool saveOptions(const OptionsRuntime &in) {
    CoreIni ini;
    ini.loadFile(optionsFilePath());

    ini.setBool("Mouse/InvertPitch", in.invertPitch);
    ini.setBool("Mouse/InvertYaw", in.invertYaw);
    ini.setBool("Mouse/InvertWheelFov", in.invertWheelFov);
    ini.setDouble("Mouse/RotateSnapDegrees", std::clamp(double(in.rotateSnapDegrees), 1.0, 90.0));

    ini.setDouble("Audio/MonitorVolume", std::clamp(double(in.monitorVolume), 0.0, 1.0));
    ini.setString("Audio/OutputDevice", in.outputDevice);

    ini.setInt("Editor/InterfaceScale", sanitizeScale(in.interfaceScale));
    ini.setBool("Editor/AutoHideEngineWindow", in.autoHideEngine);
    ini.setString("Editor/StylesheetPreset", sanitizeStylesheet(in.stylesheetPreset));
    ini.setInt("Editor/AutosaveMinutes", in.autosaveMinutes);
    ini.setInt("Editor/AutosaveRetention", std::clamp(in.autosaveRetention, 1, 50));
    ini.setInt("Editor/BookmarkRadius", std::clamp(in.bookmarkRadius, 1, 24));
    ini.setBool("Editor/SkipStartupWizard", in.skipStartupWizard);
    ini.setBool("Editor/DisableStartupScripts", in.disableStartupScripts);

    ini.setInt("Performance/ExportTargetMb", std::clamp(in.exportTargetMb, -1, 65536));
    ini.setInt("Performance/ImageWorkers", std::clamp(in.imageWorkers, 0, 32));
    ini.setInt("Performance/ImageBudgetMb", std::clamp(in.imageBudgetMb, 1, 16384));
    ini.setBool("Performance/SyncImages", in.syncImages);
    ini.setInt("Performance/VideoSlots", std::clamp(in.videoSlots, 2, 8));
    ini.setInt("Performance/VideoBudgetMb", std::clamp(in.videoBudgetMb, 32, 4096));
    ini.setBool("Performance/SyncVideo", in.syncVideo);
    ini.setBool("Performance/NoExportPreview", in.noExportPreview);

    return ini.saveFile(optionsFilePath());
}

} // namespace sfm_core
