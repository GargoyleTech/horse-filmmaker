#pragma once

#include <cstring>
#include "../sfm_dmxconvert/session_format.h"
#include "datamodel/dmelement.h"
#include "ifm_datamodel_session_header.h"
#include "session_save_safe.h"

// Owns the DataModel file and its root for as long as a session is open.
class SessionDocument final {
public:
    SessionDocument() = default;
    SessionDocument(const SessionDocument&) = delete;
    SessionDocument& operator=(const SessionDocument&) = delete;
    ~SessionDocument() { Close(); }

    bool Open(const char* path) {
        Close();
        if (!IfmDatamodelHasSupportedHeader(path)) {
            return false;
        }
        // RestoreFromFile uses the resolved path as its DataModel file ID.
        // The donor reuses an existing ID and may remove it on parse failure;
        // never take ownership of another caller's existing file record.
        // DataModel file-ID operations must be serialized by the caller.
        char fullPath[MAX_PATH];
        if (!GenerateFullPath(path, "GAME", fullPath, sizeof(fullPath)) ||
            g_pDataModel->GetFileId(fullPath) != DMFILEID_INVALID) {
            return false;
        }
        CDmElement* root = nullptr;
        const DmFileId_t file = g_pDataModel->RestoreFromFile(
            path, "GAME", sfm::kSessionFormat, &root, CR_DELETE_NEW);
        if (file == DMFILEID_INVALID) {
            return false;
        }
        CDmElement* movie = root ? root->GetValueElement<CDmElement>("activeClip") : nullptr;
        if (!movie || std::strcmp(movie->GetTypeString(), "DmeFilmClip") != 0) {
            g_pDataModel->RemoveFileId(file);
            return false;
        }
        file_ = file;
        root_ = root;
        movie_ = movie;
        return true;
    }

    // Direct serialization to a Source filesystem path.
    bool Write(const char* path) const {
        if (!root_ || !path || !*path) {
            return false;
        }
        const char* encoding = g_pDataModel->GetDefaultEncoding(sfm::kSessionFormat);
        return encoding && g_pDataModel->SaveToFile(path, "GAME", encoding, sfm::kSessionFormat, root_);
    }

    // Editor-style backup replacement for a drive-absolute local file.
    sfm_safe_save::Result SaveLocal(const char* path) const;

    void Close() {
        if (file_ != DMFILEID_INVALID) {
            g_pDataModel->RemoveFileId(file_);
        }
        file_ = DMFILEID_INVALID;
        root_ = nullptr;
        movie_ = nullptr;
    }

    const CDmElement* Movie() const { return movie_; }

private:
    DmFileId_t file_ = DMFILEID_INVALID;
    CDmElement* root_ = nullptr;
    CDmElement* movie_ = nullptr;
};
