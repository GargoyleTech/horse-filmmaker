// Runtime seam between common code and per-game Live Game Mode hooks.
// Each game DLL registers one derived CSfmGameModeHooks statically before Init.
// Recording, playback, and rendering stay in common; only live behavior goes here.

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

	// Game-specific " key=value" pairs for the trace report (empty if none).
	virtual void GetTraceDetail( char *pszBuf, int nBufSize ) = 0;

	//-------------------------------------------------------------------------
	// Shared (client and server)
	//-------------------------------------------------------------------------

	// Particle manifests to load (must match on client and server for ParticleEffectNames).
	// Default: all particles_manifest.txt on GAME plus shadowed .pcf copies.
	virtual void GetParticleManifests( CUtlVector< CUtlString > &files ) = 0;

	// Called on both sides after parsing manifests to load extra Game Mode particle packs.
	virtual void OnParticleManifestsParsed( const CUtlVector< CUtlString > &files ) = 0;

	// Called in CSoundEmitterSystem::Init after the base manifest, before level precaching.
	virtual void OnSoundEmitterInit() = 0;

	// Pitch-dependent viewmodel lag offset (live view only; Portal disables it due to portal pitch snaps).
	virtual bool UseViewModelPitchOffset() = 0;

#if defined( CLIENT_DLL )
	//-------------------------------------------------------------------------
	// Client
	//-------------------------------------------------------------------------

	// CHLClient::IN_KeyEvent, before the input system. Return true to swallow the key.
	virtual bool OnKeyEvent( int eventcode, ButtonCode_t keynum, const char *pszCurrentBinding ) = 0;

	// CHLClient::ShouldDrawDropdownConsole.
	virtual bool ShouldDrawDropdownConsole() = 0;

	// True if this game uses engine paintmaps.
	virtual bool WantsPaintmapRender() = 0;

	// FRAME_NET_UPDATE_POSTDATAUPDATE_END, before prediction copies pristine data.
	virtual void OnPostDataUpdate() = 0;

	// CHLClient::GetSoundSpatialization: extra listener-relative origins (Portal: through portals).
	virtual void GetSoundSpatialization( SpatializationInfo_t &info ) = 0;

	// RGB tint (0 = none) written as "sfm_item_tint" when recording.
	virtual uint32 GetRecordedItemTint( C_BaseAnimating *pEntity ) = 0;

	// Viewmodel particle event (AE_CL_CREATE/STOP_PARTICLE_EFFECT) options rewrite. Return
	// pszOptions unchanged, or a rewritten string stored in pBuffer.
	virtual const char *RemapViewModelParticleEvent( C_BaseViewModel *pViewModel, int eventNum, const char *pszOptions, char *pBuffer, int nBufferSize ) = 0;

	// After drawing viewmodel hands (STUDIO_RENDER): draw attached Game Mode items.
	virtual void OnViewModelDrawn( C_BaseViewModel *pViewModel, int flags, const RenderableInstance_t &instance ) = 0;

	// Resolve attachments owned by items attached to viewmodel hands (NULL = use viewmodel).
	virtual int LookupViewModelAttachment( C_BaseViewModel *pViewModel, const char *pszName ) = 0;
	virtual C_BaseAnimating *GetViewModelAttachmentOwner( C_BaseViewModel *pViewModel, int &number ) = 0;
#else
	//-------------------------------------------------------------------------
	// Server
	//-------------------------------------------------------------------------

	// Select activity sequence on the world model before setting the viewmodel (Portal).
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

// Registered hooks or the constant-initialized default (never NULL, even during static init).
extern ISfmGameModeHooks *g_pSfmGameModeHooks;

inline ISfmGameModeHooks *SfmGameModeHooks()
{
	return g_pSfmGameModeHooks;
}

// Install a game tree's hooks. One registration per DLL (asserts on a second one).
void SfmSetGameModeHooks( ISfmGameModeHooks *pHooks );

// Helpers for files shipped under the same name across multiple mounted games.

// Distinct lower-priority copies of pszFile on GAME as absolute names (highest priority first).
void SfmGetShadowedCopies( const char *pszFile, CUtlVector< CUtlString > &copies );

// Insert shadowed .pcf copies (unmarked, no extra precaches) before each entry in lowest-first order.
void SfmAddShadowedParticleFiles( CUtlVector< CUtlString > &files );

// Load every scripts/game_sounds_manifest.txt on GAME plus shadowed copies (first definition wins).
void SfmLoadAllSoundScripts();
extern int g_nSfmSoundScriptsAdded;			// scripts SfmLoadAllSoundScripts loaded by name
extern int g_nSfmShadowedSoundScripts;		// hidden copies it loaded by absolute name

struct CSfmGameModeHooksRegistration
{
	explicit CSfmGameModeHooksRegistration( ISfmGameModeHooks *pHooks ) { SfmSetGameModeHooks( pHooks ); }
};

// Per-DLL hook counters logged by SfmGameModeHooksReport when -sfm_trace_hooks / SFM_TRACE_HOOKS=1.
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
