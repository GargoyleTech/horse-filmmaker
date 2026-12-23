#include "renderer.h"
#include <unordered_set>

namespace dx11 {
void defaultStates(DWORD (&rs)[256], DWORD (&sampler)[20][16]) {
    memset(rs,0,sizeof(rs));
    memset(sampler,0,sizeof(sampler));
    rs[D3DRS_ZENABLE]=TRUE;
    rs[D3DRS_ZWRITEENABLE]=TRUE;
    rs[D3DRS_ZFUNC]=D3DCMP_LESSEQUAL;
    rs[D3DRS_ALPHAFUNC]=D3DCMP_ALWAYS;
    rs[D3DRS_FILLMODE]=D3DFILL_SOLID;
    rs[D3DRS_CULLMODE]=D3DCULL_CCW;
    rs[D3DRS_SRCBLEND]=rs[D3DRS_SRCBLENDALPHA]=D3DBLEND_ONE;
    rs[D3DRS_DESTBLEND]=rs[D3DRS_DESTBLENDALPHA]=D3DBLEND_ZERO;
    rs[D3DRS_BLENDOP]=rs[D3DRS_BLENDOPALPHA]=D3DBLENDOP_ADD;
    rs[D3DRS_STENCILFAIL]=rs[D3DRS_STENCILZFAIL]=rs[D3DRS_STENCILPASS]=D3DSTENCILOP_KEEP;
    rs[D3DRS_CCW_STENCILFAIL]=rs[D3DRS_CCW_STENCILZFAIL]=rs[D3DRS_CCW_STENCILPASS]=D3DSTENCILOP_KEEP;
    rs[D3DRS_STENCILFUNC]=rs[D3DRS_CCW_STENCILFUNC]=D3DCMP_ALWAYS;
    rs[D3DRS_STENCILMASK]=rs[D3DRS_STENCILWRITEMASK]=~0u;
    rs[D3DRS_MULTISAMPLEMASK]=rs[D3DRS_BLENDFACTOR]=~0u;
    rs[D3DRS_MULTISAMPLEANTIALIAS]=TRUE;
    rs[D3DRS_COLORWRITEENABLE]=rs[D3DRS_COLORWRITEENABLE1]=rs[D3DRS_COLORWRITEENABLE2]=rs[D3DRS_COLORWRITEENABLE3]=15;
    for (auto &v:sampler) {
        v[D3DSAMP_ADDRESSU]=v[D3DSAMP_ADDRESSV]=v[D3DSAMP_ADDRESSW]=D3DTADDRESS_WRAP;
        v[D3DSAMP_MAGFILTER]=v[D3DSAMP_MINFILTER]=D3DTEXF_POINT;
        v[D3DSAMP_MAXANISOTROPY]=1;
    }
}

Renderer::Renderer() { defaultStates(rs,sampler); }

HRESULT Renderer::init() {
    ctx.As(&ctx1);
    D3D11_FEATURE_DATA_D3D11_OPTIONS options{};
    constantOffsets = ctx1 && SUCCEEDED(gpu->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS,&options,sizeof(options))) &&
                      options.ConstantBufferOffsetting && options.MapNoOverwriteOnDynamicConstantBuffer;
    D3D11_BUFFER_DESC d{};
    d.Usage=D3D11_USAGE_DYNAMIC;
    d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    if (constantOffsets) {
        d.ByteWidth=ConstantRing;
        if (FAILED(gpu->CreateBuffer(&d,nullptr,&constantRing))) constantOffsets=false;
    }
    if (!constantOffsets) {
        for (UINT i=0;i<3;++i) {
            d.ByteWidth = i<2 ? sizeof(Registers) : sizeof(FixedConstants);
            DX_TRY(gpu->CreateBuffer(&d,nullptr,&constantBuffers[i]));
        }
    }
    d.ByteWidth=VertexRing;
    d.BindFlags=D3D11_BIND_VERTEX_BUFFER | D3D11_BIND_INDEX_BUFFER;
    DX_TRY(gpu->CreateBuffer(&d,nullptr,&immediateRing));
    constantCursor=ConstantRing;
    immediateCursor=VertexRing;
    char wish[8]{};
    if (GetEnvironmentVariableA("SFM_DX11_TIMING",wish,sizeof(wish)))
        timing=std::make_unique<Timing>(gpu.Get(),ctx.Get(),wish[0]=='2');
    return S_OK;
}

// Name the work that follows for the optional GPU timer.
void Renderer::timePass(const char *what, Target target) {
    char name[160];
    auto d=target ? target.desc() : D3DSURFACE_DESC{};
    UINT outputs=0;
    for (auto &t:rt) if (t) ++outputs;
    const bool scene=!what;
    int n=_snprintf_s(name,_TRUNCATE,"%s %ux%u fmt %d%s",scene ? "draw" : what,d.Width,d.Height,int(d.Format),
                scene && ds ? " depth" : "");
    if (scene && n>0) _snprintf_s(name+n,sizeof(name)-n,_TRUNCATE," %p out %u%s%s",static_cast<void *>(target.image),outputs,
        rs[D3DRS_ALPHABLENDENABLE] ? " blend" : "",rs[D3DRS_ALPHATESTENABLE] ? " atest" : "");
    if (scene && timing->shaders && ps) {
        n=int(strlen(name));
        _snprintf_s(name+n,sizeof(name)-n,_TRUNCATE," ps%u tex %04x const %u",UINT(ps->tokens.size()),ps->samplerMask,ps->constantBytes);
    }
    timing->mark(timing->id(name));
}

// The context no longer has any of the state this class remembers.
void Renderer::invalidate() {
    dirtyStates=AllStates;
    dirtySamples=~0u;
    dirtyStreams=0xffff;
    dirtyTargets=dirtyIndices=dirtyProgram=dirtyFixed=true;
    dirtyFrom[0]=dirtyFrom[1]=uploaded[0]=uploaded[1]=0;
    lastMask=~0u>>12;
    boundVS=nullptr;
    boundPS=nullptr;
    boundLayout=nullptr;
    boundRaster=nullptr;
    boundTopology=D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    memset(boundSamplers,0,sizeof(boundSamplers));
}

void Renderer::reset() {
    ctx->ClearState();
    defaultStates(rs,sampler);
    memset(textures,0,sizeof(textures));
    decl=nullptr; vs=ps=nullptr; indices=nullptr; wideIndices=false;
    memset(streams,0,sizeof(streams));
    memset(strides,0,sizeof(strides));
    memset(offsets,0,sizeof(offsets));
    indexFrequency=1; instanceStreams=0;
    constants[0]=constants[1]=Registers{};
    fixed=FixedConstants{};
    viewport={}; scissor={};
    for (auto &t:rt) t={};
    ds={};
    memset(boundViews,0,sizeof(boundViews));
    memset(boundImages,0,sizeof(boundImages));
    comparisons=cubeMask=volumeMask=programOptions=0;
    film.normals=nullptr;
    range.run=Range::Off;
    invalidate();
}

void Renderer::debugMessages() {
    if (!messages) return;
    static std::unordered_set<std::string> reported;
    for (UINT64 i=0; reported.size()<300 && i<messages->GetNumStoredMessages(); ++i) {
        SIZE_T size=0;
        messages->GetMessage(i,nullptr,&size);
        std::vector<uint8_t> data(size);
        auto message=reinterpret_cast<D3D11_MESSAGE *>(data.data());
        if (SUCCEEDED(messages->GetMessage(i,message,&size)) && reported.insert(message->pDescription).second)
            log("D3D11 [%d/%d] %s",message->Severity,message->ID,message->pDescription);
    }
    messages->ClearStoredMessages();
}

// One block of commands, or a look at the results that are still pending.
void Renderer::work(Stream &stream, uint64_t end) {
    AcquireSRWLockExclusive(&contextLock);
    if (end!=stream.done()) {
        stream.consume(*this,end,64u<<10);
        submitted=false;
    } else if (!submitted) {
        // Someone will ask for these results, and nothing else is coming
        // that would push the work before them to the GPU.
        flush();
        submitted=true;
        unsubmitted=false;
    }
    poll();
    ReleaseSRWLockExclusive(&contextLock);
}

// Several exports share the processor, so this thread doesn't spin for work
// or for the GPU. Finished queries are collected between blocks of commands.
// Without commands it only polls for them while somebody waits.
void Renderer::run(Stream &stream) {
    for (UINT idle=0;;) {
        const uint64_t end=stream.available();
        const bool commands=end!=stream.done();
        if (!commands && stopping.load(std::memory_order_acquire)) break;
        if (wanted.load()) { SwitchToThread(); continue; }
        if (commands || stream.takeAsked()) { work(stream,end); idle=0; continue; }
        if (++idle<100) { _mm_pause(); continue; }
        idle=0;
        if (awaited.load()) { work(stream,end); continue; }
        const bool pending=!queries.empty() || !reads.empty();
        stream.sleep(end,pending ? 1 : 1000);
        if (pending && stream.available()==end) work(stream,end);
    }
}

void Renderer::issue(const std::shared_ptr<QueryState> &state, UINT serial, DWORD flags) {
    if (rehearsing()) return;
    if (flags==D3DISSUE_BEGIN || state->type==D3DQUERYTYPE_TIMESTAMPFREQ) {
        queries.erase(std::remove_if(queries.begin(),queries.end(),[&](auto &q) { return q.state==state; }),queries.end());
        ctx->Begin(state->query.Get());
    }
    if (flags==D3DISSUE_END) {
        ctx->End(state->query.Get());
        queries.push_back({state,serial});
        if (state->type==D3DQUERYTYPE_OCCLUSION) unsubmitted=true;
    }
}

void Renderer::flush() {
    // The GPU may run dry before the next submission. Don't count that wait
    // as part of the pass that ended here.
    if (timing) timing->mark(timing->id("between submissions"));
    ctx->Flush();
}

// Visibility queries are read one sample later. Start the GPU on them as soon
// as the pass is over instead of when the reader begins to wait.
void Renderer::submit() {
    if (!unsubmitted || rehearsing()) return;
    flush();
    unsubmitted=false;
}

void Renderer::read(const std::shared_ptr<Image> &image, UINT serial) {
    if (rehearsing()) return;
    if (image->stagedData.pData) {
        ctx->Unmap(image->staging.Get(),0);
        image->stagedData={};
    }
    image->queued=false;
    reads.erase(std::remove_if(reads.begin(),reads.end(),[&](auto &r) { return r.image==image; }),reads.end());
    if (FAILED(image->stage(ctx.Get()))) {
        image->publish(serial);
        return;
    }
    flush();
    reads.push_back({image,serial});
}

// Hand finished queries and readbacks to the interface side, oldest first.
void Renderer::poll() {
    while (!queries.empty()) {
        auto &q=*queries.front().state;
        UINT64 value=0;
        HRESULT hr;
        if (q.type==D3DQUERYTYPE_TIMESTAMPFREQ || q.type==D3DQUERYTYPE_TIMESTAMPDISJOINT) {
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT d{};
            hr=ctx->GetData(q.query.Get(),&d,sizeof(d),D3D11_ASYNC_GETDATA_DONOTFLUSH);
            value = q.type==D3DQUERYTYPE_TIMESTAMPFREQ ? d.Frequency : UINT64(d.Disjoint);
        } else if (q.type==D3DQUERYTYPE_EVENT) {
            BOOL done=FALSE;
            hr=ctx->GetData(q.query.Get(),&done,sizeof(done),D3D11_ASYNC_GETDATA_DONOTFLUSH);
            value=done;
        } else hr=ctx->GetData(q.query.Get(),&value,sizeof(value),D3D11_ASYNC_GETDATA_DONOTFLUSH);
        if (hr==S_FALSE) break;
        if (FAILED(hr)) {
            failure("Query",hr);
            removed=FAILED(gpu->GetDeviceRemovedReason());
        }
        q.value=value;
        q.resolved.store(queries.front().serial);
        if (q.awaited.load()) WakeByAddressSingle(&q.resolved);
        queries.pop_front();
    }
    while (!reads.empty()) {
        auto &image=*reads.front().image;
        HRESULT hr=ctx->Map(image.staging.Get(),0,D3D11_MAP_READ,D3D11_MAP_FLAG_DO_NOT_WAIT,&image.stagedData);
        if (hr==DXGI_ERROR_WAS_STILL_DRAWING) break;
        if (FAILED(hr)) {
            failure("Map readback",hr);
            image.stagedData={};
            removed=FAILED(gpu->GetDeviceRemovedReason());
        }
        image.publish(reads.front().serial);
        reads.pop_front();
    }
}
} // namespace dx11
