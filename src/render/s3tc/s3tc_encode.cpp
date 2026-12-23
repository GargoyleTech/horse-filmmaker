#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>

#include "nvtc.h"

#define stb_compress_dxt_block sfm_s3tc_compress_dxt_block
#define STB_DXT_IMPLEMENTATION
#include "bitmap/stb_dxt.h"

namespace {
struct Pixel { unsigned char r, g, b, a; };
static_assert(sizeof(Pixel) == 4);

unsigned component(std::uint32_t value, std::uint32_t mask, unsigned fallback)
{
    if (!mask) return fallback;
    unsigned shift = 0;
    while (((mask >> shift) & 1u) == 0) ++shift;
    const unsigned maximum = mask >> shift;
    return (((value & mask) >> shift) * 255u + maximum / 2) / maximum;
}

std::uint16_t pack565(const Pixel& p)
{
    return static_cast<std::uint16_t>(((p.r * 31u + 127) / 255u << 11) |
        ((p.g * 63u + 127) / 255u << 5) | ((p.b * 31u + 127) / 255u));
}

Pixel unpack565(std::uint16_t value)
{
    const unsigned r = value >> 11;
    const unsigned g = (value >> 5) & 63;
    const unsigned b = value & 31;
    return {static_cast<unsigned char>((r << 3) | (r >> 2)),
            static_cast<unsigned char>((g << 2) | (g >> 4)),
            static_cast<unsigned char>((b << 3) | (b >> 2)), 255};
}

void put16(unsigned char* output, unsigned value)
{
    output[0] = static_cast<unsigned char>(value);
    output[1] = static_cast<unsigned char>(value >> 8);
}

void colorBlock(const Pixel pixels[16], bool transparent, const float weights[3], unsigned char* output)
{
    std::uint16_t candidates[18]{};
    int count = 0;
    for (int i = 0; i < 16; ++i) {
        if (!transparent || pixels[i].a >= 128) candidates[count++] = pack565(pixels[i]);
    }
    if (!count) {
        std::memset(output, 0, 4);
        std::memset(output + 4, 0xff, 4);
        return;
    }
    if (count == 1) candidates[count++] = candidates[0];

    double bestError = std::numeric_limits<double>::infinity();
    std::uint16_t best0 = 0, best1 = 0;
    std::uint32_t bestIndices = 0;
    for (int a = 0; a < count; ++a) for (int b = 0; b < count; ++b) {
        unsigned c0 = candidates[a], c1 = candidates[b];
        if (transparent) {
            if (c0 > c1) std::swap(c0, c1);
        } else {
            if (c0 < c1) std::swap(c0, c1);
            if (c0 == c1) {
                if (c0 < 65535) ++c0;
                else --c1;
            }
        }
        Pixel palette[4] = {unpack565(static_cast<std::uint16_t>(c0)),
                            unpack565(static_cast<std::uint16_t>(c1)), {}, {}};
        const auto blend = [transparent](unsigned a, unsigned b) {
            return static_cast<unsigned char>(transparent ? (a + b) / 2 : (2 * a + b) / 3);
        };
        palette[2] = {blend(palette[0].r, palette[1].r), blend(palette[0].g, palette[1].g),
                      blend(palette[0].b, palette[1].b), 255};
        palette[3] = {static_cast<unsigned char>((palette[0].r + 2 * palette[1].r) / 3),
                      static_cast<unsigned char>((palette[0].g + 2 * palette[1].g) / 3),
                      static_cast<unsigned char>((palette[0].b + 2 * palette[1].b) / 3), 255};
        double error = 0;
        std::uint32_t indices = 0;
        for (int i = 0; i < 16; ++i) {
            unsigned selected = 3;
            double smallest = std::numeric_limits<double>::infinity();
            if (!transparent || pixels[i].a >= 128) {
                for (unsigned j = 0; j < (transparent ? 3u : 4u); ++j) {
                    const int dr = int(pixels[i].r) - palette[j].r;
                    const int dg = int(pixels[i].g) - palette[j].g;
                    const int db = int(pixels[i].b) - palette[j].b;
                    const double value = weights[0] * dr * dr + weights[1] * dg * dg + weights[2] * db * db;
                    if (value < smallest) { smallest = value; selected = j; }
                }
                error += smallest;
            }
            indices |= selected << (2 * i);
        }
        if (error < bestError) {
            bestError = error;
            best0 = static_cast<std::uint16_t>(c0);
            best1 = static_cast<std::uint16_t>(c1);
            bestIndices = indices;
        }
    }
    put16(output, best0);
    put16(output + 2, best1);
    for (int i = 0; i < 4; ++i) output[4 + i] = static_cast<unsigned char>(bestIndices >> (8 * i));
}
}

void S3TCencode(DDSURFACEDESC* source, PALETTEENTRY* palette, DDSURFACEDESC* destination,
                void* destinationBuffer, unsigned encodeType, float* suppliedWeights)
{
    const unsigned rgbMode = encodeType & _S3TC_ENCODE_RGB_MASK;
    const unsigned alphaMode = encodeType & _S3TC_ENCODE_ALPHA_MASK;
    if (!source || !destination || !destinationBuffer || !source->lpSurface || palette ||
        (encodeType & ~(_S3TC_ENCODE_RGB_MASK | _S3TC_ENCODE_ALPHA_MASK)) != 0 ||
        (rgbMode != S3TC_ENCODE_RGB_FULL && rgbMode != S3TC_ENCODE_RGB_ALPHA_COMPARE) ||
        (alphaMode != S3TC_ENCODE_ALPHA_NONE && alphaMode != S3TC_ENCODE_ALPHA_EXPLICIT &&
         alphaMode != S3TC_ENCODE_ALPHA_INTERPOLATED) ||
        (rgbMode == S3TC_ENCODE_RGB_ALPHA_COMPARE && alphaMode != S3TC_ENCODE_ALPHA_NONE) ||
        !source->dwWidth || !source->dwHeight ||
        (source->ddpfPixelFormat.dwRGBBitCount != 24 && source->ddpfPixelFormat.dwRGBBitCount != 32) ||
        !(source->ddpfPixelFormat.dwFlags & DDPF_RGB)) {
        std::abort();
    }

    const unsigned bytesPerPixel = source->ddpfPixelFormat.dwRGBBitCount / 8;
    if (source->dwWidth > std::numeric_limits<unsigned>::max() / bytesPerPixel ||
        source->dwWidth > std::numeric_limits<unsigned>::max() - 3 ||
        source->dwHeight > std::numeric_limits<unsigned>::max() - 3) std::abort();
    const unsigned pitch = (source->dwFlags & DDSD_PITCH) ? source->lPitch : source->dwWidth * bytesPerPixel;
    if (pitch < source->dwWidth * bytesPerPixel) std::abort();
    const float defaults[] = {1.0f, 1.0f, 1.0f};
    const float* weights = suppliedWeights ? suppliedWeights : defaults;
    for (int i = 0; i < 3; ++i) if (!std::isfinite(weights[i]) || weights[i] < 0) std::abort();

    auto* output = static_cast<unsigned char*>(destinationBuffer);
    const auto* input = static_cast<const unsigned char*>(source->lpSurface);
    const unsigned blocksWide = (source->dwWidth + 3) / 4;
    const unsigned blocksHigh = (source->dwHeight + 3) / 4;
    const unsigned bytesPerBlock = alphaMode == S3TC_ENCODE_ALPHA_NONE ? 8 : 16;
    for (unsigned by = 0; by < blocksHigh; ++by) for (unsigned bx = 0; bx < blocksWide; ++bx) {
        Pixel block[16];
        bool hasTransparent = false;
        for (unsigned y = 0; y < 4; ++y) for (unsigned x = 0; x < 4; ++x) {
            const unsigned sx = std::min(bx * 4 + x, static_cast<unsigned>(source->dwWidth - 1));
            const unsigned sy = std::min(by * 4 + y, static_cast<unsigned>(source->dwHeight - 1));
            const auto* pixel = input + sy * pitch + sx * bytesPerPixel;
            std::uint32_t value = 0;
            std::memcpy(&value, pixel, bytesPerPixel);
            const auto& f = source->ddpfPixelFormat;
            Pixel& p = block[y * 4 + x];
            p = {static_cast<unsigned char>(component(value, f.dwRBitMask, 0)),
                 static_cast<unsigned char>(component(value, f.dwGBitMask, 0)),
                 static_cast<unsigned char>(component(value, f.dwBBitMask, 0)),
                 static_cast<unsigned char>((f.dwFlags & DDPF_ALPHAPIXELS)
                     ? component(value, f.dwRGBAlphaBitMask, 255) : 255)};
            hasTransparent |= p.a < 128;
        }
        unsigned char* target = output + (by * blocksWide + bx) * bytesPerBlock;
        if (alphaMode == S3TC_ENCODE_ALPHA_INTERPOLATED) {
            stb_compress_dxt_block(target, reinterpret_cast<const unsigned char*>(block), 1, STB_DXT_HIGHQUAL);
        } else if (alphaMode == S3TC_ENCODE_ALPHA_EXPLICIT) {
            for (int i = 0; i < 8; ++i) {
                const unsigned lo = (block[i * 2].a * 15u + 127) / 255;
                const unsigned hi = (block[i * 2 + 1].a * 15u + 127) / 255;
                target[i] = static_cast<unsigned char>(lo | (hi << 4));
            }
        }
        colorBlock(block, rgbMode == S3TC_ENCODE_RGB_ALPHA_COMPARE && hasTransparent,
                   weights, target + (bytesPerBlock == 16 ? 8 : 0));
    }
}
