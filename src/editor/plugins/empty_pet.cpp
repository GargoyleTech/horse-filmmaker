// SFM loads tools/pet.dll unconditionally. Register no particle editing tools
// while leaving the filmmaker dictionary in tools/ifm.dll intact.
#include "toolframework/itooldictionary.h"
#include <cstring>

namespace {
class EmptyParticleDictionary final : public IToolDictionary {
public:
    bool Connect(CreateInterfaceFn) override { return true; }
    void Disconnect() override {}
    void* QueryInterface(const char*) override { return nullptr; }
    InitReturnVal_t Init() override { return INIT_OK; }
    void Shutdown() override {}
    void CreateTools() override {}
    int GetToolCount() const override { return 0; }
    IToolSystem* GetTool(int) override { return nullptr; }
};
EmptyParticleDictionary dictionary;
}

extern "C" __declspec(dllexport) void* __cdecl CreateInterface(const char* name, int* status) {
    bool ok = name && std::strcmp(name, VTOOLDICTIONARY_INTERFACE_VERSION) == 0;
    if (status) *status = ok ? 0 : 1;
    return ok ? &dictionary : nullptr;
}
