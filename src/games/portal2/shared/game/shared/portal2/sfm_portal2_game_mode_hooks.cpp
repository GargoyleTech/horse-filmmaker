//===========================================================================//
//
// Purpose: Portal 2 Game Mode hooks (sfm_game_mode_hooks.h).
//
// Portal gameplay that common code used to reach through #ifdef PORTAL / PORTAL2: the client's
// post-update teleport fix-up, sound through portals, paint, and Valve's Portal viewmodel and
// weapon-activity behaviour. Portal rendering itself is common (every client renders portals).
//
//===========================================================================//

#include "cbase.h"
#include "sfm_game_mode_hooks.h"
#if defined( CLIENT_DLL )
#include "soundinfo.h"
#include "portal_util_shared.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if defined( CLIENT_DLL )
extern void ProcessPortalTeleportations( void );	// c_portal_base2d.cpp
#endif

class CPortal2GameModeHooks : public CSfmGameModeHooks
{
public:
	virtual const char *GetName() { return "portal2"; }

	// Sound scripts: the default (every game_sounds_manifest.txt on the GAME path). Portal 2's
	// rows come first, so its manifest is the base one and SFM's (sfm_vo, TF) are added.

	// Floor/wall and floor/floor portals change the view pitch abruptly; the pitch offset would pop.
	virtual bool UseViewModelPitchOffset() { return false; }

#if defined( CLIENT_DLL )
	// Portal 2 maps and gels paint surfaces.
	virtual bool WantsPaintmapRender() { return true; }

	virtual void OnPostDataUpdate()
	{
		ProcessPortalTeleportations();
	}

	// A sound is also heard from where it appears through each open portal pair.
	virtual void GetSoundSpatialization( SpatializationInfo_t &info )
	{
		const Vector &vSoundOrigin = info.pOrigin ? *info.pOrigin : info.info.vOrigin;
		UTIL_Portal_VectorToGlobalTransforms( vSoundOrigin, info.m_pUtlVecMultiOrigins );
	}
#else
	virtual bool WeaponActivityUsesWorldModel() { return true; }
#endif
};

static CPortal2GameModeHooks s_Portal2GameModeHooks;
static CSfmGameModeHooksRegistration s_RegisterPortal2GameModeHooks( &s_Portal2GameModeHooks );
