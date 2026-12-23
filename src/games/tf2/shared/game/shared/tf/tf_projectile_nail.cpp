//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// TF Nail
//
//=============================================================================
#include "cbase.h"
#include "tf_projectile_nail.h"
#ifdef SFM_TF_GAME
#include "syringe.h"
#endif

#ifdef CLIENT_DLL
#include "c_basetempentity.h"
#include "c_te_legacytempents.h"
#include "c_te_effect_dispatch.h"
#include "input.h"
#include "c_tf_player.h"
#include "cliententitylist.h"
#endif

//=============================================================================
//
// TF Syringe Projectile functions (Server specific).
//
#ifdef SFM_TF_GAME
#define SYRINGE_MODEL				SfmTf::SyringeModel()
#else
#define SYRINGE_MODEL				"models/weapons/w_models/w_syringe_proj.mdl"
#endif
#define SYRINGE_DISPATCH_EFFECT		"ClientProjectile_Syringe"
#define SYRINGE_GRAVITY	0.3f

#ifdef GAME_DLL
LINK_ENTITY_TO_CLASS( tf_projectile_syringe, CTFProjectile_Syringe );
#elif defined( SFM_TF_GAME )
// The client needs a precache factory, but flight is a temp entity with no network class.
LINK_ENTITY_TO_CLASS_CLIENTONLY( tf_projectile_syringe, CTFProjectile_Syringe );
#endif
PRECACHE_REGISTER( tf_projectile_syringe );

int g_sModelIndexSyringe;

PRECACHE_REGISTER_BEGIN( GLOBAL, PrecacheSyringe )
	PRECACHE_INDEX( MODEL, SYRINGE_MODEL, g_sModelIndexSyringe )
PRECACHE_REGISTER_END()

CTFProjectile_Syringe::CTFProjectile_Syringe()
{
}

CTFProjectile_Syringe::~CTFProjectile_Syringe()
{
}


//-----------------------------------------------------------------------------
// Precache
//-----------------------------------------------------------------------------
void CTFProjectile_Syringe::Precache()
{
	BaseClass::Precache();
	PrecacheEffect( SYRINGE_DISPATCH_EFFECT );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFProjectile_Syringe *CTFProjectile_Syringe::Create( const Vector &vecOrigin, const QAngle &vecAngles, CBaseEntity *pOwner, CBaseEntity *pScorer, bool bCritical )
{
#ifdef SFM_TF_GAME
	if ( g_sModelIndexSyringe <= 0 )
		g_sModelIndexSyringe = modelinfo->GetModelIndex( SYRINGE_MODEL );
	return SfmTf::LaunchSyringe( vecOrigin, vecAngles, pOwner, pScorer, bCritical,
		g_sModelIndexSyringe, SYRINGE_DISPATCH_EFFECT );
#else
	return static_cast<CTFProjectile_Syringe*>( CTFBaseProjectile::Create( "tf_projectile_syringe", vecOrigin, vecAngles, pOwner, CTFProjectile_Syringe::GetInitialVelocity(), g_sModelIndexSyringe, SYRINGE_DISPATCH_EFFECT, pScorer, bCritical ) );
#endif
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const char *CTFProjectile_Syringe::GetProjectileModelName( void )
{
	return SYRINGE_MODEL;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
float CTFProjectile_Syringe::GetGravity( void )
{
	return SYRINGE_GRAVITY;
}

#ifdef CLIENT_DLL

#ifdef SFM_TF_GAME
void ClientsideProjectileSyringeCallback( const CEffectData &data )
{
	SfmTf::SyringeVisual( data, SYRINGE_GRAVITY );
}
#else
//-----------------------------------------------------------------------------
// Purpose: 
// Output : const char
//-----------------------------------------------------------------------------
const char *GetSyringeTrailParticleName( int iTeamNumber, bool bCritical )
{
	if ( iTeamNumber == TF_TEAM_BLUE )
	{
		return ( bCritical ? "nailtrails_medic_blue_crit" : "nailtrails_medic_blue" );
	}
	else
	{
		return ( bCritical ? "nailtrails_medic_red_crit" : "nailtrails_medic_red" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void ClientsideProjectileSyringeCallback( const CEffectData &data )
{
	// Get the syringe and add it to the client entity list, so we can attach a particle system to it.
	C_TFPlayer *pPlayer = dynamic_cast<C_TFPlayer*>( ClientEntityList().GetBaseEntityFromHandle( data.m_hEntity ) );
	if ( pPlayer )
	{
		C_LocalTempEntity *pSyringe = ClientsideProjectileCallback( data, SYRINGE_GRAVITY );
		if ( pSyringe )
		{
			pSyringe->SetSkin( ( pPlayer->GetTeamNumber() == TF_TEAM_RED ) ? 0 : 1 );
			bool bCritical = ( ( data.m_nDamageType & DMG_CRITICAL ) != 0 );
			pSyringe->AddParticleEffect( GetSyringeTrailParticleName( pPlayer->GetTeamNumber(), bCritical ) );
			pSyringe->AddEffects( EF_NOSHADOW );
			pSyringe->flags |= FTENT_USEFASTCOLLISIONS;
		}
	}
}
#endif

DECLARE_CLIENT_EFFECT( ClientProjectile_Syringe, ClientsideProjectileSyringeCallback );

#endif
