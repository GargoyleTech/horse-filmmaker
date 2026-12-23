//===========================================================================//
//
// Purpose: Game Mode weapon base of the SFM camera weapons (weapon_ifmbase.h, common layer).
//          Every game provides this header in its own layer; it must define
//          CWeaponModBaseClass. Portal 2 code reaches its own weapon class
//          through dynamic_cast (CPortal_Player::GetActivePortalWeapon), so the engine base is safe.
//
//===========================================================================//

#ifndef WEAPON_IFMBASE_GAME_H
#define WEAPON_IFMBASE_GAME_H
#ifdef _WIN32
#pragma once
#endif

#include "basecombatweapon_shared.h"
#define CWeaponModBaseClass CBaseCombatWeapon

#endif // WEAPON_IFMBASE_GAME_H
