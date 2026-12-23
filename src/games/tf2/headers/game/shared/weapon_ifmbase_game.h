//===========================================================================//
//
// Purpose: Game Mode weapon base of the SFM camera weapons (weapon_ifmbase.h, common layer).
//          Every game provides this header in its own layer; it must define
//          CWeaponModBaseClass. TF code treats every active weapon as a
//          CTFWeaponBase (CTFPlayer::GetActiveTFWeapon uses static_cast), so the camera weapons
//          must derive from it here.
//
//===========================================================================//

#ifndef WEAPON_IFMBASE_GAME_H
#define WEAPON_IFMBASE_GAME_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase.h"
#define CWeaponModBaseClass CTFWeaponBase

#endif // WEAPON_IFMBASE_GAME_H
