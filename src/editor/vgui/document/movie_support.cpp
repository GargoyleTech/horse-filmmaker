//======= Copyright (c) 1996-2009, Valve Corporation, All rights reserved. ======
//
//===============================================================================

#include "cbase.h"
#include "MovieDoc.h"
#include "KeyValues.h"
#include "vgui_controls/Panel.h"
#include "toolviewportpage.h"
#include "ViewPortArea.h"
#include "FileSystem.h"
#include "tier0/icommandline.h"
#include "toolutils/enginetools_int.h"
#include "const.h"
#include "engine/ivmodelinfo.h"
#include "engine/ienginetrace.h"
#include "engine/ivdebugoverlay.h"
#include "iclientrenderable.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/itexture.h"
#include "materialsystem/icolorcorrection.h"
#include "engine/ivmodelinfo.h"
#include "engine/iclientleafsystem.h"
#include "studio.h"
#include "moviemaker.h"
#include "DmePuppet.h"
#include "tools/bonelist.h"
#include "vgui/ivgui.h"
#include "vgui/IInput.h"
#include "vgui_controls/menu.h"
#include "vgui_controls/messagebox.h"
#include "vgui/ISurface.h"
#include "toolframework/ienginetool.h"
#include "datamodel/idatamodel.h"
#include "toolutils/attributeelementchoicelist.h"
#include "datamodel/dmelement.h"
#include "ienginevgui.h"
#include "moviemaker.h"
#include "cdll_int.h"
#include "vgui/isurface.h"
#include "movieobjects/dmebookmark.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "movieobjects/dmetimeframe.h"
#include "movieobjects/dmecamera.h"
#include "movieobjects/dmetransform.h"
#include "movieobjects/dmegamemodel.h"
#include "movieobjects/dmesound.h"
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmematerialoverlayfxclip.h"
#include "movieobjects/dmeexpressionoperator.h"
#include "movieobjects/dmematerial.h"
#include "movieobjects/dmeanimationset.h"
#include "sfmobjects/dmeprojectedlight.h"
#include "dmeparticlesystem.h"
#include "dmegametempent.h"
#include "dmegamecommand.h"
#include "dmegameparticlesystem.h"
#include "bitmap/TGALoader.h"
#include "bitmap/TGAWriter.h"
#include "ifm_dragdrop.h"
#include "vstdlib/random.h"
#include "icliententity.h"
#include "iserverentity.h"
#include "toolframework/itoolframework.h"
#include "clipeditorstoryboardpage.h"
#include "clipeditortimelinepage.h"
#include "dmetransformpath.h"
#include "tier1/strtools.h"
#include "tier2/tier2.h"
#include "materialsystem/imaterialvar.h"
#include "dme_controls/dmecontrols.h"
#include "movieobjects/dmetimeselection.h"
#include "movieobjects/dmerig.h" // SFM: CollectRigsOnAnimationSet (PrepareMocap 0x297370 +0x146)
#include "dmepuppet.h" // SFM: lane copy (3-arg ctor), must come before any donor include of it
#include "dmepuppetcollide.h"
#include "AnimationSetEditor.h"
#include "sfm_utils.h"
#include "midiutils.h"
#include "soundemittersystem/isoundemittersystembase.h"
#include "movielayoff.h"
#include "sfm_poisson.h"
#include "createsfmanimation.h"
#include "ipreviewchangedlistener.h"
#include "renderparm.h"
#include "bitmap/floatbitmap.h"
#include "mathlib/halton.h"
#include "engine/SndInfo.h"
#include "shaderapi/ishaderapi.h"
#include "comiccreator/comicbookcontroller.h"
#include "soundchars.h"
#include "SetProgressiveRefinementDialog.h"
#include "sfmobjects/sfmanimationsetutils.h"
#include "tier2/fileutils.h"
#include "movieobjects/dmeusersettings.h"
#include "qtremotematerial.h"
#include "videocachectrl.h"
#include "tier0/stacktools.h"

// memdbgon must be the last include file in a .cpp file!!!

#include "vgui/IPanel.h"
#include "toolutils/toolmenubar.h"
#include "vgui_controls/Label.h"
#include "tier0/memdbgon.h"
#include "events.inl"
using namespace vgui;
void CIFMTool::UpdateTitle( bool dirty )
{
	if ( !m_pDoc )
	{
		SetFileName( "#BxNoFile", false );
		return;
	}

	SetFileName( m_pDoc->GetFileName(), dirty );
}
void CIFMTool::AutoKeyBookmarks()
{
	CAnimationSetControl *pController = GetAnimationSetController();
	if ( !pController || !pController->GetAnimationSetClip() )
		return;

	CClipEditorTimelinePage *pTimeline = GetTimelinePage();
	if ( !pTimeline )
		return;

	CDmaElementArray< CDmeBookmark > *pBookmarks = NULL;
	CDmeFilmClip *pFilmClip = pTimeline->GetBookmarks( pBookmarks );

	if ( pBookmarks == NULL )
		return;

	DmeLog_TimeSelection_t params;
	GetActiveTimeSelectionParams( params );

	CUndoScopeGuard sg( "Auto-key Bookmarks" );

	for ( int i = 0; i < 4; ++i )
	{
		pTimeline->AddBookmarkAtTime( pBookmarks, pFilmClip, params.m_nTimes[ i ] );
	}
}
void CIFMTool::OnLayerRecordingFinished()
{
	if ( g_pChannelRecordingMgr && g_pChannelRecordingMgr->IsModificationLayerEnabled() )
		return;

	if ( !m_bAutoKeyBookmarksModeEnabled )
		return;

	AutoKeyBookmarks();
}
CToolViewportPage *CIFMTool::GetViewport()
{
	return m_hViewport;
}
void CIFMTool::OnSnapToVideoSize( int nVideoHeight, int nVideoWidth )
{
	CToolViewportPage *viewportMenuBar;	// Pointer to the panel with the menu
	CToolViewportPage *viewportWindow;	// Pointer to the base panel for the tool viewport
	CToolViewportPage *viewport = GetViewport(); // Viewport

	if ( !viewport )
		return;

	// If possible, go up to the parent again (the whole viewport window)
	if ( viewportMenuBar = (CToolViewportPage *) viewport->GetParent() )
	{
		if ( viewportWindow = (CToolViewportPage *) viewportMenuBar->GetParent() )
		{
			// Hack...
			int nSlopW = 46;
			int nSlopH = 150;

			int w, h;		// Get size of tool window
			GetSize( w, h );

			// Exit if our overall tool window is too small to hold the desired viewport window
			if ( ((nVideoWidth + nSlopW) > w) || ((nVideoHeight + nSlopH) > h) )
				return;

			viewportWindow->SetBounds( w - nVideoWidth - nSlopW, 0, nVideoWidth + nSlopW, nVideoHeight + nSlopH );
		}
	}
}
void CIFMTool::AddDocumentChangedListener( vgui::Panel *panel )
{
	PHandle h;
	h = panel;
	m_ChangeListeners.AddToTail( h );

	// Send "DataChanged" message right away
	KeyValues *kv = new KeyValues( "DocumentChanged" );
	kv->SetPtr( "document", m_pDoc );
	vgui::ipanel()->SendMessage( panel->GetVPanel(), kv, 0 );
}
CClipEditorStoryboardPage *CIFMTool::GetStoryboardPage()
{
	return m_hStoryboard;
}
CDmeTimeSelection *CIFMTool::GetTimeSelection()
{
	return GetSettingsElement< CDmeTimeSelection >( "timeSelection" );
}
const CDmeTimeSelection *CIFMTool::GetTimeSelection() const
{
	return GetSettingsElement< CDmeTimeSelection >( "timeSelection" );
}
CGraphEditor *CIFMTool::GetGraphEditor() 
{
	CClipEditorTimelinePage *pTimelinePage = m_hTimeline;
	if ( pTimelinePage )
	{
		return pTimelinePage->GetGraphEditor();
	}

	return NULL;
}
CAnimationSetControl *CIFMTool::GetAnimationSetController()
{
	return m_pAnimationSetController;
}
RecordingState_t CIFMTool::GetRecordingState() const
{
	const CDmeTimeSelection *pTimeSelection = GetTimeSelection();
	if ( pTimeSelection )
	{
		return pTimeSelection->GetRecordingState();
	}
	return AS_OFF;
}
int CIFMTool::GetTimeSelectionModeType()
{
	const CDmeTimeSelection *pTimeSelection = GetTimeSelection();
	if ( !pTimeSelection )
		return CIFMTool::MODE_DETACHED;

	if ( !pTimeSelection->IsRelative() )
		return CIFMTool::MODE_DETACHED;

	return CIFMTool::MODE_ATTACHED;
}
void CIFMTool::GetActiveTimeSelectionParams( DmeLog_TimeSelection_t& params, int nUnk ) const	// SFM: see moviemaker.h
{
	CDmeTimeSelection *pTimeSelection = const_cast< CDmeTimeSelection * >( GetTimeSelection() );

	if ( ( m_pDoc == NULL ) || ( pTimeSelection == NULL	) )
		return;

	DmeTime_t curtime = m_pDoc->GetTime();

	if ( !m_pDoc->IsPaused() )
	{
		params.StartTimeAdvancing();
	}

	DmeTime_t tsTimes[ TS_TIME_COUNT ];
	m_pDoc->GetBoundedTimeSelectionTimes( curtime, pTimeSelection, tsTimes, false );

	// Add samples to clipboard (all visible controls from animation set)
	params.m_flIntensity = 1.0f;
	params.m_bAttachedMode					= pTimeSelection->IsRelative();
	params.m_flThreshold					= pTimeSelection->GetThreshold();
	params.m_nTimes[ TS_LEFT_FALLOFF ]		= tsTimes[ TS_LEFT_FALLOFF ];
	params.m_nTimes[ TS_LEFT_HOLD ]			= tsTimes[ TS_LEFT_HOLD ];
	params.m_nTimes[ TS_RIGHT_HOLD ]		= tsTimes[ TS_RIGHT_HOLD ];
	params.m_nTimes[ TS_RIGHT_FALLOFF ]		= tsTimes[ TS_RIGHT_FALLOFF ];
	params.m_nFalloffInterpolatorTypes[ 0 ] = pTimeSelection->GetFalloffInterpolatorType( 0 );
	params.m_nFalloffInterpolatorTypes[ 1 ] = pTimeSelection->GetFalloffInterpolatorType( 1 );
	params.m_nResampleInterval				= pTimeSelection->GetResampleInterval();
	params.m_bInfinite[ 0 ]					= pTimeSelection->IsInfinite( 0 );
	params.m_bInfinite[ 1 ]					= pTimeSelection->IsInfinite( 1 );
	params.m_tHeadPosition					= curtime;
}
ConVar sfm_debugpreviewchanges( "sfm_debugpreviewchanges", "0", 0, "Debug log preview change messages." );

void CIFMTool::FirePreviewChangedListeners( EPreviewChangeType eChangeType, char const *pchFormat, ... )
{
	// Stack overflow guard
	static bool bReentry = false; 
	if ( bReentry )
	{
		return;
	}
	bReentry = true;

	VPROF_BUDGET( "CIFMTool::FirePreviewChangedListeners", "SFM" );

	char reason[ 512 ];
	va_list argptr;
	va_start( argptr, pchFormat );
	Q_vsnprintf( reason, sizeof( reason ), pchFormat, argptr );
	va_end( argptr );

	if ( sfm_debugpreviewchanges.GetBool() )
	{
		if ( eChangeType & PCL_RESAMPLE_LOGS )
		{
			Msg( "PCL_RESAMPLE_LOGS\n" );
		}
		if ( eChangeType & PCL_RESET_PIVOTS )
		{
			Msg( "PCL_RESET_PIVOTS\n" );
		}
		if ( eChangeType & PCL_UPDATE_PIVOTS )
		{
			Msg( "PCL_UPDATE_PIVOTS\n" );
		}
	}

	for ( int i = 0; i < m_PreviewChangedListeners.Count(); ++i )
	{
        m_PreviewChangedListeners[ i ]->OnPreviewChanged( eChangeType, reason );
	}

	bReentry = false;
}
void CIFMTool::SetFileName( const char *filename, bool dirty )
{
	if (!m_pMenuBar) return;
	if ( dirty )
	{
		char sz[ 512 ];
		Q_snprintf( sz, sizeof( sz ), "* %s", filename );

		m_pMenuBar->SetFileName( sz );
	}
	else
	{
		m_pMenuBar->SetFileName( filename );
	}
}
void CMovieDoc::DestroySnapshot_2932a0( CDmAttribute *pSnapshotArray )
{
	CDmrElementArray<> snapshotArray( pSnapshotArray );
	if ( !snapshotArray.IsValid() )
		return;

	int nCount = snapshotArray.Count();
	for ( int i = 0; i < nCount; ++i )
	{
		CDmElement *pElement = snapshotArray[ i ];
		if ( pElement )
		{
			g_pDataModel->DestroyElement( pElement->GetHandle() );
		}
	}
	snapshotArray.RemoveAll();
}
void CMovieDoc::Unk_2a6920()
{
	m_SFMUnk63c.RemoveAll();
	CDmeFilmClip *pMovie = m_hCurrentMovie.Get();
	if ( pMovie )
	{
		DmeClipStack_t stack;
		stack.AddClipToTail( pMovie );
		Unk_2a6640( stack );
	}
	m_nSFMUnk638 = -1;
}
void CMovieDoc::Unk_2a6640( DmeClipStack_t &stack )
{
	if ( stack.GetClipCount() <= 0 )
		return;

	CDmeFilmClip *pFilmClip = CastElement< CDmeFilmClip >( stack.GetClip( stack.GetClipCount() - 1 ) );
	if ( !pFilmClip || pFilmClip->IsMute() )
		return;

	int gc = pFilmClip->GetTrackGroupCount();
	for ( int i = 0; i < gc; ++i )
	{
		CDmeTrackGroup *pTrackGroup = pFilmClip->GetTrackGroup( i );
		if ( !pTrackGroup || pTrackGroup->IsMute() )
			continue;

		int nTracks = pTrackGroup->GetTrackCount( );
		for ( int j = 0; j < nTracks; ++j )
		{
			CDmeTrack *pSoundTrack = pTrackGroup->GetTrack( j );
			if ( !pSoundTrack || ( pSoundTrack->GetClipType() != DMECLIP_SOUND ) )
				continue;

			if ( pSoundTrack->IsMute( true ) )
				continue;

			int nSoundClips = pSoundTrack->GetClipCount();
			for ( int k = 0; k < nSoundClips; ++k )
			{
				CDmeSoundClip *pClip = ( CDmeSoundClip* )pSoundTrack->GetClip( k );
				if ( pClip == NULL || pClip->IsMute() )
					continue;

				CDmeGameSound *pSound = CastElement< CDmeGameSound >( pClip->m_Sound.GetElement() );
				if ( !pSound )
					continue;

				DmeTime_t start = pClip->GetStartTime();
				DmeTime_t t = stack.FromChildMediaTime( start );
				CUtlSymbolLarge sym = pSound->m_SoundName;
				m_SFMUnk63c.Insert( t, sym );
			}
		}
	}

	CDmeTrackGroup *pFilmTrackGroup = pFilmClip->GetFilmTrackGroup( );
	if ( pFilmTrackGroup && pFilmTrackGroup->IsMute() )
		return;

	CDmeTrack *pFilmTrack = pFilmClip->GetFilmTrack( );
	if ( pFilmTrack && !pFilmTrack->IsMute( true ) )
	{
		int nFilmClips = pFilmTrack->GetClipCount();
		for ( int ci = 0; ci < nFilmClips; ++ci )
		{
			stack.AddClipToTail( CastElement< CDmeFilmClip >( pFilmTrack->GetClip( ci ) ) );
			Unk_2a6640( stack );
			stack.RemoveClip( stack.GetClipCount() - 1 );
		}
	}
}
int GetNextNarrationIndex_2765d0()
{
	int nMax = 1;
	char wildcard[ MAX_PATH ];
	V_snprintf( wildcard, sizeof( wildcard ), "sound/%s/narration????.wav", "sfm_scratch" );
	char fmt[ MAX_PATH ];
	V_snprintf( fmt, sizeof( fmt ), "narration%%d.wav" );
	FileFindHandle_t hFind;
	const char *pFileName = g_pFullFileSystem->FindFirstEx( wildcard, "MOD", &hFind );
	while ( pFileName && hFind != FILESYSTEM_INVALID_FIND_HANDLE )
	{
		int n;
		if ( sscanf_s( pFileName, fmt, &n ) == 1 && n > nMax )
			nMax = n;
		pFileName = g_pFullFileSystem->FindNext( hFind );
	}
	if (hFind != FILESYSTEM_INVALID_FIND_HANDLE) g_pFullFileSystem->FindClose(hFind);
	return nMax + 1;
}

DmeTime_t SnapClipStackTimeToFrame_197f10(const DmeClipStack_t &, DmeTime_t, DmeFramerate_t, RoundStyle_t);
void CMovieDoc::OnGlobalTimeDisplayModeChanged(int) {
    g_pMovieMaker->NotifyTimeChanged(GetTime(), 0);
}
void CMovieDoc::MsgFunc_OnEngineLevelLoadingStarted(int, KeyValues *) {
    m_bWaitingForLevelLoad = true;
    m_SFMMapLoadState = MLS_MAP_LOADING;
}
void CIFMTool::Record() {
    // Offline mode exports the current document range without opening a file dialog.
    if (m_pDoc && m_pDoc->IsValid()) m_pDoc->LayoffMovie(false);
}
void CIFMTool::SetDirty(bool dirty) {
    UpdateTitle(dirty);
}
void CMovieDoc::ShiftClipsAfterTime_296b00( CDmeClip *pClip, DmeTime_t tStart, DmeTime_t tDelta )
{
	if ( !pClip || tDelta == DMETIME_ZERO )
		return;

	CDmeTrack *pFilmTrack = pClip->GetFilmTrack();
	if ( !pFilmTrack )
		return;

	int nClips = pFilmTrack->GetClipCount();
	if ( nClips == 0 )
		return;

	DmeClipStack_t clipStack;
	pClip->BuildClipStack( &clipStack, pClip, pFilmTrack->GetClip( 0 ) );

	DmeFramerate_t framerate = GetFrameRate();
	for ( int i = 0; i < nClips; ++i )
	{
		CDmeClip *pChild = pFilmTrack->GetClip( i );
		DmeTime_t tClipStart = pChild->GetStartTime();
		if ( tStart >= tClipStart )
			continue;


		DmeTime_t tShiftedStart = pChild->GetStartTime() + tDelta;
		DmeTime_t tNewStart;
		tNewStart = SnapClipStackTimeToFrame_197f10( clipStack, tShiftedStart, framerate, ROUND_NEAREST );
		DmeTime_t tShiftedEnd = pChild->GetEndTime() + tDelta;
		DmeTime_t tNewEnd;
		tNewEnd = SnapClipStackTimeToFrame_197f10( clipStack, tShiftedEnd, framerate, ROUND_NEAREST );











		DmeTime_t duration = tNewEnd - tNewStart;
		pChild->SetStartTime( tNewStart );
		pChild->SetDuration( duration );

	}
}
CMovieLayoffProgress::CMovieLayoffProgress( vgui::Panel *parent, char const *panelName, CMovieDoc *pDoc ) :
	BaseClass( parent, panelName ),
	m_pDoc( pDoc )
{
	Assert( m_pDoc );

	SetTitle( "#BxMovieLayoffProgress", true );

	SetPaintEnabled( true );
	SetPaintBackgroundEnabled( true );
	SetVisible( true );
	SetSizeable( false );
	SetCloseButtonVisible( false );
	SetSmallCaption( true );

	m_pPercentCompleteLabel	= new Label( this, "PercentCompleteLabel", "Percent Complete:" );
	m_pTimeRemainingLabel	= new Label( this, "TimeRemainingLabel", "Time Remaining:" );

	LoadControlSettings( "resource/BxMovieRecordProgress.res" );

	vgui::ivgui()->AddTickSignal( GetVPanel(), 0 );

	g_pMovieMaker->AddDocumentChangedListener( this );

	DoModal();
}

void CMovieLayoffProgress::OnCommand( char const *cmd )
{
	Assert( !V_stricmp( cmd, "Cancel" ) );

	m_pDoc->EndLayoff();
}

void CMovieLayoffProgress::DoModal()
{
	m_startTime = enginetools->GetRealTime();
	SetProgressFraction( 0.0f );
	BaseClass::DoModal();
}

void CMovieLayoffProgress::SetProgressFraction( float fraction )
{
	float timeRemaining = 0.0f;
	if ( fraction > 0.0f )
	{
		float elapsedTime = enginetools->GetRealTime() - m_startTime;
		timeRemaining = elapsedTime * ( 1.0f - fraction ) / fraction;
	}

	char text[ 256 ];
	const char *pTimeUnits = "seconds";
	if ( timeRemaining > 60.0f )
	{
		timeRemaining /= 60;
		pTimeUnits = "minutes";
		if ( timeRemaining > 60.0f )
		{
			timeRemaining /= 60;
			pTimeUnits = "hours";
		}
	}

	// Make sure time doesn't go negative
	timeRemaining = max( 0.0f, timeRemaining );

	float flPct = min( 100.0f, 100.0f * fraction );

	// The time estimate is pretty noisy at the start...let's just show it after a little while
	if ( flPct > 0.007f ) 
	{
		V_snprintf( text, sizeof( text ), timeRemaining < 10.0f ? "Time Remaining: %2.1f %s" : "Time Remaining: %3.0f %s", timeRemaining, pTimeUnits );
		m_pTimeRemainingLabel->SetText( text );
	}

	V_snprintf( text, sizeof( text ), "Percent Complete: %3d%%", (int) flPct );
	m_pPercentCompleteLabel->SetText( text );
}

//-----------------------------------------------------------------------------
// Document changed
//-----------------------------------------------------------------------------
void CMovieLayoffProgress::OnDocumentChanged( KeyValues *data )
{
	m_pDoc = reinterpret_cast< CMovieDoc * >( data->GetPtr( "document" ) );
}
