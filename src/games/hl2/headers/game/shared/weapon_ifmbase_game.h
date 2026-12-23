//===========================================================================//
//
// Purpose: Game Mode weapon base of the SFM camera weapons (weapon_ifmbase.h, common layer).
//          Every game provides this header in its own layer; it must define
//          CWeaponModBaseClass. HL2 code never casts the active weapon to
//          CBaseHLCombatWeapon unchecked, so the engine base is safe.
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
