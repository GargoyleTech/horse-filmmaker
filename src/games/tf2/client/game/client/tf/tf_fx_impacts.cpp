//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "fx_impact.h"
#include "fx_impact_effect.h"
#include "c_te_effect_dispatch.h"
#include "precache_register.h"
#include "engine/IEngineSound.h"
#include "c_tf_player.h"

//-----------------------------------------------------------------------------
// Purpose: TF Game Mode rules for the common "Impact" effect (fx_impact_effect.cpp).
// TF sends the shooter's team in m_nDamageType: no impact on the shooter's own team, or on a
// spy disguised as that team; a bullet hit sometimes ricochets.
//-----------------------------------------------------------------------------
class CTFImpactEffectGameHooks : public IImpactEffectGameHooks
{
public:
	CTFImpactEffectGameHooks()
	{
		SetImpactEffectGameHooks( this );
	}

	virtual bool ShouldDrawImpact( const CEffectData &data, C_BaseEntity *pEntity )
	{
		bool bImpact = ( data.m_nDamageType != pEntity->GetTeamNumber() || pEntity->GetTeamNumber() < FIRST_GAME_TEAM );

		if ( data.m_nDamageType != pEntity->GetTeamNumber() && pEntity->IsPlayer() )
		{
			C_TFPlayer *pPlayer = ToTFPlayer( pEntity );

			// Don't impact spies disguised as the same team as this syringe/projectile
			if ( pPlayer && pPlayer->m_Shared.InCond( TF_COND_DISGUISED ) )
			{
				if ( pPlayer->m_Shared.GetDisguiseTeam() == data.m_nDamageType )
				{
					bImpact = false;
				}
			}
		}

		return bImpact;
	}

	virtual void OnImpactHit( const Vector &vecOrigin, int iDamageType )
	{
		//Play a ricochet sound some of the time
		if ( random->RandomInt( 1, 10 ) <= 3 && ( iDamageType == DMG_BULLET ) )
		{
			CLocalPlayerFilter filter;
			C_BaseEntity::EmitSound( filter, SOUND_FROM_WORLD, "Bounce.Shrapnel", &vecOrigin );
		}
	}
};

static CTFImpactEffectGameHooks s_TFImpactEffectGameHooks;

PRECACHE_REGISTER_BEGIN( GLOBAL, PrecacheTFImpactEffect )
	PRECACHE( GAMESOUND, "Bounce.Shrapnel" )
PRECACHE_REGISTER_END()


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void TFSplashCallbackHelper( const CEffectData &data, const char *pszEffectName )
{
	Vector	normal;

	AngleVectors( data.m_vAngles, &normal );

	CNewParticleEffect *pEffect = CNewParticleEffect::Create( NULL, pszEffectName );
	if ( pEffect )
	{
		pEffect->SetSortOrigin( data.m_vOrigin );
		pEffect->SetControlPoint( 0, data.m_vOrigin );
		pEffect->SetControlPointOrientation( 0, Vector(1,0,0), Vector(0,1,0), Vector(0,0,1) );
	}
}

void TFSplashCallback( const CEffectData &data )
{
	TFSplashCallbackHelper( data, "water_bulletsplash01" );
}
DECLARE_CLIENT_EFFECT_BEGIN( tf_gunshotsplash, TFSplashCallback )
	PRECACHE( PARTICLE_SYSTEM, "water_bulletsplash01" )
DECLARE_CLIENT_EFFECT_END()

void TFSplashCallbackMinigun( const CEffectData &data )
{
	TFSplashCallbackHelper( data, "water_bulletsplash01_minigun" );
}

DECLARE_CLIENT_EFFECT_BEGIN( tf_gunshotsplash_minigun, TFSplashCallbackMinigun )
	PRECACHE( PARTICLE_SYSTEM, "water_bulletsplash01_minigun" )
DECLARE_CLIENT_EFFECT_END()
