//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef COMICRENDERTASK_H
#define COMICRENDERTASK_H
#ifdef _WIN32
#pragma once
#endif

#include "tier1/timeutils.h"

#define RenderCacheCountDefault 48

class CDmeComicPanel;
class CDmeComicPage;
class CCairoRenderContext;

class CComicRenderTask
{
public:
	static void RequestRenderingOfPanelsForPage( CDmeComicPage *page );
	static void RequestRenderingOfPanelInMovieMaker( CDmeComicPanel *panel, bool bFlag = false );	// SFM: 0x233b0 takes a bool (panel callers pass true, page loop 0x23676 false; meaning GUESS)
	static void RemovePanelFromRendering( CDmeComicPanel *panel );
	static void UpdateRenderingForTime( DmeTime_t someTime, CDmeComicPanel *newlyCreatedPanel = NULL );
	static void FinalizeRenderingForTime( DmeTime_t someTime );

	static CCairoRenderContext *GetRenderContextForTime( DmeTime_t someTime, 
		bool createIfFailedAndNecessary = false, 
		CDmeComicPanel *newlyCreatedPanel = NULL);

	static CCairoRenderContext *GetRenderContextForPanel( CDmeComicPanel *panel );
	
	static void SetRenderCacheCount( int count );

private:
	static void RemoveGlobalTimeFromRenderShotTimeQueue( DmeTime_t aGlobalTime );
	static CCairoRenderContext *GetOldestRenderContext( CDmeComicPanel *panel );
	// static int CComicRenderTask::IndexOfOldestRenderContext();

};

#endif // COMICRENDERTASK_H
