// Portable compressor for the three formats used by bitmap/colorconversion.cpp.
// These 4x4 encoders target the legacy texture formats, not identical endpoint
// selection to ATI's Win32 compression library.
#include <cstdint>
#include <algorithm>
#include <cstring>
typedef int BOOL;
typedef unsigned int uint32;
#include "ATI_Compress.h"

using Byte = unsigned char;

ATI_TC_DWORD ATI_TC_API ATI_TC_CalculateBufferSize(const ATI_TC_Texture *t)
{
    if (!t || t->dwSize != sizeof(*t) || !t->dwWidth || !t->dwHeight) return 0;
    uint64_t w=t->dwWidth, h=t->dwHeight, pitch;
    switch(t->format) {
    case ATI_TC_FORMAT_ARGB_8888:
        pitch=t->dwPitch ? t->dwPitch : w*4;
        if(pitch<w*4) return 0;
        break;
    case ATI_TC_FORMAT_ATI1N:
    case ATI_TC_FORMAT_ATI2N:
    case ATI_TC_FORMAT_ATI2N_DXT5:
        pitch=((w+3)/4)*(t->format==ATI_TC_FORMAT_ATI1N ? 8 : 16);
        h=(h+3)/4;
        break;
    default: return 0;
    }
    return pitch>UINT32_MAX/h ? 0 : static_cast<ATI_TC_DWORD>(pitch*h);
}

static uint64_t nearest(const Byte *pixels,const int *levels,int bits)
{
    uint64_t mask=0;
    for(int i=0;i<16;i++) {
        int best=256, choice=0;
        for(int j=0;j<(1<<bits);j++) {
            int delta=std::abs(levels[j]-pixels[i]);
            if(delta<best) { best=delta; choice=j; }
        }
        mask |= uint64_t(choice)<<(bits*i);
    }
    return mask;
}

static void bc4(const Byte *pixels,Byte *dest)
{
    auto ends=std::minmax_element(pixels,pixels+16);
    int hi=*ends.second,lo=*ends.first;
    int levels[8]={hi,lo};
    for(int n=1;n<7;n++) levels[n+1]=((7-n)*hi+n*lo)/7;
    uint64_t block=hi|(lo<<8)|(nearest(pixels,levels,3)<<16);
    std::memcpy(dest,&block,8);
}

static void green565(const Byte *pixels,Byte *dest)
{
    auto ends=std::minmax_element(pixels,pixels+16);
    int hi=(*ends.second*63+127)/255, lo=(*ends.first*63+127)/255;
    int a=(hi<<2)|(hi>>4), b=(lo<<2)|(lo>>4);
    int levels[4]={a,b,(2*a+b)/3,(a+2*b)/3};
    uint64_t block=(hi<<5)|(lo<<21)|(nearest(pixels,levels,2)<<32);
    std::memcpy(dest,&block,8);
}

ATI_TC_ERROR ATI_TC_API ATI_TC_ConvertTexture(const ATI_TC_Texture *src,ATI_TC_Texture *dst,
    const ATI_TC_CompressOptions *,ATI_TC_Feedback_Proc callback,uint32 *u1,uint32 *u2)
{
    if(!src || !src->pData) return ATI_TC_ERR_INVALID_SOURCE_TEXTURE;
    if(!dst || !dst->pData) return ATI_TC_ERR_INVALID_DEST_TEXTURE;
    if(src->format!=ATI_TC_FORMAT_ARGB_8888) return ATI_TC_ERR_UNSUPPORTED_SOURCE_FORMAT;
    if(dst->format!=ATI_TC_FORMAT_ATI1N && dst->format!=ATI_TC_FORMAT_ATI2N &&
       dst->format!=ATI_TC_FORMAT_ATI2N_DXT5) return ATI_TC_ERR_UNSUPPORTED_DEST_FORMAT;
    if(src->dwWidth!=dst->dwWidth || src->dwHeight!=dst->dwHeight) return ATI_TC_ERR_SIZE_MISMATCH;
    const auto needSrc=ATI_TC_CalculateBufferSize(src),needDst=ATI_TC_CalculateBufferSize(dst);
    if(!needSrc || src->dwDataSize<needSrc) return ATI_TC_ERR_INVALID_SOURCE_TEXTURE;
    if(!needDst || dst->dwDataSize<needDst) return ATI_TC_ERR_INVALID_DEST_TEXTURE;
    const unsigned w=src->dwWidth,h=src->dwHeight,pitch=src->dwPitch ? src->dwPitch : w*4;
    Byte *p=dst->pData;
    for(unsigned y=0;y<h;y+=4) {
        for(unsigned x=0;x<w;x+=4) {
            Byte red[16],green[16];
            for(unsigned n=0;n<16;n++) {
                const Byte *in=src->pData+std::min(y+n/4,h-1)*pitch+std::min(x+n%4,w-1)*4;
                // ATI reads packed ARGB as a little-endian DWORD.
                red[n]=in[2];
                green[n]=in[1];
            }
            if(dst->format==ATI_TC_FORMAT_ATI2N) {
                // The legacy ATI2N layout is YX. ATI2N_XY is a separate format.
                bc4(green,p); bc4(red,p+8); p+=16;
            } else {
                bc4(red,p); p+=8;
                if(dst->format==ATI_TC_FORMAT_ATI2N_DXT5) { green565(green,p); p+=8; }
            }
        }
        if(callback && callback(100.f*std::min(y+4,h)/h,u1,u2)) return ATI_TC_ABORTED;
    }
    return ATI_TC_OK;
}
