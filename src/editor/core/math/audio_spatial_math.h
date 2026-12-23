#pragma once
#include <algorithm>
#include <cmath>

// Source's sound_shared.cpp and snd_dev_common.cpp calculations. These
// functions describe dry stereo gain only. Occlusion, DSP, sound mixer
// groups and listener timing are handled elsewhere.
namespace AudioSpatial {
struct FalloffSettings {
    float referenceDistance=36.f,referenceDb=60.f,foliageDbLoss=4.f;
    float gain=1.f,gainMax=1.f,gainMin=.01f;
};
inline float distanceGain(int level,float distance,const FalloffSettings &s=FalloffSettings()){
    if(level<=0)return s.gain;
    if(!(distance>=0.f) || !(s.referenceDistance>0.f) || !std::isfinite(distance))return 0.f;
    float distMult=std::pow(10.f,(s.referenceDb-float(level))/20.f)/s.referenceDistance;
    if(!(distMult>0.f) || !std::isfinite(distMult))return 0.f;
    float extra=std::pow(10.f,s.foliageDbLoss*(distance/1200.f)/20.f);
    float relative=distance*distMult*extra;
    float gain=s.gain*(relative>.1f?1.f/relative:10.f);
    if(gain>.5f){
        // The engine converts its multiplier back to an integer sound level.
        int recovered=int(20.f*std::log10(std::pow(10.f,s.referenceDb/20.f)/(distMult*s.referenceDistance)));
        float power=recovered>90?2.5f+(float(recovered)-90.f)*(.8f-2.5f)/50.f:2.5f;
        float crossover=-1.f/(std::pow(.5f,power)*(.5f-1.f));
        gain=(1.f-1.f/(crossover*std::pow(gain,power)))*s.gainMax;
    }
    if(gain<s.gainMin){
        gain=s.gainMin*(2.f-relative*s.gainMin);
        if(gain<=0.f)gain=.001f;
    }
    return std::isfinite(gain)?gain:0.f;
}
struct Stereo {float left=1.f,right=1.f;};
inline float speaker(float yaw,float pitch,float mono,float angle,bool headphones,bool front){
    float difference=std::fabs(yaw-angle);
    if(difference>180.f)difference=360.f-difference;
    float tilt=pitch;
    if(tilt<0.f)tilt+=360.f;
    if(tilt>180.f)tilt=360.f-tilt;
    if(tilt>90.f)tilt=180.f-tilt;
    if(tilt>45.f)mono=std::clamp(mono+(tilt-45.f)/45.f,0.f,1.f);
    float span=headphones?180.f:90.f;
    float scale=difference<span?1.f-std::pow(difference/span,1.5f):0.f;
    float target=(headphones || front)?.9f:0.f;
    return scale+(target-scale)*mono;
}
// yaw is measured from the listener's right direction, in degrees.
inline Stereo stereo(float yaw,float pitch,float mono,bool headphones){
    if(!std::isfinite(yaw) || !std::isfinite(pitch) || !std::isfinite(mono))return {};
    yaw=std::fmod(yaw,360.f);if(yaw<0.f)yaw+=360.f;
    mono=std::clamp(mono,0.f,1.f);
    if(headphones)return {speaker(yaw,pitch,mono,180.f,true,true),speaker(yaw,pitch,mono,0.f,true,true)};
    float right=speaker(yaw,pitch,mono,45.f,false,true)+.75f*speaker(yaw,pitch,mono,315.f,false,false);
    float left=speaker(yaw,pitch,mono,135.f,false,true)+.75f*speaker(yaw,pitch,mono,225.f,false,false);
    return {std::clamp(left,0.f,1.f),std::clamp(right,0.f,1.f)};
}
}
