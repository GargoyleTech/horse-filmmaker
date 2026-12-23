//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Entity state behind the shared game-asset material proxies.
//
// The proxies in game/client/sfm/game_material_proxies.cpp are registered by
// every client DLL, so a TF, Portal 2 or HL2 model renders the same in any
// game. Each game describes its own live entities by deriving from
// CSfmMaterialStateSource; a static instance registers itself.
//
// Rules every proxy follows (identical in all games):
//  - No entity bound (recorded SFM puppet, model panel): the proxy leaves its
//    material vars alone, so recorded material overrides survive.
//  - Entity bound, a source answers: the source's value is written.
//  - Entity bound, no source answers: the proxy writes its neutral value
//    (documented per proxy), never the previous entity's stale value.
//
//=============================================================================

#ifndef SFM_MATERIAL_STATE_H
#define SFM_MATERIAL_STATE_H
#ifdef _WIN32
#pragma once
#endif

#include "mathlib/vector.h"

class C_BaseEntity;

class CSfmMaterialStateSource
{
public:
	CSfmMaterialStateSource();
	virtual ~CSfmMaterialStateSource();

	// Each query returns true when this source answered for pEnt (never NULL).
	// War Paint (WeaponSkin) has its own source: sfm_weapon_paint.h.

	// spy_invis, Invis, weapon_invis: cloak of the player that owns pEnt
	// (the player, a weapon or wearable). Tint is optional ($cloakColorTint).
	virtual bool GetCloak( C_BaseEntity *pEnt, float &flLevel, Vector &vecTint ) { return false; }
	// vm_invis: cloak of a first-person view model.
	virtual bool GetViewModelCloak( C_BaseEntity *pEnt, float &flLevel ) { return false; }
	// BurnLevel: 0..1 burn overlay on a player or ragdoll skin.
	virtual bool GetBurnLevel( C_BaseEntity *pEnt, float &flLevel ) { return false; }
	// InvulnLevel: 1 while the owner is invulnerable and not wearing off.
	virtual bool GetInvulnLevel( C_BaseEntity *pEnt, float &flLevel ) { return false; }
	// YellowLevel: colour multiplier for a player covered in jarate.
	virtual bool GetYellowLevel( C_BaseEntity *pEnt, Vector &vecColor ) { return false; }
	// ItemTintColor: paint colour of an item (0,0,0 = unpainted).
	virtual bool GetItemTint( C_BaseEntity *pEnt, Vector &vecColor ) { return false; }
	// ModelGlowColor: crit glow multiplier.
	virtual bool GetModelGlowColor( C_BaseEntity *pEnt, Vector &vecColor ) { return false; }
	// CommunityWeapon: community quality sparkle.
	virtual bool IsCommunityWeapon( C_BaseEntity *pEnt, bool &bCommunity ) { return false; }
	// StickybombGlowColor: glow multiplier of a sticky bomb.
	virtual bool GetStickybombGlowColor( C_BaseEntity *pEnt, Vector &vecColor ) { return false; }
	// BuildingRescueLevel: vertical scale of the rescue ranger screen trace.
	virtual bool GetBuildingRescueScale( C_BaseEntity *pEnt, float &flScale ) { return false; }
	// VortEmissive: 0 (green) .. 1 (blue) emissive blend of a vortigaunt.
	virtual bool GetVortEmissive( C_BaseEntity *pEnt, float &flBlend ) { return false; }
	// HeliBlade: 0..1 rotor fade-in after the helicopter started.
	virtual bool GetHeliBladeFade( C_BaseEntity *pEnt, float &flFadeIn ) { return false; }
	// LightedFloorButton: 0..1 lit amount of a floor button.
	virtual bool GetFloorButtonLight( C_BaseEntity *pEnt, float &flLight ) { return false; }
	// LightedMouth: 0..1 mouth light of a speaking character.
	virtual bool GetMouthLight( C_BaseEntity *pEnt, float &flLight ) { return false; }

	CSfmMaterialStateSource *Next() const { return m_pNext; }
	static CSfmMaterialStateSource *First();

private:
	CSfmMaterialStateSource *m_pNext;
};

#endif // SFM_MATERIAL_STATE_H
