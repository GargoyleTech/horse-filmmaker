#pragma once

// Additional planes cross the engine / Qt boundary as one borrowed span.
// Each layer is packed, interleaved and top down. Beauty and Depth.Z keep
// their existing buffers so an ordinary EXR costs no additional copies.
namespace Exr {
    enum Pass { Linear, PreBloom, Bloom, AO, Normal, LinearDepth, Overlay, Albedo, Count };
    struct Layer { const char *key,*name,*channels; };
    static constexpr Layer layers[Count]={
        {"linear","Linear","RGB"},
        {"prebloom","PreBloom","RGB"},
        {"bloom","Bloom","RGB"},
        {"ao","AO","Y"},
        {"normal","Normal","XYZ"},
        {"linear-depth","LinearDepth","Z"},
        {"overlay","Overlay","RGBA"},
        {"albedo","Albedo","RGB"}
    };
    constexpr unsigned bit(int i){return 1u<<i;}
    constexpr unsigned all=bit(Count)-1;
    constexpr unsigned geometry=bit(AO)|bit(Normal)|bit(LinearDepth)|bit(Albedo);
    inline int components(int i){
        int n=0;
        while(layers[i].channels[n])++n;
        return n;
    }
    inline int channels(unsigned mask,int stop=Count){
        int n=0;
        for(int i=0;i<stop;++i)if(mask&bit(i))n+=components(i);
        return n;
    }
}
