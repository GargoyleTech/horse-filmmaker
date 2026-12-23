//===========================================================================//
//
// Purpose: TF Game Mode hooks (sfm_game_mode_hooks.h), registered by both TF profiles.
//
// tf and tf_movies share this unit. The modern TF Game Mode (src/games/tf2/modern and
// src/games/tf2/inventory: weapon sounds, particle packs, viewmodel weapon attachments, live
// inventory) is linked only into the tf profile (SFM_TF_GAME); tf_movies keeps the original
// weapon classes and gets the TF-wide part only. The profile split is CMake's (which sources a
// target links), so it stays compile-time here, in the game tree, and never in common code.
//
//===========================================================================//

#include "cbase.h"
#include "sfm_game_mode_hooks.h"
#include "particles/particles.h"
#if !defined( CLIENT_DLL )
#include "teamplayroundbased_gamerules.h"
#include "multiplay_gamerules.h"
#endif

#if defined( SFM_TF_GAME )
#include "weapon_sounds.h"
#include "weapon_particles.h"
#if defined( CLIENT_DLL )
#include "c_baseanimating.h"
#include "cl_animevent.h"
#include "inventory.h"
#include "weapon_attachment.h"
#endif
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if defined( CLIENT_DLL )
extern ConVar hud_freezecamhide;
extern bool IsTakingAFreezecamScreenshot();
#if defined( SFM_TF_GAME )
extern bool ToolFramework_IsGameInputEnabled();
// Trace evidence of what the key fallbacks' commands did (GetTraceDetail).
extern int g_nSfmTfInspectPresses;	// tf_input_main.cpp: +inspect ran
extern int SfmTfLoadoutVisible();	// backpack.cpp: open_charinfo_direct's loadout panel is up
extern int SfmTfActionSent();		// backpack.cpp: +use_action_slot_item sent sfm_tf_action_down
#endif
#elif defined( SFM_TF_GAME )
int g_nSfmTfActionReceived = 0;		// tf_player.cpp: sfm_tf_action_down reached the server
#endif

class CTFGameModeHooks : public CSfmGameModeHooks
{
public:
	virtual const char *GetName()
	{
#if defined( SFM_TF_GAME )
		return "tf";
#else
		return "tf_movies";
#endif
	}

#if defined( SFM_TF_GAME )
	virtual void GetTraceDetail( char *pszBuf, int nBufSize )
	{
#if defined( CLIENT_DLL )
		// The drink options with spaces as '|', so each stays one token.
		char szFrom[ 96 ], szTo[ 96 ];
		V_strncpy( szFrom, m_szDrinkFrom[0] ? m_szDrinkFrom : "-", sizeof( szFrom ) );
		V_strncpy( szTo, m_szDrinkTo[0] ? m_szDrinkTo : "-", sizeof( szTo ) );
		for ( char *p = szFrom; *p; ++p ) if ( *p == ' ' ) *p = '|';
		for ( char *p = szTo; *p; ++p ) if ( *p == ' ' ) *p = '|';
		V_snprintf( pszBuf, nBufSize, " tf.key_charinfo=%d tf.key_inspect=%d tf.key_action=%d"
			" tf.loadout_visible=%d tf.inspect_presses=%d tf.action_sent=%d"
			" tf.drink_events=%d tf.drink_remaps=%d tf.drink_from=%s tf.drink_to=%s"
			" tf.tint_calls=%d tf.tint_owned=%d tf.tint_returned=%d tf.tint_last=0x%06x",
			m_nKeyCommands[ KEY_CMD_CHARINFO ], m_nKeyCommands[ KEY_CMD_INSPECT ], m_nKeyCommands[ KEY_CMD_ACTION ],
			SfmTfLoadoutVisible(), g_nSfmTfInspectPresses, SfmTfActionSent(),
			m_nDrinkEvents, m_nDrinkRemaps, szFrom, szTo, m_nTintCalls, m_nTintOwned, m_nTintReturned, m_nTintLast );
#else
		CTeamplayRoundBasedRules *pRules = dynamic_cast< CTeamplayRoundBasedRules * >( GameRules() );
		V_snprintf( pszBuf, nBufSize, " tf.action_received=%d tf.waiting_for_players=%d tf.waitingforplayers_cancel=%d",
			g_nSfmTfActionReceived, pRules ? ( pRules->IsInWaitingForPlayers() ? 1 : 0 ) : -1, mp_waitingforplayers_cancel.GetInt() );
#endif
	}
#endif

	// The TF profiles read only the first particles_manifest.txt, SFM's TF manifest.
	// ParticleEffectNames is 12 bits (4096 names) in every game, but the tf profile mounts retail
	// TF2, whose manifest marks most of its .pcf files always-precached; Valve's SDK 2013 TF2
	// needed a 13-bit table for them, so reading every manifest could overflow the table. Widen
	// this only after counting the combined always-precached systems (or once particles are
	// recorded by name, REPORT T0-03); then this override goes and TF reads what every game reads.
	virtual void GetParticleManifests( CUtlVector< CUtlString > &files )
	{
		GetParticleManifest( files );
	}

#if defined( CLIENT_DLL )
	// The freeze-cam screenshot hides the console with the HUD.
	virtual bool ShouldDrawDropdownConsole()
	{
		return !( hud_freezecamhide.GetBool() && IsTakingAFreezecamScreenshot() );
	}
#endif

#if defined( SFM_TF_GAME )
	// Client (CParticleMgr::Init) and server (DLLInit) supplement the same manifest list with the
	// weapon packs. The client additionally imports the Halloween/items_demo packs (model-event
	// effects the server never dispatches by name), so the dictionaries are a client superset.
	virtual void OnParticleManifestsParsed( const CUtlVector< CUtlString > &files )
	{
		SfmTf::LoadWeaponParticles( &files );
	}

	virtual void OnSoundEmitterInit()
	{
		SfmTf::PrepareWeaponSounds();
	}

#if defined( CLIENT_DLL )
	virtual bool OnKeyEvent( int eventcode, ButtonCode_t keynum, const char *pszCurrentBinding )
	{
		if ( ( pszCurrentBinding && *pszCurrentBinding ) || !engine->IsInGame() )
			return false;

		if ( keynum == KEY_M )
		{
			if ( eventcode )
			{
				++m_nKeyCommands[ KEY_CMD_CHARINFO ];
				engine->ClientCmd_Unrestricted( "open_charinfo_direct" );
			}
			return true;
		}

		// SFM's default TF config predates these commands. Respect the user's bindings without
		// writing or replacing any keys in config.cfg.
		if ( ToolFramework_IsGameInputEnabled() && !engine->IsPlayingDemo() )
		{
			if ( keynum == KEY_F && !engine->Key_LookupBinding( "+inspect" ) )
			{
				m_nKeyCommands[ KEY_CMD_INSPECT ] += eventcode ? 1 : 0;
				engine->ClientCmd_Unrestricted( eventcode ? "+inspect" : "-inspect" );
				return true;
			}
			if ( keynum == KEY_H && !engine->Key_LookupBinding( "+use_action_slot_item" ) )
			{
				m_nKeyCommands[ KEY_CMD_ACTION ] += eventcode ? 1 : 0;
				engine->ClientCmd_Unrestricted( eventcode ? "+use_action_slot_item" : "-use_action_slot_item" );
				return true;
			}
		}
		return false;
	}

	// Key-down dispatches of each fallback (trace).
	enum { KEY_CMD_CHARINFO, KEY_CMD_INSPECT, KEY_CMD_ACTION, KEY_CMD_COUNT };
	int m_nKeyCommands[ KEY_CMD_COUNT ] = {};

	// Tint of the local player's painted wearables (live inventory).
	virtual uint32 GetRecordedItemTint( C_BaseAnimating *pEntity )
	{
		// Trace: calls that reached this override, props of the local player it looked up, and
		// the non-zero tints it returned (the last one's RGB).
		++m_nTintCalls;
		C_BaseEntity *pOwner = pEntity->GetOwnerEntity();
		if ( !pEntity->IsProp() || !pOwner || pOwner->entindex() != SfmTf::LocalPlayerIndex() )
			return 0;
		++m_nTintOwned;
		const uint32 tint = SfmTf::WearableTint( pEntity->entindex(), pEntity->GetModelIndex() );
		if ( tint )
		{
			++m_nTintReturned;
			m_nTintLast = tint;
		}
		return tint;
	}
	int m_nTintCalls = 0, m_nTintOwned = 0, m_nTintReturned = 0;
	uint32 m_nTintLast = 0;

	// The Scout shares one draw event across drinks and jars.
	virtual const char *RemapViewModelParticleEvent( C_BaseViewModel *pViewModel, int eventNum, const char *pszOptions, char *pBuffer, int nBufferSize )
	{
		static const char s_szDrink[] = "energydrink_splash";
		const int nDrink = sizeof( s_szDrink ) - 1;
		if ( ( eventNum != AE_CL_CREATE_PARTICLE_EFFECT && eventNum != AE_CL_STOP_PARTICLE_EFFECT ) ||
			!pszOptions || V_strnicmp( pszOptions, s_szDrink, nDrink ) ||
			( pszOptions[nDrink] && pszOptions[nDrink] != ' ' ) )
		{
			return pszOptions;
		}

		// Trace: the shared event, and what the last one became.
		++m_nDrinkEvents;
		V_strncpy( m_szDrinkFrom, pszOptions, sizeof( m_szDrinkFrom ) );
		V_strncpy( m_szDrinkTo, pszOptions, sizeof( m_szDrinkTo ) );

		const char *pszEffect = SfmTf::DrinkParticle( pViewModel );
		if ( !pszEffect )
			return pszOptions;

		V_snprintf( pBuffer, nBufferSize, "%s%s", pszEffect, pszOptions + nDrink );
		++m_nDrinkRemaps;
		V_strncpy( m_szDrinkTo, pBuffer, sizeof( m_szDrinkTo ) );
		return pBuffer;
	}
	int m_nDrinkEvents = 0, m_nDrinkRemaps = 0;
	char m_szDrinkFrom[ 96 ] = {}, m_szDrinkTo[ 96 ] = {};

	virtual void OnViewModelDrawn( C_BaseViewModel *pViewModel, int flags, const RenderableInstance_t &instance )
	{
		SfmTf::DrawWeapon( pViewModel, flags, instance );
	}

	virtual int LookupViewModelAttachment( C_BaseViewModel *pViewModel, const char *pszName )
	{
		return SfmTf::WeaponAttachmentIndex( pViewModel, pszName );
	}

	virtual C_BaseAnimating *GetViewModelAttachmentOwner( C_BaseViewModel *pViewModel, int &number )
	{
		return SfmTf::WeaponAttachmentOwner( pViewModel, number );
	}
#endif // CLIENT_DLL
#else
	// tf_movies reads only the emitter's base manifest (SFM's tf_movies one, first on its GAME
	// path), as before: the default (SfmLoadAllSoundScripts) is for Portal 2 and HL2, whose own
	// manifest now comes first and hides SFM's. The TF profiles' search order is unchanged.
	virtual void OnSoundEmitterInit() {}
#endif // SFM_TF_GAME
};

static CTFGameModeHooks s_TFGameModeHooks;
static CSfmGameModeHooksRegistration s_RegisterTFGameModeHooks( &s_TFGameModeHooks );

#if defined( SFM_TF_GAME ) && !defined( CLIENT_DLL )
#include "multiplay_gamerules.h"

//-----------------------------------------------------------------------------
// Modern TF Game Mode skips the waiting-for-players period by default: a listen server with one
// player would otherwise sit in it on every map load. mp_waitingforplayers_cancel defaults to 1
// here, and CTeamplayRoundBasedRules::CheckWaitingForPlayers reverts it to its default after each
// cancel, so it stays in effect for every round. "mp_waitingforplayers_cancel 0" restores waiting.
// Game systems initialise after the DLL registered its ConVars.
//-----------------------------------------------------------------------------
class CTFSkipWaitingForPlayers : public CAutoGameSystem
{
public:
	CTFSkipWaitingForPlayers() : CAutoGameSystem( "CTFSkipWaitingForPlayers" ) {}

	virtual bool Init()
	{
		mp_waitingforplayers_cancel.SetDefault( "1" );
		mp_waitingforplayers_cancel.Revert();
		return true;
	}
};
static CTFSkipWaitingForPlayers s_TFSkipWaitingForPlayers;
#endif
