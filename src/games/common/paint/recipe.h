#pragma once

#include <memory>
#include <string>
#include <vector>

namespace SfmTf::Paint
{
    enum class Operation { Texture, Add, Lerp, Multiply, Select, Sticker };

    struct Sticker
    {
        std::string base, spec, weight;
    };

    // Variables have been substituted. Ranges are sampled per weapon instance.
    struct Stage
    {
        Operation op = Operation::Texture;
        std::string texture, textureRed, textureBlue;
        std::string black, offset, gamma, rotation, translateU, translateV, scaleUV, flipU, flipV;
        std::string groups;
        std::vector<std::string> select;
        std::vector<Sticker> stickers;
        std::string destTL, destTR, destBL;
        std::vector<Stage> children;
        std::string materialOverride; // ItemData material path, root only.
    };

    class Recipes
    {
        struct Data;
        std::unique_ptr<Data> data;

    public:
        Recipes();
        ~Recipes();
        bool load(const void *bytes, size_t size);
        bool resolve(int kit, int item, int wearCategory, Stage &root) const;
    };
}
