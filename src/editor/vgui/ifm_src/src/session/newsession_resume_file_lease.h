#pragma once

#include "datamodel/idatamodel.h"

// Owns only a file ID created by this lease. The caller must serialize *all*
// DataModel file-ID operations for the entire lease, and keep the DataModel
// alive until destruction or release. This is not an inter-process file lock
// and does not reserve a path on disk. Do not attach borrowed elements to it.
class NewSessionResumeFileLease {
public:
    NewSessionResumeFileLease() : file_(DMFILEID_INVALID) {}
    ~NewSessionResumeFileLease() { Reset(); }

    NewSessionResumeFileLease(const NewSessionResumeFileLease&) = delete;
    NewSessionResumeFileLease& operator=(const NewSessionResumeFileLease&) = delete;

    // GetFileId and FindOrCreateFileId both normalize the filename in the donor.
    // Under the serialization precondition, a successful result is newly owned.
    bool Acquire(const char* path) {
        if (file_ != DMFILEID_INVALID || !path || !*path ||
            g_pDataModel->GetFileId(path) != DMFILEID_INVALID) {
            return false;
        }
        file_ = g_pDataModel->FindOrCreateFileId(path);
        return file_ != DMFILEID_INVALID;
    }

    DmFileId_t Get() const { return file_; }

    // Transfer the cleanup obligation to the caller only after construction
    // has succeeded and that caller can remove the ID exactly once.
    DmFileId_t Release() {
        const DmFileId_t result = file_;
        file_ = DMFILEID_INVALID;
        return result;
    }

    void Reset() {
        if (file_ != DMFILEID_INVALID) {
            g_pDataModel->RemoveFileId(file_);
            file_ = DMFILEID_INVALID;
        }
    }

private:
    DmFileId_t file_;
};
