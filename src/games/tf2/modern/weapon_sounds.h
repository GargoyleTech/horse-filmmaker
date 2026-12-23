#pragma once

#ifdef GAME_DLL
class CTFWeaponBase;
#endif

namespace SfmTf
{
    // Call after the base sound manifest is loaded, before level precaching.
    void PrepareWeaponSounds();

#ifdef GAME_DLL
    // Call when the server assigns a new definition to a weapon.
    void PrecacheWeaponSounds(const CTFWeaponBase *weapon);
#endif
}
