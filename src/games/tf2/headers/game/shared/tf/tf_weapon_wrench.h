//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_WRENCH_H
#define TF_WEAPON_WRENCH_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_melee.h"

#ifdef CLIENT_DLL
#define CTFWrench C_TFWrench
#endif

//=============================================================================
//
// Wrench class.
//
class CTFWrench : public CTFWeaponBaseMelee
{
public:

	DECLARE_CLASS( CTFWrench, CTFWeaponBaseMelee );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFWrench();
	virtual int			GetWeaponID( void ) const			{ return TF_WEAPON_WRENCH; }
	virtual void		Smack( void );
#ifdef SFM_TF_GAME
	void PrimaryAttack() override;
	bool CalcIsAttackCriticalHelper() override;
	float GetMeleeDamage( CBaseEntity *target, int &custom ) override;
	bool CanHolster() override;
	void OnEntityHit( CBaseEntity *target ) override;
#endif

#ifdef GAME_DLL
	void OnFriendlyBuildingHit( CBaseObject *pObject, CTFPlayer *pPlayer );
#endif

private:

	CTFWrench( const CTFWrench & ) {}
};

#endif // TF_WEAPON_WRENCH_H
