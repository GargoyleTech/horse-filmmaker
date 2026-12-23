//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
//
//=============================================================================
#include "cbase.h"
#include "tf_weapon_flaregun.h"
#ifdef SFM_TF_GAME
#include "weapon_runtime.h"
#include "flames.h"
#endif
#include "tf_fx_shared.h"

// Client specific.
#ifdef CLIENT_DLL
#include "c_tf_player.h"
// Server specific.
#else
#include "tf_player.h"
#endif

//=============================================================================
//
// Weapon Flare Gun tables.
//
IMPLEMENT_NETWORKCLASS_ALIASED( TFFlareGun, DT_WeaponFlareGun )

BEGIN_NETWORK_TABLE( CTFFlareGun, DT_WeaponFlareGun )
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CTFFlareGun )
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( tf_weapon_flaregun, CTFFlareGun );
PRECACHE_WEAPON_REGISTER( tf_weapon_flaregun );

// Server specific.
#ifndef CLIENT_DLL
BEGIN_DATADESC( CTFFlareGun )
END_DATADESC()
#endif

//=============================================================================
//
// Weapon Flare Gun functions.
//

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFFlareGun::CTFFlareGun()
{
	m_flLastDenySoundTime = 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFFlareGun::Precache()
{
	BaseClass::Precache();

	PrecacheParticleSystem( "stickybombtrail_blue" );
	PrecacheParticleSystem( "stickybombtrail_red" );
	PrecacheParticleSystem( "critical_grenade_blue" );
	PrecacheParticleSystem( "critical_grenade_red" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFFlareGun::PrimaryAttack( void )
{
	// Get the player owning the weapon.
	CTFPlayer *pOwner = ToTFPlayer( GetPlayerOwner() );
	if ( !pOwner )
		return;

	// Don't attack if we're underwater
	if ( pOwner->GetWaterLevel() != WL_Eyes )
	{
		BaseClass::PrimaryAttack();
	}
	else
	{
		if ( gpGlobals->curtime > m_flLastDenySoundTime )
		{
			WeaponSound( SPECIAL2 );
			m_flLastDenySoundTime = gpGlobals->curtime + 1.0f;
		}
	}
}

#ifdef SFM_TF_GAME
void CTFFlareGun::SecondaryAttack()
{
	if ( m_iSfmDefinition < 0 )
	{
		BaseClass::SecondaryAttack();
		return;
	}
#ifdef GAME_DLL
	if ( SfmTf::FlareType( this ) == SfmTf::Detonator && CanAttack() )
	{
		if ( CTFPlayer *pOwner = GetTFPlayerOwner() )
			SfmTf::DetonateFlares( pOwner, this );
	}
#endif
}

CBaseEntity *CTFFlareGun::FireProjectile( CTFPlayer *pPlayer )
{
	if ( m_iSfmDefinition < 0 )
		return BaseClass::FireProjectile( pPlayer );

	// Base gun PrimaryAttack still owns critical rolls and refire timing.
	// Spend a stored crit only when a shot actually leaves the weapon.
	const bool energy = SfmTf::FlareType( this ) == SfmTf::Manmelter;
	if ( energy && m_iSfmCount > 0 )
	{
		m_bCurrentAttackIsCrit = true;
		m_iSfmCount -= 1;
	}

	PlayWeaponShootSound();
	CBaseEntity *projectile = NULL;
#ifdef GAME_DLL
	Vector src;
	QAngle aim;
	Vector offset( 23.5f, 12.0f, ( pPlayer->GetFlags() & FL_DUCKING ) ? 8.0f : -3.0f );
	GetProjectileFireSetup( pPlayer, offset, &src, &aim, false );
	projectile = SfmTf::LaunchFlare( pPlayer, this, src, aim, GetProjectileDamage() );
#endif
	if ( !energy )
	{
		const int cost = m_pWeaponInfo->GetWeaponData( TF_WEAPON_PRIMARY_MODE ).m_iAmmoPerShot;
		if ( m_iClip1 != -1 )
			m_iClip1 -= cost;
		else
			pPlayer->RemoveAmmo( cost, m_iPrimaryAmmoType );
	}

	pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
	DoFireEffects();
	UpdatePunchAngles( pPlayer );
	return projectile;
}
#endif
