#pragma once
#include <string>

namespace sfm_core {

struct OptionsRuntime {
    // Mouse & Viewport
    bool invertPitch = false;
    bool invertYaw = false;
    bool invertWheelFov = false;
    float rotateSnapDegrees = 15.f;

    // Audio
    float monitorVolume = 1.f;
    std::string outputDevice;

    // Editor
    int interfaceScale = 100;
    bool autoHideEngine = true;
    std::string stylesheetPreset = "default";
    int autosaveMinutes = 5;
    int autosaveRetention = 3;
    int bookmarkRadius = 6;
    bool skipStartupWizard = false;
    bool disableStartupScripts = false;

    // Performance (live / next-export)
    int exportTargetMb = -1;
    int imageWorkers = 0; // 0 = auto
    int imageBudgetMb = 512;
    bool syncImages = false;
    int videoSlots = 4;
    int videoBudgetMb = 256;
    bool syncVideo = false;
    bool noExportPreview = false;
};

std::wstring optionsFilePath();
void loadOptions(OptionsRuntime &out);
bool saveOptions(const OptionsRuntime &in);

} // namespace sfm_core
