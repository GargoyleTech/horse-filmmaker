// DDS bridge for SFM's two S3TCencode callers. Retail NVTC is Win32 only.
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "nvtc.h"
namespace {
#define STB_DXT_IMPLEMENTATION
#include "stb_dxt.h"
using Pixel = uint8_t[4];

// BC1 punch-through mode uses a three-colour palette, with index 3 transparent.
void encodeCutout(uint8_t *out, const Pixel *pixels, const float *weight) {
    int first=0,last=0;
    float best=-1;
    auto distance=[&](const uint8_t *a, const uint8_t *b) {
        float d=0;
        for(int c=0;c<3;++c) {
            const int diff=a[c]-b[c];
            d+=(weight ? weight[c] : 1.f)*diff*diff;
        }
        return d;
    };
    for(int i=0;i<16;++i) if(pixels[i][3]>=128) {
        for(int j=i;j<16;++j) if(pixels[j][3]>=128) {
            const float d=distance(pixels[i],pixels[j]);
            if(d>best) { best=d; first=i; last=j; }
        }
    }
    auto pack=[](const uint8_t *p) {
        return uint16_t(((p[0]*31+127)/255<<11)|((p[1]*63+127)/255<<5)|((p[2]*31+127)/255));
    };
    uint16_t ends[2]={pack(pixels[first]),pack(pixels[last])};
    if(ends[0]>ends[1]) std::swap(ends[0],ends[1]);
    Pixel palette[3]={};
    for(int k=0;k<2;k++) {
        palette[k][0]=((ends[k]>>11)*255+15)/31;
        palette[k][1]=(((ends[k]>>5)&63)*255+31)/63;
        palette[k][2]=((ends[k]&31)*255+15)/31;
    }
    for(int c=0;c<3;c++) palette[2][c]=(palette[0][c]+palette[1][c])/2;
    uint32_t indices=0;
    for(int i=0;i<16;++i) {
        unsigned idx=3;
        float minError=1.e30f;
        if(pixels[i][3]>=128) for(int k=0;k<3;k++) {
            const float d=distance(pixels[i],palette[k]);
            if(d<minError) { idx=k; minError=d; }
        }
        indices|=idx<<(2*i);
    }
    std::memcpy(out,ends,4);
    std::memcpy(out+4,&indices,4);
}
}

void S3TCencode(DDSURFACEDESC *src, PALETTEENTRY *, DDSURFACEDESC *dst,
                void *buffer, unsigned int flags, float *weight) {
    if(!src || !dst || !src->lpSurface || !buffer || !src->dwWidth || !src->dwHeight) return;
    const auto &fmt=src->ddpfPixelFormat;
    const DWORD stride=fmt.dwRGBBitCount/8;
    if(stride!=3 && stride!=4) return;
    const DWORD width=src->dwWidth,height=src->dwHeight;
    const size_t pitch=src->lPitch>0 ? size_t(src->lPitch) : size_t(width)*stride;
    const bool bgr=fmt.dwRBitMask==0xff0000;
    const bool alpha=stride==4 && (fmt.dwFlags&DDPF_ALPHAPIXELS)!=0;
    const auto mode=flags&_S3TC_ENCODE_ALPHA_MASK;
    const bool dxt3=mode==S3TC_ENCODE_ALPHA_EXPLICIT;
    const bool dxt5=mode==S3TC_ENCODE_ALPHA_INTERPOLATED;
    const bool cutout=(flags&_S3TC_ENCODE_RGB_MASK)==S3TC_ENCODE_RGB_ALPHA_COMPARE;
    // Guard the old stb_dxt version's lazy LUT generation across render threads.
    static const bool ready=[]() {
        uint8_t tmp[8]={},zero[64]={};
        stb_compress_dxt_block(tmp,zero,0,STB_DXT_NORMAL);
        return true;
    }();
    (void)ready;
    auto *out=static_cast<uint8_t *>(buffer);
    for(DWORD y=0;y<height;y+=4) for(DWORD x=0;x<width;x+=4) {
        Pixel rgba[16];
        bool transparent=false;
        for(DWORD n=0;n<16;n++) {
            const auto *in=static_cast<const uint8_t*>(src->lpSurface)
                + std::min(height-1,y+n/4)*pitch + std::min(width-1,x+n%4)*stride;
            rgba[n][0]=in[bgr?2:0]; rgba[n][1]=in[1];
            rgba[n][2]=in[bgr?0:2]; rgba[n][3]=alpha ? in[3] : 255;
            transparent|=rgba[n][3]<128;
        }
        if(dxt3) {
            uint64_t alphaBits=0;
            for(int n=0;n<16;n++) alphaBits|=uint64_t((rgba[n][3]*15+127)/255)<<(4*n);
            std::memcpy(out,&alphaBits,8);
            out+=8;
        }
        if(cutout && transparent && !mode) encodeCutout(out,rgba,weight);
        else stb_compress_dxt_block(out,rgba[0],dxt5,STB_DXT_HIGHQUAL);
        out+=dxt5 ? 16 : 8;
    }
    *dst={};
    dst->dwSize=sizeof(*dst);
    dst->dwWidth=width; dst->dwHeight=height; dst->lpSurface=buffer;
    dst->dwFlags=DDSD_WIDTH|DDSD_HEIGHT|DDSD_PIXELFORMAT|DDSD_LPSURFACE|DDSD_LINEARSIZE;
    dst->dwLinearSize=DWORD(out-static_cast<uint8_t*>(buffer));
    dst->ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);
    dst->ddpfPixelFormat.dwFlags=DDPF_FOURCC;
    dst->ddpfPixelFormat.dwFourCC=MAKEFOURCC('D','X','T',dxt5 ? '5' : dxt3 ? '3' : '1');
}
