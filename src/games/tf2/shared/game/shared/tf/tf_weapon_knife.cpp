//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: Weapon Knife.
//
//=============================================================================
#include "cbase.h"
#ifdef SFM_TF_GAME
#include "weapon_runtime.h"
#include "covert.h"
#include "action.h"
#endif
#include "tf_gamerules.h"
#include "tf_weapon_knife.h"
#include "decals.h"

// Client specific.
#ifdef CLIENT_DLL
#include "c_tf_player.h"
// Server specific.
#else
#include "tf_player.h"
#include "tf_gamestats.h"
#endif

//=============================================================================
//
// Weapon Knife tables.
//
IMPLEMENT_NETWORKCLASS_ALIASED( TFKnife, DT_TFWeaponKnife )

BEGIN_NETWORK_TABLE( CTFKnife, DT_TFWeaponKnife )
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CTFKnife )
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( tf_weapon_knife, CTFKnife );
PRECACHE_WEAPON_REGISTER( tf_weapon_knife );

//=============================================================================
//
// Weapon Knife functions.
//

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFKnife::CTFKnife()
{
}

//-----------------------------------------------------------------------------
// Purpose: Set stealth attack bool
//-----------------------------------------------------------------------------
void CTFKnife::PrimaryAttack( void )
{
	CTFPlayer *pPlayer = ToTFPlayer( GetPlayerOwner() );

	if ( !CanAttack() )
		return;

#ifdef SFM_TF_GAME
	if ( m_iSfmDefinition >= 0 && m_flSfmReady > gpGlobals->curtime )
		return;
	m_hBackstabVictim = NULL;
#endif

	// Set the weapon usage mode - primary, secondary.
	m_iWeaponMode = TF_WEAPON_PRIMARY_MODE;

	trace_t trace;
	if ( DoSwingTrace( trace ) == true )
	{
		// we will hit something with the attack
		if( trace.m_pEnt && trace.m_pEnt->IsPlayer() )
		{
			CTFPlayer *pTarget = ToTFPlayer( trace.m_pEnt );

			if ( pTarget && pTarget->GetTeamNumber() != pPlayer->GetTeamNumber() )
			{
				// Deal extra damage to players when stabbing them from behind
				if ( IsBehindTarget( trace.m_pEnt ) )
				{
					// this will be a backstab, do the strong anim
					m_iWeaponMode = TF_WEAPON_SECONDARY_MODE;

					// store the victim to compare when we do the damage
					m_hBackstabVictim = trace.m_pEnt;
				}
			}
		}
	}

#ifndef CLIENT_DLL
	pPlayer->RemoveInvisibility();
#endif
#ifdef SFM_TF_GAME
	const bool copyVictim = SfmTf::Attr(this, "set_disguise_on_backstab") && m_hBackstabVictim.Get();
	if ( !copyVictim )
#endif
		pPlayer->RemoveDisguise();

	// Swing the weapon.
	Swing( pPlayer );
#ifdef SFM_TF_GAME
	if ( m_iSfmDefinition >= 0 )
	{
		// Modern knives resolve immediately. The base smack performs lag compensation.
		Smack();
		m_flSmackTime = -1.0f;
#ifdef GAME_DLL
		CTFPlayer *victim = ToTFPlayer(m_hBackstabVictim.Get());
		if ( victim && !victim->IsAlive() )
			SfmTf::CovertAfterStab(this, victim);
		else if ( copyVictim )
			pPlayer->RemoveDisguise();
#endif
	}
#endif

#if !defined( CLIENT_DLL ) 
	pPlayer->SpeakWeaponFire();
	CTF_GameStats.Event_PlayerFiredWeapon( pPlayer, IsCurrentAttackACrit() );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Do backstab damage
//-----------------------------------------------------------------------------
float CTFKnife::GetMeleeDamage( CBaseEntity *pTarget, int &iCustomDamage )
{
	float flBaseDamage = BaseClass::GetMeleeDamage( pTarget, iCustomDamage );

	if ( pTarget->IsPlayer() )
	{
#ifdef SFM_TF_GAME
		if ( m_iSfmDefinition >= 0 )
		{
			if ( m_hBackstabVictim.Get() == pTarget )
			{
				m_bCurrentAttackIsCrit = true;
				iCustomDamage = TF_DMG_CUSTOM_BACKSTAB;
				return pTarget->GetHealth() * 2.0f;
			}
			m_hBackstabVictim = NULL;
			m_bCurrentAttackIsCrit = GetTFPlayerOwner()->m_Shared.InCond(TF_COND_CRITBOOSTED);
			return flBaseDamage;
		}
#endif
		// This counts as a backstab if:
		// a ) we are behind the target player
		// or b) we were behind this target player when we started the stab

		// if we are definitely in front of the player, cancel the crit even if 
		// we started in a good position

		if ( !IsInFrontConeOfTarget( pTarget ) && ( IsBehindTarget( pTarget ) ||
			 ( m_iWeaponMode == TF_WEAPON_SECONDARY_MODE && m_hBackstabVictim.Get() == pTarget ) ) )
		{
			// this will be a backstab, do the strong anim.
			// Do twice the target's health so that random modification will still kill him.
			flBaseDamage = pTarget->GetHealth() * 2;

			// Declare a backstab.
			iCustomDamage = TF_DMG_CUSTOM_BACKSTAB;
		}
		else
		{
			m_bCurrentAttackIsCrit = false;	// don't do a crit if we failed the above checks.
		}
	}

	return flBaseDamage;
}


//-----------------------------------------------------------------------------
// Purpose: Are we in a backstab position?
//-----------------------------------------------------------------------------
bool CTFKnife::IsBehindTarget( CBaseEntity *pTarget )
{
#if defined(SFM_TF_GAME) && defined(GAME_DLL)
	if (SfmTf::ActionBlocksBackstab(GetTFPlayerOwner(), ToTFPlayer(pTarget))) return false;
#endif
#ifdef SFM_TF_GAME
	if ( m_iSfmDefinition >= 0 )
	{
		Vector toTarget = pTarget->WorldSpaceCenter() - GetOwner()->WorldSpaceCenter();
		Vector forward, facing;
		AngleVectors(GetOwner()->EyeAngles(), &forward);
		AngleVectors(pTarget->EyeAngles(), &facing);
		toTarget.z = forward.z = facing.z = 0.0f;
		toTarget.NormalizeInPlace();
		forward.NormalizeInPlace();
		facing.NormalizeInPlace();
		return DotProduct(toTarget, facing) > 0.0f && DotProduct(toTarget, forward) > 0.5f &&
			DotProduct(forward, facing) > -0.3f;
	}
#endif
	return ( DotProductToTarget(pTarget) > -0.1 );
}

//-----------------------------------------------------------------------------
// Purpose: Check if we are in a narrow cone in front of the player
//-----------------------------------------------------------------------------
bool CTFKnife::IsInFrontConeOfTarget( CBaseEntity *pTarget )
{
	return ( DotProductToTarget(pTarget) < -0.8 );
}

//-----------------------------------------------------------------------------
// Purpose: Utility to calculate dot product between facing angles of 
//			knife owner and stab target
//-----------------------------------------------------------------------------
float CTFKnife::DotProductToTarget( CBaseEntity *pTarget )
{
	Assert( pTarget );

	// Get the forward view vector of the target, ignore Z
	Vector vecVictimForward;
	AngleVectors( pTarget->EyeAngles(), &vecVictimForward, NULL, NULL );
	vecVictimForward.z = 0.0f;
	vecVictimForward.NormalizeInPlace();

	// Get a vector from my origin to my targets origin
	Vector vecToTarget;
	vecToTarget = pTarget->WorldSpaceCenter() - GetOwner()->WorldSpaceCenter();
	vecToTarget.z = 0.0f;
	vecToTarget.NormalizeInPlace();

	return DotProduct( vecVictimForward, vecToTarget );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFKnife::CalcIsAttackCriticalHelper( void )
{
	// Always crit from behind, never from front
	return ( m_iWeaponMode == TF_WEAPON_SECONDARY_MODE );
}

//-----------------------------------------------------------------------------
// Purpose: Allow melee weapons to send different anim events
// Input  :  - 
//-----------------------------------------------------------------------------
void CTFKnife::SendPlayerAnimEvent( CTFPlayer *pPlayer )
{
	if ( m_iWeaponMode == TF_WEAPON_SECONDARY_MODE )
	{
		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_CUSTOM_GESTURE, ACT_MP_ATTACK_STAND_SECONDARYFIRE );
	}
	else
	{
		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
	}
}

#ifdef SFM_TF_GAME
bool CTFKnife::CanDeploy()
{
	return m_flSfmReady <= gpGlobals->curtime && BaseClass::CanDeploy();
}

bool CTFKnife::CanBeSelected()
{
	return m_flSfmReady <= gpGlobals->curtime && BaseClass::CanBeSelected();
}
#endif
