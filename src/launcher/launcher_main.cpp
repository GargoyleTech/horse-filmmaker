#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <cstdlib>
#include <string>

typedef int (*SfmLauncherMainFn)(int argc, wchar_t **argv);

static std::wstring DirectoryOf(const std::wstring &path) {
    size_t pos = path.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? std::wstring() : path.substr(0, pos);
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    wchar_t exePath[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        MessageBoxW(nullptr, L"Failed to resolve launcher executable path.", L"SFM Launcher", MB_ICONERROR | MB_OK);
        return 1;
    }

    std::wstring rootDir = DirectoryOf(exePath);
    std::wstring binDir = rootDir + L"\\bin";
    SetDllDirectoryW(binDir.c_str());

    std::wstring uiDll = binDir + L"\\sfm_launcher_ui.dll";
    HMODULE mod = LoadLibraryW(uiDll.c_str());
    if (!mod) {
        DWORD err = GetLastError();
        wchar_t msg[512] = {};
        wsprintfW(msg, L"Failed to load '%s' (error %lu).\nEnsure SFM Launcher.exe sits next to bin\\.", uiDll.c_str(), err);
        MessageBoxW(nullptr, msg, L"SFM Launcher", MB_ICONERROR | MB_OK);
        return 1;
    }

    auto entry = reinterpret_cast<SfmLauncherMainFn>(GetProcAddress(mod, "SfmLauncherMain"));
    if (!entry) {
        MessageBoxW(nullptr, L"Missing entry point SfmLauncherMain in bin\\sfm_launcher_ui.dll.", L"SFM Launcher", MB_ICONERROR | MB_OK);
        return 1;
    }

    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    int rc = entry(argc, argv ? argv : __wargv);
    if (argv) {
        LocalFree(argv);
    }
    return rc;
}
