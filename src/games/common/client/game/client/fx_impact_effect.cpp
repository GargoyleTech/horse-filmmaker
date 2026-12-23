//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: the "Impact" client effect (weapon impacts) for every game. See fx_impact_effect.h.
//
// This replaces the two copies that used to register the same name (HL2's in fx_hl2_impacts.cpp
// and TF's in tf_fx_impacts.cpp); DispatchEffectToCallback took whichever it found first.
//
//=============================================================================//
#include "cbase.h"
#include "fx_impact.h"
#include "fx_impact_effect.h"
#include "c_te_effect_dispatch.h"
#include "tier0/vprof.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Constant-initialised, so a Game Mode may install its hooks from a static constructor.
static IImpactEffectGameHooks *s_pImpactEffectGameHooks = NULL;

void SetImpactEffectGameHooks( IImpactEffectGameHooks *pHooks )
{
	s_pImpactEffectGameHooks = pHooks;
}

//-----------------------------------------------------------------------------
// Purpose: Handle weapon impacts
//-----------------------------------------------------------------------------
void ImpactCallback( const CEffectData &data )
{
	VPROF_BUDGET( "ImpactCallback", VPROF_BUDGETGROUP_PARTICLE_RENDERING );

	// Zeroed: PlayImpactSound reads DidHit() (fraction, allsolid, startsolid) and m_pEnt even when
	// Impact() never traced, which the stock code left uninitialised.
	trace_t tr;
	V_memset( &tr, 0, sizeof( tr ) );
	tr.fraction = 1.0f;

	Vector vecOrigin, vecStart, vecShotDir;
	int iMaterial, iDamageType, iHitbox;
	short nSurfaceProp;
	C_BaseEntity *pEntity = ParseImpactData( data, &vecOrigin, &vecStart, &vecShotDir, nSurfaceProp, iMaterial, iDamageType, iHitbox );

	if ( !pEntity )
	{
		// This happens for impacts that occur on an object that's then destroyed (or, in playback,
		// one that is not part of the recording). Play the sound from the server's data.
		PlayImpactSound( pEntity, tr, vecOrigin, nSurfaceProp );
		return;
	}

	if ( s_pImpactEffectGameHooks && !s_pImpactEffectGameHooks->ShouldDrawImpact( data, pEntity ) )
		return;

	// If we hit, perform our custom effects and play the sound
	if ( Impact( vecOrigin, vecStart, iMaterial, iDamageType, iHitbox, pEntity, tr ) )
	{
		// Check for custom effects based on the Decal index
		PerformCustomEffects( vecOrigin, tr, vecShotDir, iMaterial, 1.0 );

		if ( s_pImpactEffectGameHooks )
		{
			s_pImpactEffectGameHooks->OnImpactHit( vecOrigin, iDamageType );
		}
	}

	PlayImpactSound( pEntity, tr, vecOrigin, nSurfaceProp );
}

DECLARE_CLIENT_EFFECT_BEGIN( Impact, ImpactCallback )
	PRECACHE( PHYSICS_GAMESOUNDS, "BulletSounds" )
DECLARE_CLIENT_EFFECT_END()
