#pragma once

#include <cstdio>
#include <string>

// Adapter for the replacement portion of the stock CMovieDoc writer. Paths
// passed to the operations must all use the same filesystem/path-ID namespace.
namespace sfm {

enum class SessionSaveStatus {
    Saved,
    InvalidPath,
    NoTemporaryName,
    WriteFailed,
    BackupRenameFailed,
    InstallRenameFailed,
};

struct SessionSaveResult {
    SessionSaveStatus status;
    // On failure this identifies the candidate, which may contain recoverable data.
    std::string temporaryPath;
    std::string backupPath;
};

inline std::string SessionSaveWithExtension(const std::string& path, const char* extension) {
    std::string result = path;
    const auto slash = result.find_last_of("/\\");
    const auto dot = result.find_last_of('.');
    if (dot != std::string::npos && (slash == std::string::npos || dot > slash)) {
        result.resize(dot);
    }
    result += '.';
    result += extension;
    return result;
}

// Ops supplies Exists(path), Write(path), Remove(path), and Rename(from, to).
// Remove has no return value in Source IFileSystem; Rename and Write return bool.
// Failed installation leaves the new candidate and (if created) the backup.
template <typename Ops>
SessionSaveResult SaveSessionWithBackup(const char* path, Ops& ops) {
    if (!path || !*path) {
        return {SessionSaveStatus::InvalidPath, {}, {}};
    }
    const std::string target(path);
    if (!ops.Exists(target.c_str())) {
        return {ops.Write(target.c_str()) ? SessionSaveStatus::Saved : SessionSaveStatus::WriteFailed, {}, {}};
    }

    std::string candidate;
    for (int i = 0; i != 1000; ++i) {
        char extension[4];
        std::snprintf(extension, sizeof(extension), "%03d", i);
        candidate = SessionSaveWithExtension(target, extension);
        if (!ops.Exists(candidate.c_str())) break;
        candidate.clear();
    }
    if (candidate.empty()) return {SessionSaveStatus::NoTemporaryName, {}, {}};
    const std::string backup = SessionSaveWithExtension(target, "bak");
    // Avoid self-renames for unusual paths such as a target already named .bak.
    if (backup == target || candidate == target || candidate == backup) {
        return {SessionSaveStatus::InvalidPath, {}, {}};
    }
    if (!ops.Write(candidate.c_str())) return {SessionSaveStatus::WriteFailed, candidate, backup};
    if (ops.Exists(backup.c_str())) ops.Remove(backup.c_str());
    if (!ops.Rename(target.c_str(), backup.c_str())) {
        return {SessionSaveStatus::BackupRenameFailed, candidate, backup};
    }
    if (!ops.Rename(candidate.c_str(), target.c_str())) {
        return {SessionSaveStatus::InstallRenameFailed, candidate, backup};
    }
    return {SessionSaveStatus::Saved, {}, backup};
}

} // namespace sfm
