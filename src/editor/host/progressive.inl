// The projection and sample schedule follow CMovieDoc::ComputeSampleCounts,
// SetupDOFMatrixSkewView and the shutter sequence in document/moviedoc.cpp.
#include "sfm_poisson.h"

static CDmElement *ProgressiveSettings(CDmElement *root){
    auto render=RenderSettings(root);
    return render?render->GetValueElement<CDmElement>("ProgressiveRefinement"):nullptr;
}
struct FrameSampling {
    int total=0,index=0,steps=1;
    int width=0,height=0;
    double shutter=0;
    float bloom=0,bloomWidth=0;
    bool dof=false,aa=false,rendering=false;
    std::vector<uint32_t> sum;
    void reset(){
        index=total=0;steps=1;shutter=0;
        dof=aa=rendering=false;
    }
    bool active()const{return total>1 && index<total;}
    void begin(const SfmMovieFrame &center){
        reset();total=1;
        auto camera=center.camera;
        // Bloom is applied to the accumulated image, using the center of the shutter.
        if(camera){bloom=camera->GetBloomScale();bloomWidth=camera->GetBloomWidth();}
        auto settings=ProgressiveSettings(center.root);
        if(!camera || !settings || !settings->GetValue<bool>("on"))return;
        dof=settings->GetValue<bool>("useDepthOfField");
        aa=settings->GetValue<bool>("useAntialiasing");
        if(aa)total=SFM_SUBPIXELS;
        if(dof){
            int q=settings->GetValue<bool>("overrideDepthOfFieldQuality")?
                settings->GetValue<int>("overrideDepthOfFieldQualityValue"):camera->GetDepthOfFieldQuality();
            int n=s_DoFQualityToSamples[q<0?0:q>SFM_MAX_DOF_QUALITY?SFM_MAX_DOF_QUALITY:q];
            if(n>total)total=n;
        }
        if(settings->GetValue<bool>("useMotionBlur")){
            int q=settings->GetValue<bool>("overrideMotionBlurQuality")?
                settings->GetValue<int>("overrideMotionBlurQualityValue"):camera->GetMotionBlurQuality();
            shutter=settings->GetValue<bool>("overrideShutterSpeed")?
                (settings->HasAttribute("overrideShutterSpeedValue",AT_TIME)?
                    settings->GetValue<DmeTime_t>("overrideShutterSpeedValue").GetTenthsOfMS():
                    settings->GetValue<float>("overrideShutterSpeedValue")*10000.):camera->GetShutterSpeed().GetTenthsOfMS();
            if(shutter>0 && shutter<=1000000){
                steps=8<<(q<0?0:q>5?5:q);
                if(steps>total)total=steps;
            }else shutter=0;
        }
    }
    static constexpr int SFM_SUBPIXELS=4;
    int offsetForStep(int step)const{
        return int(std::llround(shutter*(step+.5-steps*.5)/steps));
    }
    int offset()const{
        int step=index/(total/steps);
        return offsetForStep(step);
    }
    Vector2D jitter(int i)const{
        i%=total;
        switch(total){
        case 4:return g_vJitterTable4[i];
        case 8:return g_vJitterTable8[i];
        case 16:return g_vJitterTable16[i];
        case 32:return g_vJitterTable32[i];
        case 64:return g_vJitterTable64[i];
        case 128:return g_vJitterTable128[i];
        case 256:return g_vJitterTable256[i];
        case 512:return g_vJitterTable512[i];
        default:return g_vJitterTable1024[i];
        }
    }
    void skew(CViewSetup &view,const matrix3x4_t &world,CDmeCamera *camera,float tanHalfFOV)const{
        if(!dof && !aa)return;
        Vector2D shift(0,0);
        if(dof){
            Vector left,up;MatrixGetColumn(world,1,left);MatrixGetColumn(world,2,up);
            VectorNormalize(left);VectorNormalize(up);
            shift=jitter(index)*(camera->GetAperture()*.0008f);
            float plane=tanHalfFOV*camera->GetFocalDistance()*2;
            view.origin+=left*(shift.x*plane)-up*(shift.y*plane/view.m_flAspectRatio);
        }
        if(aa){
            auto j=jitter(index+7);
            shift.x+=j.x*.6f/view.width;shift.y+=j.y*.6f/view.height;
        }
        view.m_bOffCenter=true;
        view.m_flOffCenterBottom=shift.y;view.m_flOffCenterTop=1+shift.y;
        view.m_flOffCenterLeft=shift.x;view.m_flOffCenterRight=1+shift.x;
    }
    bool combine(std::vector<unsigned char> &pixels,int w,int h){
        if(!index){sum.assign(pixels.size(),0);width=w;height=h;}
        if(w!=width || h!=height)return false;
        // Keep the fractional linear contributions through the sRGB transfer.
        static std::vector<unsigned char> display;
        if(display.empty()){
            display.resize(65536);
            for(int i=0;i<=65535;++i){
                float x=i/65535.f;
                float y=x<=.0031308f?12.92f*x:1.055f*powf(x,1.f/2.4f)-.055f;
                display[i]=static_cast<unsigned char>(y*255+.5f);
            }
        }
        unsigned n=index+1;
        for(size_t i=0;i<pixels.size();++i){
            sum[i]+=pixels[i];pixels[i]=display[(sum[i]*257+n/2)/n];
        }
        return true;
    }
};
static FrameSampling refinement;
