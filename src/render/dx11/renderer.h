#pragma once
#include "resources.h"
#include "shader.h"
#include "stream.h"
#include "timing.h"
#include "film_passes.h"
#include <atomic>
#include <deque>

namespace dx11 {
void defaultStates(DWORD (&rs)[256], DWORD (&sampler)[20][16]);

struct Target {
    Image *image = nullptr;
    UINT index = 0;
    explicit operator bool() const { return image != nullptr; }
    bool operator==(const Target &o) const { return image == o.image && index == o.index; }
    D3DSURFACE_DESC desc() const { return image->describe(index); }
    RECT bounds() const { auto d = desc(); return {0,0,LONG(d.Width),LONG(d.Height)}; }
};

// Layout matches PS b2. Keep the images alive through the second film pass.
struct CsmConstants {
    float worldToTexture[3][4][4];
    float sun[4];
    float params[4];
};
struct CsmBinding {
    std::shared_ptr<Image> depth[3];
    CsmConstants constants{};
    UINT option = CsmLightmap;
};

// What the command stream has set. The interface side keeps the objects alive
// until after the command that replaces them.
struct Bindings {
    DWORD rs[256]{};
    DWORD sampler[20][16]{};
    Image *textures[20]{};
    Declaration *decl = nullptr;
    Bytecode *vs = nullptr, *ps = nullptr;
    Storage *streams[16]{};
    UINT strides[16]{}, offsets[16]{};
    Storage *indices = nullptr;
    bool wideIndices = false;
    UINT indexFrequency = 1, instanceStreams = 0;
    Registers constants[2]{};
    FixedConstants fixed{};
    D3DVIEWPORT9 viewport{};
    RECT scissor{};
    Target rt[4], ds;
    UINT programOptions = 0;
    CsmBinding csm;
};

// The opaque part of a scene, which runs twice. The first run leaves depth and
// the normals of occlusion receivers, the second one draws the picture.
struct Range {
    enum { Off, First, Second } run = Off;
    Image *scene = nullptr, *depth = nullptr, *mask = nullptr;
    Bindings start;
    UINT serial = 0, receivers = 0;
    std::vector<Storage *> renamed;
};

// The interface side reads the result once the serial matches its last issue.
struct QueryState {
    D3DQUERYTYPE type;
    ComPtr<ID3D11Query> query;
    UINT issued = 0;
    std::atomic<UINT> resolved{0};
    std::atomic<bool> awaited{false};
    UINT64 value = 0;
};

// What the film export passes use, see film.cpp.
struct Film {
    static constexpr UINT Batch = 8;
    struct Sum {
        ComPtr<ID3D11Texture2D> texture;
        ComPtr<ID3D11ShaderResourceView> srv;
        ComPtr<ID3D11UnorderedAccessView> uav;
    };
    ComPtr<ID3D11VertexShader> fullscreen;
    ComPtr<ID3D11PixelShader> occlusion, normal[3];     // of the mesh, with a normal map, with wrinkles
    ComPtr<ID3D11ComputeShader> average;
    ComPtr<ID3D11Buffer> occlusionParams, weightParams;
    // The engine's target and depth buffer while it renders a normal view.
    // The target has the texture of the compact image meanwhile.
    Image *normals = nullptr, *depth = nullptr;
    std::shared_ptr<Image> compact;
    // Samples of the current frame that are waiting to be added to the sum.
    std::shared_ptr<Image> samples[Batch];
    Sum sums[2];
    UINT held = 0, summed = 0, current = 0;
    HRESULT init(ID3D11Device *gpu);
};

// Owns the immediate context and everything derived from it. All of it runs on
// the render thread. The interface side may call in only after Stream::sync.
struct Renderer : Bindings {
    ComPtr<ID3D11Device> gpu;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<ID3D11DeviceContext1> ctx1;
    ComPtr<ID3D11InfoQueue> messages;

    // What the context currently has, and what must be looked at again.
    enum : UINT { Raster = 1, Depth = 2, Blend = 4, Viewport = 8, AllStates = 15 };
    UINT dirtyStates = AllStates, dirtySamples = ~0u, dirtyStreams = 0xffff;
    bool dirtyTargets = true, dirtyIndices = true, dirtyProgram = true, dirtyFixed = true;
    UINT dirtyFrom[2]{0,0}, uploaded[2]{0,0};
    UINT comparisons = 0, lastMask = 0, cubeMask = 0, volumeMask = 0, usedConstants[2]{0,0};
    ID3D11ShaderResourceView *boundViews[20]{};
    Image *boundImages[20]{};
    ID3D11SamplerState *boundSamplers[20]{};
    ID3D11VertexShader *boundVS = nullptr;
    ID3D11PixelShader *boundPS = nullptr;
    ID3D11InputLayout *boundLayout = nullptr;
    ID3D11RasterizerState *boundRaster = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY boundTopology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;

    Cache<D3D11_RASTERIZER_DESC,ID3D11RasterizerState> rasterizers;
    Cache<D3D11_DEPTH_STENCIL_DESC,ID3D11DepthStencilState> depthStates;
    Cache<D3D11_BLEND_DESC,ID3D11BlendState> blends;
    Cache<D3D11_SAMPLER_DESC,ID3D11SamplerState> samplers;
    // Constants go to consecutive ranges of one buffer when the driver allows
    // it, otherwise to one discarded buffer per bank.
    static constexpr UINT ConstantRing = 8u << 20, VertexRing = 4u << 20;
    bool constantOffsets = false;
    ComPtr<ID3D11Buffer> constantBuffers[3], constantRing;
    UINT constantCursor = 0;
    ComPtr<ID3D11Buffer> immediateRing;
    UINT immediateCursor = 0;

    ComPtr<ID3D11Buffer> csmBuffer;
    ComPtr<ID3D11SamplerState> csmSampler;
    CsmConstants uploadedCsm{};
    bool boundCsm = false;
    UINT boundCsmSlot = 0;

    ComPtr<ID3D11VertexShader> copyVS;
    ComPtr<ID3D11PixelShader> copyPS;
    ComPtr<ID3D11Buffer> copyParams;
    ComPtr<ID3D11SamplerState> copySampler[2];
    ComPtr<ID3D11DepthStencilState> copyDepth;
    ComPtr<ID3D11RasterizerState> copyRaster;

    struct PendingQuery { std::shared_ptr<QueryState> state; UINT serial; };
    struct PendingRead { std::shared_ptr<Image> image; UINT serial; };
    std::deque<PendingQuery> queries;
    std::deque<PendingRead> reads;
    bool submitted = true, unsubmitted = false;
    // Held by whichever thread is using the context.
    SRWLOCK contextLock = SRWLOCK_INIT;
    std::atomic<UINT> wanted{0};
    std::atomic<bool> awaited{false};       // somebody sleeps until a query is done
    std::atomic<bool> stopping{false}, removed{false};
    UINT64 draws = 0, missed = 0;
    std::unique_ptr<Timing> timing;
    Film film;
    Range range;
    bool rehearsing() const { return range.run==Range::First; }
    // What a draw needs of its pixel shader. The tests keep its discards.
    enum Work { Shade, DepthTest, DepthOnly, NormalTest, Normal, BumpedNormal, WrinkledNormal };
    Work drawWork = Shade;
    void timePass(const char *what, Target target);

    Renderer();
    HRESULT init();
    void run(Stream &stream);
    void work(Stream &stream, uint64_t end);
    void poll();
    void reset();
    void invalidate();
    void debugMessages();
    Owner owner() { return {nullptr,gpu.Get(),ctx.Get()}; }

    // pipeline.cpp
    void setRenderState(UINT state, DWORD value);
    void updateOptions();
    void setTexture(UINT i, Image *image);
    void setSampler(UINT i, UINT state, DWORD value);
    void setStream(UINT i, Storage *buffer, UINT offset, UINT stride);
    void setIndices(Storage *buffer, bool wide);
    void setConstants(UINT stage, UINT offset, const void *data, UINT bytes);
    void setPlane(UINT i, const float *plane);
    void draw(D3DPRIMITIVETYPE type, UINT count, INT base, UINT first, bool indexed);
    void drawImmediate(D3DPRIMITIVETYPE type, UINT count, const uint8_t *vertices, UINT vertexBytes, UINT stride,
                       const uint8_t *indices, UINT indexBytes, bool wide);
    HRESULT apply();
    HRESULT bindStates();
    HRESULT bindSamples(UINT mask);
    void unbindCsm();
    HRESULT bindCsm(UINT mask);
    HRESULT bindProgram();
    HRESULT bindConstants();
    HRESULT uploadConstants(UINT bank, const void *data, UINT bytes);
    HRESULT makeSampler(UINT i, bool shadow, ID3D11SamplerState **out);

    // film.cpp
    bool rehearsed() const;
    Work rehearsalWork() const;
    void beginRange(Stream &stream, Image &scene, Image &depth, Image &mask);
    void endRange(Stream &stream, Target mask, const SfmOcclusion &how);
    void cancelRange(Stream &stream);
    void rewind(Stream &stream);
    void writeOcclusion(Target mask, Image &depth, bool receivers, const SfmOcclusion &how);
    void beginNormals(Image &normals, Image &depth);
    void endNormals();
    void occlude(Target mask, const SfmOcclusion &how);
    void collect(Image &scene, UINT index);
    void addSamples();
    void average(Image &result);

    // targets.cpp
    void setTarget(UINT i, Target target);
    void setDepth(Target target);
    void setViewport(const D3DVIEWPORT9 &v);
    void setScissor(const RECT &r);
    void bindTargets();
    void unbindReads();
    void touched(Image &image);
    HRESULT fill(Target target, const RECT *area, D3DCOLOR color);
    void clear(const D3DRECT *rects, DWORD count, DWORD flags, D3DCOLOR color, float z, DWORD stencil);
    void copy(Target src, const RECT &from, Target dst, const RECT &to, bool whole, bool linear);
    void copyAll(Image &src, Image &dst);
    void upload(Image &image, UINT index, const D3D11_BOX *box, const void *data, UINT pitch, UINT slice);
    void submit();
    void flush();
    void use(Storage &memory, ID3D11Buffer *buffer);
    void updateBuffer(Storage &memory, UINT offset, UINT bytes, bool discard, const void *data);
    HRESULT blit(Target src, const RECT *from, ID3D11RenderTargetView *dest, const RECT &to, bool linear, bool stretch=false);
    HRESULT initBlit();
    void issue(const std::shared_ptr<QueryState> &state, UINT serial, DWORD flags);
    void read(const std::shared_ptr<Image> &image, UINT serial);
};

// Lets the interface side use the context for calls that need an answer.
class Direct {
    Renderer &renderer;
public:
    Direct(Stream &stream, Renderer &r) : renderer(r) {
        stream.sync();
        ++renderer.wanted;
        AcquireSRWLockExclusive(&renderer.contextLock);
        --renderer.wanted;
    }
    ~Direct() { ReleaseSRWLockExclusive(&renderer.contextLock); }
    Direct(const Direct &) = delete;
};
} // namespace dx11
