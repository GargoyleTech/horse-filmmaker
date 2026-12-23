//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Draws CSPort's death notices
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "c_playerresource.h"
#include "iclientmode.h"
#include <vgui_controls/controls.h>
#include <vgui_controls/panel.h>
#include <vgui/ISurface.h>
#include <vgui/ILocalize.h>
#include <KeyValues.h>
#include "c_baseplayer.h"
#include "c_team.h"

#include "hud_basedeathnotice.h"

#include "tf_shareddefs.h"
#include "clientmode_tf.h"
#include "c_tf_player.h"
#include "c_tf_playerresource.h"
#include "tf_hud_freezepanel.h"
#include "engine/ienginesound.h"
#ifdef SFM_TF_GAME
#include "hud.h"
#include "melee.h"
#include "weapon_notices.h"
#endif


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Must match resource/tf_objects.txt!!!
const char *szLocalizedObjectNames[OBJ_LAST] =
{
	"#TF_Object_Dispenser",
	"#TF_Object_Tele_Entrance",
	"#TF_Object_Tele_Exit",
	"#TF_Object_Sentry",
	"#TF_object_sapper"			
};

class CTFHudDeathNotice : public CHudBaseDeathNotice
{
	DECLARE_CLASS_SIMPLE( CTFHudDeathNotice, CHudBaseDeathNotice );
public:
	CTFHudDeathNotice( const char *pElementName ) : CHudBaseDeathNotice( pElementName ) {};
#ifdef SFM_TF_GAME
	void Init() override;
	void FireGameEvent( IGameEvent *event ) override;
	void MsgFunc_SfmMeleeNotice( bf_read &msg );
#endif
	virtual void ApplySchemeSettings( vgui::IScheme *scheme );
	virtual bool IsVisible( void );

	void PlayRivalrySounds( int iKillerIndex, int iVictimIndex, int iType  );

protected:	
	virtual void OnGameEvent( IGameEvent *event, DeathNoticeItem &msg );
	virtual Color GetTeamColor( int iTeamNumber );

private:
#ifdef SFM_TF_GAME
	struct HitCounter
	{
		char key[32];
		int hits;
	};
	CUtlVector<HitCounter> m_HitCounters;
	int FindNotice( const char *key );
	int CountHits( const char *key, bool killed );
	void ShowMeleeNotice( int kind, int attacker, int victim, int assister, bool killed );
	CHudTexture *GetWeaponIcon( const char *icon, bool inverted );
	void ResolveWeaponIcon( IGameEvent *event, DeathNoticeItem &msg, int custom );
#endif
	void AddAdditionalMsg( int iKillerID, int iVictimID, const char *pMsgKey );

	CHudTexture		*m_iconDomination;

	CPanelAnimationVar( Color, m_clrBlueText, "TeamBlue", "153 204 255 255" );
	CPanelAnimationVar( Color, m_clrRedText, "TeamRed", "255 64 64 255" );

};

DECLARE_HUDELEMENT( CTFHudDeathNotice );

#ifdef SFM_TF_GAME
DECLARE_HUD_MESSAGE( CTFHudDeathNotice, SfmMeleeNotice );

void CTFHudDeathNotice::Init()
{
	BaseClass::Init();
	for ( const auto &notice : SfmTf::MeleeFeed::notices )
		ListenForGameEvent( notice.event );
	if ( usermessages && usermessages->LookupUserMessage( "SfmMeleeNotice" ) >= 0 )
	{
		HOOK_HUD_MESSAGE( CTFHudDeathNotice, SfmMeleeNotice );
	}
}

void CTFHudDeathNotice::MsgFunc_SfmMeleeNotice( bf_read &msg )
{
	const int kind = msg.ReadByte();
	const bool killed = msg.ReadByte() != 0;
	const int attacker = msg.ReadShort();
	const int victim = msg.ReadShort();
	const int assister = msg.ReadShort();
	if ( !msg.IsOverflowed() && kind >= 0 && kind < SfmTf::MeleeFeed::KindCount )
		ShowMeleeNotice( kind, attacker, victim, assister, killed );
}

// After icon lookup, Paint only uses iconDeath. Keep a user-ID key in the
// name slot so duplicate names, vector reallocations and HUD culling are safe.
int CTFHudDeathNotice::FindNotice( const char *key )
{
	for ( int i = m_DeathNotices.Count() - 1; i >= 0; --i )
	{
		DeathNoticeItem &row = m_DeathNotices[i];
		if ( FStrEq( row.szIcon, key ) && row.GetExpiryTime() >= gpGlobals->curtime )
			return i;
	}
	return -1;
}

int CTFHudDeathNotice::CountHits( const char *key, bool killed )
{
	int hits = 1;
	for ( int i = m_HitCounters.Count() - 1; i >= 0; --i )
	{
		HitCounter &counter = m_HitCounters[i];
		const bool match = FStrEq( counter.key, key );
		if ( ( killed && match ) || FindNotice( counter.key ) < 0 )
			m_HitCounters.FastRemove( i );
		else if ( match )
			hits = ++counter.hits;
	}
	if ( !killed && hits == 1 )
	{
		HitCounter &counter = m_HitCounters[m_HitCounters.AddToTail()];
		Q_strncpy( counter.key, key, sizeof( counter.key ) );
		counter.hits = hits;
	}
	return hits;
}

void CTFHudDeathNotice::FireGameEvent( IGameEvent *event )
{
	using namespace SfmTf::MeleeFeed;
	for ( int kind = 0; kind < KindCount; ++kind )
	{
		if ( !FStrEq( event->GetName(), notices[kind].event ) )
			continue;

		const int victim = event->GetInt( "userid" );
		const bool feign = ( event->GetInt( "death_flags" ) & FeignDeath ) != 0;
		if ( feign && g_PR )
		{
			const int local = GetLocalPlayerIndex();
			const int target = engine->GetPlayerForUserID( victim );
			if ( local == target || ( local > 0 && target > 0 && g_PR->GetTeam( local ) == g_PR->GetTeam( target ) ) )
				return;
		}
		const int custom = event->GetInt( "customkill" );
		ShowMeleeNotice( kind, event->GetInt( "attacker" ), victim, event->GetInt( "assister", -1 ),
			feign || custom == FishKill || custom == SlapKill );
		return;
	}

	// Keep console logging, assists and rivalry messages on the real death.
	// The dedicated notice and player_death can arrive in either order.
	const int index = m_DeathNotices.Count();
	BaseClass::FireGameEvent( event );
	if ( !FStrEq( event->GetName(), "player_death" ) || index >= m_DeathNotices.Count() ||
		 !( event->GetInt( "damagebits" ) & DMG_CLUB ) )
		return;

	// The backing stock entities report legacy IDs on real kills. Some
	// older event tables omit weaponid, so retain the damagebits check.
	const int weapon = event->GetInt( "weaponid" );
	if ( weapon != TF_WEAPON_NONE && weapon != TF_WEAPON_BAT && weapon != TF_WEAPON_FIREAXE &&
		 weapon != BatFishID && weapon != SlapID )
		return;

	const int attacker = event->GetInt( "attacker" );
	const int victim = event->GetInt( "userid" );
	char key[32];
	Q_snprintf( key, sizeof( key ), "sfm_kill_%d_%d", attacker, victim );
	const int pending = FindNotice( key );
	DeathNoticeItem &death = m_DeathNotices[index];
	if ( pending >= 0 )
	{
		death.iconDeath = m_DeathNotices[pending].iconDeath;
		V_wcsncpy( death.wzInfoText, m_DeathNotices[pending].wzInfoText, sizeof( death.wzInfoText ) );
		m_DeathNotices.Remove( pending );
	}
	else
	{
		Q_snprintf( death.szIcon, sizeof( death.szIcon ), "sfm_death_%d_%d", attacker, victim );
	}
}

void CTFHudDeathNotice::ShowMeleeNotice( int kind, int attacker, int victim, int assister, bool killed )
{
	using namespace SfmTf::MeleeFeed;
	static ConVarRef duration( "hud_deathnotice_time" );
	if ( !g_PR || duration.GetFloat() == 0 )
		return;
	const int killer = engine->GetPlayerForUserID( attacker );
	const int target = engine->GetPlayerForUserID( victim );
	if ( killer <= 0 || target <= 0 || killer == target )
		return;

	char key[32];
	Q_snprintf( key, sizeof( key ), "sfm_hit_%d_%d_%d", kind == Slap ? SlapID : BatFishID, attacker, victim );
	int index = FindNotice( key );
	const int count = CountHits( key, killed );
	bool realDeath = false;
	if ( killed )
	{
		Q_snprintf( key, sizeof( key ), "sfm_death_%d_%d", attacker, victim );
		const int death = FindNotice( key );
		if ( death >= 0 )
		{
			const int hit = index;
			index = death;
			if ( hit >= 0 )
			{
				m_DeathNotices.Remove( hit );
				if ( hit < death )
					--index;
			}
			realDeath = true;
		}
		Q_snprintf( key, sizeof( key ), "sfm_kill_%d_%d", attacker, victim );
	}

	if ( index < 0 )
		index = AddDeathNoticeItem();
	DeathNoticeItem &row = m_DeathNotices[index];
	if ( !realDeath )
	{
		const int assist = assister > 0 ? engine->GetPlayerForUserID( assister ) : 0;
		const int local = GetLocalPlayerIndex();
		row.bLocalPlayerInvolved = local == killer || local == target || ( assist > 0 && local == assist );
		row.Killer.iTeam = g_PR->GetTeam( killer );
		row.Victim.iTeam = g_PR->GetTeam( target );
		const char *name = g_PR->GetPlayerName( killer );
		const char *helper = assist > 0 ? g_PR->GetPlayerName( assist ) : NULL;
		const char *victimName = g_PR->GetPlayerName( target );
		Q_snprintf( row.Killer.szName, sizeof( row.Killer.szName ), "%s%s%s",
			name ? name : "", helper ? " + " : "", helper ? helper : "" );
		Q_strncpy( row.Victim.szName, victimName ? victimName : "", sizeof( row.Victim.szName ) );
	}

	const Notice &notice = notices[kind];
	char icon[32];
	Q_snprintf( icon, sizeof( icon ), "d_%s", notice.weapon );
	row.iconDeath = killed ? GetWeaponIcon( icon, row.bLocalPlayerInvolved ) : GetIcon( icon, row.bLocalPlayerInvolved );
	if ( killed && !row.iconDeath )
		row.iconDeath = SfmTf::NoticeItemIcon( notice.weapon, killer );
	if ( !row.iconDeath )
		row.iconDeath = GetIcon( kind == Slap ? "d_fireaxe" : "d_bat", row.bLocalPlayerInvolved );
	if ( !row.iconDeath )
		row.iconDeath = GetIcon( "d_skull_tf", row.bLocalPlayerInvolved );
	Q_strncpy( row.szIcon, realDeath ? icon : key, sizeof( row.szIcon ) );
	if ( killed )
	{
		row.flCreationTime = gpGlobals->curtime;
		const wchar_t *text = g_pVGuiLocalize->Find( notice.token );
		V_wcsncpy( row.wzInfoText, text && *text ? text : notice.fallback, sizeof( row.wzInfoText ) );
	}
	else
	{
		wchar_t number[16];
		V_snwprintf( number, ARRAYSIZE( number ), L"%d", count );
		const wchar_t *format = g_pVGuiLocalize->Find( "#Humiliation_Count" );
		g_pVGuiLocalize->ConstructString( row.wzInfoText, sizeof( row.wzInfoText ),
			format && *format ? format : L"x%s1", 1, number );
	}
}

CHudTexture *CTFHudDeathNotice::GetWeaponIcon( const char *icon, bool inverted )
{
	if ( CHudTexture *native = GetIcon( icon, inverted ) )
		return native;

	// Prefer SFM's original spellings before consulting the mounted sheets.
	const char *alias = NULL;
	if ( FStrEq( icon, "d_holymackerel" ) )
		alias = "d_holy_mackerel";
	else if ( FStrEq( icon, "d_shortstop" ) )
		alias = "d_short_stop";
	if ( alias )
	{
		if ( CHudTexture *native = GetIcon( alias, inverted ) )
			return native;
	}
	return SfmTf::NoticeAtlasIcon( icon, inverted );
}

void CTFHudDeathNotice::ResolveWeaponIcon( IGameEvent *event, DeathNoticeItem &msg, int custom )
{
	const char *weapon = event->GetString( "weapon", "" );
	const bool inverted = IsGameConsole() ? !msg.bLocalPlayerInvolved : msg.bLocalPlayerInvolved;
	const int attacker = event->GetInt( "attacker" );
	if ( custom == TF_DMG_CUSTOM_SUICIDE )
	{
		const bool assisted = event->GetInt( "userid" ) != attacker;
		const wchar_t *text = g_pVGuiLocalize->Find( assisted ? "#DeathMsg_AssistedSuicide" : "#DeathMsg_Suicide" );
		if ( text )
			V_wcsncpy( msg.wzInfoText, text, sizeof( msg.wzInfoText ) );
		return;
	}

	// Preserve a reflected arrow's attribution even if it hit the head.
	if ( custom == TF_DMG_CUSTOM_BACKSTAB )
	{
		if ( FStrEq( weapon, "sharp_dresser" ) )
			msg.iconDeath = GetWeaponIcon( "d_sharp_dresser_backstab", inverted );
		if ( !msg.iconDeath )
			msg.iconDeath = GetWeaponIcon( "d_backstab", inverted );
	}
	else if ( custom == TF_DMG_CUSTOM_HEADSHOT && Q_strnicmp( weapon, "deflect_", 8 ) )
	{
		if ( FStrEq( weapon, "ambassador" ) )
			msg.iconDeath = GetWeaponIcon( "d_ambassador_headshot", inverted );
		else if ( FStrEq( weapon, "huntsman" ) )
			msg.iconDeath = GetWeaponIcon( "d_huntsman_headshot", inverted );
		if ( !msg.iconDeath )
			msg.iconDeath = GetWeaponIcon( "d_headshot", inverted );
	}
	else if ( custom == TF_DMG_CUSTOM_BURNING && attacker == event->GetInt( "userid" ) )
	{
		msg.iconDeath = GetWeaponIcon( "d_firedeath", inverted );
		msg.wzInfoText[0] = 0;
	}

	// The base HUD has already applied world, vehicle and fall handling.
	if ( !msg.iconDeath && msg.szIcon[0] )
		msg.iconDeath = GetWeaponIcon( msg.szIcon, inverted );
	if ( msg.iconDeath || !weapon[0] )
		return;

	msg.iconDeath = SfmTf::NoticeItemIcon( weapon, engine->GetPlayerForUserID( attacker ) );
	if ( !msg.iconDeath )
	{
		const char *fallback = SfmTf::NoticeFallback( weapon, event->GetInt( "weaponid" ) );
		if ( fallback )
			msg.iconDeath = GetIcon( fallback, inverted );
	}
}
#endif

void CTFHudDeathNotice::ApplySchemeSettings( vgui::IScheme *scheme )
{
	BaseClass::ApplySchemeSettings( scheme );

	m_iconDomination = HudIcons().GetIcon( "leaderboard_dominated" );
}

bool CTFHudDeathNotice::IsVisible( void )
{
	if ( IsTakingAFreezecamScreenshot() )
		return false;

	return BaseClass::IsVisible();
}

void CTFHudDeathNotice::PlayRivalrySounds( int iKillerIndex, int iVictimIndex, int iType )
{
	int iLocalPlayerIndex = GetLocalPlayerIndex();

	//We're not involved in this kill
	if ( iKillerIndex != iLocalPlayerIndex && iVictimIndex != iLocalPlayerIndex )
		return;

	const char *pszSoundName = NULL;

	if ( iType == TF_DEATH_DOMINATION )
	{
		if ( iKillerIndex == iLocalPlayerIndex )
		{
			pszSoundName = "Game.Domination";
		}
		else if ( iVictimIndex == iLocalPlayerIndex )
		{
			pszSoundName = "Game.Nemesis";
		}
	}
	else if ( iType == TF_DEATH_REVENGE )
	{
		pszSoundName = "Game.Revenge";
	}

	CLocalPlayerFilter filter;
	C_BaseEntity::EmitSound( filter, SOUND_FROM_LOCAL_PLAYER, pszSoundName );
}

//-----------------------------------------------------------------------------
// Purpose: Called when a game event happens and a death notice is about to be 
//			displayed.  This method can examine the event and death notice and
//			make game-specific tweaks to it before it is displayed
//-----------------------------------------------------------------------------
void CTFHudDeathNotice::OnGameEvent( IGameEvent *event, DeathNoticeItem &msg )
{
	const char *pszEventName = event->GetName();

	if ( FStrEq( pszEventName, "player_death" ) || FStrEq( pszEventName, "object_destroyed" ) )
	{
		bool bIsObjectDestroyed = FStrEq( pszEventName, "object_destroyed" );
		int iCustomDamage = event->GetInt( "customkill" );
		int iLocalPlayerIndex = GetLocalPlayerIndex();

		// if there was an assister, put both the killer's and assister's names in the death message
		int iAssisterID = engine->GetPlayerForUserID( event->GetInt( "assister" ) );
		const char *assister_name = ( iAssisterID > 0 ? g_PR->GetPlayerName( iAssisterID ) : NULL );
		if ( assister_name )
		{
			char szKillerBuf[MAX_PLAYER_NAME_LENGTH*2];
			Q_snprintf( szKillerBuf, ARRAYSIZE(szKillerBuf), "%s + %s", msg.Killer.szName, assister_name );
			Q_strncpy( msg.Killer.szName, szKillerBuf, ARRAYSIZE( msg.Killer.szName ) );
			if ( iLocalPlayerIndex == iAssisterID )
			{
				msg.bLocalPlayerInvolved = true;
			}
		}

#ifdef SFM_TF_GAME
		// Resolve after local assists, before AddAdditionalMsg can reallocate
		// the vector and invalidate the original notice reference.
		ResolveWeaponIcon( event, msg, iCustomDamage );
#endif
		if ( !bIsObjectDestroyed )
		{
			// if this death involved a player dominating another player or getting revenge on another player, add an additional message
			// mentioning that
			int iKillerID = engine->GetPlayerForUserID( event->GetInt( "attacker" ) );
			int iVictimID = engine->GetPlayerForUserID( event->GetInt( "userid" ) );
		
			if ( event->GetInt( "dominated" ) > 0 )
			{
				AddAdditionalMsg( iKillerID, iVictimID, "#Msg_Dominating" );
				PlayRivalrySounds( iKillerID, iVictimID, TF_DEATH_DOMINATION );
			}
			if ( event->GetInt( "assister_dominated" ) > 0 && ( iAssisterID > 0 ) )
			{
				AddAdditionalMsg( iAssisterID, iVictimID, "#Msg_Dominating" );
				PlayRivalrySounds( iAssisterID, iVictimID, TF_DEATH_DOMINATION );
			}
			if ( event->GetInt( "revenge" ) > 0 ) 
			{
				AddAdditionalMsg( iKillerID, iVictimID, "#Msg_Revenge" );
				PlayRivalrySounds( iKillerID, iVictimID, TF_DEATH_REVENGE );
			}
			if ( event->GetInt( "assister_revenge" ) > 0 && ( iAssisterID > 0 ) ) 
			{
				AddAdditionalMsg( iAssisterID, iVictimID, "#Msg_Revenge" );
				PlayRivalrySounds( iAssisterID, iVictimID, TF_DEATH_REVENGE );
			}
		}
		else
		{
			// if this is an object destroyed message, set the victim name to "<object type> (<owner>)"
			int iObjectType = event->GetInt( "objecttype" );
			if ( iObjectType >= 0 && iObjectType < OBJ_LAST )
			{
				// get the localized name for the object
				char szLocalizedObjectName[MAX_PLAYER_NAME_LENGTH];
				szLocalizedObjectName[ 0 ] = 0;
				const wchar_t *wszLocalizedObjectName = g_pVGuiLocalize->Find( szLocalizedObjectNames[iObjectType] );
				if ( wszLocalizedObjectName )
				{
					g_pVGuiLocalize->ConvertUnicodeToANSI( wszLocalizedObjectName, szLocalizedObjectName, ARRAYSIZE( szLocalizedObjectName ) );
				}
				else
				{
					Warning( "Couldn't find localized object name for '%s'\n", szLocalizedObjectNames[iObjectType] );
					Q_strncpy( szLocalizedObjectName, szLocalizedObjectNames[iObjectType], sizeof( szLocalizedObjectName ) );
				}

				// compose the string
				if ( msg.Victim.szName[0] )
				{
					char szVictimBuf[MAX_PLAYER_NAME_LENGTH*2];
					Q_snprintf( szVictimBuf, ARRAYSIZE(szVictimBuf), "%s (%s)", szLocalizedObjectName, msg.Victim.szName );
					Q_strncpy( msg.Victim.szName, szVictimBuf, ARRAYSIZE( msg.Victim.szName ) );
				}
				else
				{
					Q_strncpy( msg.Victim.szName, szLocalizedObjectName, ARRAYSIZE( msg.Victim.szName ) );
				}
				
			}
			else
			{
				Assert( false ); // invalid object type
			}
		}

#ifndef SFM_TF_GAME
		const wchar_t *pMsg = NULL;
		switch ( iCustomDamage )
		{
		case TF_DMG_CUSTOM_BACKSTAB:
			Q_strncpy( msg.szIcon, "d_backstab", ARRAYSIZE( msg.szIcon ) );
			break;
		case TF_DMG_CUSTOM_HEADSHOT:
			Q_strncpy( msg.szIcon, "d_headshot", ARRAYSIZE( msg.szIcon ) );
			break;
		case TF_DMG_CUSTOM_BURNING:
			// special-case if custom kill is burning; if the attacker is dead we can't get weapon information, so force flamethrower as weapon
			Q_strncpy( msg.szIcon, "d_flamethrower", ARRAYSIZE( msg.szIcon ) );
			msg.wzInfoText[0] = 0;
			break;
		case TF_DMG_CUSTOM_SUICIDE:
			{
				// display a different message if this was suicide, or assisted suicide (suicide w/recent damage, kill awarded to damager)
				bool bAssistedSuicide = event->GetInt( "userid" ) != event->GetInt( "attacker" );
				pMsg = g_pVGuiLocalize->Find( bAssistedSuicide ? "#DeathMsg_AssistedSuicide" : "#DeathMsg_Suicide" );
				if ( pMsg )
				{
					V_wcsncpy( msg.wzInfoText, pMsg, sizeof( msg.wzInfoText ) );
				}			
				break;
			}
		default:
			break;
		}
#endif
	} 
	else if ( FStrEq( "teamplay_point_captured", pszEventName ) || FStrEq( "teamplay_capture_blocked", pszEventName ) || 
		FStrEq( "teamplay_flag_event", pszEventName ) )
	{
		bool bDefense = ( FStrEq( "teamplay_capture_blocked", pszEventName ) || ( FStrEq( "teamplay_flag_event", pszEventName ) &&
			TF_FLAGEVENT_DEFEND == event->GetInt( "eventtype" ) ) );

		const char *szCaptureIcons[] = { "d_redcapture", "d_bluecapture" };
		const char *szDefenseIcons[] = { "d_reddefend", "d_bluedefend" };
		
		int iTeam = msg.Killer.iTeam;
		Assert( iTeam >= FIRST_GAME_TEAM );
		Assert( iTeam < FIRST_GAME_TEAM + TF_TEAM_COUNT );
		if ( iTeam < FIRST_GAME_TEAM || iTeam >= FIRST_GAME_TEAM + TF_TEAM_COUNT )
			return;

		int iIndex = msg.Killer.iTeam - FIRST_GAME_TEAM;
		Assert( iIndex < ARRAYSIZE( szCaptureIcons ) );

		Q_strncpy( msg.szIcon, bDefense ? szDefenseIcons[iIndex] : szCaptureIcons[iIndex], ARRAYSIZE( msg.szIcon ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Adds an additional death message
//-----------------------------------------------------------------------------
void CTFHudDeathNotice::AddAdditionalMsg( int iKillerID, int iVictimID, const char *pMsgKey )
{
	DeathNoticeItem &msg2 = m_DeathNotices[AddDeathNoticeItem()];
	Q_strncpy( msg2.Killer.szName, g_PR->GetPlayerName( iKillerID ), ARRAYSIZE( msg2.Killer.szName ) );
	Q_strncpy( msg2.Victim.szName, g_PR->GetPlayerName( iVictimID ), ARRAYSIZE( msg2.Victim.szName ) );
	const wchar_t *wzMsg =  g_pVGuiLocalize->Find( pMsgKey );
	if ( wzMsg )
	{
		V_wcsncpy( msg2.wzInfoText, wzMsg, sizeof( msg2.wzInfoText ) );
	}
	msg2.iconDeath = m_iconDomination;
	int iLocalPlayerIndex = GetLocalPlayerIndex();
	if ( iLocalPlayerIndex == iVictimID || iLocalPlayerIndex == iKillerID )
	{
		msg2.bLocalPlayerInvolved = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: returns the color to draw text in for this team.  
//-----------------------------------------------------------------------------
Color CTFHudDeathNotice::GetTeamColor( int iTeamNumber )
{
	switch ( iTeamNumber )
	{
	case TF_TEAM_BLUE:
		return m_clrBlueText;
		break;
	case TF_TEAM_RED:
		return m_clrRedText;
		break;
	case TEAM_UNASSIGNED:		
		return Color( 255, 255, 255, 255 );
		break;
	default:
		AssertOnce( false );	// invalid team
		return Color( 255, 255, 255, 255 );
		break;
	}
}
