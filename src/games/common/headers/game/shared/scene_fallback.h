//========= SFM: Game Mode supplement for the choreo scene image cache =========//
//
// Purpose: lets a game's Game Mode supply choreo scenes that the stock scene image
// (scenefilecache) does not hold, without per-game #ifdefs in the shared scene code.
//
// The shared scene code (server sceneentity.cpp, client c_sceneentity.cpp) asks the
// registered provider only after the normal scene cache misses. No provider is
// registered by default, so a game without one behaves exactly like stock Source.
// TF registers one (src/games/tf2/modern/weapon_scenes.cpp: weapon-taunt scenes
// read from the retail TF2 scene image).
//
//=============================================================================//

#ifndef SCENE_FALLBACK_H
#define SCENE_FALLBACK_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/platform.h"

class CChoreoScene;
class IChoreoEventCallback;

abstract_class ISceneFallback
{
public:
	// True if this provider answers for the scene name (whether or not it can load it).
	virtual bool Owns( const char *pszScene ) = 0;
	// Called only after the scene cache misses. The caller owns the returned scene.
	virtual CChoreoScene *Load( const char *pszScene, IChoreoEventCallback *pCallback ) = 0;
	// Drop everything cached (scene_flush, level shutdown).
	virtual void Flush() = 0;

#ifdef GAME_DLL
	// Duration and speech-sound count of a scene the cache does not hold. False if unknown.
	virtual bool GetInfo( const char *pszScene, unsigned int &msecs, int &numSounds ) = 0;
	// Precache the scene's sounds.
	virtual void Precache( const char *pszScene ) = 0;
#endif

protected:
	~ISceneFallback() {}
};

// One provider per game DLL (an inline function's static is per module). Register at static
// initialisation; nullptr detaches it.
inline ISceneFallback *&SceneFallbackSlot()
{
	static ISceneFallback *s_pFallback = nullptr;
	return s_pFallback;
}

inline ISceneFallback *GetSceneFallback()
{
	return SceneFallbackSlot();
}

inline void SetSceneFallback( ISceneFallback *pFallback )
{
	SceneFallbackSlot() = pFallback;
}

#endif // SCENE_FALLBACK_H
