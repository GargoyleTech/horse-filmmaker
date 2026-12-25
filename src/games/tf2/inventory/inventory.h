#pragma once

#include <stdint.h>
#include "weapon_paint.h"

#ifdef SFM_INVENTORY_EXPORTS
#define SFM_INVENTORY_API __declspec(dllexport)
#else
#define SFM_INVENTORY_API __declspec(dllimport)
#endif

namespace SfmTf
{
    enum Slot { Primary, Secondary, Melee, Utility, Building, Pda, Pda2, Cosmetic1, Cosmetic2, Cosmetic3, SlotCount };
    enum class Status { Closed, NoContent, NoSdk, Offline, Requesting, Denied, Failed, Ready, NoTicket };

    struct ItemView
    {
        uint64_t id;
        uint32_t definition;
        uint32_t quality;
        uint32_t level;
        uint32_t quantity;
        uint32_t position;
        uint32_t redPaint, bluePaint;
        bool attachToHands;
        int redSkin;
        int blueSkin;
        char animation[24];
        char name[192];
        char token[128];
        char icon[260];
        char model[260];
        char entity[96];
        WeaponPaint paint;
        char paintLabel[128];
    };

    SFM_INVENTORY_API void Open(const char *gameDirectory, bool offline, uint32_t appId, const char *language);
    SFM_INVENTORY_API void Tick();
    SFM_INVENTORY_API void Shutdown();
    SFM_INVENTORY_API Status State();
    SFM_INVENTORY_API bool CanRefresh();
    SFM_INVENTORY_API unsigned Revision();
    SFM_INVENTORY_API int Count();
    SFM_INVENTORY_API bool Stock(int playerClass, int slot, ItemView &view);
    SFM_INVENTORY_API bool ViewDefinition(uint32_t definition, int playerClass, ItemView &view);
    // A schema weapon for a movie scene (sfm_tf_scene_weapons): the definition's view when it
    // belongs in this class's weapon slot (Primary..Melee). Independent of the backpack.
    SFM_INVENTORY_API bool SceneWeapon(uint32_t definition, int playerClass, int slot, ItemView &view);
    // A schema cosmetic for a movie scene (sfm_tf_scene_wearables): the definition's view when this
    // class can wear it, painted with the given RGB (0 = unpainted; bluePaint 0 = redPaint), as the
    // 'set item tint RGB' attributes 142/261 would. Independent of the backpack.
    SFM_INVENTORY_API bool SceneWearable(uint32_t definition, int playerClass, uint32_t redPaint, uint32_t bluePaint, ItemView &view);
    // Use the exact schema class (e.g. mult_dmg). Values are raw and independent
    // of the equipped instance. Missing or mistyped keys return fallback or "".
    SFM_INVENTORY_API float WeaponAttribute(uint32_t definition, const char *attributeClass, float fallback);
    // String attributes, visuals sound_* overrides and the unmodified item_class
    // are catalog-owned and remain valid until the DLL unloads.
    SFM_INVENTORY_API const char *WeaponStringAttribute(uint32_t definition, const char *attributeClass);
    SFM_INVENTORY_API const char *WeaponEntity(uint32_t definition);
    SFM_INVENTORY_API void SetLocalPlayerIndex(int index);
    SFM_INVENTORY_API int LocalPlayerIndex();
    SFM_INVENTORY_API bool Inspect(int index, int playerClass, ItemView &view);
    SFM_INVENTORY_API bool Fits(int index, int playerClass, int slot);
    SFM_INVENTORY_API bool Select(uint64_t id, int playerClass, int slot);
    SFM_INVENTORY_API bool RestoreClass(int playerClass);
    SFM_INVENTORY_API bool Equipped(uint64_t owner, int playerClass, int slot, ItemView &view);
    SFM_INVENTORY_API bool HidesBodygroup(uint32_t definition, const char *name);
    SFM_INVENTORY_API void SetWearableTint(int slot, int entity, int model, uint32_t color);
    SFM_INVENTORY_API uint32_t WearableTint(int entity, int model);
    SFM_INVENTORY_API void SetEntityPaint(int entity, int serial, const WeaponPaint &paint, bool blue);
    SFM_INVENTORY_API bool GetEntityPaint(int entity, int serial, WeaponPaint &paint, bool &blue);
    SFM_INVENTORY_API void ClearEntityPaints();
    SFM_INVENTORY_API bool ActivityOverride(int playerClass, const char *model, const char *activity, char (&name)[96]);
}
