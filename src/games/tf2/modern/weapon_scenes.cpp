// TF Game Mode weapon-taunt scenes: the 13 taunt .vcd files missing from SFM's stock scene
// image, read from the retail TF2 scene image. Registered with the shared scene code as its
// ISceneFallback (scene_fallback.h); the shared code has no TF-specific calls.
#include "cbase.h"
#include "scene_fallback.h"
#include "choreoscene.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "igamesystem.h"
#include "scenefilecache/sceneimagefile.h"
#include "tier0/icommandline.h"
#include "tier0/threadtools.h"
#include "tier1/lzmadecoder.h"
#include "tier1/utlbuffer.h"
#include "tier1/utlmap.h"
#include "tier1/utlstring.h"

namespace SfmTf
{
void ClearWeaponScenes();

namespace
{
// Exact missing responses from taunts_server.cpp. Do not expand the Spy
// response prefix or replace the Pyro, Heavy and Spy scenes already in SFM.
const char *const paths[] = {
    "scenes/player/pyro/low/taunt_bubbles.vcd",
    "scenes/player/pyro/low/taunt_scorch_shot.vcd",
    "scenes/player/pyro/low/taunt_gasblast.vcd",
    "scenes/player/scout/low/taunt05_v1.vcd",
    "scenes/player/sniper/low/taunt04.vcd",
    "scenes/player/medic/low/taunt06.vcd",
    "scenes/player/medic/low/taunt08.vcd",
    "scenes/player/soldier/low/taunt05.vcd",
    "scenes/player/demoman/low/taunt09.vcd",
    "scenes/player/engineer/low/taunt07.vcd",
    "scenes/player/engineer/low/taunt09.vcd",
    "scenes/workshop/player/engineer/low/taunt_texan_trickshot.vcd",
    "scenes/player/heavy/low/taunt05.vcd"
};

int PathIndex(const char *filename)
{
    if (!filename || V_strlen(filename) >= MAX_PATH) return -1;
    char path[MAX_PATH];
    V_strncpy(path, filename, sizeof(path));
    V_FixSlashes(path, '/');
    for (int i = 0; i < ARRAYSIZE(paths); ++i)
        if (!V_stricmp(path, paths[i]))
            return !V_stricmp(CommandLine()->ParmValue("-sfm_tf_profile", ""), "tf") ? i : -1;
    return -1;
}

struct Taunt
{
    unsigned int msecs = 0;
    CUtlBuffer data;
    CUtlVector<short> sounds;
};

// A private, sparse pool per game DLL. Only referenced strings survive the
// image read. The stock cache never sees a TF2 scene index or string ID.
class TauntCache : public CAutoGameSystem, public IChoreoStringPool
{
public:
    TauntCache() : CAutoGameSystem("SfmTfWeaponScenes"), strings(DefLessFunc(short)) {}
    void LevelShutdownPostEntity() override { ClearWeaponScenes(); }
    short FindOrAddString(const char *) override { return -1; }
    bool GetString(short id, char *dest, int size) override
    {
        const int i = strings.Find(id);
        V_strncpy(dest, i == strings.InvalidIndex() ? "" : strings[i].String(), size);
        return i != strings.InvalidIndex();
    }

    Taunt *Find(const char *filename);
    void Clear();
    CThreadMutex mutex;

private:
    void ReadImage();
    bool ReadEntry(SceneImageHeader_t &image, int size, const SceneImageEntry_t &entry, Taunt &out);
    bool Validate(SceneImageHeader_t &image, CUtlBuffer &buf);
    bool KeepString(SceneImageHeader_t &image, int id, int capacity = 256);

    bool loaded = false;
    Taunt taunts[ARRAYSIZE(paths)];
    CUtlMap<short, CUtlString> strings;
};
TauntCache cache;

bool TauntCache::KeepString(SceneImageHeader_t &image, int id, int capacity)
{
    if (id < 0 || id >= image.nNumStrings) return false;
    const auto *table = reinterpret_cast<const unsigned int *>(&image + 1);
    const unsigned int offset = table[id];
    if (offset < sizeof(image) + image.nNumStrings * sizeof(*table) ||
        offset >= static_cast<unsigned int>(image.nSceneEntryOffset)) return false;
    const char *text = reinterpret_cast<const char *>(&image) + offset;
    const int available = image.nSceneEntryOffset - static_cast<int>(offset);
    if (!memchr(text, 0, MIN(available, capacity))) return false;
    if (strings.Find(id) == strings.InvalidIndex()) strings.Insert(id, CUtlString(text));
    return true;
}

// SDK and SFM use the same BVCD v4 encoding for these three event types.
// RestoreFromBinaryBuffer trusts counts and ignores failed string lookups.
// Walk the small weapon-taunt subset first, rejecting any unfamiliar layout.
bool TauntCache::Validate(SceneImageHeader_t &image, CUtlBuffer &buf)
{
    static_assert(SCENE_BINARY_VERSION == 4 && CChoreoEvent::EXPRESSION == 2 &&
        CChoreoEvent::SPEAK == 5 && CChoreoEvent::SEQUENCE == 7, "Review TF2 BVCD layout");
    if (buf.GetInt() != SCENE_BINARY_TAG || buf.GetUnsignedChar() != SCENE_BINARY_VERSION) return false;
    buf.GetInt(); // Original text CRC.
    if (buf.GetUnsignedChar() != 0 || buf.GetUnsignedChar() != 1) return false; // No global events, one actor.
    auto name = [&](int capacity = 256) { return KeepString(image, buf.GetShort(), capacity); };
    auto ramp = [&]() {
        const int samples = buf.GetUnsignedChar();
        for (int i = 0; i < samples; ++i)
        {
            if (!IsFinite(buf.GetFloat())) return false;
            buf.GetUnsignedChar();
        }
        return buf.IsValid();
    };

    if (!name()) return false;
    const int channels = buf.GetUnsignedChar();
    bool hasSequence = false;
    for (int channel = 0; channel < channels; ++channel)
    {
        if (!name()) return false;
        const int events = buf.GetUnsignedChar();
        for (int i = 0; i < events; ++i)
        {
            const int type = buf.GetUnsignedChar();
            if (type != CChoreoEvent::SEQUENCE && type != CChoreoEvent::EXPRESSION && type != CChoreoEvent::SPEAK)
                return false;
            if (!name() || !IsFinite(buf.GetFloat()) || !IsFinite(buf.GetFloat()) ||
                !name(2048) || !name(2048) || !name(2048) || !ramp()) return false;
            const int flags = buf.GetUnsignedChar();
            if ((flags & ~0x3f) || !IsFinite(buf.GetFloat())) return false;
            if (type == CChoreoEvent::SEQUENCE && (flags & 8)) hasSequence = true;
            // Relative, timing and two absolute tag counts, tag use and flex tracks.
            for (int j = 0; j < 6; ++j)
                if (buf.GetUnsignedChar() != 0) return false;
            if (type == CChoreoEvent::SPEAK &&
                (buf.GetUnsignedChar() > CChoreoEvent::CC_DISABLED || !name() || (buf.GetUnsignedChar() & ~7)))
                return false;
        }
        if (buf.GetUnsignedChar() > 1) return false; // Channel active.
    }
    return hasSequence && buf.GetUnsignedChar() == 1 && ramp() && buf.GetUnsignedChar() <= 1 &&
        buf.IsValid() && buf.GetBytesRemaining() == 0;
}

bool TauntCache::ReadEntry(SceneImageHeader_t &image, int size, const SceneImageEntry_t &entry, Taunt &out)
{
    const int directoryEnd = image.nSceneEntryOffset + image.nNumScenes * sizeof(SceneImageEntry_t);
    const int start = entry.nDataOffset;
    const int length = entry.nDataLength;
    const int summary = entry.nSceneSummaryOffset;
    if (summary < directoryEnd || summary % 4 || length < 9 || length > 16384 ||
        start > size - length || start < 8 || summary > start - 8) return false;

    // VSIF v2 omits v3's lastspeech_msecs word.
    byte *base = reinterpret_cast<byte *>(&image);
    const auto *words = reinterpret_cast<const unsigned int *>(base + summary);
    const unsigned int count = words[1];
    if (!words[0] || count > 64 || count > static_cast<unsigned int>((start - summary - 8) / 4)) return false;
    for (unsigned int i = 0; i < count; ++i)
    {
        const int id = words[i + 2];
        if (!KeepString(image, id)) return false;
        out.sounds.AddToTail(static_cast<short>(id));
    }

    byte *input = base + start;
    CLZMA decoder;
    if (decoder.IsCompressed(input))
    {
        if (length < static_cast<int>(sizeof(lzma_header_t))) return false;
        const auto *header = reinterpret_cast<const lzma_header_t *>(input);
        const unsigned int bytes = header->actualSize;
        if (bytes < 9 || bytes > 16384 || header->lzmaSize != length - sizeof(*header) ||
            header->lzmaSize < 5 || header->properties[0] != 0x5d) return false;
        out.data.EnsureCapacity(bytes);
        if (decoder.Uncompress(input, static_cast<byte *>(out.data.Base())) != bytes) return false;
        out.data.SeekPut(CUtlBuffer::SEEK_HEAD, bytes);
    }
    else
    {
        out.data.Put(input, length);
    }

    CUtlBuffer check(out.data.Base(), out.data.TellPut(), CUtlBuffer::READ_ONLY);
    if (!Validate(image, check)) return false;
    out.msecs = words[0];
    return true;
}

void TauntCache::ReadImage()
{
    const unsigned int size = g_pFullFileSystem->Size(SFM_TF2_WEAPON_SCENES, "GAME");
    if (size < sizeof(SceneImageHeader_t) || size > 32 * 1024 * 1024) return;
    CUtlBuffer buffer;
    if (!g_pFullFileSystem->ReadFile(SFM_TF2_WEAPON_SCENES, "GAME", buffer, size) ||
        buffer.GetBytesRemaining() != static_cast<int>(size)) return;
    byte *base = static_cast<byte *>(buffer.Base()) + buffer.TellGet();
    auto *image = reinterpret_cast<SceneImageHeader_t *>(base);
    const int offset = image->nSceneEntryOffset;
    if (image->nId != SCENE_IMAGE_ID || image->nVersion != 2 || offset < static_cast<int>(sizeof(*image)) ||
        offset > static_cast<int>(size) || offset % 4 || image->nNumStrings <= 0 || image->nNumStrings > 32768 ||
        image->nNumStrings > (offset - static_cast<int>(sizeof(*image))) / 4 || image->nNumScenes <= 0 ||
        image->nNumScenes > (static_cast<int>(size) - offset) / static_cast<int>(sizeof(SceneImageEntry_t))) return;

    const auto *entries = reinterpret_cast<const SceneImageEntry_t *>(base + offset);
    for (int i = 0; i < ARRAYSIZE(paths); ++i)
    {
        char key[MAX_PATH];
        V_strncpy(key, paths[i], sizeof(key));
        V_FixSlashes(key, '\\');
        const CRC32_t crc = CRC32_ProcessSingleBuffer(key, V_strlen(key));
        int lo = 0, hi = image->nNumScenes;
        while (lo < hi)
        {
            const int mid = lo + (hi - lo) / 2;
            if (entries[mid].crcFilename < crc) lo = mid + 1;
            else hi = mid;
        }
        if (lo < image->nNumScenes && entries[lo].crcFilename == crc &&
            !ReadEntry(*image, size, entries[lo], taunts[i]))
            DevWarning("TF2 weapon scene rejected: %s\n", paths[i]);
    }
}

Taunt *TauntCache::Find(const char *filename)
{
    const int i = PathIndex(filename);
    if (i < 0 || !g_pFullFileSystem) return nullptr;
    if (!loaded)
    {
        loaded = true;
        ReadImage();
    }
    return taunts[i].msecs ? &taunts[i] : nullptr;
}

void TauntCache::Clear()
{
    for (auto &taunt : taunts)
    {
        taunt.msecs = 0;
        taunt.data.Purge();
        taunt.sounds.Purge();
    }
    strings.Purge();
    loaded = false;
}
}

void ClearWeaponScenes()
{
    AUTO_LOCK(cache.mutex);
    cache.Clear();
}

namespace
{
class WeaponSceneFallback final : public ISceneFallback
{
public:
    WeaponSceneFallback() { SetSceneFallback(this); }
    ~WeaponSceneFallback() { if (GetSceneFallback() == this) SetSceneFallback(nullptr); }

    bool Owns(const char *filename) override { return PathIndex(filename) >= 0; }

    // Each playback owns its scene.
    CChoreoScene *Load(const char *filename, IChoreoEventCallback *callback) override
    {
        AUTO_LOCK(cache.mutex);
        Taunt *taunt = cache.Find(filename);
        if (!taunt) return nullptr;
        CUtlBuffer data(taunt->data.Base(), taunt->data.TellPut(), CUtlBuffer::READ_ONLY);
        auto *scene = new CChoreoScene(callback);
        if (!scene->RestoreFromBinaryBuffer(data, filename, &cache) || !data.IsValid() || data.GetBytesRemaining())
        {
            delete scene;
            return nullptr;
        }
        return scene;
    }

    void Flush() override { ClearWeaponScenes(); }

#ifdef GAME_DLL
    bool GetInfo(const char *filename, unsigned int &msecs, int &numSounds) override
    {
        AUTO_LOCK(cache.mutex);
        const Taunt *taunt = cache.Find(filename);
        if (!taunt) return false;
        msecs = taunt->msecs;
        numSounds = taunt->sounds.Count();
        return true;
    }

    void Precache(const char *filename) override
    {
        CUtlVector<CUtlString> sounds;
        {
            AUTO_LOCK(cache.mutex);
            const Taunt *taunt = cache.Find(filename);
            if (!taunt) return;
            for (int i = 0; i < taunt->sounds.Count(); ++i)
            {
                char name[256];
                if (cache.GetString(taunt->sounds[i], name, sizeof(name)) && *name)
                    sounds.AddToTail(CUtlString(name));
            }
        }
        for (int i = 0; i < sounds.Count(); ++i)
            CBaseEntity::PrecacheScriptSound(sounds[i].String());
    }
#endif
};
WeaponSceneFallback fallback;
}
}
