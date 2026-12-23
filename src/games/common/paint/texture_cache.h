#pragma once

#include "composite.h"

class IFileSystem;
class IMaterialSystem;
class ITexture;

namespace SfmTf { namespace Paint
{
    struct Texture
    {
        ITexture *image = nullptr;
        std::string material;
    };

    // Returns a borrowed texture. Live draws can defer a cache miss until
    // the next frame. A recorded frame needs the finished texture immediately.
    enum class Usage { Live, Recording, Preview };
    const Texture *resolve(const Finish &finish, IFileSystem *files, IMaterialSystem *materials, Usage usage);
    void shutdown();
} }
