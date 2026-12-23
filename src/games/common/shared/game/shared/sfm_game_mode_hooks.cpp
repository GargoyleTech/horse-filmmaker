//===========================================================================//
//
// Purpose: Default Game Mode hooks (sfm_game_mode_hooks.h) and the per-DLL registration.
//
//===========================================================================//

#include "cbase.h"
#include "sfm_game_mode_hooks.h"
#include "particles/particles.h"
#include "filesystem.h"
#include "soundemittersystem/isoundemittersystembase.h"
#include "tier1/checksum_crc.h"
#include "tier1/keyvalues.h"
#include "tier1/utlbuffer.h"
#if defined( CLIENT_DLL )
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ISoundEmitterSystemBase *soundemitterbase;

//-----------------------------------------------------------------------------
// Copies of one file name on the GAME path (sfm_game_mode_hooks.h)
//-----------------------------------------------------------------------------
void SfmGetShadowedCopies( const char *pszFile, CUtlVector< CUtlString > &copies )
{
	copies.Purge();
	CUtlVector< CUtlString > all;
	filesystem->FindFileAbsoluteList( all, pszFile, "GAME" );
	if ( all.Count() < 2 )
		return;

	// The copy the name opens is not always the first one listed (the pak01 VPKs of a game
	// folder are searched before every row but listed last), so compare contents.
	CUtlBuffer buf;
	if ( !filesystem->ReadFile( pszFile, "GAME", buf ) )
		return;
	CUtlVector< CRC32_t > seen;
	seen.AddToTail( CRC32_ProcessSingleBuffer( buf.Base(), buf.TellPut() ) );
	for ( int i = 0; i < all.Count(); ++i )
	{
		buf.Purge();
		if ( !filesystem->ReadFile( all[ i ].Get(), NULL, buf ) )
			continue;
		const CRC32_t crc = CRC32_ProcessSingleBuffer( buf.Base(), buf.TellPut() );
		if ( seen.Find( crc ) >= 0 )
			continue;
		seen.AddToTail( crc );
		copies.AddToTail( all[ i ] );
	}
}

void SfmAddShadowedParticleFiles( CUtlVector< CUtlString > &files )
{
	CUtlVector< CUtlString > out;
	CUtlVector< CUtlString > copies;
	for ( int i = 0; i < files.Count(); ++i )
	{
		const char *pszBare = files[ i ].Get();
		if ( *pszBare == '!' )
			++pszBare;
		SfmGetShadowedCopies( pszBare, copies );
		for ( int c = copies.Count(); --c >= 0; )
		{
			bool bListed = false;
			for ( int j = 0; j < out.Count() && !bListed; ++j )
				bListed = !V_stricmp( out[ j ].Get(), copies[ c ].Get() );
			if ( !bListed )
				out.AddToTail( copies[ c ] );
		}
		out.AddToTail( files[ i ] );
	}
	files.Swap( out );
}

int g_nSfmSoundScriptsAdded;
int g_nSfmShadowedSoundScripts;

void SfmLoadAllSoundScripts()
{
	if ( !soundemitterbase || !filesystem )
		return;
	const char *pszManifestName = "scripts/game_sounds_manifest.txt";
	// The manifest the emitter read (the name's copy) first, then every copy in search order.
	CUtlVector< CUtlString > manifests;
	filesystem->FindFileAbsoluteList( manifests, pszManifestName, "GAME" );
	manifests.InsertBefore( 0, CUtlString( pszManifestName ) );

	CUtlVector< CUtlString > done;		// script names whose copies are all handled
	CUtlVector< CUtlString > copies;
	for ( int m = 0; m < manifests.Count(); ++m )
	{
		KeyValues *pManifest = new KeyValues( pszManifestName );
		if ( pManifest->LoadFromFile( filesystem, manifests[ m ].Get(), m ? NULL : "GAME" ) )
		{
			for ( KeyValues *pFile = pManifest->GetFirstSubKey(); pFile; pFile = pFile->GetNextKey() )
			{
				const bool bPreload = !V_stricmp( pFile->GetName(), "preload_file" );
				char szScript[ MAX_PATH ];
				V_strncpy( szScript, pFile->GetString(), sizeof( szScript ) );
				V_FixSlashes( szScript, '/' );
				if ( ( !bPreload && V_stricmp( pFile->GetName(), "precache_file" ) ) || !szScript[0] )
					continue;
				bool bDone = false;
				for ( int j = 0; j < done.Count() && !bDone; ++j )
					bDone = !V_stricmp( done[ j ].Get(), szScript );
				if ( bDone )
					continue;
				done.AddToTail( CUtlString( szScript ) );

				if ( soundemitterbase->FindSoundScript( szScript ) < 0 && filesystem->FileExists( szScript, "GAME" ) )
				{
					soundemitterbase->AddSoundsFromFile( szScript, bPreload );
					++g_nSfmSoundScriptsAdded;
				}
				SfmGetShadowedCopies( szScript, copies );
				for ( int c = 0; c < copies.Count(); ++c )
				{
					if ( soundemitterbase->FindSoundScript( copies[ c ].Get() ) < 0 )
					{
						soundemitterbase->AddSoundsFromFile( copies[ c ].Get(), bPreload );
						++g_nSfmShadowedSoundScripts;
					}
				}
			}
		}
		pManifest->deleteThis();
	}
}

//-----------------------------------------------------------------------------
// Portal 2 and HL2 read every particles/particles_manifest.txt on the GAME path, lowest
// priority first, so a name defined twice resolves to the higher row's copy, and before each
// .pcf the copies of it a higher row hides, so the systems only those define exist too.
//-----------------------------------------------------------------------------
void CSfmGameModeHooks::GetParticleManifests( CUtlVector< CUtlString > &files )
{
	GetAllParticleManifests( files );
	SfmAddShadowedParticleFiles( files );
}

// The game's base manifest is the highest copy only: also every other one on the GAME path.
void CSfmGameModeHooks::OnSoundEmitterInit()
{
	SfmLoadAllSoundScripts();
}

// Constant-initialised (no constructor code runs), so g_pSfmGameModeHooks is valid before any
// dynamic initialiser of this DLL, including a game tree's registration object.
static CSfmGameModeHooks s_DefaultGameModeHooks;
ISfmGameModeHooks *g_pSfmGameModeHooks = &s_DefaultGameModeHooks;

void SfmSetGameModeHooks( ISfmGameModeHooks *pHooks )
{
	// One game tree registers once per DLL. A second registration would make the result depend
	// on static initialisation order.
	Assert( g_pSfmGameModeHooks == &s_DefaultGameModeHooks || !pHooks );
	g_pSfmGameModeHooks = pHooks ? pHooks : &s_DefaultGameModeHooks;
}

//-----------------------------------------------------------------------------
// Diagnostics (sfm_game_mode_hooks.h)
//-----------------------------------------------------------------------------
int g_nSfmGameModeHookCalls[ SFM_HOOK_CALL_COUNT ];
int g_nSfmParticleManifestCount;
#if defined( CLIENT_DLL )
int g_nSfmSoundOriginsAdded;
int g_nSfmItemTintsRecorded;
uint32 g_nSfmLastItemTint;
int g_nSfmViewModelEventsRemapped;
char g_szSfmLastRemappedViewModelEvent[ 96 ];
extern int g_nSfmKeyEvents[ BUTTON_CODE_LAST ];				// cdll_client_int.cpp IN_KeyEvent
extern int g_nSfmKeyEventsSwallowed[ BUTTON_CODE_LAST ];
#endif

static const char *const s_pszHookCallNames[ SFM_HOOK_CALL_COUNT ] =
{
	"OnParticleManifestsParsed",
	"OnSoundEmitterInit",
	"UseViewModelPitchOffset.calls",
	"OnKeyEvent",
	"OnKeyEvent.swallowed",
	"OnPostDataUpdate",
	"GetSoundSpatialization",
	"GetRecordedItemTint",
	"RemapViewModelParticleEvent",
	"OnViewModelDrawn",
	"LookupViewModelAttachment",
	"WeaponActivityUsesWorldModel.calls",
};

// Appends one line to sfm-movie.log (the editor's log, in the working directory):
// [SFM hooks] <when> <client|server> impl=<name> <hook>=<value or call count> ... [detail]
extern "C" __declspec( dllexport ) void SfmGameModeHooksReport( const char *pszWhen )
{
	ISfmGameModeHooks *pHooks = SfmGameModeHooks();
	// What the default reads (every particles_manifest.txt, plus the .pcf copies a higher row
	// hides), to compare the game's list with.
	CUtlVector< CUtlString > all;
	GetAllParticleManifests( all );
	SfmAddShadowedParticleFiles( all );
	char szLine[ 2048 ];
	int nLen = V_snprintf( szLine, sizeof( szLine ), "[SFM hooks] %s %s impl=%s manifests=%d manifests_all=%d UseViewModelPitchOffset=%d",
		pszWhen && *pszWhen ? pszWhen : "report",
#if defined( CLIENT_DLL )
		"client",
#else
		"server",
#endif
		pHooks->GetName(), g_nSfmParticleManifestCount, all.Count(), pHooks->UseViewModelPitchOffset() ? 1 : 0 );
#if defined( CLIENT_DLL )
	// The last remapped viewmodel event's options as one token (spaces as '|', "-" for none).
	char szFired[ sizeof( g_szSfmLastRemappedViewModelEvent ) ];
	V_strncpy( szFired, g_szSfmLastRemappedViewModelEvent[0] ? g_szSfmLastRemappedViewModelEvent : "-", sizeof( szFired ) );
	for ( char *p = szFired; *p; ++p ) if ( *p == ' ' ) *p = '|';
	nLen += V_snprintf( szLine + nLen, sizeof( szLine ) - nLen, " ShouldDrawDropdownConsole=%d WantsPaintmapRender=%d"
		" GetSoundSpatialization.origins=%d GetRecordedItemTint.tinted=%d GetRecordedItemTint.last=0x%06x"
		" RemapViewModelParticleEvent.changed=%d RemapViewModelParticleEvent.fired=%s",
		pHooks->ShouldDrawDropdownConsole() ? 1 : 0, pHooks->WantsPaintmapRender() ? 1 : 0,
		g_nSfmSoundOriginsAdded, g_nSfmItemTintsRecorded, g_nSfmLastItemTint,
		g_nSfmViewModelEventsRemapped, szFired );
	// Burn overlay of a TF player skin as an unbound (puppet) draw sees it: BurnLevel writes 0 at
	// Init, so the VMT's $detailblendfactor .01 never shows. -1 when the material is not available.
	float flBurnBlend = -1.0f;
	IMaterial *pScout = materials->FindMaterial( "models/player/scout/scout_red", TEXTURE_GROUP_MODEL, false );
	if ( pScout && !pScout->IsErrorMaterial() )
	{
		bool bFound = false;
		IMaterialVar *pVar = pScout->FindVar( "$detailblendfactor", &bFound, false );
		if ( bFound && pVar )
			flBurnBlend = pVar->GetFloatValue();
	}
	nLen += V_snprintf( szLine + nLen, sizeof( szLine ) - nLen, " BurnLevel.scout_red=%.3f", flBurnBlend );
#else
	nLen += V_snprintf( szLine + nLen, sizeof( szLine ) - nLen, " WeaponActivityUsesWorldModel=%d",
		pHooks->WeaponActivityUsesWorldModel() ? 1 : 0 );
#endif
	for ( int i = 0; i < SFM_HOOK_CALL_COUNT; ++i )
	{
		nLen += V_snprintf( szLine + nLen, sizeof( szLine ) - nLen, " %s=%d", s_pszHookCallNames[ i ], g_nSfmGameModeHookCalls[ i ] );
	}
#if defined( CLIENT_DLL )
	// Per key (ButtonCode_t number) that reached OnKeyEvent: "OnKeyEvent.key<code>=<calls>/<swallowed>".
	for ( int i = 0; i < BUTTON_CODE_LAST && nLen < (int)sizeof( szLine ) - 64; ++i )
	{
		if ( g_nSfmKeyEvents[ i ] )
		{
			nLen += V_snprintf( szLine + nLen, sizeof( szLine ) - nLen, " OnKeyEvent.key%d=%d/%d", i, g_nSfmKeyEvents[ i ], g_nSfmKeyEventsSwallowed[ i ] );
		}
	}
#endif
	nLen += V_snprintf( szLine + nLen, sizeof( szLine ) - nLen, " SoundScripts.added=%d SoundScripts.shadowed=%d sounds=%d",
		g_nSfmSoundScriptsAdded, g_nSfmShadowedSoundScripts, soundemitterbase ? soundemitterbase->GetSoundCount() : -1 );
	char szDetail[ 512 ];
	pHooks->GetTraceDetail( szDetail, sizeof( szDetail ) );
	V_snprintf( szLine + nLen, sizeof( szLine ) - nLen, "%s", szDetail );

	if ( FILE *pFile = fopen( "sfm-movie.log", "a" ) )
	{
		fprintf( pFile, "%s\n", szLine );
		fclose( pFile );
	}
}
