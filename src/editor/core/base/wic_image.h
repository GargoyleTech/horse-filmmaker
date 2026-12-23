#pragma once

namespace sfm_core {

// Encode packed 24bpp BGR pixels to PNG or JPEG using Windows Imaging Component.
bool encodeWicImageW(const wchar_t *nativePath, const unsigned char *pixels,
                     int w, int h, int dpi, bool png,
                     unsigned int stride = 0, bool isMainThread = true);

bool encodeWicImageUtf8(const char *utf8Path, const unsigned char *pixels,
                        int w, int h, int dpi, bool png,
                        unsigned int stride = 0, bool isMainThread = true);

} // namespace sfm_core
