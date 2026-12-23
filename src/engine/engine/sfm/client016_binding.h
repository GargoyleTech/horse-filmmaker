// Standalone, non-owning Win32 view of the verified VClient016 prefix.
// This is a caller-side ABI declaration, not a client implementation or a
// factory registration. It must not be cast to the donor IBaseClientDLL.
#pragma once

#if !defined(_WIN32) || !defined(_M_IX86)
#error VClient016 binding requires the measured MSVC-compatible Win32 x86 ABI
#endif

class CGlobalVarsBase;
class ClientClass;

namespace sfm_client016 {
using Factory = void *(__cdecl *)(const char *name, int *returnCode);

// No virtual destructor: the shipped table starts with Connect at slot zero.
// Only the first eight slots are exposed. A returned ClientClass list and
// globals are opaque until their cross-module layouts are independently matched.
class InterfacePrefix {
public:
    virtual int Connect(Factory factory, CGlobalVarsBase *globals) = 0; // +0x00
    virtual int Init(Factory factory, CGlobalVarsBase *globals) = 0;    // +0x04
    virtual void PostInit() = 0;                                       // +0x08
    virtual void Shutdown() = 0;                                       // +0x0c
    virtual void LevelInitPreEntity(const char *map) = 0;              // +0x10
    virtual void LevelInitPostEntity() = 0;                            // +0x14
    virtual void LevelShutdown() = 0;                                  // +0x18
    virtual ClientClass *GetAllClasses() = 0;                          // +0x1c
};

// The owner must keep the module, factory, and receiver alive. Explicit calls
// leave startup ordering and fatal error handling to the integrating engine.
class Binding {
public:
    explicit Binding(InterfacePrefix *receiver) : receiver_(receiver) {}
    static Binding Query(Factory factory) {
        return Binding(factory ? static_cast<InterfacePrefix *>(factory("VClient016", nullptr)) : nullptr);
    }
    explicit operator bool() const { return receiver_ != nullptr; }
    InterfacePrefix *get() const { return receiver_; }

    // Precondition for each dispatch: receiver_ is non-null. Connect's return
    // is exposed for diagnostics; the shipped caller ignores it. Init's zero
    // result triggers the stock fatal initialization path.
    int Connect(Factory factory, CGlobalVarsBase *globals) const { return receiver_->Connect(factory, globals); }
    int Init(Factory factory, CGlobalVarsBase *globals) const { return receiver_->Init(factory, globals); }
    void PostInit() const { receiver_->PostInit(); }
    void Shutdown() const { receiver_->Shutdown(); }
    void LevelInitPreEntity(const char *map) const { receiver_->LevelInitPreEntity(map); }
    void LevelInitPostEntity() const { receiver_->LevelInitPostEntity(); }
    void LevelShutdown() const { receiver_->LevelShutdown(); }
    ClientClass *GetAllClasses() const { return receiver_->GetAllClasses(); }
private:
    InterfacePrefix *receiver_;
};
}
