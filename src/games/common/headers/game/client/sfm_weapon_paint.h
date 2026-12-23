#pragma once

// TF2 War Paint rendering, shared by every client DLL (tf2, tf_movies, portal2, hl2).
//
// SFM_WEAPON_PAINT is defined on a client that links the compositor (src/games/common/paint, built
// when the Source SDK 2013 protobuf runtime is configured). Without it these calls are no-ops and
// the host reports recorded finishes as unavailable. Callers never test the macro or the game.
//
// Recording and playback: record() writes MovieWeaponPaint's reserved texture name
// (toolframework/isfmweaponpaint.h) into the entity's recording message. The host stores it as a
// $basetexture override and resolves it through ISfmWeaponPaint, which every client with the
// compositor exposes. A recorded finish therefore renders the same in every game.
//
// Live finishes come from Game Mode (TF: the equipped War Paint), through SetLiveSource.

#include "datacache/imdlcache.h"

class C_BaseAnimating;
class IMaterialVar;
class ITexture;
class KeyValues;

namespace SfmTf
{
namespace Paint
{
    struct Finish;
    struct Texture;

    // Game Mode's view of which finish an entity carries while it plays.
    class LiveSource
    {
    public:
        // The finish the entity's own model shows. False if it has none.
        virtual bool Find(C_BaseAnimating *entity, Finish &finish) = 0;
        // False while Game Mode draws the entity with a replacement look (TF: Ubercharge).
        virtual bool Drawable(C_BaseAnimating *entity) { return true; }

    protected:
        ~LiveSource() = default;
    };

#ifdef SFM_WEAPON_PAINT
    // One source per client DLL. Register at static initialisation; nullptr detaches it.
    void SetLiveSource(LiveSource *source);
    // True if the entity draws a live finish. Such entities skip the fast model path.
    bool hasFinish(C_BaseAnimating *entity);
    // Add the entity's live finish to its tool recording message.
    void record(C_BaseAnimating *entity, KeyValues *message);

    // The material system shares VMTs across live, stock and puppet draws.
    // Keep a reference to each saved texture until the draw is complete.
    class Draw
    {
        struct Saved { IMaterialVar *var; ITexture *texture; };
        Saved saved[8];
        int count = 0;
        bool forced = false;
        ITexture *image = nullptr;
        Draw *previous;
        static thread_local Draw *current;
        void begin(MDLHandle_t model, int skin, int body, const Texture &texture);

    public:
        // Scope around DrawModelExecute of a live entity.
        Draw(C_BaseAnimating *entity, int flags);
        // Scope around a model panel draw with an explicit finish (TF backpack preview).
        Draw(MDLHandle_t model, int skin, const Texture &texture);
        ~Draw();
        Draw(const Draw &) = delete;
        Draw &operator=(const Draw &) = delete;
        // Called by the WeaponSkin material proxy. True if the variable now shows this draw's finish.
        static bool bind(IMaterialVar *base);
    };
#else
    inline void SetLiveSource(LiveSource *) {}
    inline bool hasFinish(C_BaseAnimating *) { return false; }
    inline void record(C_BaseAnimating *, KeyValues *) {}

    class Draw
    {
    public:
        Draw(C_BaseAnimating *, int) {}
        static bool bind(IMaterialVar *) { return false; }
    };
#endif
}
}
