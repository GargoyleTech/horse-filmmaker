#pragma once

#include <cstddef>

// Win32 IMaterialProxy003 implementation. See analysis/tool_lifecycle_shape_proxy.md.
// Bind data points to a record whose first field is an ITexture*.
namespace ifm_shape_proxy {

inline constexpr char kInterfaceName[] = "sfm_shape_proxy_IMaterialProxy003";

class Material;
class MaterialVar;
class Texture;
class KeyValues;

struct BindData {
    Texture* texture;
};

template <typename Method, typename Object>
Method MethodAt(Object* object, std::size_t index) {
    return reinterpret_cast<Method>((*reinterpret_cast<void***>(object))[index]);
}

class Proxy final {
public:
    virtual bool Init(Material* material, KeyValues*) {
        using FindVar = MaterialVar* (__thiscall*)(Material*, const char*, bool*, bool);
        bool found = false;
        texture_ = MethodAt<FindVar>(material, 0x2c / 4)(material, "$BASETEXTURE", &found, false);
        return found;
    }

    virtual void OnBind(void* data) {
        if (texture_) {
            using SetTexture = void (__thiscall*)(MaterialVar*, Texture*);
            MethodAt<SetTexture>(texture_, 0x38 / 4)(texture_, static_cast<BindData*>(data)->texture);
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
};

static_assert(sizeof(void*) == 4, "This proxy targets the Win32 material ABI.");
static_assert(sizeof(BindData) == 4);
static_assert(sizeof(Proxy) == 8);

} // namespace ifm_shape_proxy
