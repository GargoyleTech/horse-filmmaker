//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
//
//=============================================================================
#include "cbase.h"
#ifdef SFM_TF_GAME
#include "weapon_runtime.h"
#endif
#include "tf_weapon_revolver.h"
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
// Weapon Revolver tables.
//
IMPLEMENT_NETWORKCLASS_ALIASED( TFRevolver, DT_WeaponRevolver )

BEGIN_NETWORK_TABLE( CTFRevolver, DT_WeaponRevolver )
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CTFRevolver )
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( tf_weapon_revolver, CTFRevolver );
PRECACHE_WEAPON_REGISTER( tf_weapon_revolver );

// Server specific.
#ifndef CLIENT_DLL
BEGIN_DATADESC( CTFRevolver )
END_DATADESC()
#endif

//=============================================================================
//
// Weapon Revolver functions.
//

bool CTFRevolver::DefaultReload( int iClipSize1, int iClipSize2, int iActivity )
{
	// The the owning local player.
	CTFPlayer *pPlayer = GetTFPlayerOwner();
	if ( !pPlayer )
		return false;

	if ( pPlayer->IsPlayerClass( TF_CLASS_SPY ) )
	{
		if ( pPlayer->m_Shared.InCond( TF_COND_STEALTHED ) )
		{
			return false;
		}
	}

	return BaseClass::DefaultReload( iClipSize1, iClipSize2, iActivity );

}

#ifdef SFM_TF_GAME
void CTFRevolver::PrimaryAttack()
{
	// The gun base removes disguise before it asks for projectile damage.
	CTFPlayer *owner = GetTFPlayerOwner();
	if ( owner && SfmTf::Attr(this, "mult_dmg_disguised") && owner->m_Shared.InCond(TF_COND_DISGUISED) )
		m_iSfmMode = 1;
	BaseClass::PrimaryAttack();
	m_iSfmMode = 0;
}

CBaseEntity *CTFRevolver::FireProjectile( CTFPlayer *pPlayer )
{
	// Once here the trigger and ammo checks have passed. Spend a stored crit even on a miss.
	const bool revenge = m_iSfmCount > 0 && SfmTf::Attr(this, "sapper_kills_collect_crits");
	if ( revenge )
		m_bCurrentAttackIsCrit = true;
	CBaseEntity *projectile = BaseClass::FireProjectile( pPlayer );
	if ( revenge )
		--m_iSfmCount;
	if ( SfmTf::Attr(this, "set_weapon_mode") == 1 )
		m_flSfmReady = gpGlobals->curtime + 1.0f;
	return projectile;
}

int CTFRevolver::GetDamageType() const
{
	int damageType = BaseClass::GetDamageType();
	if ( SfmTf::Attr(this, "set_weapon_mode") == 1 && gpGlobals->curtime >= m_flSfmReady )
		damageType |= DMG_USE_HITLOCATIONS;
	return damageType;
}

float CTFRevolver::GetWeaponSpread()
{
	const float spread = BaseClass::GetWeaponSpread();
	if ( SfmTf::Attr(this, "set_weapon_mode") == 1 )
		return RemapValClamped( m_flSfmReady - gpGlobals->curtime, 0.0f, 0.5f, 0.0f, spread );
	return spread;
}

float CTFRevolver::GetProjectileDamage()
{
	const float damage = BaseClass::GetProjectileDamage();
	return m_iSfmMode ? damage * SfmTf::Attr(this, "mult_dmg_disguised", 1.0f) : damage;
}

#ifdef GAME_DLL
void CTFRevolver::ApplyOnHitAttributes( CTFPlayer *victim, CTFPlayer *attacker, const CTakeDamageInfo &info )
{
	BaseClass::ApplyOnHitAttributes( victim, attacker, info );
	const float cloak = SfmTf::Attr(this, "add_cloak_on_hit");
	if ( cloak && attacker && victim && attacker->GetTeamNumber() != victim->GetTeamNumber() )
		attacker->m_Shared.SetSpyCloakMeter( MIN(100.0f, attacker->m_Shared.GetSpyCloakMeter() + cloak) );
}
#endif
#endif
