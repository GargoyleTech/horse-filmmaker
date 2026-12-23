#include "lights.h"
#include "tier0/icommandline.h"
#include "movie_host.h"
#include "movie_diagnostics.h"
#include "movieobjects/dmeclip.h"
#include "toolframework/itoolentity.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/itexture.h"
#include "sfmobjects/dmeprojectedlight.h"
#include "movieobjects/dmechannel.h"
#include <cmath>
#include <vector>

namespace {
    // The host supplies the visible DAG in draw order. Reuse handles by
    // slot and replace the entire state on every sample, even at shot cuts.
    // No pointers into a borrowed SfmMovieFrame survive evaluation.
    IClientTools *owner = nullptr;
    std::vector<ClientShadowHandle_t> handles;

    void Trim(IClientTools *tools, size_t count) {
        while (handles.size() > count) {
            tools->DestroyFlashlight(handles.back());
            handles.pop_back();
        }
        if (handles.empty()) owner = nullptr;
    }

    // CMovieDoc::UpdateSpotlight calls rand() per light after sample zero.
    // Derive the seed from the sample and scene slot so a tile, eye or redraw
    // always uses the same shadow kernel without advancing the game's RNG.
    float ShadowSeed(unsigned sample,unsigned slot) {
        if (!sample) return 0.f;
        unsigned x=sample*0x9e3779b9u+slot;
        x=(x^(x>>16))*0x7feb352du;
        x=(x^(x>>15))*0x846ca68bu;
        return ((x^(x>>16))>>8)*(1.f/16777216.f);
    }

    float PlaneOffset(unsigned sample,unsigned slot,unsigned count) {
        // IFM uses a base-17 Halton generator. GetElement(0) observes the
        // initial seed of 1, then NextValue advances it once per light.
        unsigned seed=sample?2+(sample-1)*count+slot:1;
        float offset=0.f;
        for (float factor=1.f/17;seed;seed/=17,factor/=17)
            offset+=(seed%17)*factor;
        return offset;
    }

    bool AnimatedByChannel(CDmeProjectedLight *light) {
        auto *time=light->GetAttribute("animationTime");
        if (!time) return false;
        for (CAttributeReferenceIterator it(light);it;++it) {
            auto *channel=it.FilterReference<CDmeChannel>();
            if (channel && channel->GetToAttribute()==time) return true;
        }
        return false;
    }

    // Use a transient flashlight state. Do not write sample values into the
    // session, its undo history or the light used by the viewport controls.
    void SampleLight(CDmeProjectedLight *light,FlashlightState_t &state,float time,
                     unsigned sample,unsigned total,unsigned slot,unsigned count,
                     float jitterX,float jitterY,const Vector *overrideOrigin) {
        const float radius=light->GetValue<float>("radius");
        if (radius!=0.f) {
            // GetFlashlightState already includes any saved positionJitter.
            // Start at the actual DAG origin to replace that offset exactly.
            matrix3x4_t world;
            light->GetAbsTransform(world);
            if (overrideOrigin) state.m_vecLightOrigin=*overrideOrigin;
            else MatrixGetColumn(world,3,state.m_vecLightOrigin);
            if (total>1 && std::isfinite(radius)) {
                QAngle angles;
                QuaternionAngles(state.m_quatOrientation,angles);
                Vector forward,right,up;
                AngleVectors(angles,&forward,&right,&up);
                state.m_vecLightOrigin+=jitterX*right*radius;
                state.m_vecLightOrigin+=jitterY*up*radius;
            }
        }
        state.m_flShadowJitterSeed=ShadowSeed(sample,slot);
        state.m_flFlashlightTime=time;
        state.m_nNumPlanes=64;
        state.m_flPlaneOffset=PlaneOffset(sample,slot,count);

        // The default gobo clock uses the frame center. A driven animationTime
        // has already been evaluated at the current shutter sample.
        int frames=state.m_pSpotlightTexture->GetNumAnimationFrames();
        if (frames>1 && !AnimatedByChannel(light)) {
            float index=light->GetValue<float>("frameRate")*time;
            if (std::isfinite(index)) {
                int frame=int(std::fmod(index,float(frames)));
                state.m_nSpotlightTextureFrame=frame<0?frame+frames:frame;
            }
        }
    }

    const char *ReadLight(CDmeProjectedLight *light, FlashlightState_t &state) {
        if (!light) return "light element unavailable";
        light->Resolve(); // refresh the cookie if a channel changed its name
        light->GetFlashlightState(state);
        static int remaining=3;
        if(remaining-->0)if(auto f=fopen("sfm-movie.log","a")){
            fprintf(f,"Shadow slope %g depth %g filter %g\n",state.m_flShadowSlopeScaleDepthBias,state.m_flShadowDepthBias,state.m_flShadowFilterSize);
            fclose(f);
        }
        state.m_flShadowSlopeScaleDepthBias=CommandLine()->ParmValue("-sfm_light_slope",state.m_flShadowSlopeScaleDepthBias);
        state.m_flShadowDepthBias=CommandLine()->ParmValue("-sfm_light_depth",state.m_flShadowDepthBias);
        // SFM fields left untouched by the Portal 2 constructor.
        state.m_bSFMUnknownFlag2 = false;
        state.m_bProjectOnDynamicModels = true;
        if(CommandLine()->FindParm("-sfm_test_unshadowed"))state.m_bEnableShadows=false;
        if (!state.m_pSpotlightTexture || state.m_pSpotlightTexture->IsError()) return "gobo texture unavailable";
        // The retail slider includes zero, but perspective projection
        // needs a positive near plane. Keep the authored log unchanged.
        if (state.m_NearZ == 0.f) state.m_NearZ = .1f;
        const bool valid=state.m_vecLightOrigin.IsValid() && state.m_quatOrientation.IsValid()
            && state.m_NearZ > 0 && state.m_FarZ > state.m_NearZ && std::isfinite(state.m_FarZ)
            && state.m_fHorizontalFOVDegrees > 0 && state.m_fHorizontalFOVDegrees < 180
            && state.m_fVerticalFOVDegrees > 0 && state.m_fVerticalFOVDegrees < 180;
        return valid?nullptr:"invalid light pose or projection";
    }
}

void ClearMovieLights(IClientTools *tools) {
    if (tools && tools == owner) Trim(tools, 0);
}

bool ApplyMovieLights(IClientTools *tools,const SfmMovieFrame &frame,bool exporting,
                      int sampleIndex,int totalSamples,float jitterX,float jitterY,const MovieLightOverride *overrideLight) {
    if (sampleIndex<0 || sampleIndex>=totalSamples) return false;
    if (!tools || (owner && owner != tools)) return false;
    if (frame.lightCount < 0 || (frame.lightCount && !frame.lights)) {
        ClearMovieLights(tools);
        return false;
    }
    const size_t count = CommandLine()->FindParm("-sfm_test_ambient")?0:static_cast<size_t>(frame.lightCount);
    Trim(tools, count);
    handles.reserve(count);
    const float time=DmeTime_t(frame.globalTicks).GetSeconds();
    size_t i=0;
    for (size_t source=0; source<count; ++source) {
        auto light=frame.lights[source];
        FlashlightState_t state{};
        auto warn=[&](const char *reason,const char *outcome){
            const int shot=frame.shot?int(frame.shot->GetHandle()):-1;
            const char *gobo=light?light->GetFlashlightTexture():nullptr;
            if(MovieAssetWarnings().first(shot,light?int(light->GetHandle()):-1,reason,gobo?gobo:""))
                MovieWarning("[SFM light] '%s', shot '%s', frame %d, gobo '%s', near %g, far %g, FOV %g x %g: %s; %s",
                    light?light->GetName():"",frame.shot?frame.shot->GetName():"",frame.frame,gobo?gobo:"",
                    state.m_NearZ,state.m_FarZ,state.m_fHorizontalFOVDegrees,state.m_fVerticalFOVDegrees,reason,outcome);
        };
        // A missing gobo or crossed near/far curves must not stop the
        // editor on this frame. Repack the valid lights in scene order.
        if(const char *reason=ReadLight(light,state)){warn(reason,"light skipped");continue;}
        Vector overrideOrigin;
        const Vector *origin=nullptr;
        if (overrideLight && int(light->GetHandle())==overrideLight->handle) {
            const auto &o=*overrideLight;
            const float vertical=state.m_fVerticalFOVDegrees+o.fovDelta;
            if (std::isfinite(o.x) && std::isfinite(o.y) && std::isfinite(o.z) &&
                std::isfinite(o.pitch) && std::isfinite(o.yaw) && std::isfinite(o.roll) &&
                std::isfinite(o.fov) && o.fov>0 && o.fov<180 &&
                std::isfinite(vertical) && vertical>0 && vertical<180) {
                overrideOrigin=Vector(o.x,o.y,o.z);
                origin=&overrideOrigin;
                state.m_vecLightOrigin=overrideOrigin;
                AngleQuaternion(QAngle(o.pitch,o.yaw,o.roll),state.m_quatOrientation);
                state.m_fHorizontalFOVDegrees=o.fov;
                state.m_fVerticalFOVDegrees=vertical;
            }
        }
        SampleLight(light,state,time,sampleIndex,totalSamples,
                    unsigned(source),unsigned(count),jitterX,jitterY,origin);
        if (!state.m_vecLightOrigin.IsValid()){warn("invalid sampled origin","light skipped");continue;}
        // The native client draws debug lines into the scene itself.
        // Mask the guide on every output sample without changing the DMX.
        if (exporting) state.m_bDrawShadowFrustum=false;
        if (i == handles.size()) {
            // CClientShadowMgr::CreateFlashlight sets the initial state and
            // calls UpdateProjectedTexture on the newly allocated handle.
            auto handle = tools->CreateFlashlight(state);
            if (handle == CLIENTSHADOW_INVALID_HANDLE) {
                warn("client could not allocate a flashlight handle","light setup failed");
                ClearMovieLights(tools);
                return false;
            }
            owner = tools;
            handles.push_back(handle);
        } else {
            tools->UpdateFlashlightState(handles[i], state);
            tools->UpdateProjectedTexture(handles[i], true);
        }
        ++i;
    }
    Trim(tools,i);
    return true;
}

#include "istudiorender.h"
#include <cstdio>

void TraceMovieLightReceiver(IShadowMgr *shadows, IClientRenderable *renderable, const char *modelName) {
    static int traced = 0;
    if (!renderable || traced >= 64) return;
    FILE *log = fopen("sfm-movie.log","a");
    if (!log) return;
    ++traced;
    auto instance = renderable->GetModelInstance();
    ShadowHandle_t ids[MAX_FLASHLIGHTS_PER_INSTANCE_DRAW_CALL]{};
    uint32 mask = 0;
    const int count = (shadows && instance != MODEL_INSTANCE_INVALID)
        ? shadows->SetupFlashlightRenderInstanceInfo(ids,&mask,sizeof(mask),1,&instance) : 0;
    Vector lo,hi;
    renderable->GetRenderBoundsWorldspace(lo,hi);
    const Vector center = (lo+hi)*0.5f;
    fprintf(log,"Receiver %s instance=%u center=%.3f,%.3f,%.3f registered=%zu singlepass=%d uses=%d mask=%08x\n",
        modelName?modelName:"?", unsigned(instance), center.x,center.y,center.z,handles.size(),
        shadows?int(shadows->SinglePassFlashlightModeEnabled()):-1,count,unsigned(mask));
    for (int i=0;i<count && i<MAX_FLASHLIGHTS_PER_INSTANCE_DRAW_CALL;++i) {
        FlashlightInstance_t data{};
        shadows->GetFlashlightRenderInfo(&data,1,&ids[i]);
        const auto &s = data.m_FlashlightState;
        const auto &m = data.m_WorldToTexture;
        auto project = [&](int r) { return m[r][0]*center.x+m[r][1]*center.y+m[r][2]*center.z+m[r][3]; };
        float w=project(3);
        float iw=w?1.f/w:0.f;
        fprintf(log,"Light %u pos=%.2f,%.2f,%.2f rgb=%.3g,%.3g,%.3g scale=%.3g attenuation=%.3g,%.3g,%.3g shadow=%d depth=%p cookie=%p centerUVZ=%.3f,%.3f,%.3f w=%.3f\n",
            unsigned(ids[i]),s.m_vecLightOrigin.x,s.m_vecLightOrigin.y,s.m_vecLightOrigin.z,
            s.m_Color[0],s.m_Color[1],s.m_Color[2],s.m_fBrightnessScale,
            s.m_fConstantAtten,s.m_fLinearAtten,s.m_fQuadraticAtten,int(s.m_bEnableShadows),
            static_cast<void*>(data.m_pFlashlightDepthTexture),static_cast<void*>(s.m_pSpotlightTexture),
            project(0)*iw,project(1)*iw,project(2)*iw,w);
        auto *depth = data.m_pFlashlightDepthTexture;
        fprintf(log,"Shadow %u actual=%dx%d declared=%g format=%d near=%g far=%g slope=%g bias=%.9g size=%g atten=%g jitter=%g\n",
            unsigned(ids[i]),depth?depth->GetActualWidth():0,depth?depth->GetActualHeight():0,
            s.m_flShadowMapResolution,depth?int(depth->GetImageFormat()):-1,s.m_NearZ,s.m_FarZ,
            s.m_flShadowSlopeScaleDepthBias,s.m_flShadowDepthBias,s.m_flShadowFilterSize,
            s.m_flShadowAtten,s.m_flShadowJitterSeed);
    }
    fclose(log);
}
