#pragma once

#include <cstddef>

// Stock Win32 IMaterialProxy003 ABI; see analysis/tool_lifecycle_blur_y_proxy.md.
namespace ifm_blur_y_proxy {

inline constexpr char kInterfaceName[] = "sfm_blurfiltery_proxy_IMaterialProxy003";
class Material;
class MaterialVar;
class Texture;
class KeyValues;

struct BindData {
    Texture* texture;
    float bloomWidth;
};

template <typename Method, typename Object>
Method MethodAt(Object* object, std::size_t index) {
    return reinterpret_cast<Method>((*reinterpret_cast<void***>(object))[index]);
}

class Proxy final {
public:
    virtual bool Init(Material* material, KeyValues*) {
        using FindVar = MaterialVar* (__thiscall*)(Material*, const char*, bool*, bool);
        const auto find = MethodAt<FindVar>(material, 0x2c / 4);
        bool found = false;
        texture_ = find(material, "$BASETEXTURE", &found, false);
        if (!found) return false;
        found = false;
        bloomWidth_ = find(material, "$BLOOMWIDTH", &found, false);
        return found;
    }

    virtual void OnBind(void* data) {
        if (texture_ && bloomWidth_) {
            const auto& bind = *static_cast<BindData*>(data);
            using SetTexture = void (__thiscall*)(MaterialVar*, Texture*);
            using SetFloat = void (__thiscall*)(MaterialVar*, float);
            MethodAt<SetTexture>(texture_, 0x38 / 4)(texture_, bind.texture);
            MethodAt<SetFloat>(bloomWidth_, 0x0c / 4)(bloomWidth_, bind.bloomWidth);
        }
    }

    virtual void Release() { delete this; }

    virtual Material* GetMaterial() {
        if (!texture_) return nullptr;
        using GetOwningMaterial = Material* (__thiscall*)(MaterialVar*);
        return MethodAt<GetOwningMaterial>(texture_, 0x60 / 4)(texture_);
    }

private:
    virtual ~Proxy() = default;
    MaterialVar* texture_ = nullptr;
    MaterialVar* bloomWidth_ = nullptr;
};

static_assert(sizeof(void*) == 4, "This proxy targets the Win32 material ABI.");
static_assert(offsetof(BindData, bloomWidth) == 4);
static_assert(sizeof(BindData) == 8);
static_assert(sizeof(Proxy) == 12);

} // namespace ifm_blur_y_proxy
