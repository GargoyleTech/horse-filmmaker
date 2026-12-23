//===========================================================================//
//
// Purpose: Game Mode hooks: the runtime seam between common code and a game tree.
//
// Common code (src/games/common) is the single implementation of everything the editor,
// recording, playback and rendering depend on. Where a game's live Game Mode genuinely behaves
// differently (TF key fallbacks, Portal 2 teleport fix-up, TF weapon attachments, ...) common
// code calls through ISfmGameModeHooks instead of testing SFM_TF_GAME / TF_DLL / PORTAL. The
// default implementation (CSfmGameModeHooks, sfm_game_mode_hooks.cpp) is what every game gets
// unless its tree registers a derived class.
//
// Registration: one object per DLL, at static initialisation, so it is in place before any
// IGameSystem, CHLClient::Init or DLLInit runs:
//
//     static CMyGameModeHooks s_Hooks;
//     static CSfmGameModeHooksRegistration s_Register( &s_Hooks );
//
// Rules for adding a hook:
//  - Only Game Mode behaviour goes through here. Anything that changes what is recorded, how a
//    recording plays back or how a frame renders must be one implementation in common.
//    A hook may supply Game Mode DATA to a common recording path (GetRecordedItemTint), but the
//    recorded key and its playback are common.
//  - Network table layout is compile-time (SendTable/RecvTable are static) and cannot be a hook;
//    those keeps stay under TF_DLL etc., each with a comment at its site saying why.
//  - Client-only and server-only hooks are separated with CLIENT_DLL. Each DLL is built with one
//    side, so the vtable is consistent within a DLL.
//
//===========================================================================//

#ifndef SFM_GAME_MODE_HOOKS_H
#define SFM_GAME_MODE_HOOKS_H
#ifdef _WIN32
#pragma once
#endif

#include "inputsystem/ButtonCode.h"
#include "tier0/platform.h"
#include "tier1/utlvector.h"
#include "tier1/utlstring.h"

struct SpatializationInfo_t;
struct RenderableInstance_t;

#if defined( CLIENT_DLL )
class C_BaseAnimating;
class C_BaseViewModel;
#endif

abstract_class ISfmGameModeHooks
{
public:
	//-------------------------------------------------------------------------
	// Diagnostics (SfmGameModeHooksReport below)
	//-------------------------------------------------------------------------

	// Implementation name: "default", "tf", "tf_movies" or "portal2".
	virtual const char *GetName() = 0;

	// Game-specific evidence for the trace report as " key=value" pairs (TF: what its key
	// fallbacks dispatched and what that did). Writes an empty string when there is none.
	virtual void GetTraceDetail( char *pszBuf, int nBufSize ) = 0;

	//-------------------------------------------------------------------------
	// Shared (client and server)
	//-------------------------------------------------------------------------

	// Particle manifests this game resolves definitions from (client and server must agree:
	// the always-precached systems fill the networked ParticleEffectNames table). Default: every
	// particles/particles_manifest.txt on the GAME path, plus the copies of their .pcf files that
	// a higher row hides (SfmAddShadowedParticleFiles).
	virtual void GetParticleManifests( CUtlVector< CUtlString > &files ) = 0;

	// After ParseParticleEffects read the manifests: supplement Game Mode particle packs. Called on
	// both sides with the same list, so both dictionaries match.
	virtual void OnParticleManifestsParsed( const CUtlVector< CUtlString > &files ) = 0;

	// CSoundEmitterSystem::Init, after the base sound manifest, before level precaching. Default:
	// every scripts/game_sounds_manifest.txt on the GAME path (SfmLoadAllSoundScripts).
	virtual void OnSoundEmitterInit() = 0;

	// CBaseViewModel::CalcViewModelLag: Valve's pitch-dependent viewmodel offset. Live view only
	// (recordings store the resulting viewmodel transform). Portal turns it off: floor/wall
	// portals change pitch abruptly and the offset pops.
	virtual bool UseViewModelPitchOffset() = 0;

#if defined( CLIENT_DLL )
	//-------------------------------------------------------------------------
	// Client
	//-------------------------------------------------------------------------

	// CHLClient::IN_KeyEvent, before the input system. Return true to swallow the key.
	virtual bool OnKeyEvent( int eventcode, ButtonCode_t keynum, const char *pszCurrentBinding ) = 0;

	// CHLClient::ShouldDrawDropdownConsole.
	virtual bool ShouldDrawDropdownConsole() = 0;

	// CHLClient::Init, before the game systems: true if this game's content paints surfaces
	// (engine paintmaps). The paint renderer itself is the engine's, identical in every game.
	virtual bool WantsPaintmapRender() = 0;

	// FRAME_NET_UPDATE_POSTDATAUPDATE_END, before prediction copies pristine data.
	virtual void OnPostDataUpdate() = 0;

	// CHLClient::GetSoundSpatialization: extra listener-relative origins (Portal: through portals).
	virtual void GetSoundSpatialization( SpatializationInfo_t &info ) = 0;

	// Recording: RGB tint (0 = none) of a Game Mode item the entity shows. Common code writes it
	// as "sfm_item_tint" for every game; playback is common.
	virtual uint32 GetRecordedItemTint( C_BaseAnimating *pEntity ) = 0;

	// Viewmodel particle event (AE_CL_CREATE/STOP_PARTICLE_EFFECT) options rewrite. Return
	// pszOptions unchanged, or a rewritten string stored in pBuffer.
	virtual const char *RemapViewModelParticleEvent( C_BaseViewModel *pViewModel, int eventNum, const char *pszOptions, char *pBuffer, int nBufferSize ) = 0;

	// After C_BaseViewModel::DrawModel drew the hands (STUDIO_RENDER only): Game Mode items
	// attached to the hands that the viewmodel itself does not draw.
	virtual void OnViewModelDrawn( C_BaseViewModel *pViewModel, int flags, const RenderableInstance_t &instance ) = 0;

	// Viewmodel attachments provided by a Game Mode item attached to the hands. LookupAttachment
	// returns > 0 for a handled name; GetAttachmentOwner returns the entity that resolves the
	// (possibly remapped) attachment number, or NULL to use the viewmodel's own.
	virtual int LookupViewModelAttachment( C_BaseViewModel *pViewModel, const char *pszName ) = 0;
	virtual C_BaseAnimating *GetViewModelAttachmentOwner( C_BaseViewModel *pViewModel, int &number ) = 0;
#else
	//-------------------------------------------------------------------------
	// Server
	//-------------------------------------------------------------------------

	// CBaseCombatWeapon::SetActivity: select the activity's sequence on the world model and leave
	// the view model set afterwards (Valve's Portal weapon behaviour).
	virtual bool WeaponActivityUsesWorldModel() = 0;
#endif
};

//-----------------------------------------------------------------------------
// Default behaviour of every game. Game trees derive from this and override what differs.
//-----------------------------------------------------------------------------
class CSfmGameModeHooks : public ISfmGameModeHooks
{
public:
	virtual const char *GetName() { return "default"; }
	virtual void GetTraceDetail( char *pszBuf, int nBufSize ) { if ( nBufSize > 0 ) *pszBuf = 0; }
	virtual void GetParticleManifests( CUtlVector< CUtlString > &files );
	virtual void OnParticleManifestsParsed( const CUtlVector< CUtlString > &files ) {}
	virtual void OnSoundEmitterInit();
	virtual bool UseViewModelPitchOffset() { return true; }

#if defined( CLIENT_DLL )
	virtual bool OnKeyEvent( int eventcode, ButtonCode_t keynum, const char *pszCurrentBinding ) { return false; }
	virtual bool ShouldDrawDropdownConsole() { return true; }
	virtual bool WantsPaintmapRender() { return false; }
	virtual void OnPostDataUpdate() {}
	virtual void GetSoundSpatialization( SpatializationInfo_t &info ) {}
	virtual uint32 GetRecordedItemTint( C_BaseAnimating *pEntity ) { return 0; }
	virtual const char *RemapViewModelParticleEvent( C_BaseViewModel *pViewModel, int eventNum, const char *pszOptions, char *pBuffer, int nBufferSize ) { return pszOptions; }
	virtual void OnViewModelDrawn( C_BaseViewModel *pViewModel, int flags, const RenderableInstance_t &instance ) {}
	virtual int LookupViewModelAttachment( C_BaseViewModel *pViewModel, const char *pszName ) { return 0; }
	virtual C_BaseAnimating *GetViewModelAttachmentOwner( C_BaseViewModel *pViewModel, int &number ) { return NULL; }
#else
	virtual bool WeaponActivityUsesWorldModel() { return false; }
#endif
};

//-----------------------------------------------------------------------------
// The hooks of this DLL: the registered object, or the common default. Never NULL, also during
// static initialisation (the default is constant-initialised).
//-----------------------------------------------------------------------------
extern ISfmGameModeHooks *g_pSfmGameModeHooks;

inline ISfmGameModeHooks *SfmGameModeHooks()
{
	return g_pSfmGameModeHooks;
}

// Install a game tree's hooks. One registration per DLL (asserts on a second one).
void SfmSetGameModeHooks( ISfmGameModeHooks *pHooks );

//-----------------------------------------------------------------------------
// Files several mounted games ship under one name. SFM mounts its own content (tf_movies, tf,
// hl2, ...) and the profile's retail game together, and the Portal 2 and HL2 profiles put the
// game's rows first: a name such as scripts/game_sounds_player.txt or particles/explosion.pcf
// reaches the game's copy, and SFM's copy (sfm_vo, the TF sounds, tf_movies' effects) is hidden;
// the TF profiles are the other way round. Data whose definitions merge by name (sound entries,
// particle systems) loads the hidden copies too, the higher copy keeping every name it defines.
//-----------------------------------------------------------------------------

// Every other distinct copy of pszFile on the GAME path than the one the name opens, highest
// priority first, as absolute names (FindFileAbsoluteList's form, "<vpk>\<file>" for a VPK
// member, which ReadFile and KeyValues::LoadFromFile open again). A copy whose bytes equal the
// opened file's or an earlier copy's is left out, so identical files load once.
void SfmGetShadowedCopies( const char *pszFile, CUtlVector< CUtlString > &copies );

// Before each .pcf in a manifest list (lowest priority first; a later file replaces the systems
// it defines again), its hidden copies, lowest first, so a system only a hidden copy defines is
// available and every other one resolves as before. The copies are not marked '!': they add no
// always-precached names to the networked ParticleEffectNames table.
void SfmAddShadowedParticleFiles( CUtlVector< CUtlString > &files );

// Every scripts/game_sounds_manifest.txt on the GAME path, highest first: each script is loaded
// by name (the highest copy) unless the emitter has it, then its hidden copies by absolute name.
// The emitter keeps a sound's first definition, so a hidden copy only adds the names the higher
// copies lack. Client and server share the emitter; the second call finds everything loaded.
void SfmLoadAllSoundScripts();
extern int g_nSfmSoundScriptsAdded;			// scripts SfmLoadAllSoundScripts loaded by name
extern int g_nSfmShadowedSoundScripts;		// hidden copies it loaded by absolute name

struct CSfmGameModeHooksRegistration
{
	explicit CSfmGameModeHooksRegistration( ISfmGameModeHooks *pHooks ) { SfmSetGameModeHooks( pHooks ); }
};

//-----------------------------------------------------------------------------
// Diagnostics: how often each call site reached its hook in this DLL. Plain counters, cheap
// enough to stay on. SfmGameModeHooksReport (exported by client.dll and server.dll) appends one
// "[SFM hooks]" line with the implementation name, the hook values and these counters to
// sfm-movie.log; the editor calls it on entering and leaving Game Mode when started with
// -sfm_trace_hooks or SFM_TRACE_HOOKS=1 (tests/game_mode_hooks.py).
//-----------------------------------------------------------------------------
enum SfmGameModeHookCall_t
{
	SFM_HOOK_PARTICLE_MANIFESTS_PARSED,
	SFM_HOOK_SOUND_EMITTER_INIT,
	SFM_HOOK_VIEWMODEL_PITCH_OFFSET,
	SFM_HOOK_KEY_EVENT,
	SFM_HOOK_KEY_SWALLOWED,
	SFM_HOOK_POST_DATA_UPDATE,
	SFM_HOOK_SOUND_SPATIALIZATION,
	SFM_HOOK_ITEM_TINT,
	SFM_HOOK_VIEWMODEL_PARTICLE_EVENT,
	SFM_HOOK_VIEWMODEL_DRAWN,
	SFM_HOOK_VIEWMODEL_ATTACHMENT,
	SFM_HOOK_WEAPON_ACTIVITY,
	SFM_HOOK_CALL_COUNT
};

extern int g_nSfmGameModeHookCalls[ SFM_HOOK_CALL_COUNT ];
extern int g_nSfmParticleManifestCount;	// particle files in the last GetParticleManifests list
#if defined( CLIENT_DLL )
// What the client hooks returned (call sites in common code), for the trace report.
extern int g_nSfmSoundOriginsAdded;		// GetSoundSpatialization: listener origins appended in total
extern int g_nSfmItemTintsRecorded;		// GetRecordedItemTint: non-zero tints written as sfm_item_tint
extern uint32 g_nSfmLastItemTint;		// the last of those
extern int g_nSfmViewModelEventsRemapped;	// RemapViewModelParticleEvent: events fired with rewritten options
extern char g_szSfmLastRemappedViewModelEvent[ 96 ];	// the options the last of those fired with
#endif

inline void SfmCountGameModeHook( SfmGameModeHookCall_t call )
{
	++g_nSfmGameModeHookCalls[ call ];
}

#endif // SFM_GAME_MODE_HOOKS_H
