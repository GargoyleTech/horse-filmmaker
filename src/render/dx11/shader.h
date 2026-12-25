#pragma once
#include "common.h"

namespace dx11 {
struct Declaration final : Child<IDirect3DVertexDeclaration9> {
    std::vector<D3DVERTEXELEMENT9> elements;
    uint64_t id;
    Declaration(Owner owner, const D3DVERTEXELEMENT9 *data);
    HRESULT STDMETHODCALLTYPE GetDeclaration(D3DVERTEXELEMENT9 *out, UINT *count) override;
    const D3DVERTEXELEMENT9 *find(UINT semantic) const;
};

// Shared with the generated shader prologue. Boolean registers are packed
// four to a vector, matching the scalar BOOL array supplied by Source.
struct Registers {
    int i[16][4]{};
    BOOL b[16]{};
    float c[256][4]{};      // last, so that only the used part is uploaded
};
struct FixedConstants {
    float plane[6][4]{};
    float fogColor[4]{};
    float alphaRef = 0;
    UINT alphaFunc = 0;
    UINT clipMask = 0;
    UINT fogEnabled = 0;
};

struct Program {
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3DBlob> signature;
    std::unordered_map<uint64_t, ComPtr<ID3D11InputLayout>> layouts;
};

// How long the render thread spent on new shaders, for the log.
struct ShaderCost { UINT count = 0; double seconds = 0; };
extern ShaderCost shaderCost;

// Fixed-function state baked into a shader. Only alpha-tested draws discard
// (to keep early depth writes); NormalOutput writes world normals for AO.
enum : UINT { AlphaTest = 1, Fog = 2, ClipPlanes = 4, NormalOutput = 8, CsmLightmap = 16,
              CsmVertex = 32, CsmPixel13 = 64, CsmPixel20 = 128,
              CsmModel = CsmVertex | CsmPixel13 | CsmPixel20 };

// Source's Phong shader uses s15 for AO. Pick a free slot from the actual
// pixel shader declaration, including on wrinkle and detail permutations.
inline UINT csmSamplerSlot(UINT mask) {
    for (int i=15; i>=0; --i) if (!(mask & (1u<<i))) return i;
    return 16;
}

// How the phong material finds that normal. It is the only one that reads the
// occlusion at sampler 15, and the columns of its tangent space are t2 to t4.
enum : UINT { BumpSampler = 1u<<3, WrinkleSamplers = 3u<<11, PhongOcclusion = 1u<<15 };
inline constexpr char wrinkledBump[] =
    "{ float squeezed=saturate(-io.t5.w), stretched=saturate(io.t5.w);\n"
    "bump=(1-squeezed-stretched)*bump+squeezed*tex11.Sample(samp11,io.t0.xy).xyz+stretched*tex12.Sample(samp12,io.t0.xy).xyz; }\n";
inline constexpr char bumpedNormal[] =
    "normalize(io.t2.xyz*(bump.x*2-1)+io.t3.xyz*(bump.y*2-1)+io.t4.xyz*(bump.z*2-1))";

struct Bytecode {
    std::vector<DWORD> tokens;
    UINT inputs[16]{};
    UINT inputMask = 0, samplerMask = 0, cubeMask = 0, volumeMask = 0;
    UINT constantBytes = 0;     // extent of the registers the program can read
    UINT major;
    bool vertex;
    bool kills = false;         // discards or replaces the depth of a pixel
    std::unordered_map<uint64_t,Program> variants;
    std::unordered_map<uint64_t,Program *> byDeclaration;
    explicit Bytecode(const DWORD *src);
    bool valid() const { return !tokens.empty(); }
    Program *select(Owner owner, const Declaration *decl, UINT comparison, UINT options);
    ID3D11InputLayout *layout(Owner owner, Program &program, const Declaration &decl, UINT instanceStreams);
};

template<class T> struct Shader final : Child<T> {
    Bytecode bytecode;
    Shader(Owner o, const DWORD *code) : Child<T>(o), bytecode(code) {}
    HRESULT STDMETHODCALLTYPE GetFunction(void *data, UINT *bytes) override {
        if (!bytes) return E_POINTER;
        UINT size = UINT(bytecode.tokens.size()*sizeof(DWORD));
        if (data && *bytes < size) return D3DERR_MOREDATA;
        if (data) memcpy(data,bytecode.tokens.data(),size);
        *bytes = size;
        return S_OK;
    }
};
using VertexShader = Shader<IDirect3DVertexShader9>;
using PixelShader = Shader<IDirect3DPixelShader9>;

HRESULT compile(const std::string &hlsl, const char *profile, ID3DBlob **bytecode, const char *entry = "main");
} // namespace dx11
