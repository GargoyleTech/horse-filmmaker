//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
//
//=============================================================================
#ifndef TF_WEAPON_REVOLVER_H
#define TF_WEAPON_REVOLVER_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"

// Client specific.
#ifdef CLIENT_DLL
#define CTFRevolver C_TFRevolver
#endif

//=============================================================================
//
// TF Weapon Revolver.
//
class CTFRevolver : public CTFWeaponBaseGun
{
public:

	DECLARE_CLASS( CTFRevolver, CTFWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CTFRevolver() {}
	~CTFRevolver() {}

	virtual int		GetWeaponID( void ) const			{ return TF_WEAPON_REVOLVER; }

	virtual bool DefaultReload( int iClipSize1, int iClipSize2, int iActivity );

#ifdef SFM_TF_GAME
	void PrimaryAttack() override;
	CBaseEntity *FireProjectile( CTFPlayer *pPlayer ) override;
	int GetDamageType() const override;
	float GetWeaponSpread() override;
	float GetProjectileDamage() override;
#ifdef GAME_DLL
	void ApplyOnHitAttributes( CTFPlayer *victim, CTFPlayer *attacker, const CTakeDamageInfo &info ) override;
#endif
#endif

private:

	CTFRevolver( const CTFRevolver & ) {}
};

#endif // TF_WEAPON_REVOLVER_H
