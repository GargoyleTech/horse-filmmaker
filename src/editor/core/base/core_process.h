#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace sfm_core {

struct ProcessResult {
    bool started = false;
    uint32_t exitCode = 0;
    std::string stdoutText;
    std::string stderrText;
    std::string error;
};

ProcessResult runProcess(const std::wstring &exePath,
                         const std::vector<std::wstring> &args,
                         const std::wstring &workDir = {},
                         bool noWindow = true);

} // namespace sfm_core
