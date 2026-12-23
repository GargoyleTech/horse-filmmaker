#pragma once

#include <cstddef>

class IMaterial;
class IMaterialVar;
class ITexture;
class KeyValues;

// Stock ifm.dll, preferred base 0x10000000, SHA-256
// 12504c248047e181d31a8500fb6693d1a2d3c805e841fc2227e41aa4e2d2b47e.
// Factory registration 0x10a67f40 -> creator 0x10222160. Creator allocates
// 8 bytes and installs vtable 0x10ad7f50, with variable pointer at +4.
// Init 0x10222110 calls IMaterial +0x2c for "$INPUT"; OnBind 0x10222140
// forwards the bind argument itself as ITexture* to IMaterialVar +0x38.
// Release 0x10221d20 uses deleting destructor; GetMaterial 0x10221cd0
// forwards to the stored variable's +0x60. No runtime parity test yet.
namespace sfm_filmgrain2 {
constexpr char kInterfaceName[] = "hsl_filmgrain_pass2_IMaterialProxy003";
static_assert(sizeof(void*) == 4, "Stock IFM proxy ABI is Win32 x86");

template <typename Function, typename Object>
Function Method(Object* object, std::size_t byteOffset) {
    auto table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Function>(table[byteOffset / sizeof(void*)]);
}

class Proxy final {
public:
    virtual bool Init(IMaterial* material, KeyValues*) {
        if (!material) return false; // Additional guard for invalid callers.
        using FindVar = IMaterialVar* (__thiscall*)(IMaterial*, const char*, bool*, bool);
        bool found = false;
        input_ = Method<FindVar>(material, 0x2c)(material, "$INPUT", &found, false);
        return found;
    }

    virtual void OnBind(void* data) {
        if (!input_) return;
        using SetTexture = void (__thiscall*)(IMaterialVar*, ITexture*);
        Method<SetTexture>(input_, 0x38)(input_, static_cast<ITexture*>(data));
    }

    virtual void Release() { delete this; }
    virtual IMaterial* GetMaterial() {
        if (!input_) return nullptr;
        using GetOwner = IMaterial* (__thiscall*)(IMaterialVar*);
        return Method<GetOwner>(input_, 0x60)(input_);
    }

private:
    virtual ~Proxy() = default;
    IMaterialVar* input_ = nullptr;
};
static_assert(sizeof(Proxy) == 0x08);
} // namespace sfm_filmgrain2
