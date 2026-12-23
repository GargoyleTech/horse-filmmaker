//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======//
//
// Purpose: CTF HealthKit.
//
//=============================================================================//
#include "cbase.h"
#include "items.h"
#include "tf_gamerules.h"
#include "tf_shareddefs.h"
#include "tf_player.h"
#include "tf_team.h"
#include "engine/IEngineSound.h"
#include "entity_healthkit.h"
#ifdef SFM_TF_GAME
#include "melee.h"
#include "throwables.h"
#endif

//=============================================================================
//
// CTF HealthKit defines.
//

#define TF_HEALTHKIT_MODEL			"models/items/healthkit.mdl"
#define TF_HEALTHKIT_PICKUP_SOUND	"HealthKit.Touch"

LINK_ENTITY_TO_CLASS( item_healthkit_full, CHealthKit );
LINK_ENTITY_TO_CLASS( item_healthkit_small, CHealthKitSmall );
LINK_ENTITY_TO_CLASS( item_healthkit_medium, CHealthKitMedium );

//=============================================================================
//
// CTF HealthKit functions.
//

//-----------------------------------------------------------------------------
// Purpose: Spawn function for the healthkit
//-----------------------------------------------------------------------------
void CHealthKit::Spawn( void )
{
	Precache();
	SetModel( GetPowerupModel() );

	BaseClass::Spawn();
}

//-----------------------------------------------------------------------------
// Purpose: Precache function for the healthkit
//-----------------------------------------------------------------------------
void CHealthKit::Precache( void )
{
	PrecacheModel( GetPowerupModel() );
	PrecacheScriptSound( TF_HEALTHKIT_PICKUP_SOUND );
}

//-----------------------------------------------------------------------------
// Purpose: MyTouch function for the healthkit
//-----------------------------------------------------------------------------
bool CHealthKit::MyTouch( CBasePlayer *pPlayer )
{
	bool bSuccess = false;

	if ( ValidTouch( pPlayer ) )
	{
		float flHealth = ceil(pPlayer->GetMaxHealth() * PackRatios[GetPowerupSize()]);
#ifdef SFM_TF_GAME
		CTFPlayer *recipient = ToTFPlayer(pPlayer);
		if (!recipient) return false;
		flHealth = ceil(SfmTf::MeleePackHeal(recipient, flHealth));
#endif
		int nHealthGiven = pPlayer->TakeHealth( flHealth, DMG_GENERIC );

#ifdef SFM_TF_GAME
		const bool used = SfmTf::ThrowableHealthKit(recipient, nHealthGiven > 0);
		if (used || nHealthGiven > 0 || recipient->m_Shared.InCond(TF_COND_BURNING))
#else
		if ( nHealthGiven > 0 )
#endif
		{
			// subtract this from the drowndmg in case they're drowning and being healed at the same time
			pPlayer->AdjustDrownDmg( -1.0 * flHealth );

			CSingleUserRecipientFilter user( pPlayer );
			user.MakeReliable();

			UserMessageBegin( user, "ItemPickup" );
				WRITE_STRING( GetClassname() );
			MessageEnd();

			EmitSound( user, entindex(), TF_HEALTHKIT_PICKUP_SOUND );

			bSuccess = true;

			CTFPlayer *pTFPlayer = ToTFPlayer( pPlayer );

			Assert( pTFPlayer );

			// Healthkits also contain a fire blanket.
			if ( pTFPlayer->m_Shared.InCond( TF_COND_BURNING ) )
			{
				pTFPlayer->m_Shared.RemoveCond( TF_COND_BURNING );		
			}

			if ( pTFPlayer->IsPlayerClass( TF_CLASS_HEAVYWEAPONS ) )
			{
				UserMessageBegin( user, "UpdateAchievement" );
					WRITE_SHORT( ACHIEVEMENT_TF_HEAVY_HEAL_MEDIKITS );
					WRITE_SHORT( nHealthGiven );
				MessageEnd();
			}
		}
	}

	return bSuccess;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
float CHealthKit::GetRespawnDelay( void )
{
	float flDefault = 1.0f;

	if ( TFGameRules() && TFGameRules()->IsInArenaMode() == true )
	{
		flDefault = 2.0f;
	}

	return g_pGameRules->FlItemRespawnTime( this ) * flDefault;
}