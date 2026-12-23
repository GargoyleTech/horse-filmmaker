#pragma once
#include <cstddef>
#include <cstdint>

// Standalone reconstruction, not an engine ABI declaration. The caller supplies
// an adapter with zero as invalid handle and read semantics matching Source.
namespace sfm_map_loading {
using Handle = std::uintptr_t;
struct BspLump { std::int32_t offset, length, version; char fourCC[4]; };
struct BspHeader { std::int32_t ident, version; BspLump lumps[64]; std::int32_t revision; };
struct ExternalHeader { std::int32_t offset, id, version, length, revision; };
struct ExternalLump { Handle file; int index; ExternalHeader header; };
struct Files {
    void *context;
    Handle (*openBsp)(void *, const char *); // OpenEx(path, "rb", 0, nullptr, nullptr)
    bool (*exists)(void *, const char *);     // FileExists(path, nullptr)
    Handle (*openLump)(void *, const char *); // Open(path, "rb", nullptr)
    void (*read)(void *, void *, std::size_t, Handle);
    void (*close)(void *, Handle);
    void (*invalidLump)(void *, const char *, std::int32_t); // optional warning
    void (*initLighting)(void *, int); // optional; stock calls after validation
    void (*freeMapBuffer)(void *); // optional; adapter checks whether buffer is used
};
enum class InitResult { ready, nested, unavailableWhileClearing, openFailed, badIdentifier, badVersion, lumpOpenFailed };
struct Selection { Handle file; std::int32_t offset, length, version; bool external; int externalIndex; };
class Context {
public:
    explicit Context(Files files);
    Context(const Context &) = delete;
    Context &operator=(const Context &) = delete;
    // modelPath wins if non-null; caller resolves model + 4, not this class.
    InitResult init(const char *modelPath, const char *path, bool clearingClientState, int &serverMapRevision);
    void shutdown();
    bool select(unsigned id, Selection &out) const;
    int refCount() const { return recursion_; }
    const BspHeader &header() const { return header_; }
    const char *path() const { return path_; }
    bool hasMap() const { return hasMap_; }
private:
    Files files_;
    int recursion_;
    Handle bsp_;
    BspHeader header_;
    ExternalLump external_[64];
    char path_[260];
    bool hasMap_;
};
void GenerateExternalLumpFilename(const char *, char *, int, int);
}
