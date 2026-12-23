//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Tracks stats for use in game
//
//=============================================================================//

#include "cbase.h"
#include "interfaces/interfaces.h"
#include "portal_mp_stats.h"
#include "fmtstr.h"
#include "utlstringmap.h"
#include "team.h"
#include "player_voice_listener.h"
#include "portal2_local_progress.h"
#include "CegClientWrapper.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if !defined( NO_STEAM )
CPortalMPStats::StatContainerList_t* CPortalMPStats::s_StatLists = new CPortalMPStats::StatContainerList_t();
#endif //!defined( _GAMECONSOLE )

BEGIN_NETWORK_TABLE_NOBASE( CPortalMPStats, DT_Portal_MP_Stats )
	SendPropArray3	( SENDINFO_ARRAY3( m_rgPlayerSteps ), SendPropInt( SENDINFO_ARRAY( m_rgPlayerSteps ) ) ),
	SendPropArray3	( SENDINFO_ARRAY3( m_rgPortalsPlaced ), SendPropInt( SENDINFO_ARRAY( m_rgPortalsPlaced ) ) ),
	SendPropArray3	( SENDINFO_ARRAY3( m_rgPortalsTraveled ), SendPropInt( SENDINFO_ARRAY( m_rgPortalsTraveled ) ) ),
	SendPropInt( SENDINFO( m_iTeamTaunts_Hug ) ),
END_NETWORK_TABLE()

IMPLEMENT_NETWORKCLASS( CPortalMPStatsProxy, DT_PortalMPStatsProxy )
LINK_ENTITY_TO_CLASS( portal_mp_stats, CPortalMPStatsProxy );

void* SendProxy_PortalMPStats( const SendProp *pProp, const void *pStructBase, const void *pData, CSendProxyRecipients *pRecipients, int objectID )
{
	CPortalMPStats *pStats = GetPortalMPStats();
	Assert( pStats );
	return pStats;
}

BEGIN_SEND_TABLE( CPortalMPStatsProxy, DT_PortalMPStatsProxy )
SendPropDataTable( "portalmp_stats_data", 0, &REFERENCE_SEND_TABLE( DT_Portal_MP_Stats ), SendProxy_PortalMPStats )
END_SEND_TABLE()

static CPortalMPStats *g_pPortalMPStats = NULL;
CPortalMPStats* GetPortalMPStats( void )
{
	if( g_pPortalMPStats == NULL )
	{
		g_pPortalMPStats = new CPortalMPStats();
	}

	return g_pPortalMPStats;
}

CPortalMPStats::CPortalMPStats( void )
{
	g_pPortalMPStats = this;
	for( int i=0; i<MAX_COOP_PLAYER_STATS; ++i )
	{
		m_rgPlayerSteps.Set( i, 0 );
		m_rgPortalsPlaced.Set( i, 0 );
		m_rgPortalsTraveled.Set( i, 0 );
	}

	memset( m_nPlayerStepsMap, 0, sizeof( m_nPlayerStepsMap ) );
	memset( m_nPortalsPlacedMap, 0, sizeof( m_nPortalsPlacedMap ) );
	memset( m_nPortalsTraveledMap, 0, sizeof( m_nPortalsTraveledMap ) );
	memset( m_nDeathsPerMap, 0, sizeof( m_nDeathsPerMap ) );
	memset( m_vecDeathPosInMap, 0, sizeof( m_vecDeathPosInMap ) );
	memset( m_nTauntsUsedInMap, 0, sizeof( m_nTauntsUsedInMap ) );

	m_iTeamTaunts_Hug = 0;
	m_flTimeToCompleteMap = 0;

	m_nGameType = 0; // local game; retail derived lan/friends/quickmatch from the match session
	m_fSystemStartTime = Plat_FloatTime();
	m_nMapsCompleted = 0;

	ListenForGameEvent( "server_pre_shutdown" );
}

CPortalMPStats::~CPortalMPStats( void )
{
	g_pPortalMPStats = NULL;
}

void CPortalMPStats::SetStats( int nIndex, int nSteps, int nPortalsPlaced, int nPortalsTraveled )
{
	if ( nIndex < 0 || nIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	m_rgPlayerSteps.GetForModify( nIndex ) = nSteps;
	m_rgPortalsPlaced.GetForModify( nIndex ) = nPortalsPlaced;
	m_rgPortalsTraveled.GetForModify( nIndex ) = nPortalsTraveled;
}

void CPortalMPStats::ClearPerMapStats( void )
{
	memset( m_nPlayerStepsMap, 0, sizeof( m_nPlayerStepsMap ) );
	memset( m_nPortalsPlacedMap, 0, sizeof( m_nPortalsPlacedMap ) );
	memset( m_nPortalsTraveledMap, 0, sizeof( m_nPortalsTraveledMap ) );
	memset( m_nDeathsPerMap, 0, sizeof( m_nDeathsPerMap ) );
	memset( m_vecDeathPosInMap, 0, sizeof( m_vecDeathPosInMap ) );
	memset( m_nTauntsUsedInMap, 0, sizeof( m_nTauntsUsedInMap ) );
	m_flTimeToCompleteMap = 0;

#if !defined( NO_STEAM )
	ClearOGSPerMapStats();
#endif //!defined( _GAMECONSOLE )
}

void CPortalMPStats::SetPlayerStepsMap( int nIndex, int nSteps ) 
{ 
	if ( nIndex < 0 || nIndex >= MAX_COOP_PLAYER_STATS ) 
		return;
	
	m_nPlayerStepsMap[nIndex] = nSteps;
}

void CPortalMPStats::SetPlayerPortalsPlacedMap( int nIndex, int nPortals )
{ 
	if ( nIndex < 0 || nIndex >= MAX_COOP_PLAYER_STATS ) 
		return;

	m_nPortalsPlacedMap[nIndex] = nPortals;
}

void CPortalMPStats::SetPlayerPortalsTraveledMap( int nIndex, int nPortals )
{ 
	if ( nIndex < 0 || nIndex >= MAX_COOP_PLAYER_STATS ) 
		return;

	m_nPortalsTraveledMap[nIndex] = nPortals;
}

void CPortalMPStats::SetPlayerDeathsMap( int nIndex, int nDeaths )
{ 
	if ( nIndex < 0 || nIndex >= MAX_COOP_PLAYER_STATS ) 
		return;

	m_nDeathsPerMap[nIndex] = nDeaths;
}


void CPortalMPStats::SetTimeToCompleteMap( float flTime )
{
	m_flTimeToCompleteMap = flTime;
}

// we save these stats when the map changes
void CPortalMPStats::SaveStats( CBaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	KeyValues *kvClientRequest = new KeyValues( "write_stats" );
	KeyValues::AutoDelete autodelete_kvClientRequest( kvClientRequest );
	kvClientRequest->SetInt( "GAME.stat_player_steps", m_rgPlayerSteps[ iIndex ] );
	kvClientRequest->SetInt( "GAME.stat_portals_placed", m_rgPortalsPlaced[ iIndex ] );
	kvClientRequest->SetInt( "GAME.stat_portals_traveled", m_rgPortalsTraveled[ iIndex ] );

	Portal2LocalProgress_Write( kvClientRequest );
}

void CPortalMPStats::IncrementPlayerSteps( CBaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	m_nPlayerStepsMap[iIndex]++;
	m_rgPlayerSteps.GetForModify( iIndex )++;
}


void CPortalMPStats::IncrementPlayerPortals( CBaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	m_nPortalsPlacedMap[iIndex]++;
	m_rgPortalsPlaced.GetForModify( iIndex )++;
}

void CPortalMPStats::IncrementPlayerPortalsTraveled( CBaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	m_nPortalsTraveledMap[iIndex]++;
	m_rgPortalsTraveled.GetForModify( iIndex )++;
}

void CPortalMPStats::IncrementPlayerDeathsMap( CBaseEntity *pPlayer )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	int iCurrentDeaths = m_nDeathsPerMap[iIndex];
	if ( iCurrentDeaths < MAX_COOP_DEATH_VECTOR_STATS )
	{
		m_vecDeathPosInMap[iIndex][iCurrentDeaths] = pPlayer->GetAbsOrigin();
	}
	m_nDeathsPerMap[iIndex]++;
}

void CPortalMPStats::IncrementPlayerTauntsUsedMap( CBaseEntity *pPlayer, int nTaunt )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		return;
	}

	if ( nTaunt < 0 || nTaunt >= MAX_PORTAL2_COOP_TAUNTS )
		return;

	m_nTauntsUsedInMap[iIndex][nTaunt]++;
}

void CPortalMPStats::TeamTauntSuccess( const char *pchTaunt )
{
	if ( !pchTaunt )
	{
		return;
	}

	if ( !V_stricmp( pchTaunt, "teamhug" ) )
	{
		m_iTeamTaunts_Hug++;
	}
}

int CPortalMPStats::GetIndexFromPlayer( CBaseEntity *pPlayer )
{
	if ( !pPlayer )
	{
		return -1;
	}

	CTeam *pPlayerTeam = pPlayer->GetTeam();
	if ( !pPlayerTeam )
	{
		return -1;
	}

	return pPlayerTeam->GetTeamNumber() - TEAM_RED;
}

void CPortalMPStatsProxy::NotifyNetworkStateChanged()
{
	if ( s_pPortalMPStatsProxy )
	{
		s_pPortalMPStatsProxy->NetworkStateChanged();
	}
}

CPortalMPStatsProxy::CPortalMPStatsProxy( void )
{
	if ( s_pPortalMPStatsProxy == NULL )
	{
		s_pPortalMPStatsProxy = this;
	}
}

CPortalMPStatsProxy::~CPortalMPStatsProxy( void )
{
	if ( s_pPortalMPStatsProxy == this )
	{
		s_pPortalMPStatsProxy = NULL;
	}
}

CPortalMPStatsProxy *CPortalMPStatsProxy::s_pPortalMPStatsProxy = NULL;

void CPortalMPStats::FireGameEvent( IGameEvent *event )
{
	const char *type = event->GetName();

	if ( Q_strcmp( "server_pre_shutdown", type ) == 0 )
	{
		if ( g_pPortalMPStats )
		{
			delete g_pPortalMPStats;
			g_pPortalMPStats = NULL;
		}
	}
}

CEG_NOINLINE void CPortalMPStats::InitPortalMPStats( void )
{
	if ( g_pPortalMPStats == NULL )
	{
		g_pPortalMPStats = new CPortalMPStats();
	}

	// Create stats entities
	CreateEntityByName( "portal_mp_stats" );
}

CEG_PROTECT_STATIC_MEMBER_FUNCTION( CPortalMPStats_InitPortalMPStats, CPortalMPStats::InitPortalMPStats );

#if !defined( NO_STEAM )

void CPortalMPStats::SubmitOGSEndOfMapStatsForPlayer( CBasePlayer *pPlayer, const char* pszMapName )
{
	int iIndex = GetIndexFromPlayer( pPlayer );

	if ( iIndex < 0 || iIndex >= MAX_COOP_PLAYER_STATS )
	{
		Assert( 0 );
		return;
	}

	m_MapStats.m_PlayerID = engine->GetClientXUID( pPlayer->edict() );
	V_strncpy( m_MapStats.m_MapName, pszMapName, ARRAYSIZE( m_MapStats.m_MapName ) );
	m_MapStats.m_GameType = m_nGameType;
	m_MapStats.m_GameTime = Plat_FloatTime() - m_fSystemStartTime;
	m_MapStats.m_MapsCompleted = m_nMapsCompleted;
	m_MapStats.m_NumSteps = m_nPlayerStepsMap[ iIndex ];
	m_MapStats.m_NumPortalsPlaced = m_nPortalsPlacedMap[ iIndex ];
	m_MapStats.m_NumPortalsTraveled = m_nPortalsTraveledMap[ iIndex ];
	m_MapStats.m_NumDeaths = m_nDeathsPerMap[ iIndex ];
	m_MapStats.m_TimeToComplete = m_flTimeToCompleteMap;

	AddData();

	ClearOGSPerMapStats();
}

void CPortalMPStats::ClearOGSPerMapStats( void )
{
	memset( &m_MapStats, 0, sizeof( m_MapStats ) );
}

void CPortalMPStats::AddData( void )
{
	KeyValues *pKV = new KeyValues( "basedata" );
	if ( !pKV )
		return;

	const char *pzMapName = gpGlobals->mapname.ToCStr();
	pKV->SetString( "MapID", pzMapName );

	// Add any single object based stats
	SubmitStat( m_MapStats );

	// Perform the actual submission
	SubmitGameStats( pKV );

	pKV->deleteThis();

}

void CPortalMPStats::SubmitGameStats( KeyValues *pKV )
{
	int listCount = s_StatLists->Count();
	for( int i=0; i < listCount; ++i )
	{
		// Create a master key value that has stats everybody should share (map name, session ID, etc)
		(*s_StatLists)[i]->SendData(pKV);
		(*s_StatLists)[i]->Clear();
	}
}

#endif //!defined( _GAMECONSOLE )
