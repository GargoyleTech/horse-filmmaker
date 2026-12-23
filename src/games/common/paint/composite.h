#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace SfmTf { namespace Paint
{
    struct Stage;

    struct Pixel
    {
        uint8_t r, g, b, a;
    };
    static_assert(sizeof(Pixel) == 4);

    struct Image
    {
        int width = 0, height = 0;
        std::vector<Pixel> pixels;
        bool clampU = false, clampV = false;
    };

    struct Finish
    {
        int kit = -1, item = 0, wear = 0;
        uint32_t seed = 0;
        bool blue = false;

        bool operator==(const Finish &b) const
        {
            return kit == b.kit && item == b.item && wear == b.wear && seed == b.seed && blue == b.blue;
        }
    };

    // The compositor only needs a random stream seed. Keep inventory IDs
    // out of texture names, recorded sessions and diagnostics.
    uint32_t patternSeed(uint64_t seed);

    // Source names are relative to materials/. Most omit the extension.
    using ReadImage = bool (*)(const std::string &name, Image &image, void *context);
    bool composite(const Stage &root, const Finish &finish, int width, int height,
                   ReadImage read, void *context, Image &result, std::string &missing);
    // Append successively smaller mip levels to a square, power-of-two bake.
    void buildMipChain(std::vector<Image> &levels);
} }
