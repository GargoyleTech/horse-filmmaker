#include "texture_cache.h"
#include "recipe.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <future>
#include <list>
#include <memory>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/itexture.h"
#include "texture_group_names.h"
#include "tier1/utlbuffer.h"
#include "vtf/vtf.h"

namespace SfmTf::Paint
{
namespace
{
// Same SFM_CLIENT_INIT_LOG line format as the TF inventory trace, without depending on it:
// every client DLL links this library, the inventory DLL only exists in the TF Game Mode.
void trace(const char *stage, unsigned value)
{
    const char *path = std::getenv("SFM_CLIENT_INIT_LOG");
    if (!path || !*path) return;
    FILE *output = nullptr;
    if (!fopen_s(&output, path, "a"))
    {
        std::fprintf(output, "TF inventory %s %u\n", stage, value);
        std::fclose(output);
    }
}

constexpr int Size = 2048;
constexpr int PreviewSize = 256;
constexpr unsigned MaxTextures = 6;
constexpr unsigned MaxPreviews = 64;

bool loadDefinitions(Recipes &recipes)
{
    const wchar_t *variable = L"SFM_TF2_CONTENT";
    DWORD count = GetEnvironmentVariableW(variable, nullptr, 0);
    if (!count) return false;
    std::wstring text(count, 0);
    DWORD length = GetEnvironmentVariableW(variable, text.data(), count);
    if (!length || length >= count) return false;
    text.resize(length);
    const std::filesystem::path root(text);
    if (!root.is_absolute()) return false;
    std::ifstream file(root / L"scripts/protodefs/proto_defs.vpd", std::ios::binary | std::ios::ate);
    auto size = file.tellg();
    if (size <= 0 || size > 32 * 1024 * 1024) return false;
    std::vector<char> bytes(static_cast<size_t>(size));
    file.seekg(0);
    return file.read(bytes.data(), bytes.size()) && recipes.load(bytes.data(), bytes.size());
}

struct Source
{
    IFileSystem *files;
    bool preview;
};

bool readTexture(const std::string &name, Image &image, void *context)
{
    auto &input = *static_cast<Source *>(context);
    auto *fs = input.files;
    std::string path = name;
    std::replace(path.begin(), path.end(), '\\', '/');
    // Miami Element names its source TGA files in the compiled recipe.
    const auto ext = path.rfind('.');
    if (ext != path.npos && (!_stricmp(path.c_str()+ext, ".tga") || !_stricmp(path.c_str()+ext, ".vtf")))
        path.resize(ext);
    if (path.empty() || path.size() > 220 || path[0] == '/' || path.find("..") != path.npos ||
        path.find(':') != path.npos || path.find('\0') != path.npos) return false;
    path = SFM_TF2_MATERIAL_PREFIX + path + ".vtf";
    // The private prefix bypasses older SFM textures that share these names.
    FileHandle_t file = fs->Open(path.c_str(), "rb", "GAME");
    if (file == FILESYSTEM_INVALID_HANDLE) return false;
    auto close = [fs](FileHandle_t handle) { fs->Close(handle); };
    std::unique_ptr<void, decltype(close)> scopedFile(file, close);
    const unsigned length = fs->Size(file);
    if (length < sizeof(VTFFileHeader_t) || length > 32 * 1024 * 1024) return false;

    // VTF stores mips smallest first. As in CMaterial::GetPreviewImage,
    // read only the directory and the single level the bake will use.
    const int head = std::min(int(length), VTFFileHeaderSize());
    CUtlBuffer buffer;
    buffer.EnsureCapacity(head);
    if (fs->Read(buffer.Base(), head, file) != head) return false;
    buffer.SeekPut(CUtlBuffer::SEEK_HEAD, head);
    auto *header = static_cast<const VTFFileHeader_t *>(buffer.Base());
    if (memcmp(header->fileTypeString, "VTF", 4) || header->version[0] != 7 ||
        header->version[1] < 2 || header->version[1] > VTF_MINOR_VERSION ||
        (header->version[1] >= 3 && header->numResources > MAX_RSRC_DICTIONARY_ENTRIES) ||
        !header->width || !header->height || header->width > 4096 || header->height > 4096 ||
        header->numFrames != 1 || header->depth != 1 || (header->flags & TEXTUREFLAGS_ENVMAP))
        return false;
    if (header->imageFormat != IMAGE_FORMAT_DXT5 && header->imageFormat != IMAGE_FORMAT_DXT1 &&
        header->imageFormat != IMAGE_FORMAT_BGRA8888 && header->imageFormat != IMAGE_FORMAT_RGBA8888)
        return false;

    std::unique_ptr<IVTFTexture, decltype(&DestroyVTFTexture)> source(CreateVTFTexture(), DestroyVTFTexture);
    if (!source || !source->Unserialize(buffer, true) || !source->HasResourceEntry(VTF_LEGACY_RSRC_IMAGE) ||
        !header->numMipLevels || header->numMipLevels > source->MipCount()) return false;
    // Small backpack panels don't need full-size pattern maps. Keep group
    // IDs sharp, since averaging them can select an unrelated surface.
    int skip = 0;
    if (input.preview && name.find("group") == name.npos)
        while (skip+1 < header->numMipLevels && (header->width >> skip) > 2 * PreviewSize &&
               (header->height >> skip) > 2 * PreviewSize) ++skip;
    int offset, bytes, depth;
    source->ImageFileInfo(0, 0, skip, &offset, &bytes);
    // ImageFileInfo assumes a complete chain. Older VTFs can omit small levels.
    for (int i = header->numMipLevels; i < source->MipCount(); ++i)
        offset -= source->ComputeMipSize(i);
    if (offset < 0 || bytes <= 0 || unsigned(offset) > length || unsigned(bytes) > length - offset) return false;
    source->ComputeMipLevelDimensions(skip, &image.width, &image.height, &depth);
    image.clampU = (header->flags & TEXTUREFLAGS_CLAMPS) != 0;
    image.clampV = (header->flags & TEXTUREFLAGS_CLAMPT) != 0;
    buffer.EnsureCapacity(bytes);
    fs->Seek(file, offset, FILESYSTEM_SEEK_HEAD);
    if (fs->Read(buffer.Base(), bytes, file) != bytes) return false;
    image.pixels.resize(image.width * image.height);
    return ImageLoader::ConvertImageFormat(static_cast<const uint8 *>(buffer.Base()), source->Format(),
        reinterpret_cast<uint8 *>(image.pixels.data()), IMAGE_FORMAT_RGBA8888, image.width, image.height);
}

using Mips = std::vector<Image>;

class Regenerator final : public ITextureRegenerator
{
    Mips levels;

public:
    explicit Regenerator(Mips &&images) : levels(std::move(images)) {}
    void Release() override { delete this; }

    void RegenerateTextureBits(ITexture *, IVTFTexture *texture, Rect_t *) override
    {
        size_t level = 0;
        while (level < levels.size() && levels[level].width > texture->Width()) ++level;
        for (int mip = 0; mip < texture->MipCount() && level < levels.size(); ++mip, ++level)
        {
            const auto &src = levels[level];
            ImageLoader::ConvertImageFormat(reinterpret_cast<const uint8 *>(src.pixels.data()), IMAGE_FORMAT_RGBA8888,
                texture->ImageData(0, 0, mip), texture->Format(), src.width, src.height);
        }
    }
};

struct Bake
{
    Mips levels;
    std::string material;
};

struct Entry
{
    Finish finish;
    Texture texture;
};

// Only the CPU compositor touches the decoded sources and recipes. Engine
// texture creation, binding and eviction stay on the client thread.
class Cache
{
    IMaterialSystem *materials;
    std::list<Entry> weapons, previews;
    std::unique_ptr<Recipes> recipes;
    bool loaded = false;
    unsigned serial = 0;
    Finish current;
    bool small = false;
    std::future<Bake> job;

    Bake bake(const Finish &finish, Source input)
    {
        if (!recipes)
        {
            recipes = std::make_unique<Recipes>();
            loaded = loadDefinitions(*recipes);
            trace("paint definitions loaded", loaded);
        }
        Stage root;
        if (!loaded || !recipes->resolve(finish.kit, finish.item, finish.wear, root))
        {
            trace("paint recipe unavailable", finish.kit);
            return {};
        }

        Bake output;
        std::string missing;
        Image image;
        const int size = input.preview ? PreviewSize : Size;
        if (!composite(root, finish, size, size, readTexture, &input, image, missing))
        {
            trace("paint composite failed", finish.kit);
            if (!missing.empty()) DevWarning("TF paint kit %d missing texture '%.220s'\n", finish.kit, missing.c_str());
            return {};
        }
        output.material = std::move(root.materialOverride);
        std::replace(output.material.begin(), output.material.end(), '\\', '/');
        output.levels.push_back(std::move(image));
        buildMipChain(output.levels);
        return output;
    }

    void evict(std::list<Entry> &entries)
    {
        if (auto *texture = entries.back().texture.image)
        {
            texture->SetTextureRegenerator(nullptr);
            texture->DecrementReferenceCount();
            texture->DeleteIfUnreferenced();
        }
        entries.pop_back();
    }

    void install(Bake &&output)
    {
        // Synchronize queued draws before dropping references. Material
        // variables in this branch queue raw ITexture pointers.
        auto lock = materials->Lock();
        auto &entries = small ? previews : weapons;
        if (entries.size() >= (small ? MaxPreviews : MaxTextures)) evict(entries);
        entries.push_front({current, {}});
        if (!output.levels.empty())
        {
            char name[64];
            V_snprintf(name, sizeof(name), "_sfm_tf_warpaint_%u", ++serial);
            const int size = output.levels.front().width;
            auto *texture = materials->CreateProceduralTexture(name, TEXTURE_GROUP_MODEL, size, size,
                IMAGE_FORMAT_BGRA8888, TEXTUREFLAGS_PROCEDURAL | TEXTUREFLAGS_EIGHTBITALPHA |
                TEXTUREFLAGS_TRILINEAR | TEXTUREFLAGS_NOLOD);
            if (texture)
            {
                texture->SetTextureRegenerator(new Regenerator(std::move(output.levels)));
                texture->Download();
                entries.front().texture = {texture, std::move(output.material)};
                trace(small ? "paint preview ready" : "paint texture ready", current.kit);
            }
        }
        materials->Unlock(lock);
    }

public:
    explicit Cache(IMaterialSystem *system) : materials(system) {}

    void clear()
    {
        if (job.valid()) job.wait();
        if (weapons.empty() && previews.empty()) return;
        auto lock = materials->Lock();
        while (!weapons.empty()) evict(weapons);
        while (!previews.empty()) evict(previews);
        materials->Unlock(lock);
    }

    const Texture *get(const Finish &finish, IFileSystem *files, Usage usage)
    {
        const bool wait = usage == Usage::Recording;
        const bool preview = usage == Usage::Preview;
        auto &entries = preview ? previews : weapons;
        if (job.valid() && (wait || job.wait_for(std::chrono::seconds(0)) == std::future_status::ready))
            install(job.get());

        // Large composites are also suitable for the backpack.
        if (preview)
            for (const auto &entry : weapons)
                if (entry.finish == finish && entry.texture.image) return &entry.texture;
        for (auto it = entries.begin(); it != entries.end(); ++it)
        {
            if (!(it->finish == finish)) continue;
            entries.splice(entries.begin(), entries, it);
            return it->texture.image ? &it->texture : nullptr;
        }

        if (job.valid()) return nullptr;
        current = finish;
        small = preview;
        Source input{files, preview};
        if (!wait)
        {
            job = std::async(std::launch::async, &Cache::bake, this, finish, input);
            return nullptr;
        }
        install(bake(finish, input));
        const auto &texture = entries.front().texture;
        return texture.image ? &texture : nullptr;
    }
};
std::unique_ptr<Cache> cache;
}

const Texture *resolve(const Finish &finish, IFileSystem *files, IMaterialSystem *materials, Usage usage)
{
    if (!files || !materials || finish.kit < 0 || finish.item < 0 || finish.wear < 1 || finish.wear > 5)
        return nullptr;
    if (!cache) cache = std::make_unique<Cache>(materials);
    return cache->get(finish, files, usage);
}

void shutdown()
{
    if (cache) cache->clear();
    cache.reset();
}
}
