#include "device.h"

// Film export passes. Every sample of a frame needs the depth and normals of
// the scene for the ambient occlusion, the occlusion itself, the picture, and
// is added to the frame. See film_passes.h for the calls.
//
// The engine normally walks the scene twice, because the materials read the
// occlusion while they draw. Here the commands of the opaque part run twice
// instead. The first run keeps only what the occlusion needs. It also leaves
// the final depth, so the second one shades each pixel about once.
namespace dx11 {
static const char occlusionHlsl[] = R"(
cbuffer Occlusion : register(b0) {
    float3 ray0;  float zNear;
    float3 stepX; float zFar;
    float3 stepY; float radius;
    float2 noise; float bias, strength;
    uint horizonSet;
};
Texture2D<float3> normals : register(t0);
Texture2D<float> depths : register(t1);

float4 fullscreen(uint i : SV_VertexID) : SV_Position {
    return float4(float2((i<<1)&2,i&2)*float2(2,-2)+float2(-1,1),0,1);
}

// Same estimator as sfm_ambientocclusion_ps30 with AO_MODE 0: four taps along
// each of six azimuths, or along three that alternate between samples. Only
// surfaces that read the mask have a normal here. Depth is forward distance
// over the far plane. Reading outside the image returns a depth of zero.
float4 main(float4 position : SV_Position) : SV_Target {
    const int2 texel=int2(position.xy);
    float3 n=normals.Load(int3(texel,0));
    const float size=dot(n,n);
    [branch] if (size<1e-6) return 1;
    n*=rsqrt(max(size,1e-8));
    const float range=zFar-zNear;
    const float depth=zNear/(zFar-depths.Load(int3(texel,0))*range);
    const float3 ray=ray0+stepX*texel.x+stepY*texel.y;
    const float2 tile=frac(texel/32.0)*32.0;
    const float phase=frac(52.9829189*frac(dot(tile,float2(0.06711056,0.00583715)))+dot(noise,float2(1,0.618034)));
    const bool split=horizonSet>0;
    const float first=split ? horizonSet-1.0 : 0;
    float2 dir;
    sincos((phase+first)*1.04719755,dir.y,dir.x);
    const float pixels=min(256,radius/max(length(stepX)*depth,1e-6));
    const uint directions=split ? 3 : 6;
    float occlusion=0;
    [loop] for (uint a=0;a<directions;++a) {
        const float jitter=frac(phase*3.73+(first+a*(split?2:1))*0.618034);
        const float4 r=(float4(0,1,2,3)+0.25+0.75*jitter)*0.25;
        const float4 reach=1+pixels*r*r;
        const float4 x=floor(dir.x*reach+0.5), y=floor(dir.y*reach+0.5);
        float4 z;
        z.x=depths.Load(int3(texel+int2(x.x,y.x),0));
        z.y=depths.Load(int3(texel+int2(x.y,y.y),0));
        z.z=depths.Load(int3(texel+int2(x.z,y.z),0));
        z.w=depths.Load(int3(texel+int2(x.w,y.w),0));
        const float4 taps=zNear/(zFar-z*range), away=taps-depth;
        const float4 dx=ray.x*away+(stepX.x*x+stepY.x*y)*taps;
        const float4 dy=ray.y*away+(stepX.y*x+stepY.y*y)*taps;
        const float4 dz=ray.z*away+(stepX.z*x+stepY.z*y)*taps;
        const float4 d2=max(dx*dx+dy*dy+dz*dz,1e-8);
        const float4 elevation=saturate((dx*n.x+dy*n.y+dz*n.z-depth*bias)*rsqrt(d2));
        const float4 horizon=elevation*saturate(1-d2/(radius*radius))*(z>0 && z<1);
        occlusion+=max(max(horizon.x,horizon.y),max(horizon.z,horizon.w));
        dir=dir*(split?-0.5:0.5)+float2(-dir.y,dir.x)*0.8660254;
    }
    return float4(saturate(1-strength*occlusion/directions).xxx,1);
})";

// The inputs repeat the beginning of the translated shaders' signature.
static const char normalHlsl[] = R"(
struct Raster {
    precise float4 pos : SV_Position;
    float4 t0:TEXCOORD0; float4 t1:TEXCOORD1; float4 t2:TEXCOORD2; float4 t3:TEXCOORD3; float4 t4:TEXCOORD4; float4 t5:TEXCOORD5;
};
Texture2D<float4> tex3 : register(t3);
Texture2D<float4> tex11 : register(t11);
Texture2D<float4> tex12 : register(t12);
SamplerState samp3 : register(s3);
SamplerState samp11 : register(s11);
SamplerState samp12 : register(s12);
float4 main(Raster io) : SV_Target { return io.t4; }
float4 bumped(Raster io) : SV_Target {
    float3 bump=tex3.Sample(samp3,io.t0.xy).xyz;
    return float4(BUMP,0);
}
float4 wrinkled(Raster io) : SV_Target {
    float3 bump=tex3.Sample(samp3,io.t0.xy).xyz;
    WRINKLE
    return float4(BUMP,0);
})";

static const char averageHlsl[] = R"(
cbuffer Weights : register(b0) { float keep, add; };
Texture2D<float4> samples[8] : register(t0);
Texture2D<float4> before : register(t8);
RWTexture2D<float4> after : register(u0);
[numthreads(8,8,1)] void main(uint2 texel : SV_DispatchThreadID) {
    float4 sum=0;
    [unroll] for (uint i=0;i<8;++i) sum+=samples[i][texel];
    sum*=add;
    [branch] if (keep>0) sum+=before[texel]*keep;
    after[texel]=sum;
})";

struct OcclusionConstants {
    float ray0[3], zNear, stepX[3], zFar, stepY[3], radius, noise[2], bias, strength;
    UINT horizonSet, unused[3];
};
struct WeightConstants { float keep, add, unused[2]; };

HRESULT Film::init(ID3D11Device *gpu) {
    ComPtr<ID3DBlob> code;
    DX_TRY(compile(occlusionHlsl,"vs_5_0",&code,"fullscreen"));
    DX_TRY(gpu->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&fullscreen));
    DX_TRY(compile(occlusionHlsl,"ps_5_0",&code));
    DX_TRY(gpu->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&occlusion));
    std::string source=normalHlsl;
    for (auto part:{std::pair("BUMP",bumpedNormal),std::pair("WRINKLE",wrinkledBump)})
        for (size_t at; (at=source.find(part.first))!=std::string::npos;) source.replace(at,strlen(part.first),part.second);
    const char *entries[]={"main","bumped","wrinkled"};
    for (int i=0;i<3;++i) {
        DX_TRY(compile(source,"ps_5_0",&code,entries[i]));
        DX_TRY(gpu->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&normal[i]));
    }
    DX_TRY(compile(averageHlsl,"cs_5_0",&code));
    DX_TRY(gpu->CreateComputeShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&average));
    D3D11_BUFFER_DESC d{sizeof(OcclusionConstants),D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER};
    DX_TRY(gpu->CreateBuffer(&d,nullptr,&occlusionParams));
    d.ByteWidth=sizeof(WeightConstants);
    DX_TRY(gpu->CreateBuffer(&d,nullptr,&weightParams));
    return S_OK;
}

void Renderer::beginNormals(Image &normals, Image &depth) {
    endNormals();
    film.normals=&normals;
    film.depth=&depth;
    normals.exchange(*film.compact);
    dirtyTargets=true;
    dirtySamples=~0u;
}

void Renderer::endNormals() {
    if (!film.normals) return;
    film.normals->exchange(*film.compact);
    film.normals=nullptr;
    dirtyTargets=true;
    dirtySamples=~0u;
}

void Renderer::occlude(Target mask, const SfmOcclusion &how) {
    if (!film.normals) return;
    endNormals();
    writeOcclusion(mask,*film.depth,true,how);
}

// Only surfaces that replace what is behind them can be drawn ahead. Anything
// else, such as a light or a decal, belongs to the picture alone.
bool Renderer::rehearsed() const {
    return rt[0].image==range.scene && ds.image==range.depth && !rt[1] && rs[D3DRS_ZENABLE] && rs[D3DRS_ZWRITEENABLE] &&
        (rs[D3DRS_ZFUNC]==D3DCMP_LESSEQUAL || rs[D3DRS_ZFUNC]==D3DCMP_LESS) && !rs[D3DRS_ALPHABLENDENABLE] &&
        !rs[D3DRS_STENCILENABLE] && (rs[D3DRS_COLORWRITEENABLE]&7)==7;
}

// The materials that read the occlusion have the mask bound already. Phong,
// which reads it at sampler 15, has a normal map at 3 and wrinkles at 11 and 12.
Renderer::Work Renderer::rehearsalWork() const {
    if (!ps) return DepthOnly;
    const bool tests=ps->kills || (programOptions&AlphaTest);
    for (UINT left=ps->samplerMask; left; left&=left-1) {
        unsigned long i;
        _BitScanForward(&i,left);
        if (!textures[i] || textures[i]!=range.mask) continue;
        if (tests) return NormalTest;
        return i!=15 || !(ps->samplerMask&BumpSampler) ? Normal : ps->samplerMask&WrinkleSamplers ? WrinkledNormal : BumpedNormal;
    }
    return tests ? DepthTest : DepthOnly;
}

void Renderer::beginRange(Stream &stream, Image &scene, Image &depth, Image &mask) {
    endNormals();
    range.start=*this;
    range.scene=&scene;
    range.depth=&depth;
    range.mask=&mask;
    range.run=Range::First;
    range.renamed.clear();
    ++range.serial;
    range.receivers=0;
    const float none[4]{};
    ctx->ClearRenderTargetView(film.compact->rtv(0,false),none);
    dirtyTargets=true;
    dirtySamples=~0u;
    stream.hold();
}

void Renderer::rewind(Stream &stream) {
    static_cast<Bindings &>(*this)=range.start;
    for (auto memory:range.renamed) memory->now=memory->before;
    range.renamed.clear();
    range.run=Range::Second;
    invalidate();
    stream.rewind();
}

void Renderer::endRange(Stream &stream, Target mask, const SfmOcclusion &how) {
    if (range.run==Range::First) {
        writeOcclusion(mask,*range.depth,range.receivers>0,how);
        rewind(stream);
    } else cancelRange(stream);
}

// The range was given up during its first run. The second one still has to
// draw what it can, and takes over from the first at this command.
void Renderer::cancelRange(Stream &stream) {
    if (range.run==Range::First) rewind(stream);
    else {
        range.run=Range::Off;
        dirtyStates|=Depth;
    }
}

void Renderer::writeOcclusion(Target mask, Image &depth, bool receivers, const SfmOcclusion &how) {
    if (timing) timePass("occlusion",mask);
    auto view=mask.image->rtv(mask.index,false);
    touched(*mask.image);
    if (!receivers) {
        const float white[4]={1,1,1,1};
        ctx->ClearRenderTargetView(view,white);
        return;
    }
    OcclusionConstants v{};
    memcpy(v.ray0,how.ray,sizeof(v.ray0));
    memcpy(v.stepX,how.stepX,sizeof(v.stepX));
    memcpy(v.stepY,how.stepY,sizeof(v.stepY));
    memcpy(v.noise,how.noise,sizeof(v.noise));
    v.zNear=how.zNear; v.zFar=how.zFar;
    v.radius=how.radius; v.bias=how.bias; v.strength=how.strength;
    v.horizonSet=how.horizonSet;
    ctx->UpdateSubresource(film.occlusionParams.Get(),0,nullptr,&v,0,0);
    if (!copyRaster && FAILED(initBlit())) return;
    unbindReads();
    ctx->OMSetRenderTargets(1,&view,nullptr);
    ctx->OMSetDepthStencilState(copyDepth.Get(),0);
    ctx->OMSetBlendState(nullptr,nullptr,~0u);
    ctx->RSSetState(copyRaster.Get());
    const auto d=mask.desc();
    D3D11_VIEWPORT vp{0,0,float(d.Width),float(d.Height),0,1};
    ctx->RSSetViewports(1,&vp);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->IASetInputLayout(nullptr);
    ctx->VSSetShader(film.fullscreen.Get(),nullptr,0);
    ctx->PSSetShader(film.occlusion.Get(),nullptr,0);
    ctx->PSSetConstantBuffers(0,1,film.occlusionParams.GetAddressOf());
    ID3D11ShaderResourceView *views[2]={film.compact->srv(ctx.Get(),false),depth.srv(ctx.Get(),false)};
    ctx->PSSetShaderResources(0,2,views);
    ctx->Draw(3,0);
    views[0]=views[1]=nullptr;
    ctx->PSSetShaderResources(0,2,views);
    ctx->OMSetRenderTargets(0,nullptr,nullptr);
    invalidate();
}

// Keep the finished sample and give the engine another surface for the next.
void Renderer::collect(Image &scene, UINT index) {
    if (!index) film.held=film.summed=0;
    scene.exchange(*film.samples[film.held++]);
    dirtyTargets=true;
    dirtySamples=~0u;
    if (film.held==Film::Batch) addSamples();
}

void Renderer::addSamples() {
    if (!film.held) return;
    if (timing) timePass("add samples",{film.samples[0].get(),0});
    const float total=float(film.summed+film.held);
    const WeightConstants weights{film.summed/total,1/total};
    ctx->UpdateSubresource(film.weightParams.Get(),0,nullptr,&weights,0,0);
    ID3D11ShaderResourceView *views[Film::Batch+1]{};
    for (UINT i=0;i<film.held;++i) views[i]=film.samples[i]->srv(ctx.Get(),false);
    auto &from=film.sums[film.current], &to=film.sums[film.current^1];
    if (film.summed) views[Film::Batch]=from.srv.Get();
    // The last sample is still bound as the render target.
    ctx->OMSetRenderTargets(0,nullptr,nullptr);
    dirtyTargets=true;
    ctx->CSSetShader(film.average.Get(),nullptr,0);
    ctx->CSSetConstantBuffers(0,1,film.weightParams.GetAddressOf());
    ctx->CSSetShaderResources(0,Film::Batch+1,views);
    ctx->CSSetUnorderedAccessViews(0,1,to.uav.GetAddressOf(),nullptr);
    const auto &d=film.samples[0]->desc;
    ctx->Dispatch((d.Width+7)/8,(d.Height+7)/8,1);
    ID3D11UnorderedAccessView *none=nullptr;
    memset(views,0,sizeof(views));
    ctx->CSSetUnorderedAccessViews(0,1,&none,nullptr);
    ctx->CSSetShaderResources(0,Film::Batch+1,views);
    film.summed+=film.held;
    film.held=0;
    film.current^=1;
}

void Renderer::average(Image &result) {
    addSamples();
    ctx->CopyResource(result.gpu.Get(),film.sums[film.current].texture.Get());
    touched(result);
}

// The recording side makes every object, so a failure is known in time to
// use the engine's own passes instead.
bool Passes::ready() {
    if (state==Unknown) {
        auto made=std::make_shared<Film>();
        state=SUCCEEDED(made->init(device.render.gpu.Get())) ? Ready : Failed;
        if (state==Ready) device.push([made](Renderer &r) { r.film=*made; });
    }
    return state==Ready;
}

static bool sameSize(const D3DSURFACE_DESC &a, const D3DSURFACE_DESC &b) {
    return a.Width==b.Width && a.Height==b.Height && a.MultiSampleType==b.MultiSampleType;
}

// Whether the current targets can take normals, with a surface for them.
bool Passes::prepareNormals() {
    auto &target=device.rt[0], &depth=device.ds;
    if (!target || !depth || device.rt[1] || target->index || depth->index || target->image->levels!=1) return false;
    const auto &d=target->desc;
    if (d.MultiSampleType || !sameSize(d,depth->desc) || !depth->image->format.depth || !ready()) return false;
    if (!compact || !sameSize(d,compact->desc)) {
        auto image=std::make_shared<Image>(device.owner(),d.Width,d.Height,0,1,1,D3DFMT_Q16W16V16U16,
                                           D3DUSAGE_RENDERTARGET,D3DPOOL_DEFAULT);
        if (FAILED(image->init())) return false;
        compact=image;
        device.push([image](Renderer &r) { r.endNormals(); r.film.compact=image; });
    }
    return true;
}

bool Passes::beginNormals() {
    if (!prepareNormals()) return false;
    device.push([normals=device.rt[0]->image.get(),z=device.ds->image.get()](Renderer &r) { r.beginNormals(*normals,*z); });
    return true;
}

bool Passes::useMask() {
    mask=device.rt[0];
    if (!mask || mask->index || mask->image->levels!=1) return false;
    // The sky box is drawn before there is an occlusion for this sample.
    device.push([target=Target{mask->image.get(),0}](Renderer &r) { r.fill(target,nullptr,~0u); });
    return true;
}

// Blended surfaces come after the opaque ones, and so do the opaque parts of a
// model that has a blended one. If such a part reads the occlusion, it needs a
// normal view of the whole scene. Only two materials read it: phong and eyes.
void Passes::check(const State &s) {
    auto reads=[&](UINT sampler, UINT strength) {
        auto &texture=s.textures[sampler];
        return texture && (s.ps->bytecode.samplerMask>>sampler&1) && s.constants[1].c[strength][3]>0 &&
               texture->GetType()==D3DRTYPE_TEXTURE && imageOf(texture.Get())==mask->image.get();
    };
    if (s.ps && (reads(15,11) || reads(8,5))) finished=false;
}

bool Passes::beginOpaque() {
    auto &stream=device.stream;
    stream.breakRange();
    finished=false;
    if (!mask || !prepareNormals() || !sameSize(mask->desc,device.rt[0]->desc)) return false;
    stream.abandon=[](Stream &s) {
        s.record(0,[&s](Renderer &r,uint8_t *) { r.cancelRange(s); });
    };
    device.push([&stream,scene=device.rt[0]->image.get(),z=device.ds->image.get(),mask=mask->image.get()](Renderer &r) {
        r.beginRange(stream,*scene,*z,*mask);
    });
    stream.openRange();
    return true;
}

void Passes::endOpaque(const SfmOcclusion &how) {
    auto &stream=device.stream;
    if (!stream.closeRange()) return;
    device.push([&stream,mask=Target{mask->image.get(),mask->index},how](Renderer &r) { r.endRange(stream,mask,how); });
    stream.flush();
    finished=true;
}

bool Passes::opaqueFinished() {
    device.stream.breakRange();
    return std::exchange(finished,false);
}

bool Passes::occlude(const SfmOcclusion &how) {
    auto &mask=device.rt[0];
    if (!mask) return false;
    device.push([mask=Target{mask->image.get(),mask->index},how](Renderer &r) { r.occlude(mask,how); });
    return true;
}

bool Passes::collect(unsigned index) {
    auto &scene=device.rt[0];
    if (!scene || scene->index || scene->image->levels!=1 || scene->desc.MultiSampleType || !ready()) return false;
    const auto &d=scene->desc;
    if (!samples[0] || !sameSize(d,samples[0]->desc) || d.Format!=samples[0]->desc.Format) {
        if (index || (tooLarge && sameSize(d,refused) && d.Format==refused.Format)) return false;
        refused=d;
        tooLarge=true;      // unless everything below succeeds
        std::shared_ptr<Image> images[Film::Batch];
        for (auto &image:images) {
            image=std::make_shared<Image>(device.owner(),d.Width,d.Height,0,1,1,d.Format,D3DUSAGE_RENDERTARGET,D3DPOOL_DEFAULT);
            if (FAILED(image->init())) return false;
        }
        Film::Sum sums[2];
        for (auto &sum:sums) {
            auto gpu=device.render.gpu.Get();
            D3D11_TEXTURE2D_DESC t{d.Width,d.Height,1,1,DXGI_FORMAT_R32G32B32A32_FLOAT,{1,0},D3D11_USAGE_DEFAULT,
                                   D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_UNORDERED_ACCESS};
            if (FAILED(gpu->CreateTexture2D(&t,nullptr,&sum.texture)) ||
                FAILED(gpu->CreateShaderResourceView(sum.texture.Get(),nullptr,&sum.srv)) ||
                FAILED(gpu->CreateUnorderedAccessView(sum.texture.Get(),nullptr,&sum.uav))) return false;
        }
        for (UINT i=0;i<Film::Batch;++i) {
            samples[i]=images[i];
            device.push([i,image=images[i]](Renderer &r) { r.film.samples[i]=image; });
        }
        for (UINT i=0;i<2;++i) device.push([i,sum=sums[i]](Renderer &r) { r.film.sums[i]=sum; });
        tooLarge=false;
    }
    device.push([scene=scene->image.get(),index](Renderer &r) { r.collect(*scene,index); });
    return true;
}

bool Passes::average() {
    auto &target=device.rt[0];
    if (!target || !samples[0] || target->index || target->desc.Format!=D3DFMT_A32B32G32R32F ||
        !sameSize(target->desc,samples[0]->desc)) return false;
    device.push([image=target->image.get()](Renderer &r) { r.average(*image); });
    return true;
}

void Passes::release() {
    device.stream.breakRange();
    mask.Reset();
    tooLarge=false;
    compact.reset();
    for (auto &image:samples) image.reset();
    device.push([](Renderer &r) {
        r.endNormals();
        r.film.compact.reset();
        for (auto &image:r.film.samples) image.reset();
        for (auto &sum:r.film.sums) sum={};
    });
}
} // namespace dx11
