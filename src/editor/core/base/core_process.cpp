#include "core_process.h"
#include <windows.h>
#include <thread>

namespace sfm_core {

static std::wstring quoteArg(const std::wstring &arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        return arg;
    }
    std::wstring out;
    out.push_back(L'"');
    for (size_t i = 0; i < arg.size(); ++i) {
        size_t backslashes = 0;
        while (i < arg.size() && arg[i] == L'\\') {
            ++backslashes;
            ++i;
        }
        if (i == arg.size()) {
            out.append(backslashes * 2, L'\\');
            break;
        }
        if (arg[i] == L'"') {
            out.append(backslashes * 2 + 1, L'\\');
            out.push_back(L'"');
        } else {
            out.append(backslashes, L'\\');
            out.push_back(arg[i]);
        }
    }
    out.push_back(L'"');
    return out;
}

static void drainPipe(HANDLE hRead, std::string &dest) {
    char buf[4096];
    DWORD n = 0;
    while (ReadFile(hRead, buf, sizeof(buf), &n, nullptr) && n > 0) {
        dest.append(buf, buf + n);
    }
}

ProcessResult runProcess(const std::wstring &exePath,
                         const std::vector<std::wstring> &args,
                         const std::wstring &workDir,
                         bool noWindow) {
    ProcessResult res;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE outRead = nullptr, outWrite = nullptr;
    HANDLE errRead = nullptr, errWrite = nullptr;
    if (!CreatePipe(&outRead, &outWrite, &sa, 0) || !CreatePipe(&errRead, &errWrite, &sa, 0)) {
        if (outRead) CloseHandle(outRead);
        if (outWrite) CloseHandle(outWrite);
        if (errRead) CloseHandle(errRead);
        if (errWrite) CloseHandle(errWrite);
        res.error = "Failed to create process pipes.";
        return res;
    }
    SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(errRead, HANDLE_FLAG_INHERIT, 0);

    std::wstring cmdLine = quoteArg(exePath);
    for (const auto &a : args) {
        cmdLine.push_back(L' ');
        cmdLine += quoteArg(a);
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = nullptr;
    si.hStdOutput = outWrite;
    si.hStdError = errWrite;

    PROCESS_INFORMATION pi{};
    const DWORD flags = noWindow ? CREATE_NO_WINDOW : 0;
    const BOOL ok = CreateProcessW(
        exePath.c_str(),
        cmdLine.data(),
        nullptr,
        nullptr,
        TRUE,
        flags,
        nullptr,
        workDir.empty() ? nullptr : workDir.c_str(),
        &si,
        &pi);

    // Close child ends in parent so ReadFile hits EOF when child exits.
    CloseHandle(outWrite);
    CloseHandle(errWrite);

    if (!ok) {
        const DWORD code = GetLastError();
        CloseHandle(outRead);
        CloseHandle(errRead);
        res.error = "CreateProcessW failed (error " + std::to_string(code) + ").";
        return res;
    }

    res.started = true;
    std::thread tOut(drainPipe, outRead, std::ref(res.stdoutText));
    std::thread tErr(drainPipe, errRead, std::ref(res.stderrText));

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    res.exitCode = exitCode;

    tOut.join();
    tErr.join();

    CloseHandle(outRead);
    CloseHandle(errRead);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return res;
}

} // namespace sfm_core
