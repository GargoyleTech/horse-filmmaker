#include "wic_image.h"
#include "core_util.h"
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <optional>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

namespace sfm_core {

bool encodeWicImageW(const wchar_t *nativePath, const unsigned char *pixels,
                     int w, int h, int dpi, bool png,
                     unsigned int stride, bool isMainThread) {
    using Microsoft::WRL::ComPtr;
    struct Apartment {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        ComPtr<IWICImagingFactory> factory;
        ~Apartment() {
            factory.Reset();
            if (SUCCEEDED(hr)) CoUninitialize();
        }
    };
    // WIC encoders are single-use. Cache their factory only on worker threads,
    // which exit before DLL teardown. Balance GUI/main-thread calls in scope.
    std::optional<Apartment> local;
    auto context = [&]() -> Apartment & {
        if (isMainThread) return local.emplace();
        static thread_local Apartment worker;
        return worker;
    };
    auto &com = context();
    if (FAILED(com.hr) && com.hr != RPC_E_CHANGED_MODE) return false;
    auto &factory = com.factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IPropertyBag2> props;
    if ((!factory && FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                             IID_PPV_ARGS(factory.GetAddressOf())))) ||
        FAILED(factory->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromFilename(nativePath, GENERIC_WRITE)) ||
        FAILED(factory->CreateEncoder(png ? GUID_ContainerFormatPng : GUID_ContainerFormatJpeg, nullptr, &encoder)) ||
        FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) ||
        FAILED(encoder->CreateNewFrame(&frame, &props))) {
        return false;
    }
    wchar_t quality[] = L"ImageQuality";
    PROPBAG2 opt{};
    opt.pstrName = quality;
    VARIANT val{};
    val.vt = VT_R4;
    val.fltVal = dpi > 0 ? 1.f : .95f;
    WICPixelFormatGUID fmt = GUID_WICPixelFormat24bppBGR;
    if ((!png && (!props || FAILED(props->Write(1, &opt, &val)))) ||
        FAILED(frame->Initialize(props.Get())) ||
        FAILED(frame->SetSize(w, h)) ||
        (dpi > 0 && FAILED(frame->SetResolution(dpi, dpi))) ||
        FAILED(frame->SetPixelFormat(&fmt)) ||
        fmt != GUID_WICPixelFormat24bppBGR) {
        return false;
    }
    if (!stride) stride = UINT(w) * 3;
    for (int y = 0; y < h; y += 64) {
        const UINT rows = UINT(std::min(64, h - y));
        if (FAILED(frame->WritePixels(rows, stride, stride * rows,
                                      const_cast<BYTE *>(pixels + size_t(y) * stride)))) {
            return false;
        }
    }
    return SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

bool encodeWicImageUtf8(const char *utf8Path, const unsigned char *pixels,
                        int w, int h, int dpi, bool png,
                        unsigned int stride, bool isMainThread) {
    const std::wstring native = toNativePath(utf8Path ? utf8Path : "");
    return encodeWicImageW(native.c_str(), pixels, w, h, dpi, png, stride, isMainThread);
}

} // namespace sfm_core
