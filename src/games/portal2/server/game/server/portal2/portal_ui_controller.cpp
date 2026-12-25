//========= Copyright © 1996-2011, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//
#include "cbase.h"

#include "portal_ui_controller.h"
#include "portal_player.h"
#include "portal_mp_gamerules.h"
#include "eventqueue.h"
#include "portal2_research_data_tracker.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static const float LEADERBOARD_DELAY_SECONDS = 3.5f;


// HACK HACK!! temp server entity that exist with the player to control vgui element on the client
class CPortalStatsController : public CPointEntity
{
public:
	DECLARE_CLASS( CPortalStatsController, CPointEntity );
	DECLARE_DATADESC()

	CPortalStatsController();
	~CPortalStatsController();

	virtual void Spawn();
	virtual void Think();

	// Don't carry these across a transition, they are recreated.
	virtual int	ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	void LevelStart( float fDisplayTime );
	void LevelEnd( float fDisplayTime );

	void SetPlayersReady( void ) { m_bPlayersReady = true; }

private:
	void OnLevelStart( inputdata_t &inputdata );
	void OnLevelEnd( inputdata_t &inputdata );

	float m_flTransitionTime;
	float m_flLeaderboardSpawnTime;
	bool m_bPlayersReady;
};


static CPortalStatsController *g_pPlayerPortalStatsController = NULL;


BEGIN_DATADESC( CPortalStatsController )

	DEFINE_INPUTFUNC( FIELD_FLOAT, "OnLevelStart", OnLevelStart ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "OnLevelEnd", OnLevelEnd ),

END_DATADESC()

LINK_ENTITY_TO_CLASS( portal_stats_controller, CPortalStatsController );


CPortalStatsController::CPortalStatsController()
{
	m_flTransitionTime = -1.0f;
	m_flLeaderboardSpawnTime = -1.0f;
	m_bPlayersReady = false;
}

CPortalStatsController::~CPortalStatsController()
{
	g_pPlayerPortalStatsController = NULL;
}


void CPortalStatsController::Spawn()
{
	BaseClass::Spawn();

	m_flTransitionTime = -1.0f;

	//HACKHACK: This is to fix a bug where the challenge mode panel doesn't show up in the incinerator level
	if( !V_strcmp( STRING( gpGlobals->mapname ), "sp_a2_intro" ) ||
		!V_strcmp( STRING( gpGlobals->mapname ), "sp_a4_speed_tb_catch" ) )
	{
		//We add the output to display the leaderboard manually since the function in the script doesn't get called in this map
		variant_t value;
		value.SetFloat( 3.0f );
		g_EventQueue.AddEvent( this, "OnLevelStart", value, 3.0f, this, this );
	}
}


void CPortalStatsController::Think()
{
	if ( !UTIL_GetLocalPlayerOrListenServerHost() )
	{
		return;
	}

	bool bNeedsThink = false;

	if ( UTIL_GetLocalPlayerOrListenServerHost()->GetBonusChallenge() <= 0 && m_flTransitionTime != -1.0f )
	{
		bNeedsThink = true;

		// transition to the next level
		if ( m_flTransitionTime < gpGlobals->curtime )
		{
			CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, "@transition_script" );
			if ( !pEntity )
			{
				pEntity = gEntList.FindEntityByName( NULL, "script_check_finish_game" );	// Final level in coop
				if ( !pEntity )
				{
					CBaseEntity *pTempEntity = gEntList.FindEntityByClassname( NULL, "logic_script" );
					while ( pTempEntity )
					{
						if ( V_stristr( pTempEntity->GetEntityName().ToCStr(), "transition_script" ) )	// DLC levels
						{
							pEntity = pTempEntity;
							break;
						}
						pTempEntity = gEntList.FindEntityByClassname( pTempEntity, "logic_script" );;
					}
				}
			}

			if ( pEntity )
			{
				pEntity->RunScript( "RealTransitionFromMap()" );
				m_flTransitionTime = -1.0f;
				UTIL_Remove( this );
				return;
			}
		}
	}

	if ( m_flLeaderboardSpawnTime >= 0.0f )
	{
		bNeedsThink = true;

		if ( m_flLeaderboardSpawnTime < gpGlobals->curtime && m_bPlayersReady )
		{
			for ( int i = 1; i <= gpGlobals->maxClients; ++i )
			{
				CPortal_Player *pPortalPlayer = ToPortalPlayer( UTIL_PlayerByIndex( i ) );
				if ( pPortalPlayer && pPortalPlayer->IsFullyConnected() )
				{
					engine->ClientCommand( pPortalPlayer->edict(), "+leaderboard 4" ); // 4 == Start of level
				}
			}
			//engine->ClientCommand( UTIL_GetLocalPlayerOrListenServerHost()->edict(), "+leaderboard 4" ); // 4 == Start of level
			m_flLeaderboardSpawnTime = -1.0f;
			return;
		}
	}

	if ( bNeedsThink )
	{
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}


static void ShowPortalLeaderboard( float flTime, bool bEndOfLevel )
{
	//
	// Tells the client to display leaderboard for specified amount of time
	//
	CBasePlayer *pPlayer = UTIL_GetLocalPlayerOrListenServerHost();
	if ( pPlayer && pPlayer->GetBonusChallenge() > 0 )
	{
		char szCommand[32];
		if ( IsPC() )
		{
			V_snprintf( szCommand, sizeof( szCommand ), "leaderboard_open %i", bEndOfLevel ? 1 : 0 );
		}
		else
		{
			V_snprintf( szCommand, sizeof( szCommand ), "+leaderboard %i", bEndOfLevel ? 2 : 0 );
		}

		for ( int i = 1; i <= gpGlobals->maxClients; ++i )
		{
			CPortal_Player *pPortalPlayer = ToPortalPlayer( UTIL_PlayerByIndex( i ) );
			if ( pPortalPlayer && pPortalPlayer->IsFullyConnected() )
			{
				engine->ClientCommand( pPortalPlayer->edict(), "%s", szCommand );
			}
		}
	}
}



void CPortalStatsController::LevelStart( float flDisplayTime )
{
	m_flLeaderboardSpawnTime = LEADERBOARD_DELAY_SECONDS;
	SetNextThink( gpGlobals->curtime + 0.1f );

	if ( !GameRules()->IsSavingAllowed() )
	{
		static ConVarRef map_wants_save_disable( "map_wants_save_disable" );
		map_wants_save_disable.SetValue( 1 );
	}
	
	m_flTransitionTime = -1.f;
}


void CPortalStatsController::LevelEnd( float flDisplayTime )
{
	float flTime = flDisplayTime;
	
	// If we're in challenge mode
	CBasePlayer *pPlayer = UTIL_GetLocalPlayerOrListenServerHost();
	if( pPlayer && pPlayer->GetBonusChallenge() > 0 )
	{
		// Retail checked the match session's "game/sv_cheats" and uploaded the run to the
		// Steam leaderboard through the match framework. Without a session it always showed the
		// local leaderboard panel, which is what SFM keeps.
		ShowPortalLeaderboard( flDisplayTime, true );
	}
	else
	{
		flTime = 0.0f;
	}
	
	m_flTransitionTime = gpGlobals->curtime + flTime;

	SetNextThink( gpGlobals->curtime + 0.1f );
}

void CPortalStatsController::OnLevelStart( inputdata_t &inputdata )
{
	CBasePlayer *pPlayer = UTIL_GetLocalPlayerOrListenServerHost();
	if ( pPlayer && pPlayer->GetBonusChallenge() > 0 )
	{
		CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, "@transition_script" );
		if ( pEntity )
		{
			//char szScriptCommand[ 64 ];
			//V_snprintf( szScriptCommand, sizeof( szScriptCommand ), " TransitionReady ()", iEventType );
			pEntity->RunScript( "TransitionReady ()", " TransitionReady" );
		}

	}
	LevelStart( inputdata.value.Float() );
}


void CPortalStatsController::OnLevelEnd( inputdata_t &inputdata )
{
	LevelEnd( inputdata.value.Float() );
}


CPortal_UI_Controller g_portal_ui_controller( "Portal_UI_Controller" );


CPortal_UI_Controller::CPortal_UI_Controller( char const *name ) : CAutoGameSystem( name )
{
}


CPortal_UI_Controller::~CPortal_UI_Controller()
{
}


void ResetAllPlayersStats( void )
{
	for( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CPortal_Player *pPortalPlayer = ToPortalPlayer( UTIL_PlayerByIndex( i ) );
		if ( pPortalPlayer )
		{
			pPortalPlayer->ResetThisLevelStats();
		}
	}
}

void ChallengePlayersReady( void )
{
	g_pPlayerPortalStatsController->SetPlayersReady();
}


void CPortal_UI_Controller::LevelInitPostEntity()
{
	ResetAllPlayersStats();

	if ( !g_pPlayerPortalStatsController )
	{
		g_pPlayerPortalStatsController = static_cast< CPortalStatsController* >( CreateEntityByName( "portal_stats_controller" ) );
		DispatchSpawn( g_pPlayerPortalStatsController );
	}
}


void CPortal_UI_Controller::LevelShutdownPreEntity()
{
	if ( g_pPlayerPortalStatsController )
	{
		UTIL_Remove( g_pPlayerPortalStatsController );
		g_pPlayerPortalStatsController = NULL;
	}
}

void CPortal_UI_Controller::OnLevelStart( float flDisplayTime /*= 5.0f*/ )
{
	if ( g_pPlayerPortalStatsController )
	{
		g_pPlayerPortalStatsController->LevelStart( flDisplayTime );
	}
}

void CPortal_UI_Controller::OnLevelEnd( float flDisplayTime /*= 5.0f*/ )
{
	if ( g_pPlayerPortalStatsController )
	{
		g_pPlayerPortalStatsController->LevelEnd( flDisplayTime );
		g_Portal2ResearchDataTracker.Event_LevelCompleted();
	}
}
