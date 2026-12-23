//====== Copyright � 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "tf_weapon_wrench.h"
#include "decals.h"
#include "baseobject_shared.h"
#ifdef SFM_TF_GAME
#include "engineer.h"
#endif

// Client specific.
#ifdef CLIENT_DLL
	#include "c_tf_player.h"
// Server specific.
#else
	#include "tf_player.h"
	#include "variant_t.h"
#endif

//=============================================================================
//
// Weapon Wrench tables.
//
IMPLEMENT_NETWORKCLASS_ALIASED( TFWrench, DT_TFWeaponWrench )

BEGIN_NETWORK_TABLE( CTFWrench, DT_TFWeaponWrench )
END_NETWORK_TABLE()

BEGIN_PREDICTION_DATA( CTFWrench )
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( tf_weapon_wrench, CTFWrench );
PRECACHE_WEAPON_REGISTER( tf_weapon_wrench );

//=============================================================================
//
// Weapon Wrench functions.
//

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFWrench::CTFWrench()
{
}

#ifdef SFM_TF_GAME
void CTFWrench::PrimaryAttack()
{
	CTFPlayer *owner = GetTFPlayerOwner();
	if ( !owner || !CanAttack() )
		return;

	const bool combo = SfmTf::Attr( this, "gunslinger_punch_combo" ) != 0;
	if ( combo && gpGlobals->curtime - m_flSfmNext > 1.0f )
		m_iSfmCount = 0;

	BaseClass::PrimaryAttack();

	// Guaranteed combo crits are independent of random crit settings.
	if ( combo && m_iSfmCount == 2 )
		m_bCurrentAttackIsCrit = true;

	const float rate = SfmTf::Attr( this, "mult_postfiredelay", 1.0f );
	if ( rate != 1.0f )
	{
		m_flNextPrimaryAttack = gpGlobals->curtime + ( m_flNextPrimaryAttack - gpGlobals->curtime ) * rate;
		m_flNextSecondaryAttack = m_flNextPrimaryAttack.Get();
		owner->m_Shared.SetNextStealthTime( m_flNextPrimaryAttack );
	}
}

bool CTFWrench::CalcIsAttackCriticalHelper()
{
	if ( SfmTf::Attr( this, "gunslinger_punch_combo" ) && m_iSfmCount == 2 )
		return true;
	if ( SfmTf::Attr( this, "mult_crit_chance", 1.0f ) == 0 )
	{
		CTFPlayer *owner = GetTFPlayerOwner();
		return owner && owner->m_Shared.InCond( TF_COND_CRITBOOSTED );
	}
	return BaseClass::CalcIsAttackCriticalHelper();
}

float CTFWrench::GetMeleeDamage( CBaseEntity *target, int &custom )
{
	float damage = BaseClass::GetMeleeDamage( target, custom ) * SfmTf::Attr( this, "mult_dmg", 1.0f );
	if ( target && target->IsBaseObject() )
		damage *= SfmTf::Attr( this, "mult_dmg_vs_buildings", 1.0f );
	return damage;
}

void CTFWrench::OnEntityHit( CBaseEntity *target )
{
	BaseClass::OnEntityHit( target );
	CTFPlayer *owner = GetTFPlayerOwner();
	CTFPlayer *victim = ToTFPlayer( target );
	const bool enemy = victim && owner && victim->GetTeamNumber() != owner->GetTeamNumber();
	if ( SfmTf::Attr( this, "gunslinger_punch_combo" ) )
	{
		m_iSfmCount = enemy ? ( m_iSfmCount.Get() + 1 ) % 3 : 0;
		if ( enemy )
			m_flSfmNext = gpGlobals->curtime;
	}
}

bool CTFWrench::CanHolster()
{
	if ( SfmTf::Attr( this, "alt_fire_teleport_to_spawn" ) && m_iSfmMode >= 2 && m_flSfmEnd > gpGlobals->curtime )
		return false;
	return BaseClass::CanHolster();
}
#endif

#ifdef GAME_DLL
void CTFWrench::OnFriendlyBuildingHit( CBaseObject *pObject, CTFPlayer *pPlayer )
{
	// Did this object hit do any work? repair or upgrade?
	bool bUsefulHit = pObject->InputWrenchHit( pPlayer );

	CDisablePredictionFiltering disabler;

	if ( bUsefulHit )
	{
		// play success sound
		WeaponSound( SPECIAL1 );
	}
	else
	{
		// play failure sound
		WeaponSound( SPECIAL2 );
	}
}
#endif

class CTraceFilterIgnorePlayers : public CTraceFilterSimple
{
public:
	// It does have a base, but we'll never network anything below here..
	DECLARE_CLASS( CTraceFilterIgnorePlayers, CTraceFilterSimple );

	CTraceFilterIgnorePlayers( const IHandleEntity *passentity, int collisionGroup )
		: CTraceFilterSimple( passentity, collisionGroup )
	{
	}

	virtual bool ShouldHitEntity( IHandleEntity *pServerEntity, int contentsMask )
	{
		CBaseEntity *pEntity = EntityFromEntityHandle( pServerEntity );
		return pEntity && !pEntity->IsPlayer();
	}
};


void CTFWrench::Smack( void )
{
	// see if we can hit an object with a higher range

	// Get the current player.
	CTFPlayer *pPlayer = GetTFPlayerOwner();
	if ( !pPlayer )
		return;

	if ( !CanAttack() )
		return;

	// Setup a volume for the melee weapon to be swung - approx size, so all melee behave the same.
	static Vector vecSwingMins( -18, -18, -18 );
	static Vector vecSwingMaxs( 18, 18, 18 );

	// Setup the swing range.
	Vector vecForward; 
	AngleVectors( pPlayer->EyeAngles(), &vecForward );
	Vector vecSwingStart = pPlayer->Weapon_ShootPosition();
	Vector vecSwingEnd = vecSwingStart + vecForward * 70;

	// only trace against objects

	// See if we hit anything.
	trace_t trace;	

	CTraceFilterIgnorePlayers traceFilter( NULL, COLLISION_GROUP_NONE );
	UTIL_TraceLine( vecSwingStart, vecSwingEnd, MASK_SOLID, &traceFilter, &trace );
	if ( trace.fraction >= 1.0 )
	{
		UTIL_TraceHull( vecSwingStart, vecSwingEnd, vecSwingMins, vecSwingMaxs, MASK_SOLID, &traceFilter, &trace );
	}

	// We hit, setup the smack.
	if ( trace.fraction < 1.0f &&
		 trace.m_pEnt &&
		 trace.m_pEnt->IsBaseObject() &&
		 trace.m_pEnt->GetTeamNumber() == pPlayer->GetTeamNumber() )
	{
#ifdef SFM_TF_GAME
		if ( SfmTf::Attr( this, "gunslinger_punch_combo" ) )
			m_iSfmCount = 0;
#endif
#ifdef GAME_DLL
		OnFriendlyBuildingHit( dynamic_cast< CBaseObject * >( trace.m_pEnt ), pPlayer );
#endif
	}
	else
	{
#if defined( SFM_TF_GAME ) && defined( CLIENT_DLL )
		// Server melee already calls OnEntityHit with the lag-compensated
		// victim. Predict the punch using ordinary melee reach on the client.
		if ( SfmTf::Attr( this, "gunslinger_punch_combo" ) )
		{
			trace_t punch;
			if ( DoSwingTrace( punch ) && punch.m_pEnt )
				OnEntityHit( punch.m_pEnt );
		}
#endif
		// if we cannot, Smack as usual for player hits
		BaseClass::Smack();
#ifdef SFM_TF_GAME
		if ( !m_bConnected && SfmTf::Attr( this, "gunslinger_punch_combo" ) )
			m_iSfmCount = 0;
#endif
	}
}
