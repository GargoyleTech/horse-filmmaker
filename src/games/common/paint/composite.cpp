#include "composite.h"
#include "recipe.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <unordered_map>
#include "vstdlib/random.h"

namespace SfmTf::Paint
{
// Mix both halves before initializing Source's 31-bit random stream. This
// also keeps consecutive original item IDs from producing adjacent UVs.
uint32_t patternSeed(uint64_t seed)
{
    uint32_t value = static_cast<uint32_t>(seed) ^ (static_cast<uint32_t>(seed >> 32) * 0x9e3779b9u);
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    value ^= value >> 16;
    return std::max(1u, value & 0x7fffffffu);
}

namespace
{
using Pixels = std::vector<Pixel>;

struct UV { float u, v; };

// Numeric fields in the compiled paint definitions are strings. A second
// number means a range, or the V coordinate for a sticker corner.
UV numbers(const std::string &text, float fallback)
{
    const char *p = text.c_str();
    char *end;
    const float a = std::strtof(p, &end);
    if (end == p || !std::isfinite(a)) return {fallback, fallback};
    p = end;
    const float b = std::strtof(p, &end);
    return {a, end != p && std::isfinite(b) ? b : a};
}

uint8_t byte(float x)
{
    return static_cast<uint8_t>(std::clamp(x + 0.5f, 0.f, 255.f));
}

// compositor_ps2x reads RGB in linear light except for group selectors.
// Intermediate render targets store sRGB, with linear specularity in alpha.
// Tables avoid exponentiation per channel per texel.
constexpr int White = 32768;
struct Transfer
{
    int linear[256];
    uint8_t srgb[White + 1];

    Transfer()
    {
        for (int i = 0; i <= 255; ++i)
        {
            float v = i / 255.f;
            float l = v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f);
            linear[i] = int(White * l + 0.5f);
        }
        for (int i = 0; i <= White; ++i)
        {
            float v = float(i) / White;
            float s = v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow(v, 1.f / 2.4f) - 0.055f;
            srgb[i] = byte(255 * s);
        }
    }
};
const Transfer transfer;

int mix(int a, int b, int amount)
{
    return (a * (White - amount) + b * amount + White / 2) / White;
}

Pixel lerp(Pixel a, Pixel b, int amount)
{
    if (!amount) return a;
    if (amount == White) return b;
    auto rgb = [amount](int x, int y) { return transfer.srgb[mix(transfer.linear[x], transfer.linear[y], amount)]; };
    return {rgb(a.r, b.r), rgb(a.g, b.g), rgb(a.b, b.b), uint8_t(mix(a.a, b.a, amount))};
}

Pixel sample(const Image &image, float u, float v)
{
    // Sample around texel centres. Some decals tile along only one axis.
    const float x = u * image.width - 0.5f, y = v * image.height - 0.5f;
    const int xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
    auto address = [](int i, int n, bool clamp) { return clamp ? std::clamp(i, 0, n - 1) : (i & (n - 1)); };
    const int x0 = address(xi, image.width, image.clampU), x1 = address(xi + 1, image.width, image.clampU);
    const int y0 = address(yi, image.height, image.clampV) * image.width;
    const int y1 = address(yi + 1, image.height, image.clampV) * image.width;
    const int tx = int((x - xi) * White + 0.5f), ty = int((y - yi) * White + 0.5f);
    const Pixel *p = image.pixels.data();
    return lerp(lerp(p[y0+x0], p[y0+x1], tx), lerp(p[y1+x0], p[y1+x1], tx), ty);
}

struct Transform
{
    float uu, uv, vu, vv, u0, v0;

    UV operator()(float u, float v) const
    {
        return {u * uu + v * uv + u0, u * vu + v * vv + v0};
    }
};

class Baker
{
    const Finish &finish;
    const int width, height;
    const ReadImage read;
    void *context;
    std::string &missing;
    CUniformRandomStream random;
    std::unordered_map<std::string, Image> images;
    size_t texels = 0;

    float range(const std::string &value, float fallback = 0)
    {
        UV pair = numbers(value, fallback);
        return pair.u == pair.v ? pair.u : random.RandomFloat(pair.u, pair.v);
    }

    const Image *load(const std::string &name, bool optional = false)
    {
        auto [it, inserted] = images.try_emplace(name);
        Image &image = it->second;
        if (inserted)
        {
            auto valid = [](int size) { return size > 0 && size <= 4096 && !(size & (size - 1)); };
            if (name.empty() || !read(name, image, context) || !valid(image.width) || !valid(image.height) ||
                image.pixels.size() != size_t(image.width) * image.height ||
                texels + image.pixels.size() > 80u * 1024 * 1024)
                image = {};
            texels += image.pixels.size();
        }
        if (image.width) return &image;
        if (!optional) missing = name;
        return nullptr;
    }

    Transform transform(const Stage &s)
    {
        float angle = std::fmod(range(s.rotation), 360.f) * 0.01745329252f;
        float u = std::fmod(range(s.translateU), 1.f), v = std::fmod(range(s.translateV), 1.f);
        float scale = std::clamp(range(s.scaleUV, 1), 0.001f, 2048.f);
        float su = range(s.flipU) >= 0.5f ? -scale : scale;
        float sv = range(s.flipV) >= 0.5f ? -scale : scale;
        float c = std::cos(angle), t = std::sin(angle);
        return {c * su, -t * sv, t * su, c * sv,
            u + 0.5f - (c * su - t * sv) * 0.5f, v + 0.5f - (t * su + c * sv) * 0.5f};
    }

    void adjust(Pixels &pixels, const Stage &s)
    {
        float black = range(s.black), offset = range(s.offset, 255), gamma = range(s.gamma, 1);
        if (black == 0 && offset == 255 && gamma == 1) return;
        std::array<uint8_t, 256> values;
        for (int i = 0; i < 256; ++i)
        {
            float f = std::clamp((i - black) / std::max(1.f, offset), 0.f, 1.f);
            values[i] = byte(255 * std::pow(f, 1 / std::max(0.001f, gamma)));
        }
        for (auto &p : pixels)
            p = {values[p.r], values[p.g], values[p.b], values[p.a]};
    }

    void resample(const Image &image, const Stage &s, Pixels &out)
    {
        Transform t = transform(s);
        if (image.width == width && image.height == height && t.uu == 1 && t.vv == 1 &&
            t.uv == 0 && t.vu == 0 && t.u0 == 0 && t.v0 == 0)
        {
            out = image.pixels;
            return;
        }
        out.resize(width * height);
        for (int y = 0; y < height; ++y)
        {
            float v = (y + 0.5f) / height;
            for (int x = 0; x < width; ++x)
            {
                auto uv = t((x + 0.5f) / width, v);
                out[y * width + x] = sample(image, uv.u, uv.v);
            }
        }
    }

    bool select(const Stage &s, Pixels &out)
    {
        const Image *groups = load(s.groups);
        if (!groups) return false;
        // See compositor_ps2x.fxc main_selector. Use raw red, disable
        // selector zero, and keep the final bucket for selector 255.
        std::array<uint8_t, 17> mask{};
        for (const auto &selector : s.select)
        {
            const float id = numbers(selector, -1).u;
            if (id > 0 && id <= 255) mask[int(id / 16 + 0.5f)] = 255;
        }
        out.resize(width * height);
        for (int y = 0; y < height; ++y)
        {
            int row = ((2 * y + 1) * groups->height / (2 * height)) * groups->width;
            for (int x = 0; x < width; ++x)
            {
                int col = (2 * x + 1) * groups->width / (2 * width);
                auto amount = mask[(groups->pixels[row + col].r + 8) / 16];
                out[y * width + x] = {amount, amount, amount, amount};
            }
        }
        return true;
    }

    bool sticker(const Stage &s, Pixels &out)
    {
        if (s.children.size() != 1 || !render(s.children.front(), out)) return false;
        auto weight = [](const Sticker &sticker) { return std::max(0.f, numbers(sticker.weight, 1).u); };
        float total = 0;
        for (const auto &choice : s.stickers) total += weight(choice);
        if (total <= 0) return true;
        float pick = random.RandomFloat(0, total);
        const Sticker *chosen = nullptr;
        for (const auto &choice : s.stickers)
        {
            pick -= weight(choice);
            if (pick < 0) { chosen = &choice; break; }
        }
        if (!chosen || chosen->base.empty() || chosen->base == "patterns/" ||
            chosen->base == "patterns/stickers/blank") return true;

        // Invert the parallelogram defined by three corners. Several kits
        // use rotated or mirrored decals, and some leave a zero-area slot.
        UV a = numbers(s.destTL, 0), b = numbers(s.destTR, 0), c = numbers(s.destBL, 0);
        if (s.destTR.empty()) b = {1, 0};
        if (s.destBL.empty()) c = {0, 1};
        b.u -= a.u; b.v -= a.v; c.u -= a.u; c.v -= a.v;
        float det = b.u * c.v - b.v * c.u;
        if (std::abs(det) < 1e-8f) return true;
        const Image *albedo = load(chosen->base);
        if (!albedo) return false;
        const Image *spec = load(chosen->spec.empty() ? chosen->base + "_spec" : chosen->spec, true);
        if (!spec && chosen->spec.empty()) spec = load(chosen->base + "_s", true);
        for (int y = 0; y < height; ++y)
        {
            float dy = (y + 0.5f) / height - a.v;
            for (int x = 0; x < width; ++x)
            {
                float dx = (x + 0.5f) / width - a.u;
                float u = (c.v * dx - c.u * dy) / det;
                float v = (b.u * dy - b.v * dx) / det;
                if ((albedo->clampU && (u < 0 || u >= 1)) || (albedo->clampV && (v < 0 || v >= 1))) continue;
                Pixel &p = out[y * width + x];
                Pixel decal = sample(*albedo, u, v);
                int coverage = (decal.a * White + 127) / 255;
                decal.a = spec ? byte(255.f * transfer.linear[sample(*spec, u, v).r] / White) : 255;
                p = lerp(p, decal, coverage);
            }
        }
        return true;
    }

    bool combine(const Stage &s, Pixels &out)
    {
        if (s.children.empty() || !render(s.children[0], out)) return false;
        Pixels layer;
        if (s.op == Operation::Lerp)
        {
            Pixels mask;
            if (s.children.size() != 3 || !render(s.children[1], layer) || !render(s.children[2], mask))
                return false;
            for (size_t i = 0; i < out.size(); ++i)
                out[i] = lerp(out[i], layer[i], transfer.linear[mask[i].r]);
        }
        else
        {
            for (size_t k = 1; k < s.children.size(); ++k)
            {
                if (!render(s.children[k], layer)) return false;
                for (size_t i = 0; i < out.size(); ++i)
                {
                    Pixel &a = out[i];
                    Pixel b = layer[i];
                    if (s.op == Operation::Multiply)
                    {
                        auto mul = [](int x, int y) {
                            return transfer.srgb[(transfer.linear[x] * transfer.linear[y] + White / 2) / White];
                        };
                        a = {mul(a.r,b.r), mul(a.g,b.g), mul(a.b,b.b), uint8_t((a.a * b.a + 127) / 255)};
                    }
                    else
                    {
                        auto add = [](int x, int y) {
                            return transfer.srgb[std::min(transfer.linear[x] + transfer.linear[y], White)];
                        };
                        a = {add(a.r,b.r), add(a.g,b.g), add(a.b,b.b), uint8_t(std::min(a.a + b.a, 255))};
                    }
                }
            }
        }
        if (!s.rotation.empty() || !s.translateU.empty() || !s.translateV.empty() ||
            !s.scaleUV.empty() || !s.flipU.empty() || !s.flipV.empty())
            resample(Image{width, height, std::move(out)}, s, out);
        return true;
    }

public:
    Baker(const Finish &f, int w, int h, ReadImage r, void *ctx, std::string &error)
        : finish(f), width(w), height(h), read(r), context(ctx), missing(error)
    {
        random.SetSeed(static_cast<int>(finish.seed & 0x7fffffffu));
    }

    bool render(const Stage &s, Pixels &out)
    {
        switch (s.op)
        {
        case Operation::Texture:
        {
            const auto &team = finish.blue ? s.textureBlue : s.textureRed;
            const Image *image = load(team.empty() ? s.texture : team);
            if (!image) return false;
            resample(*image, s, out);
            break;
        }
        case Operation::Select:
            return select(s, out);
        case Operation::Sticker:
            if (!sticker(s, out)) return false;
            break;
        default:
            if (!combine(s, out)) return false;
            break;
        }
        adjust(out, s);
        return true;
    }
};
}

// Filter the finished pattern in linear light, keeping the specular
// channel linear throughout. Group selector IDs must never be filtered.
void buildMipChain(std::vector<Image> &levels)
{
    while (!levels.empty() && levels.back().width > 1 && levels.back().height > 1)
    {
        const Image &src = levels.back();
        Image next{src.width / 2, src.height / 2};
        next.pixels.resize(next.width * next.height);
        for (int y = 0; y < next.height; ++y)
        {
            for (int x = 0; x < next.width; ++x)
            {
                const Pixel *a = &src.pixels[(y * src.width + x) * 2];
                const Pixel *b = a + src.width;
                auto rgb = [&](uint8_t Pixel::*channel) {
                    return transfer.srgb[(transfer.linear[a[0].*channel] + transfer.linear[a[1].*channel] +
                                          transfer.linear[b[0].*channel] + transfer.linear[b[1].*channel] + 2) / 4];
                };
                next.pixels[y * next.width + x] = {rgb(&Pixel::r), rgb(&Pixel::g), rgb(&Pixel::b),
                    uint8_t((a[0].a + a[1].a + b[0].a + b[1].a + 2) / 4)};
            }
        }
        levels.push_back(std::move(next));
    }
}

bool composite(const Stage &root, const Finish &finish, int width, int height, ReadImage read,
               void *context, Image &result, std::string &missing)
{
    result = {};
    missing.clear();
    if (!read || width <= 0 || width > 2048 || height <= 0 || height > 2048) return false;
    Baker baker(finish, width, height, read, context, missing);
    Pixels pixels;
    if (!baker.render(root, pixels)) return false;
    result = {width, height, std::move(pixels)};
    return true;
}
}
