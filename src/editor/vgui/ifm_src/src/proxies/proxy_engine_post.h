#pragma once
#include <cstddef>
#include <cstring>
#include <new>
class IMaterial;
class IMaterialVar;
class ITexture;
class KeyValues;

namespace sfm_engine_post_proxy {
template<class F, class T> F Method(T* p, std::size_t offset) {
    return reinterpret_cast<F>((*reinterpret_cast<void* const* const*>(p))[offset / sizeof(void*)]);
}
class Proxy {
public:
    virtual bool Init(IMaterial* material, KeyValues*) {
        struct Entry { unsigned index; const char* name; };
        static const Entry entries[] = {
            {0,"$FBTEXTURE"},{1,"$BASETEXTURE"},{2,"$BLOOMENABLE"},{3,"$BLOOMAMOUNT"},
            {4,"$VIGNETTEENABLE"},{5,"$NOISEENABLE"},{6,"$NOISESCALE"},{7,"$LOCALCONTRASTENABLE"},
            {8,"$LOCALCONTRASTSCALE"},{9,"$LOCALCONTRASTMIDTONEMASK"},{10,"$LOCALCONTRASTVIGNETTESTART"},
            {11,"$LOCALCONTRASTVIGNETTEEND"},{12,"$LOCALCONTRASTEDGESCALE"},{13,"$BLURREDVIGNETTEENABLE"},
            {14,"$BLURREDVIGNETTESCALE"},{16,"$TOOLMODE"},{15,"$TOOLCOLORCORRECTION"},{25,"$TV_GAMMA"},
            {26,"$DESATURATEENABLE"},{27,"$DESATURATION"},{17,"$AAINTERNAL2"},{18,"$WEIGHT_DEFAULT"},
            {19,"$WEIGHT0"},{20,"$WEIGHT1"},{21,"$WEIGHT2"},{22,"$WEIGHT3"},{23,"$NUM_LOOKUPS"},{24,"$TOOLTIME"}
        };
        using Find = IMaterialVar* (__thiscall*)(IMaterial*, const char*, bool*, bool);
        auto find = Method<Find>(material, 0x2c);
        bool found = false;
        for (const auto& entry : entries) {
            vars_[entry.index] = find(material, entry.name, &found, false);
            if (!found) return false;
        }
        return true;
    }
    virtual void OnBind(void* data) {
        for (auto* v : vars_) if (!v) return;
        const auto* p = static_cast<const unsigned char*>(data);
        using Texture = void (__thiscall*)(IMaterialVar*, ITexture*);
        using Float = void (__thiscall*)(IMaterialVar*, float);
        using Vector = void (__thiscall*)(IMaterialVar*, const float*, int);
        auto texture = [&](unsigned i, unsigned o) {
            ITexture* value; std::memcpy(&value, p + o, sizeof(value));
            Method<Texture>(vars_[i], 0x38)(vars_[i], value);
        };
        auto scalar = [&](unsigned i, float v) { Method<Float>(vars_[i], 0x0c)(vars_[i], v); };
        auto vec = [&](unsigned i, const float* v, int n) { Method<Vector>(vars_[i], 0x30)(vars_[i], v, n); };
        auto number = [&](unsigned o) { float v; std::memcpy(&v, p + o, sizeof(v)); return v; };
        auto single = [&](unsigned i, float v) { vec(i, &v, 1); };
        texture(0,0); texture(1,4);
        single(2,p[8] ? 1.0f : 0.0f); single(3,number(0x0c));
        single(4,p[0x10] ? 1.0f : 0.0f); single(5,p[0x11] ? 1.0f : 0.0f);
        scalar(6,number(0x14)); single(7,p[0x18] ? 1.0f : 0.0f);
        for (unsigned i=8; i<=12; ++i) single(i,number(0x1c + (i-8)*4));
        single(13,p[0x30] ? 1.0f : 0.0f); single(14,number(0x34));
        scalar(15,1.0f); scalar(16,1.0f);
        const float transform[] = {0.0f,0.0f,1.0f,1.0f}; vec(17,transform,4);
        for (unsigned i=18; i<=24; ++i) single(i,number(0x38 + (i-18)*4));
        single(25,p[0x54] ? 1.0f : 0.0f); single(26,p[0x55] ? 1.0f : 0.0f);
        scalar(27,number(0x58));
    }
    virtual void Release() { delete this; }
    virtual IMaterial* GetMaterial() {
        if (!vars_[3]) return nullptr;
        using GetOwner = IMaterial* (__thiscall*)(IMaterialVar*);
        return Method<GetOwner>(vars_[3],0x60)(vars_[3]);
    }
private:
    virtual ~Proxy() = default;
    IMaterialVar* vars_[28]{};
};
static_assert(sizeof(Proxy)==0x74,"Engine Post proxy requires x86");
inline void* Create() { return new (std::nothrow) Proxy; }
}
