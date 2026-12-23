// Thin Qt wrapper over sfm_core::encodeWicImageW (pure Win32 WIC in sfm_editor_core).
#include "base/wic_image.h"
static bool encodeWicImage(const QString &path,const unsigned char *pixels,int w,int h,int dpi,bool png,UINT stride=0){
    const QString nativePath=QDir::toNativeSeparators(path);
    const bool isMain=qApp && QThread::currentThread()==qApp->thread();
    return sfm_core::encodeWicImageW(reinterpret_cast<const wchar_t*>(nativePath.utf16()),
                                     pixels,w,h,dpi,png,stride,isMain);
}
