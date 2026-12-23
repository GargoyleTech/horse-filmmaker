#pragma once

#include <cstdio>
#include <string>

namespace sfm_safe_save {

// Unknown must include errors and any state that the provider cannot prove.
enum class Presence { Absent, Present, Unknown };
enum class Identity { Same, Different, Unknown };
enum class Status {
    Saved, InvalidPath, LookupUnknown, IdentityUnknown, AliasedPath,
    NoTemporaryName, WriteFailed, BackupRemoveFailed, BackupRenameFailed, InstallRenameFailed
};
struct Result {
    Status status;
    std::string temporaryPath;
    std::string backupPath;
};

inline std::string WithExtension(const std::string& path, const char* extension) {
    std::string result = path;
    const auto slash = result.find_last_of("/\\");
    const auto dot = result.find_last_of('.');
    if (dot != std::string::npos && (slash == std::string::npos || dot > slash)) result.resize(dot);
    result += '.';
    result += extension;
    return result;
}

// A lexical .BAK check is necessary even when a file provider claims that
// missing paths have no identity. ValidatePath must reject other ambiguity.
inline bool HasBakExtension(const std::string& path) {
    const auto slash = path.find_last_of("/\\");
    const auto dot = path.find_last_of('.');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash) || path.size() - dot != 4) return false;
    auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? char(c + ('a' - 'A')) : c; };
    return lower(path[dot + 1]) == 'b' && lower(path[dot + 2]) == 'a' && lower(path[dot + 3]) == 'k';
}

// Provider contract, applied in a single physical filesystem namespace:
// ValidatePath(path) proves a fully-qualified ordinary file path and rejects
// unsupported, ambiguous or truncated names (including trailing spaces/dots,
// device and alternate-stream syntax). The existing parent must be writable.
// Probe(path) distinguishes Absent from errors, non-files and Unknown.
// CompareExisting(a,b) compares physical identity of two Present files and
// returns Unknown whenever identity is unprovable; it must detect hard links.
// Write(path), Remove(path), Rename(from,to) return bool. Operations must not
// replace an existing destination unexpectedly; Remove reports failure.
// All participants must remain stable under an external exclusive save lock.
// This API alone cannot prevent races from processes outside that lock.
template <typename Ops>
Result Save(const char* path, Ops& ops) {
    if (!path || !*path || !ops.ValidatePath(path)) return {Status::InvalidPath, {}, {}};
    const std::string target(path);
    if (HasBakExtension(target)) return {Status::AliasedPath, {}, {}};
    const Presence targetState = ops.Probe(target.c_str());
    if (targetState == Presence::Unknown) return {Status::LookupUnknown, {}, {}};
    if (targetState == Presence::Absent) {
        return {ops.Write(target.c_str()) ? Status::Saved : Status::WriteFailed, {}, {}};
    }

    const std::string backup = WithExtension(target, "bak");
    if (!ops.ValidatePath(backup.c_str())) return {Status::InvalidPath, {}, {}};
    const Presence backupState = ops.Probe(backup.c_str());
    if (backupState == Presence::Unknown) return {Status::LookupUnknown, {}, backup};
    if (backupState == Presence::Present) {
        const Identity identity = ops.CompareExisting(target.c_str(), backup.c_str());
        if (identity == Identity::Unknown) return {Status::IdentityUnknown, {}, backup};
        if (identity == Identity::Same) return {Status::AliasedPath, {}, backup};
    }

    std::string candidate;
    for (int i = 0; i != 1000; ++i) {
        char extension[4];
        std::snprintf(extension, sizeof(extension), "%03d", i);
        candidate = WithExtension(target, extension);
        if (!ops.ValidatePath(candidate.c_str())) return {Status::InvalidPath, {}, backup};
        const Presence state = ops.Probe(candidate.c_str());
        if (state == Presence::Unknown) return {Status::LookupUnknown, candidate, backup};
        if (state == Presence::Absent) break;
        candidate.clear();
    }
    if (candidate.empty()) return {Status::NoTemporaryName, {}, backup};
    if (!ops.Write(candidate.c_str())) return {Status::WriteFailed, candidate, backup};
    if (backupState == Presence::Present && !ops.Remove(backup.c_str())) {
        return {Status::BackupRemoveFailed, candidate, backup};
    }
    if (!ops.Rename(target.c_str(), backup.c_str())) return {Status::BackupRenameFailed, candidate, backup};
    if (!ops.Rename(candidate.c_str(), target.c_str())) return {Status::InstallRenameFailed, candidate, backup};
    return {Status::Saved, {}, backup};
}

} // namespace sfm_safe_save


