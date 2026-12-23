//========= Copyright � 1996-2009, Valve Corporation, All rights reserved. ============//
//
//=============================================================================//

#include "cbase.h"
#include "c_baseplayer.h"
#include "c_portal_player.h"

#include "hudelement.h"
#include "iclientmode.h"
#include <vgui_controls/editablepanel.h>

#include <vgui_controls/label.h>
#include <vgui/ivgui.h>
#include <vgui/isurface.h>

#include "portal_player_shared.h"
#include "portal_mp_gamerules.h"
#include "portal2_leaderboard_manager.h"
#include "portal_gamerules.h"
#include "portal_mp_gamerules.h"

// SFM: this enum lived in the BaseModUI header portal2/gameui/portal2/vportalleaderboard.h, which was
// deleted with the BaseModUI lobby front end; this panel is its only remaining user.
typedef enum
{
	STATE_MAIN_MENU,
	STATE_PAUSE_MENU,
	STATE_END_OF_LEVEL,
	STATE_TRIGGERED,
	STATE_START_OF_LEVEL,
	STATE_COUNT
} LeaderboardState_t;


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
class CHUDChallengeStats : public CHudElement, public EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHUDChallengeStats, EditablePanel );
public:
	CHUDChallengeStats( const char *pElementName );

	virtual void Init( void );
	virtual void VidInit( void );
	virtual void Reset( void );

	virtual bool ShouldDraw( void );

	virtual void OnTick( void );

	virtual void PerformLayout();
	virtual void ApplySchemeSettings( IScheme *pScheme );

	void DisplayLeaderboardHUD( LeaderboardState_t leaderboardState, bool bCheated );

	// temp - allows the font color to be changed via convar
	Color m_fontColor;

private:
	void UpdateTimeLabel( C_Portal_Player *pPlayer );
	bool InChallengeMap();

	// localized labels
	vgui::Label *m_pPortalsLabel;
	vgui::Label *m_pTimeLabel;

	// labels for the actual stat numbers
	vgui::Label *m_pPortalCountLabel;
	vgui::Label *m_pTimeCountLabel;

	char szMapName[MAX_MAP_NAME];
	bool m_bInChallengeMap;
	bool m_bCheated;

	bool m_bDisplayLeaderboardHUD;
	LeaderboardState_t m_leaderboardState;
};


DECLARE_HUDELEMENT_FLAGS( CHUDChallengeStats, HUDELEMENT_SS_FULLSCREEN_ONLY );


//-----------------------------------------------------------------------------
void SetLabelColors( vgui::Label *pLabel, Color fgColor, Color bgColor )
{
	pLabel->SetFgColor( fgColor );
	pLabel->SetBgColor( bgColor );
}


//-----------------------------------------------------------------------------
CHUDChallengeStats::CHUDChallengeStats( const char *pElementName )
	: CHudElement( pElementName ), BaseClass( NULL, "ChallengeStats" )
{
	SetParent( GetFullscreenClientMode()->GetViewport() );
	SetHiddenBits( HIDEHUD_PLAYERDEAD );
	SetScheme("basemodui_scheme");

	m_pPortalsLabel = new vgui::Label( this, "PortalsLabel", "" ); 
	m_pTimeLabel = new vgui::Label( this, "TimeLabel", "" ); 

	m_pPortalCountLabel = new vgui::Label( this, "PortalCountLabel", "" ); 
	m_pTimeCountLabel = new vgui::Label( this, "TimeCountLabel", "" );

	V_strncpy(szMapName, "", sizeof(szMapName) );
	m_bInChallengeMap = false;
	m_bCheated = false;

	m_bDisplayLeaderboardHUD = false;
	m_leaderboardState = STATE_PAUSE_MENU;

	m_fontColor = Color( 255, 255, 255, 255 );

	vgui::ivgui()->AddTickSignal( GetVPanel(), 50 );
}


//-----------------------------------------------------------------------------
void CHUDChallengeStats::DisplayLeaderboardHUD( LeaderboardState_t leaderboardState, bool bCheated )
{
	m_leaderboardState = leaderboardState;
	m_bDisplayLeaderboardHUD = true;
	m_bCheated = bCheated;
}


//-----------------------------------------------------------------------------
bool CHUDChallengeStats::InChallengeMap()
{ return false;
}

//-----------------------------------------------------------------------------
bool CHUDChallengeStats::ShouldDraw( void )
{
	return InChallengeMap() ? CHudElement::ShouldDraw() : false;
}


//-----------------------------------------------------------------------------
void CHUDChallengeStats::OnTick( void )
{
}


//-----------------------------------------------------------------------------
void CHUDChallengeStats::ApplySchemeSettings( IScheme *pScheme )
{
	LoadControlSettings( "resource/ui/hud_challenge_stats_panel.res" );

	BaseClass::ApplySchemeSettings( pScheme );
}

//-----------------------------------------------------------------------------
void CHUDChallengeStats::PerformLayout()
{
	BaseClass::PerformLayout();
}


//-----------------------------------------------------------------------------
void CHUDChallengeStats::Init( void )
{
	Reset();
}


//-----------------------------------------------------------------------------
void CHUDChallengeStats::Reset( void )
{
	Color bgColor( 0, 0, 0, 0 );

	// reset the label colors
	if ( m_pPortalsLabel )
	{
		SetLabelColors( m_pPortalsLabel, m_fontColor, bgColor );
	}
	
	if ( m_pTimeLabel )
	{
		SetLabelColors( m_pTimeLabel, m_fontColor, bgColor );
	}

	if ( m_pPortalCountLabel )
	{
		SetLabelColors( m_pPortalCountLabel, m_fontColor, bgColor );
	}

	if ( m_pTimeCountLabel )
	{
		SetLabelColors( m_pTimeCountLabel, m_fontColor, bgColor );
	}
}


//-----------------------------------------------------------------------------
void CHUDChallengeStats::VidInit( void )
{
	Reset();
}


//-----------------------------------------------------------------------------
void CHUDChallengeStats::UpdateTimeLabel( C_Portal_Player *pPlayer )
{
	// change total seconds into minutes:seconds:miliseconds
	float flTotalSeconds = pPlayer->m_StatsThisLevel.fNumSecondsTaken.Get();
	int nSeconds = flTotalSeconds;
	int nMiliseconds = (flTotalSeconds - nSeconds) * 100;
	int nMinutes = nSeconds / 60;
	nSeconds = nSeconds % 60;

	// update the label
	char szTime[32];
	if ( nMinutes >= 10 )
	{
		V_snprintf( szTime, sizeof(szTime), "%02d:%02d", nMinutes, nSeconds );
	}
	else
	{
		V_snprintf( szTime, sizeof(szTime), "%02d:%02d.%02d", nMinutes, nSeconds, nMiliseconds );
	}

	m_pTimeCountLabel->SetText( szTime );
}


//-----------------------------------------------------------------------------
CON_COMMAND( hud_set_challenge_font_color, "Set a new font color for challenge stats.")
{
	if ( args.ArgC() != 4 )
	{
		DevMsg("hud_set_challenge_font_color r g b");
		return;
	}

	int nRed = atoi(args[1]);
	int nGreen = atoi(args[2]);
	int nBlue = atoi(args[3]);

	CHUDChallengeStats *pChallengeStats = GET_HUDELEMENT( CHUDChallengeStats );
	if ( pChallengeStats )
	{
		pChallengeStats->m_fontColor = Color( nRed, nGreen, nBlue, 255 );
		pChallengeStats->Reset();
	}
}

void cc_leaderboard_enable( const CCommand &args )
{
	// It's a fullscreen hud element, so we don't need to activate it for other slots
	if ( GET_ACTIVE_SPLITSCREEN_SLOT() != 0 )
		return;

	//bool bMidLevel = true;
	LeaderboardState_t nLevelState = STATE_TRIGGERED;
	bool bCheated = false;

	if ( args.ArgC() > 1 )
	{
		nLevelState = (LeaderboardState_t)V_atoi( args.Arg( 1 ) );
		if ( nLevelState < 0 || nLevelState >= STATE_COUNT )
		{
			nLevelState = STATE_TRIGGERED;
		}

		bCheated = V_atoi( args.Arg( 2 ) ) == 1;
	}

	if ( nLevelState != STATE_END_OF_LEVEL )
	{
		
	}

	CHUDChallengeStats *pChallengeStats = GET_HUDELEMENT( CHUDChallengeStats );
	if ( pChallengeStats )
	{
		pChallengeStats->DisplayLeaderboardHUD( nLevelState, bCheated );
	}
	//OpenPortalHUDLeaderboard( nLevelState );
}
static ConCommand leaderboard_enable("+leaderboard", cc_leaderboard_enable, "Display in game leaderboard" );

void cc_leaderboard_disable( const CCommand &args )
{
	
	engine->ExecuteClientCmd("gameui_hide");
	
}
static ConCommand leaderboard_disable( "-leaderboard", cc_leaderboard_disable, "Hide in game leaderboard" );
