#include "shader.h"
#include "csm.h"
#include <atomic>
#include <cstdio>
#include <sstream>

namespace dx11 {
using std::string;
using std::to_string;

static UINT reg(DWORD p) { return p & D3DSP_REGNUM_MASK; }
static UINT type(DWORD p) {
    return ((p & D3DSP_REGTYPE_MASK) >> D3DSP_REGTYPE_SHIFT) |
           ((p & D3DSP_REGTYPE_MASK2) >> D3DSP_REGTYPE_SHIFT2);
}
static UINT usage(DWORD p) { return (p & 15) | ((p >> 8) & 0xf00); }
static UINT length(DWORD inst) {
    return (inst & D3DSI_OPCODE_MASK) == D3DSIO_COMMENT ? (inst >> 16) & 0x7fff :
           (inst & D3DSI_INSTLENGTH_MASK) >> D3DSI_INSTLENGTH_SHIFT;
}

Declaration::Declaration(Owner owner, const D3DVERTEXELEMENT9 *data) : Child(owner) {
    static std::atomic_uint64_t next{0};
    id = ++next;
    for (UINT i=0; i<=MAXD3DDECLLENGTH; ++i) {
        elements.push_back(data[i]);
        if (data[i].Stream==0xff) break;
    }
}

HRESULT Declaration::GetDeclaration(D3DVERTEXELEMENT9 *out, UINT *count) {
    if (!count) return E_POINTER;
    if (out && *count < elements.size()) return D3DERR_MOREDATA;
    *count = UINT(elements.size());
    if (out) memcpy(out,elements.data(),elements.size()*sizeof(*out));
    return S_OK;
}

const D3DVERTEXELEMENT9 *Declaration::find(UINT semantic) const {
    for (auto &e : elements)
        if (e.Stream != 0xff && (e.Usage | UINT(e.UsageIndex)<<8)==semantic) return &e;
    return nullptr;
}

// Material snapshots select .vcs combos in the legacy token format. Decode
// declarations eagerly but compile only combos actually submitted for drawing.
Bytecode::Bytecode(const DWORD *src) : major(D3DSHADER_VERSION_MAJOR(*src)), vertex((*src >> 16)==0xfffe) {
    if (major < 2 || major > 3) {
        log("Expected Shader Model 2/3, found %08x",*src);
        return;
    }
    UINT constants=0;
    bool literal[256]{};
    for (auto p=src+1; p-src < 65536; p+=1+length(*p)) {
        if (*p==D3DSIO_END) {
            tokens.assign(src,p+1);
            constantBytes=offsetof(Registers,c)+constants*UINT(sizeof(float[4]));
            return;
        }
        const UINT op=*p & D3DSI_OPCODE_MASK;
        if (op==D3DSIO_TEXKILL || (!vertex && op!=D3DSIO_DCL && op!=D3DSIO_COMMENT && op!=D3DSIO_DEF && op!=D3DSIO_DEFI &&
                                   op!=D3DSIO_DEFB && length(*p) && type(p[1])==D3DSPR_DEPTHOUT)) kills=true;
        if (op==D3DSIO_DEF && reg(p[1])<256) literal[reg(p[1])]=true;
        if (op!=D3DSIO_DCL && op!=D3DSIO_COMMENT && op!=D3DSIO_DEF && op!=D3DSIO_DEFI && op!=D3DSIO_DEFB) {
            for (UINT i=1;i<=length(*p);++i) {
                if (type(p[i])!=D3DSPR_CONST) continue;
                const UINT n=reg(p[i]);
                if (p[i] & D3DSHADER_ADDRESSMODE_MASK) constants=256;
                else if (n>=256 || !literal[n]) constants=std::max(constants,std::min(n+1,256u));
            }
        }
        if ((*p & D3DSI_OPCODE_MASK)!=D3DSIO_DCL || length(*p)!=2) continue;
        UINT n = reg(p[2]);
        if (n>=16) continue;
        if (type(p[2])==D3DSPR_SAMPLER) {
            samplerMask |= 1u<<n;
            if ((p[1]&D3DSP_TEXTURETYPE_MASK)==D3DSTT_CUBE) cubeMask |= 1u<<n;
            if ((p[1]&D3DSP_TEXTURETYPE_MASK)==D3DSTT_VOLUME) volumeMask |= 1u<<n;
        } else if (vertex && type(p[2])==D3DSPR_INPUT) {
            inputs[n] = usage(p[1]);
            inputMask |= 1u<<n;
        }
    }
}

static DXGI_FORMAT elementFormat(BYTE kind) {
    static const DXGI_FORMAT formats[] = {
        DXGI_FORMAT_R32_FLOAT, DXGI_FORMAT_R32G32_FLOAT, DXGI_FORMAT_R32G32B32_FLOAT, DXGI_FORMAT_R32G32B32A32_FLOAT,
        DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UINT, DXGI_FORMAT_R16G16_SINT, DXGI_FORMAT_R16G16B16A16_SINT,
        DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R16G16_SNORM, DXGI_FORMAT_R16G16B16A16_SNORM,
        DXGI_FORMAT_R16G16_UNORM, DXGI_FORMAT_R16G16B16A16_UNORM, DXGI_FORMAT_R10G10B10A2_UINT,
        DXGI_FORMAT_R10G10B10A2_UNORM, DXGI_FORMAT_R16G16_FLOAT, DXGI_FORMAT_R16G16B16A16_FLOAT
    };
    return kind < std::size(formats) ? formats[kind] : DXGI_FORMAT_UNKNOWN;
}

ID3D11InputLayout *Bytecode::layout(Owner owner, Program &program, const Declaration &decl, UINT instanceStreams) {
    auto &result = program.layouts[(decl.id<<16) | instanceStreams];
    if (!result) {
        D3D11_INPUT_ELEMENT_DESC list[16]{};
        UINT n = 0;
        for (UINT i=0; i<16; ++i) {
            if (!(inputMask & (1u<<i))) continue;
            auto e = decl.find(inputs[i]);
            if (!e) continue;
            bool instance=(instanceStreams & (1u<<e->Stream))!=0;
            list[n++] = {"ATTR",i,elementFormat(e->Type),e->Stream,e->Offset,
                         instance ? D3D11_INPUT_PER_INSTANCE_DATA : D3D11_INPUT_PER_VERTEX_DATA,instance ? 1u : 0u};
        }
        auto code = program.signature.Get();
        HRESULT hr = owner.gpu->CreateInputLayout(list,n,code->GetBufferPointer(),code->GetBufferSize(),&result);
        if (FAILED(hr)) failure("CreateInputLayout",hr);
    }
    return result.Get();
}

ShaderCost shaderCost;

HRESULT compile(const std::string &hlsl, const char *profile, ID3DBlob **bytecode, const char *entry) {
    ComPtr<ID3DBlob> errors;
    HRESULT hr = D3DCompile(hlsl.data(),hlsl.size(),"sfm_dx11",nullptr,nullptr,entry,profile,
                            D3DCOMPILE_OPTIMIZATION_LEVEL3,0,bytecode,&errors);
    if (FAILED(hr)) {
        log("Compilation failed for %s: %s",profile,errors ? (const char*)errors->GetBufferPointer() : "unknown");
        log("%s",hlsl.c_str());
    }
    return hr;
}

namespace {
// One signature across all independently compiled vertex/pixel permutations.
// D3D11 links by register, while SM3 associates data by semantic and index.
const char *common = R"(
cbuffer Registers : register(b0) { int4 ci[16]; int4 cb[4]; float4 c[256]; };
cbuffer Fixed : register(b1) {
    float4 plane[6];
    float4 fogColor;
    float alphaRef; uint alphaFunc; uint clipMask; uint fogEnabled;
};
struct Raster {
    // Preserve the bytecode's operation order. Reassociating the final
    // transform can move a silhouette across a subpixel coverage boundary.
    precise float4 pos : SV_Position;
    float4 t0:TEXCOORD0; float4 t1:TEXCOORD1; float4 t2:TEXCOORD2; float4 t3:TEXCOORD3;
    float4 t4:TEXCOORD4; float4 t5:TEXCOORD5; float4 t6:TEXCOORD6; float4 t7:TEXCOORD7;
    float4 t8:TEXCOORD8; float4 t9:TEXCOORD9;
    float4 d0:COLOR0; float4 d1:COLOR1;
    float4 fog:FOG;
#ifdef SFM_CSM
    float3 world:TEXCOORD10;
#elif defined(SFM_CSM_MODEL)
    float4 csmClip:TEXCOORD10;
#ifdef SFM_CSM_VERTEX
    float4 noSun0:TEXCOORD11;
    float4 noSun1:TEXCOORD12;
    float3 noSunDiffuse:TEXCOORD13;
#endif
#endif
};
bool alphaPass(float a) {
    switch(alphaFunc) {
    case 1: return false;
    case 2: return a < alphaRef;
    case 3: return a == alphaRef;
    case 4: return a <= alphaRef;
    case 5: return a > alphaRef;
    case 6: return a != alphaRef;
    case 7: return a >= alphaRef;
    default: return true;
    }
}
// D3D9 cubemaps clamp per face; D3D11 blends across edges.
// Derive LOD from the original vector and clamp each mip independently.
float3 boundedCube(float3 d,float size) {
    float3 a=abs(d);
    float m=max(max(a.x,a.y),a.z);
    float b=m*(1-1/size);
    bool x=a.x==m, y=!x && a.y==m;
    float3 c=clamp(d,-b,b);
    return float3(x?d.x:c.x, y?d.y:c.y, x||y?c.z:d.z);
}
float4 sampleCube(TextureCube t, SamplerState s, float3 dir, float bias) {
    uint width,height,levels;
    t.GetDimensions(0,width,height,levels);
    float l=bias==0 ? t.CalculateLevelOfDetail(s,dir)
                    : clamp(t.CalculateLevelOfDetailUnclamped(s,dir)+bias,0,levels-1);
    float w=max(1,width*exp2(-floor(l)));
    float4 a=t.SampleLevel(s,boundedCube(dir,w),floor(l));
    float4 b=t.SampleLevel(s,boundedCube(dir,max(1,w*0.5)),floor(l)+1);
    return lerp(a,b,frac(l));
}
)";

string field(UINT sem) {
    UINT n = sem>>8;
    switch (sem & 255) {
    case D3DDECLUSAGE_POSITION: return "pos";
    case D3DDECLUSAGE_COLOR: return "d"+to_string(n);
    case D3DDECLUSAGE_TEXCOORD: return "t"+to_string(n);
    case D3DDECLUSAGE_FOG: return "fog";
    case D3DDECLUSAGE_PSIZE: return "pointSize";
    default: return "unknown"+to_string(sem);
    }
}

string mask(DWORD token) {
    string s;
    for (int j=0;j<4;++j) if (token & (D3DSP_WRITEMASK_0<<j)) s+="xyzw"[j];
    return s.empty() || s=="xyzw" ? "" : "."+s;
}

string swizzle(DWORD token) {
    if ((token & D3DSP_SWIZZLE_MASK)==D3DSP_NOSWIZZLE) return "";
    string s = ".";
    for (int j=0;j<4;++j) s+="xyzw"[(token>>(16+2*j))&3];
    return s;
}

struct Translator {
    const Bytecode &bc;
    const Declaration *decl;
    UINT comparison, options;
    std::ostringstream header, body;
    string in[16], out[16];
    std::unordered_map<UINT,string> defined;
    bool failed=false, depth=false;
    UINT targets=0, loop=0;
    Translator(const Bytecode &b, const Declaration *d, UINT cmp, UINT opt) : bc(b),decl(d),comparison(cmp),options(opt) {}

    string error(const char *message, DWORD token) {
        if (!failed) log("SM%d %s: %s (%08x)",bc.major,bc.vertex?"VS":"PS",message,token);
        failed=true;
        return "0";
    }

    string name(DWORD t, string relative="") {
        UINT n = reg(t), kind = type(t);
        string i = to_string(n);
        if (kind==D3DSPR_CONST || kind==D3DSPR_CONSTINT || kind==D3DSPR_CONSTBOOL) {
            auto def = defined.find((kind<<16)|n);
            if (relative.empty() && def!=defined.end()) return def->second;
        }
        switch (kind) {
        case D3DSPR_TEMP: return "r"+i;
        case D3DSPR_INPUT: return bc.vertex ? "v"+i : "io."+(bc.major==2 ? "d"+i : in[n%16]);
        case D3DSPR_CONST: {
            string data="c["+i+relative+"]";
            if (bc.vertex && (options&CsmVertex) && n<47 &&
                (!relative.empty() || (n>=27 && (n-27)%5==0)))
                return "vertexLight("+data+","+i+relative+",removeSun)";
            if (!bc.vertex && (options&(CsmPixel13|CsmPixel20))) {
                UINT base=(options&CsmPixel13) ? 13 : 20;
                if (n>=base && n<base+6)
                    return "shadowLight("+data+","+to_string(n-base)+",csmSample.a)";
            }
            return data;
        }
        case D3DSPR_CONSTINT: return "float4(ci["+i+"])";
        case D3DSPR_CONSTBOOL: return "float(cb["+to_string(n/4)+"]["+to_string(n%4)+"]).xxxx";
        case D3DSPR_ADDR: return bc.vertex ? "a0" : "io.t"+i;
        case D3DSPR_RASTOUT: return n==0 ? "io.pos" : n==1 ? "io.fog" : "pointSize";
        case D3DSPR_ATTROUT: return "io.d"+i;
        case D3DSPR_OUTPUT:
            if (bc.major==2) return "io.t"+i;
            return out[n%16]=="pointSize" ? "pointSize" : "io."+out[n%16];
        case D3DSPR_COLOROUT:
            if (n>3) return error("invalid MRT",t);
            targets|=1u<<n;
            return "color"+i;
        case D3DSPR_DEPTHOUT: depth=true; return "depthOut";
        case D3DSPR_MISCTYPE: return n==0 ? "vpos" : "vface";
        case D3DSPR_PREDICATE: return "pred";
        case D3DSPR_LOOP: return "aL";
        default: return error("unsupported register",t);
        }
    }

    string source(const DWORD *&p, const DWORD *end) {
        if (p>=end) return error("missing source",0);
        DWORD t=*p++;
        string rel;
        if ((t & D3DSHADER_ADDRESSMODE_MASK) && p<end) {
            DWORD a=*p++;
            rel = "+int(("+name(a)+swizzle(a)+").x)";
        }
        string x = name(t,rel)+swizzle(t);
        switch (t & D3DSP_SRCMOD_MASK) {
        case D3DSPSM_NONE: return x;
        case D3DSPSM_NEG: return "(-"+x+")";
        case D3DSPSM_ABS: return "abs("+x+")";
        case D3DSPSM_ABSNEG: return "(-abs("+x+"))";
        case D3DSPSM_COMP: return "(1-"+x+")";
        case D3DSPSM_NOT: return "float4(!"+x+")";
        default: return error("unsupported source modifier",t);
        }
    }

    string texture(DWORD inst, const DWORD *&p, const DWORD *end) {
        string coord=source(p,end);
        if (p>=end) return error("missing sampler",inst);
        DWORD s=*p++;
        UINT n=reg(s), bit=1u<<(n%16);
        const string index=to_string(n);
        string size = ((bc.cubeMask|bc.volumeMask)&bit) ? ".xyz" : ".xy";
        string pos = coord+size;
        if (inst & D3DSI_TEXLD_PROJECT) pos="("+pos+"/"+coord+".w)";
        string obj="tex"+index, a="samp"+index+","+pos;
        if ((bc.cubeMask&bit) && (inst&0xffff)==D3DSIO_TEX && !bc.vertex)
            return "sampleCube("+obj+","+a+","+(inst & D3DSI_TEXLD_BIAS ? coord+".w" : "0")+")"+swizzle(s);
        if (comparison&bit) {
            string z=coord+".z";
            if (inst & D3DSI_TEXLD_PROJECT) z+="/"+coord+".w";
            return obj+".SampleCmpLevelZero("+a+","+z+").xxxx";
        }
        string fetch;
        if ((inst&0xffff)==D3DSIO_TEXLDD) {
            auto dx=source(p,end),dy=source(p,end);
            fetch=".SampleGrad("+a+","+dx+size+","+dy+size+")";
        } else if ((inst&0xffff)==D3DSIO_TEXLDL || bc.vertex) fetch=".SampleLevel("+a+","+coord+".w)";
        else if (inst & D3DSI_TEXLD_BIAS) fetch=".SampleBias("+a+","+coord+".w)";
        else fetch=".Sample("+a+")";
        if (!bc.vertex && (options&CsmLightmap) && n==1)
            return "shadowLightmap("+obj+fetch+",csmSample)"+swizzle(s);
        return obj+fetch+swizzle(s);
    }

    void instruction(const DWORD *p) {
        DWORD inst=*p++;
        UINT op=inst&D3DSI_OPCODE_MASK;
        auto end=p+length(inst);
        static const char *ops[]={""," > "," == "," >= "," < "," != "," <= ",""};
        string cmp=ops[(inst>>16)&7];
        switch (op) {
        case D3DSIO_NOP: case D3DSIO_COMMENT: return;
        case D3DSIO_DCL:
            if (p+2<=end && type(p[1])==D3DSPR_INPUT) in[reg(p[1])%16]=field(usage(p[0]));
            if (p+2<=end && type(p[1])==D3DSPR_OUTPUT) out[reg(p[1])%16]=field(usage(p[0]));
            return;
        case D3DSIO_DEF: case D3DSIO_DEFI: case D3DSIO_DEFB: {
            UINT key=(type(*p)<<16)|reg(*p);
            string id="def"+to_string(key);
            defined[key]=id;
            header<<"static const float4 "<<id<<"=";
            if (op==D3DSIO_DEFB) header<<(p[1]?"1":"0");
            else {
                header<<(op==D3DSIO_DEF ? "asfloat(uint4(" : "float4(int4(");
                for (int j=1;j<=4;++j) header<<(j>1?",":"")<<p[j]<<"u";
                header<<"))";
            }
            header<<";\n";
            return;
        }
        case D3DSIO_IF: body<<"if (("<<source(p,end)<<").x!=0) {\n"; return;
        case D3DSIO_IFC: case D3DSIO_BREAKC: {
            string a=source(p,end), b=source(p,end);
            body<<"if (("<<a<<").x"<<cmp<<"("<<b<<").x)"<<(op==D3DSIO_IFC?" {":" break;")<<"\n";
            return;
        }
        case D3DSIO_ELSE: body<<"} else {\n"; return;
        case D3DSIO_ENDIF: case D3DSIO_ENDREP: case D3DSIO_ENDLOOP: body<<"}\n"; return;
        case D3DSIO_BREAK: body<<"break;\n"; return;
        case D3DSIO_BREAKP: body<<"if (("<<source(p,end)<<").x) break;\n"; return;
        case D3DSIO_REP: case D3DSIO_LOOP: {
            if (op==D3DSIO_LOOP) ++p;
            string count=source(p,end), i="loop"+to_string(++loop);
            body<<"[loop] for (int "<<i<<"=0;"<<i<<"<int(("<<count<<").x);++"<<i<<") {\n";
            if (op==D3DSIO_LOOP) body<<"aL=("<<count<<").y+"<<i<<"*("<<count<<").z;\n";
            return;
        }
        case D3DSIO_TEXKILL: body<<"clip("<<name(*p)<<".xyz);\n"; return;
        }
        if (p>=end) { error("missing destination",inst); return; }
        DWORD dst=*p++;
        string d=name(dst), m=mask(dst);
        if (inst&D3DSHADER_INSTRUCTION_PREDICATED) body<<"if (("<<source(p,end)<<").x) ";
        string v;
        if (op==D3DSIO_TEX || op==D3DSIO_TEXLDD || op==D3DSIO_TEXLDL) v=texture(inst,p,end);
        else {
            string a=p<end ? source(p,end) : "";
            string b=p<end ? source(p,end) : "";
            string c=p<end ? source(p,end) : "";
            switch (op) {
            case D3DSIO_MOV: v=a; break;
            case D3DSIO_ADD: v=a+"+"+b; break;
            case D3DSIO_SUB: v=a+"-"+b; break;
            case D3DSIO_MUL: v=a+"*"+b; break;
            case D3DSIO_MAD: v="mad("+a+","+b+","+c+")"; break;
            case D3DSIO_MOVA: v="round("+a+")"; break;
            case D3DSIO_ABS: v="abs("+a+")"; break;
            case D3DSIO_RCP: v="rcp("+a+".x).xxxx"; break;
            case D3DSIO_RSQ: v="rsqrt(abs("+a+".x)).xxxx"; break;
            case D3DSIO_DP3: v="dot("+a+".xyz,"+b+".xyz).xxxx"; break;
            case D3DSIO_DP4: v="dot("+a+","+b+").xxxx"; break;
            case D3DSIO_DP2ADD: v="(dot("+a+".xy,"+b+".xy)+"+c+".x).xxxx"; break;
            case D3DSIO_MIN: v="min("+a+","+b+")"; break;
            case D3DSIO_MAX: v="max("+a+","+b+")"; break;
            case D3DSIO_SLT: v="float4("+a+"<"+b+")"; break;
            case D3DSIO_SGE: v="float4("+a+">="+b+")"; break;
            case D3DSIO_SETP: v="float4("+a+cmp+b+")"; break;
            case D3DSIO_EXP: case D3DSIO_EXPP: v="exp2("+a+".x).xxxx"; break;
            case D3DSIO_LOG: case D3DSIO_LOGP: v="log2(abs("+a+".x)).xxxx"; break;
            case D3DSIO_POW: v="pow(abs("+a+".x),"+b+".x).xxxx"; break;
            case D3DSIO_LRP: v="lerp("+c+","+b+","+a+")"; break;
            case D3DSIO_FRC: v="frac("+a+")"; break;
            case D3DSIO_CRS: v="float4(cross("+a+".xyz,"+b+".xyz),1)"; break;
            case D3DSIO_NRM: v="("+a+"*rsqrt(dot("+a+".xyz,"+a+".xyz)))"; break;
            case D3DSIO_SINCOS: v="float4(cos("+a+".x),sin("+a+".x),0,0)"; break;
            case D3DSIO_CMP: v="("+a+">=0 ? "+b+" : "+c+")"; break;
            case D3DSIO_DSX: v="ddx("+a+")"; break;
            case D3DSIO_DSY: v="ddy("+a+")"; break;
            case D3DSIO_DST: v="float4(1,"+a+".y*"+b+".y,"+a+".z,"+b+".w)"; break;
            default: error("unsupported instruction",inst); return;
            }
        }
        if (dst & D3DSPDM_SATURATE) v="saturate("+v+")";
        body<<d<<m<<"=("<<v<<")"<<m<<";\n";
    }

    string translate() {
        for (auto p=bc.tokens.data()+1; *p!=D3DSIO_END && !failed; p+=1+length(*p)) instruction(p);
        if (failed) return {};
        std::ostringstream h;
        if (options&CsmLightmap) h<<"#define SFM_CSM 1\n";
        if (options&CsmModel) h<<"#define SFM_CSM_MODEL 1\n";
        if (options&CsmVertex) h<<"#define SFM_CSM_VERTEX 1\n";
        h<<common<<header.str();
        if (!bc.vertex && (options&(CsmLightmap|CsmModel)))
            h<<"#define CSM_SAMPLER s"<<csmSamplerSlot(bc.samplerMask)<<"\n"<<csmShader;
        if (bc.vertex && (options&CsmVertex)) {
            // The five-register light records begin at VERTEX_SHADER_LIGHTS.
            h<<csmVertexLight;
        }
        for (UINT i=0;i<16;++i) {
            UINT bit=1u<<i;
            if (!(bc.samplerMask & bit)) continue;
            const char *kind = bc.cubeMask&bit ? "TextureCube" : bc.volumeMask&bit ? "Texture3D" : "Texture2D";
            h<<kind<<(comparison&bit ? "<float>" : "<float4>")<<" tex"<<i<<":register(t"<<i<<");\n"
             <<(comparison&bit ? "SamplerComparisonState" : "SamplerState")<<" samp"<<i<<":register(s"<<i<<");\n";
        }
        const char *clipArgs=options&ClipPlanes ? ", out float4 clip0:SV_ClipDistance0, out float2 clip1:SV_ClipDistance1" : "";
        if (bc.vertex) {
            std::ostringstream assignments;
            h<<"struct Input {\n";
            for (UINT i=0;i<16;++i) {
                if (!(bc.inputMask & (1u<<i))) continue;
                auto e=decl->find(bc.inputs[i]);
                if (!e) {
                    assignments<<"float4 v"<<i<<"=float4(0,0,0,1);\n";
                    continue;
                }
                bool sign=e->Type==D3DDECLTYPE_SHORT2 || e->Type==D3DDECLTYPE_SHORT4;
                bool uns=e->Type==D3DDECLTYPE_UBYTE4 || e->Type==D3DDECLTYPE_UDEC3;
                h<<(sign?"int4":uns?"uint4":"float4")<<" a"<<i<<":ATTR"<<i<<";\n";
                assignments<<"float4 v"<<i<<"=vin.a"<<i<<(e->Type==D3DDECLTYPE_D3DCOLOR?".bgra":"")<<";\n";
            }
            h<<"};\n";
            if (options&CsmVertex) h<<"Raster evaluate(Input vin, bool removeSun";
            else h<<"Raster main(Input vin"<<clipArgs;
            h<<") {\nRaster io=(Raster)0; io.fog=1; float4 pointSize=1;\n"<<assignments.str();
        } else {
            h<<"void main(Raster io, bool front:SV_IsFrontFace";
            for (UINT i=0;i<4;++i) if (targets&(1u<<i)) h<<",out float4 col"<<i<<":SV_Target"<<i;
            if (depth) h<<",out float z:SV_Depth";
            h<<") {\nfloat4 vpos=io.pos-float4(.5,.5,0,0), vface=front?1:-1;\n"
               "float4 color0=0,color1=0,color2=0,color3=0,depthOut=0;\n";
        }
        h<<"float4 pred=0,a0=0,aL=0;\n";
        for (int i=0;i<32;++i) h<<"float4 r"<<i<<"=0;\n";
        if (options&CsmLightmap) {
            if (bc.vertex) {
                // Source VERTEX_SHADER_MODEL, the current affine brush transform.
                for (UINT i=0;i<16;++i) if ((bc.inputMask&(1u<<i)) && bc.inputs[i]==D3DDECLUSAGE_POSITION) {
                    h<<"float4 localPos=float4(v"<<i<<".xyz,1);\n"
                       "io.world=float3(dot(c[58],localPos),dot(c[59],localPos),dot(c[60],localPos));\n";
                    break;
                }
            } else h<<"float4 csmSample=sampleCascades(float4(io.world,1));\n";
        }
        if (!bc.vertex && (options&CsmModel)) {
            h<<"float4 csmSample=sampleCascades(io.csmClip);\n";
            if (options&CsmVertex)
                h<<"io.d0.rgb=lerp(io.noSun0.rgb,io.d0.rgb,csmSample.a);\n"
                   "io.d1.rgb=lerp(io.noSun1.rgb,io.d1.rgb,csmSample.a);\n"
                   "io.t6.rgb=lerp(io.noSunDiffuse,io.t6.rgb,csmSample.a);\n";
        }
        h<<body.str();
        if (!bc.vertex && (options&(CsmLightmap|CsmModel)))
            h<<"if(csmParams.y==2) color0.rgb=csmSample.rgb; if(csmParams.y==3) color0.rgb=csmSample.aaa;\n";
        if (bc.vertex) {
            if (bc.major<3) h<<"io.d0=saturate(io.d0); io.d1=saturate(io.d1);\n";
            // VertexLitGeneric uses TEXCOORD6 for diffuse, older shaders use COLOR.
            // Interpolate both endpoints per pixel without disturbing other outputs.
            if (options&CsmVertex)
                h<<"return io;\n}\nRaster main(Input vin"<<clipArgs<<") {\n"
                   "Raster io=evaluate(vin,false), dark=evaluate(vin,true);\n"
                   "io.noSun0=dark.d0; io.noSun1=dark.d1; io.noSunDiffuse=dark.t6.rgb;\n";
            if (options&CsmModel) h<<"io.csmClip=io.pos;\n";
            for (int i=0;i<6 && options&ClipPlanes;++i)
                h<<"clip"<<i/4<<"["<<i%4<<"]=(clipMask & "<<(1<<i)<<")?dot(io.pos,plane["<<i<<"]):1;\n";
            h<<"return io;\n";
        } else {
            if (targets&1 && options&AlphaTest) h<<"if(!alphaPass(color0.a)) discard;\n";
            if (targets&1 && options&Fog) h<<"color0.rgb=lerp(fogColor.rgb,color0.rgb,saturate(io.fog.x));\n";
            if (options&NormalOutput) {
                const UINT needs=BumpSampler|PhongOcclusion;
                if ((bc.samplerMask&needs)!=needs) h<<"color0=io.t4;\n";
                else {
                    h<<"float3 bump=tex3.Sample(samp3,io.t0.xy).xyz;\n"<<((bc.samplerMask&WrinkleSamplers)==WrinkleSamplers ? wrinkledBump : "")
                     <<"color0=float4("<<bumpedNormal<<",0);\n";
                }
            }
            for (UINT i=0;i<4;++i) if (targets&(1u<<i)) h<<"col"<<i<<"=color"<<i<<";\n";
            if (depth) h<<"z=depthOut.x;\n";
        }
        return h.str()+"}\n";
    }
};
} // namespace

Program *Bytecode::select(Owner owner, const Declaration *decl, UINT comparison, UINT options) {
    comparison &= samplerMask;
    uint64_t key = comparison | uint64_t(options)<<16;
    if (vertex) {
        auto known=byDeclaration.find(decl->id<<8 | options);
        if (known!=byDeclaration.end()) return known->second;
        key=uint64_t(options)<<48;
        for (UINT i=0;i<16;++i) {
            if (!(inputMask&(1u<<i))) continue;
            auto e=decl->find(inputs[i]);
            UINT kind = !e ? 1 : e->Type==D3DDECLTYPE_D3DCOLOR ? 2 :
                e->Type==D3DDECLTYPE_UBYTE4 || e->Type==D3DDECLTYPE_UDEC3 ? 3 :
                e->Type==D3DDECLTYPE_SHORT2 || e->Type==D3DDECLTYPE_SHORT4 ? 4 : 0;
            key|=uint64_t(kind)<<(3*i);
        }
    }
    auto it=variants.try_emplace(key);
    auto &program=it.first->second;
    if (it.second) {
        LARGE_INTEGER began, ended, frequency;
        QueryPerformanceCounter(&began);
        auto hlsl=Translator(*this,decl,comparison,options).translate();
        ComPtr<ID3DBlob> code;
        if (hlsl.empty() || FAILED(compile(hlsl,vertex?"vs_5_0":"ps_5_0",&code))) return nullptr;
        auto data=code->GetBufferPointer();
        auto size=code->GetBufferSize();
        HRESULT hr;
        if (vertex) {
            hr=owner.gpu->CreateVertexShader(data,size,nullptr,&program.vs);
            program.signature=code;
        } else hr=owner.gpu->CreatePixelShader(data,size,nullptr,&program.ps);
        if (FAILED(hr)) failure("CreateShader",hr);
        QueryPerformanceCounter(&ended);
        QueryPerformanceFrequency(&frequency);
        ++shaderCost.count;
        shaderCost.seconds+=double(ended.QuadPart-began.QuadPart)/frequency.QuadPart;
    }
    auto result = program.vs || program.ps ? &program : nullptr;
    if (vertex && result) byDeclaration[decl->id<<8 | options] = result;
    return result;
}
} // namespace dx11
