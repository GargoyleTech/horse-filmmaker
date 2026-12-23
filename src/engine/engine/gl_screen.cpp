//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: master for refresh, status bar, console, chat, notify, etc
//
//=====================================================================================//


#include "render_pch.h"
#include "client.h"
#include "console.h"
#include "screen.h"
#include "sound.h"
#include "sbar.h"
#include "debugoverlay.h"
#include "cdll_int.h"
#include "gl_matsysiface.h"
#include "cdll_engine_int.h"
#include "demo.h"
#include "cl_main.h"
#include "vgui_baseui_interface.h"
#include "con_nprint.h"
#include "sys_mainwind.h"
#include "ivideomode.h"
#include "lightcache.h"
#include "toolframework/itoolframework.h"
#include "datacache/idatacache.h"
#include "sys_dll.h"
#include "host.h"
#include "mapreslistgenerator.h"
#include "tier1/callqueue.h"
#include "tier0/icommandline.h"
#include "cl_steamauth.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar g_cv_miniprofiler_dump( "miniprofiler_dump", "0" );
DLL_IMPORT void PublishAllMiniProfilers(int nHistoryMax);

// In other C files.
extern bool V_CheckGamma( void );
extern void	V_RenderView( void );
extern void V_RenderVGuiOnly( void );

extern bool HostState_IsTransitioningToLoad();

bool		scr_initialized;		// ready to draw
bool		scr_disabled_for_loading;
bool		scr_drawloading;
int			scr_nextdrawtick;		// A hack to let things settle on reload/reconnect
float		scr_loadingStartTime;


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void SCR_Init (void)
{
	scr_initialized = true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void SCR_Shutdown( void )
{
	scr_initialized = false;
}

//-----------------------------------------------------------------------------
// The loading screen is not drawn in tool mode, and a level load runs inside
// one engine call. Tell the tool about its checkpoints.
//-----------------------------------------------------------------------------
void SCR_ToolLoadHeartbeat( int nProgress )
{
#ifndef NO_TOOLFRAMEWORK
	static double s_flLast = 0.0;
	if ( !toolframework->InToolMode() || !ThreadInMainThread() )
		return;

	double flNow = Plat_FloatTime();
	if ( flNow - s_flLast < 0.016 )
		return;
	s_flLast = flNow;

	KeyValues *pToolMsg = new KeyValues( "LevelLoadingHeartbeat", "progress", nProgress );
	toolframework->PostMessage( pToolMsg );
	pToolMsg->deleteThis();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: starts loading
//-----------------------------------------------------------------------------
void SCR_BeginLoadingPlaque( const char *levelName /*= NULL*/ )
{
	if ( !scr_drawloading )
	{
		MEM_ALLOC_CREDIT();


		scr_loadingStartTime = Plat_FloatTime();

		// make sure game UI is allowed to show (gets disabled if chat window is up)
		EngineVGui()->SetNotAllowedToShowGameUI( false );

		// force QMS to serialize during loading
		Host_AllowQueuedMaterialSystem( false );

		scr_drawloading = true;

		S_StopAllSounds( true );
		S_PreventSound( true ); //this will stop audio from reaching the mixer until SCR_EndLoadingPlaque is called.
		S_OnLoadScreen( true );

		g_pFileSystem->AsyncFinishAll();
		g_pMDLCache->FinishPendingLoads();

		// redraw with no console and the loading plaque
		Con_ClearNotify();
		
		// NULL HudText clears HudMessage system
		if ( g_ClientDLL )
		{
			g_ClientDLL->CenterStringOff();
			g_ClientDLL->HudText( NULL );
		}

		// let everybody know we're starting loading
		EngineVGui()->OnLevelLoadingStarted( levelName, HostState_IsTransitioningToLoad() );

#ifndef NO_TOOLFRAMEWORK
		if ( toolframework->InToolMode() )
		{
			// Notify the active tool that the level has started loading
			KeyValues *pToolMsg = new KeyValues( "OnEngineLevelLoadingStarted", "name", levelName );
			toolframework->PostMessage( pToolMsg );
			pToolMsg->deleteThis();
		}
#endif

		// Don't run any more simulation on the client!!!
		g_ClientGlobalVariables.frametime = 0.0f;

		host_framecount++;
		g_ClientGlobalVariables.framecount = host_framecount;
		// Ensure the screen is painted to reflect the loading state
		SCR_UpdateScreen();
		host_framecount++;
		g_ClientGlobalVariables.framecount = host_framecount;
		SCR_UpdateScreen();

		g_ClientGlobalVariables.frametime = GetBaseLocalClient().GetFrameTime();

		scr_disabled_for_loading = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: finished loading
//-----------------------------------------------------------------------------
void SCR_EndLoadingPlaque( void )
{
	// UNDONE: This pattern came over from l4d but needed to change since the new clients don't have the same mission/game structure
	if ( scr_drawloading )
	{
		EngineVGui()->HideLoadingPlaque();

#ifndef NO_TOOLFRAMEWORK
		// SFM: the editor's CMovieDoc relies on this message. It used to be posted only inside an
		// "match framework present" block; it is now unconditional.
		if ( toolframework->InToolMode() )
		{
			// Notify the active tool that the level has finished loading
			KeyValues *pToolMsg = new KeyValues( "OnEngineLevelLoadingFinished" );
			if ( gfExtendedError )
			{
				pToolMsg->SetInt( "error", gfExtendedError );
				pToolMsg->SetString( "reason", gszDisconnectReason );
			}
			toolframework->PostMessage( pToolMsg );
			pToolMsg->deleteThis();
		}
#endif
		return;
	}
	else if ( gfExtendedError )
	{
		if ( IsPC() )
		{
			EngineVGui()->ShowErrorMessage();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: This is called every frame, and can also be called explicitly to flush
//  text to the screen.
//-----------------------------------------------------------------------------
extern bool g_bSfmSkippedGameViewLastFrame;
void SCR_UpdateScreen( void )
{
	R_StudioCheckReinitLightingCache();
	
	// Always force the Gamma Table to be rebuilt. Otherwise,
	// we'll load textures with an all white gamma lookup table.
	V_CheckGamma();

	// This is a HACK to let things settle for a bit on level start
	// NOTE: If you remove scr_nextdrawtick, remove it from enginetool.cpp too
	if ( scr_nextdrawtick != 0 )
	{
		if ( host_tickcount < scr_nextdrawtick )
			return;

		scr_nextdrawtick = 0;
	}

	if ( scr_disabled_for_loading )
	{
		if ( !Host_IsSinglePlayerGame() )
		{
			V_RenderVGuiOnly();
		}

		return;
	}

	if ( !scr_initialized || !con_initialized )
	{
		// not initialized yet
		return;				
	}

	// Let demo system overwrite view origin/angles during playback
	if ( demoplayer->IsPlayingBack() )
	{
		demoplayer->InterpolateViewpoint();
	}

	materials->BeginFrame( host_frametime );

	CMatRenderContextPtr pRenderContext;
	pRenderContext.GetFrom( materials );

	if ( pRenderContext->GetCallQueue() )
	{
		pRenderContext->GetCallQueue()->QueueCall( g_pMDLCache, &IMDLCache::BeginCoarseLock );
	}
	pRenderContext.SafeRelease();

	if ( !( g_bSfmSkippedGameViewLastFrame && toolframework && toolframework->InToolMode() && !scr_drawloading ) )
	{
		EngineVGui()->Simulate();
	}

	ClientDLL_FrameStageNotify( FRAME_RENDER_START );

	Host_BeginThreadedSound();

	// Simulation meant to occur before any views are rendered
	// This needs to happen before the client DLL is called because the client DLL depends on 
	// some of the setup in FRAME_RENDER_START.
	g_EngineRenderer->FrameBegin();
	toolframework->RenderFrameBegin();

	GetBaseLocalClient().UpdateAreaBits_BackwardsCompatible();
	
	Shader_BeginRendering();
				
	// Draw world, etc.
	V_RenderView();

	CL_TakeSnapshotAndSwap();	   
	
	ClientDLL_FrameStageNotify( FRAME_RENDER_END );

	toolframework->RenderFrameEnd();

	g_EngineRenderer->FrameEnd();

	pRenderContext.GetFrom( materials );
	if ( pRenderContext->GetCallQueue() )
	{
		pRenderContext->GetCallQueue()->QueueCall( g_pMDLCache, &IMDLCache::EndCoarseLock );
	}
	pRenderContext.SafeRelease();

	materials->EndFrame();

#if !defined( _CERT )
	PublishAllMiniProfilers( g_cv_miniprofiler_dump.GetInt() );
#endif

	// NOTE: It isn't super awesome to do this here, but it has to occur after
	// the client DLL where it knows its read in all entities, which happens in
	// ClientDLL_FrameStageNotify( FRAME_RENDER_START )
#ifndef DEDICATED
	#endif
}

