#pragma once

#include <string>
#include "session_save_safe.h"

// Experimental document coordinator; this is not the stock CMovieDoc ABI.
// Storage must satisfy every contract of sfm_safe_save::Save and remain locked
// for the entire call, including Document::Write. Paths must address the same
// physical files through Storage and the DataModel's GAME namespace.
namespace document_resume {

enum class Action { Saved, NoDocument, NoPath, SaveFailed };
struct SaveResult {
    Action action;
    sfm_safe_save::Result storage;
};

template<class Document, class Storage>
class Coordinator {
public:
    Coordinator(Document& document, Storage& storage) : document_(document), storage_(storage) {}
    Coordinator(const Coordinator&) = delete;
    Coordinator& operator=(const Coordinator&) = delete;

    // Open closes the previous document even on failure, like SessionDocument.
    // Only use a validated absolute path, stable in the GAME namespace.
    bool Open(const char* path) {
        path_.clear();
        loaded_ = dirty_ = false;
        if (!path || !*path || !storage_.ValidatePath(path)) {
            document_.Close();
            return false;
        }
        if (!document_.Open(path)) return false;
        path_ = path;
        loaded_ = true;
        return true;
    }
    void Close() { document_.Close(); path_.clear(); loaded_ = dirty_ = false; }
    void MarkDirty() { if (loaded_) dirty_ = true; }
    bool Loaded() const { return loaded_; }
    bool Dirty() const { return dirty_; }
    const std::string& Path() const { return path_; }

    SaveResult Save() {
        if (!loaded_) return Empty(Action::NoDocument);
        if (path_.empty()) return Empty(Action::NoPath);
        return SaveAs(path_.c_str());
    }
    SaveResult SaveAs(const char* path) {
        if (!loaded_) return Empty(Action::NoDocument);
        // Copy before Save: Save() may pass a pointer into path_.
        const std::string target = path ? path : "";
        Ops ops{document_, storage_};
        auto result = sfm_safe_save::Save(target.c_str(), ops);
        if (result.status != sfm_safe_save::Status::Saved)
            return {Action::SaveFailed, result};
        path_ = target;
        dirty_ = false;
        return {Action::Saved, result};
    }
private:
    static SaveResult Empty(Action action) {
        return {action, {sfm_safe_save::Status::InvalidPath, {}, {}}};
    }
    struct Ops {
        Document& document;
        Storage& storage;
        bool ValidatePath(const char* p) { return storage.ValidatePath(p); }
        sfm_safe_save::Presence Probe(const char* p) { return storage.Probe(p); }
        sfm_safe_save::Identity CompareExisting(const char* a, const char* b) { return storage.CompareExisting(a, b); }
        bool Write(const char* p) { return document.Write(p); }
        bool Remove(const char* p) { return storage.Remove(p); }
        bool Rename(const char* a, const char* b) { return storage.Rename(a, b); }
    };
    Document& document_;
    Storage& storage_;
    std::string path_;
    bool loaded_ = false;
    bool dirty_ = false;
};
} // namespace document_resume
