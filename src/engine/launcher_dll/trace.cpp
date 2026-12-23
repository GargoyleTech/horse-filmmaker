#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>

// Avoid the engine logging system here. It comes and goes with the modules
// that this trace is meant to diagnose, especially during startup failures.
void SfmStage(const char *phase, const char *detail) {
    const DWORD saved = GetLastError();
    char line[2048];
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "%lu %llu %s %s\r\n",
                        GetCurrentProcessId(), GetTickCount64(), phase, detail ? detail : "");
    if (n > 0) {
        HANDLE file = CreateFileW(L"sfm-launcher.log", FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                  nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE) {
            DWORD written;
            WriteFile(file, line, n, &written, nullptr);
            CloseHandle(file);
        }
    }
    SetLastError(saved);
}
