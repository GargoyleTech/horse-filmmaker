//====== Copyright © 1996-2004, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef CLIPEDITORTIMELINEPAGE_H
#define CLIPEDITORTIMELINEPAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "tier1/KeyValues.h"
#include "tier1/UtlMap.h"
#include "vgui/KeyCode.h"
#include "ClipEditorBasePage.h"
#include "AnimSetTimelineOverlayPanel.h"


//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class CTimeLinePanel;
class CDmeClip;
class CDmeFilmClip;
class CDmeBookmark;
class CClipEditorTimelinePage;
class CTimelineScalerPanel;
class CFilmStripPanel;
class CClipTimeline;
class CTrackGroupSplitter;
class CGraphEditorPanel;
class CGraphEditor;

namespace vgui
{
	class ScrollBar;
};

#define PLACE_BOOKMARK_KEY	KEY_J

template <typename E, typename T, typename I = unsigned short> 
class CDmeHandleMap : public CUtlMap< CDmeHandle< E >, T, I >
{
public:
	CDmeHandleMap( int growSize = 0, int initSize = 0 )
		: CUtlMap< CDmeHandle< E >, T, I >( growSize, initSize, DefLessFunc( CDmeHandle< E > ) )
	{
	}

	IndexType_t Find( DmElementHandle_t hElement ) const
	{
		I current = m_Tree.Root();
		while ( current != InvalidIndex() )
		{
			if ( hElement < Key( current ).GetHandle() )
				current = m_Tree.LeftChild( current );
			else if ( Key( current ).GetHandle() < hElement )
				current = m_Tree.RightChild( current );
			else
				break;
		}
		return current;
	}
};

// SFM: the bookmark-array searches are free (cdecl) functions in stock: GetBookmarkAfterTime(time) 0x1fdde0 calls
// 0x17f1d0 and GetBookmarkBeforeTime(time) 0x1fde20 calls 0x17f2b0 with 3 pushed args and add esp, 0xc. Names invented.
// DECOMP: soft
CDmeBookmark *GetBookmarkAtTime( CDmaElementArray< CDmeBookmark > &bookmarks, CDmeFilmClip *pFilmClip, DmeTime_t time, DmeTime_t maxDiff = DMETIME_ZERO );
CDmeBookmark *GetBookmarkAfterTime( CDmaElementArray< CDmeBookmark > &bookmarks, CDmeFilmClip *pFilmClip, DmeTime_t time );
CDmeBookmark *GetBookmarkBeforeTime( CDmaElementArray< CDmeBookmark > &bookmarks, CDmeFilmClip *pFilmClip, DmeTime_t time );
// SFM: likewise ToBookmarkLocalTime 0x17ef80 / FromBookmarkLocalTime 0x17f030 (cdecl, hidden return pointer;
// JumpToClosestBookmark 0x1fe0f0 calls 0x17f030).
DmeTime_t ToBookmarkLocalTime( DmeTime_t time, CDmeFilmClip *pFilmClip );
DmeTime_t FromBookmarkLocalTime( DmeTime_t time, CDmeFilmClip *pFilmClip );
// DECOMP: endsoft

// SFM: CClipEditorTimelinePage also derives from ITimeHelperListener: ctor 0x208c50 +0x29 stores
// ??_7ITimeHelperListener@@6B@ at +0x2d0, then the derived 1-slot vftable (slot 0 = 0x1fbe30, ret 4). OnThink 0x2083d0
// +0x1bf calls slot 0 through +0x2d0 with GetTimeHelper() (0x165ad0). Names are placeholders.
// DECOMP: soft
// SFM: Unk_00165150 returns the timeline scale (pixels per second, x87 float); OnHeadMoved 0x203550 +0xb1 divides
// the snap pixel count by it.
class ITimeHelperListener;
class SoftTimeHelper_165ad0
{
public:
	float Unk_00165150();
	// SFM: adds a listener (ctor 0x208c50 +0x73b passes this+0x2d0)
	void Unk_165b60( ITimeHelperListener *pListener );
};
SoftTimeHelper_165ad0 *GetTimeHelper_165ad0();
class ITimeHelperListener
{
public:
	virtual void OnTimeHelperChanged_Soft( SoftTimeHelper_165ad0 *pHelper ) = 0;
};
// DECOMP: endsoft

class CClipEditorTimelinePage : public CClipEditorBasePage, public ITimeHelperListener
{
	DECLARE_CLASS_SIMPLE( CClipEditorTimelinePage, CClipEditorBasePage );
public:

	CClipEditorTimelinePage( vgui::Panel *parent, const char *panelName );
	~CClipEditorTimelinePage();

	virtual void		ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void		PerformLayout();
	virtual void		PostChildPaint();
	virtual bool		IsKeyRebound( vgui::KeyCode keyCode, int modifiers );
	// SFM: ITimeHelperListener slot 0 (0x1fbe30, body not reconstructed)
	// DECOMP: soft
	virtual void		OnTimeHelperChanged_Soft( SoftTimeHelper_165ad0 *pHelper );
	// DECOMP: endsoft

	MESSAGE_FUNC_PARAMS( OnOpenContextMenu, "OpenContextMenu", params );
	MESSAGE_FUNC_PARAMS( OnDataChanged, "DataChanged", params );
	MESSAGE_FUNC_PARAMS( OnInputCompleted, "InputCompleted", params );
	MESSAGE_FUNC( OnOpenEmptyTrackContextMenu, "OpenEmptyTrackContextMenu" );

	virtual void		PaintBackground();

	DmeTime_t			GetGlobalTimeDeltaForPixelDelta( int dx );
	DmeTime_t			GetSnapTime( DmeTime_t time, SnapLocationFlags_t snaploc );
	// SFM: GetScale/SetScale/SetPixelForTime are not virtual: stock timeline vftable has GetDocument (0x3135d0)
	// at slot 326 right after OnOpenEmptyTrackContextMenu (325) and OnScrollBarSliderMoved at 360 (PerformLayout 0x2058b0)
	float				GetScale() const;
	void				SetScale( float scale );
	virtual DmeTime_t	GetTimeForPixel( int pixel ) const;
	// SFM: slot 265 takes a third argument (0x1fb280 ends in ret 0xc); stock callers push (t, 0, 1), e.g.
	// DrawBookmark 0x1fb820+0x4f, DrawPreviewTime 0x1fb550+0x49 (found by the timeline lane).
	virtual int			GetPixelForTime( DmeTime_t t, RoundStyle_t roundStyle = ROUND_NEAREST, bool bSFMUnknown = true ) const;
	void				SetPixelForTime( int pixel, DmeTime_t t );
	TimeSelectionEdge_t	GetEdgeForPixel( int pixel ) const;
	void				SetTimeRange( DmeTime_t minTime, DmeTime_t maxTime );
	int					GetTimeDisplayWidth();

	virtual CMovieDoc	*GetDocument();

	void				OnMouseWheelScaled( int delta, CDmeClip *pClip, CDmeTrack *pTrack, CDmeTrackGroup *pGroup );

	virtual void		OnMouseWheeled( int delta );
	virtual void		OnMousePressed( vgui::MouseCode code );
	virtual void		OnMouseDoublePressed( vgui::MouseCode code );
	virtual void		OnMouseReleased( vgui::MouseCode code );
	virtual void		OnMouseCaptureLost();
	virtual void		OnCursorMoved( int x, int y );
	virtual void		OnThink();
	virtual void		OnTimeChanged();
	virtual void		OnSetFocus();
	virtual	void		OnHeadMoved( DmeTime_t newTime, DmeTime_t originalTime );

	void				StartDraggingHead( int x, vgui::MouseCode code );
	void				ScaleAboutHead( float flScaleFactor );

	void				PaintMediaPreview( CDmeTrackGroup *pTrackGroup );
 	virtual void		OnNewClip();

	// Track group context menu
	void				OpenTrackGroupContextMenu();

	// Gets the timelines (pass NULL for ppClipTimeline to get the count)
	int					GetTimelines( int nMaxCount = 0, CClipTimeline **ppClipTimeline = 0 );

	// Show, hide the animation set overlay
	bool				IsAnimationSetOverlayVisible() const;
	//void				ShowAnimationSetOverlay( bool bEnable );

	void				PostMessageToActiveTool( KeyValues *pKeyValues, float flDelay );
	void				PassMouseWheelToActiveTool( float delta );
	void				SetCurveType( int curve, bool bForceBilateral );
	void				GetTimeSelectionTimes( DmeTime_t curtime, DmeTime_t t[ TS_TIME_COUNT ] );
	void				SetTimeSelectionTimes( DmeTime_t curtime, DmeTime_t t[ TS_TIME_COUNT ] );

	CDmeBookmark *GetBookmarkAtPixel( int pixel, int maxDiff = 4 );
	CDmeBookmark *GetBookmarkAtTime ( DmeTime_t time, DmeTime_t maxDiff = DMETIME_ZERO );
	CDmeBookmark *GetBookmarkAfterTime( DmeTime_t time );
	CDmeBookmark *GetBookmarkBeforeTime( DmeTime_t time );
	CDmeFilmClip *GetBookmarkFilmClip();
	CDmeFilmClip *GetBookmarks( CDmaElementArray< CDmeBookmark > *&pBookmarks );
	// SFM: To/FromBookmarkLocalTime are free functions (declared above the class)
	void ClearBookmarkSelection(); // HACK required by selection being implemented all over the place

	void RetimeBookmarks( const DmeTime_t oldtimes[ TS_TIME_COUNT ], const DmeTime_t newtimes[ TS_TIME_COUNT ] );
	bool AreBookmarksAttachedToData() const;

	bool InPreviewMode() const;

	void SetTimeSelection( DmeTime_t selectionTimes[ TS_TIME_COUNT ], bool bMoveHead = true );
	void SetRecordingState( RecordingState_t setRecordingState );
	void UpdateTimeSelection();

	// helpers for finding the next/prev time selection edge when snapping to bookmarks
	DmeTime_t GetPrevTimeSelectionTime( CDmaElementArray< CDmeBookmark > &bookmarks, CDmeFilmClip *pFilmClip, DmeTime_t time, DmeTime_t duration );
	DmeTime_t GetNextTimeSelectionTime( CDmaElementArray< CDmeBookmark > &bookmarks, CDmeFilmClip *pFilmClip, DmeTime_t time, DmeTime_t duration );
	CDmeBookmark *GetBookmarkAtTime		( CDmaElementArray< CDmeBookmark > &bookmarks, CDmeFilmClip *pFilmClip, DmeTime_t time, DmeTime_t maxDiff = DMETIME_ZERO );
	CDmeBookmark *GetBookmarkAfterTime	( CDmaElementArray< CDmeBookmark > &bookmarks, CDmeFilmClip *pFilmClip, DmeTime_t time );
	CDmeBookmark *GetBookmarkBeforeTime	( CDmaElementArray< CDmeBookmark > &bookmarks, CDmeFilmClip *pFilmClip, DmeTime_t time );
	void CenterZeroDurationTimeSelectionOnBookmark( CDmeBookmark *pClosest );
	bool ShouldAutoFalloffToBookmarks();
	bool AutoFalloffToBookmarks( DmeTime_t newTime );
	bool AutoFalloffToBookmarks( DmeTime_t selectionTimes[ TS_TIME_COUNT ] );

	CGraphEditor *GetGraphEditor();

	KEYBINDING_FUNC( bookmark_head, KEY_M, 0, OnAddBookmarkAtHead, "#add_bookmark_at_head_help", 0 );
	KEYBINDING_FUNC( bookmark_time_selection, KEY_M, vgui::MODIFIER_ALT, OnAddBookmarksAtTimeSelection, "#add_bookmarks_at_time_selection_help", 0 );

	// Overloaded
	virtual void OnKBSelectAll();
	KEYBINDING_FUNC( ts_invert,			KEY_I, vgui::MODIFIER_CONTROL, OnTimeSelectionInvert, "#ts_invert_help", 0 );

private:

	KEYBINDING_FUNC( toggle_expand_trackgroup,	KEY_Q,		0, OnKBToggleExpandTrackGroup, "#toggle_expand_trackgroup", 0 );
	KEYBINDING_FUNC( hide_trackgroup,			KEY_V,		0, OnKBHideTrackGroup, "#hide_trackgroup", 0 );
	KEYBINDING_FUNC( show_hide_trackgroup,		KEY_T,		0, OnKBShowHideTrackGroup, "#show_hide_trackgroups", 0 );
	KEYBINDING_FUNC( toggle_record_narration,	KEY_Y,		0, OnKBToggleRecordNarration, "#toggle_record_narration", 0 );
	KEYBINDING_FUNC( preview_clip,				KEY_L,		0, OnKBPreviewClip, "#SFM_PreviewClip", 0 );
	KEYBINDING_FUNC( bump_clip_back_frame,		KEY_LEFT,	vgui::MODIFIER_ALT,								OnKBBumpClipBackFrame,	"#bump_clip_back_frame",0 );
//	KEYBINDING_FUNC( bump_clip_back,			KEY_LEFT,	vgui::MODIFIER_ALT | vgui::MODIFIER_CONTROL,	OnKBBumpClipBack,		"#bump_clip_back",		0 );
	KEYBINDING_FUNC( bump_clip_fwd_frame,		KEY_RIGHT,	vgui::MODIFIER_ALT,								OnKBBumpClipFwdFrame,	"#bump_clip_fwd_frame", 0 );
//	KEYBINDING_FUNC( bump_clip_fwd,				KEY_RIGHT,	vgui::MODIFIER_ALT | vgui::MODIFIER_CONTROL,	OnKBBumpClipFwd,		"#bump_clip_fwd",		0 );

	KEYBINDING_FUNC( prev_bookmark,				KEY_LEFT,	vgui::MODIFIER_ALT | vgui::MODIFIER_CONTROL,	OnKBPrevBookmark,		"#prev_bookmark",		0 );
	KEYBINDING_FUNC( next_bookmark,				KEY_RIGHT,	vgui::MODIFIER_ALT | vgui::MODIFIER_CONTROL,	OnKBNextBookmark,		"#next_bookmark",		0 );
	KEYBINDING_FUNC( scrub_prev_bookmark,		KEY_LBRACKET,	0,											OnKBScrubPrevBookmark,	"#scrub_prev_bookmark",		0 );
	KEYBINDING_FUNC( scrub_next_bookmark,		KEY_RBRACKET,	0,											OnKBScrubNextBookmark,	"#scrub_next_bookmark",		0 );
	// SFM: no half-bookmark scrub bindings (no 'scrub_prev_half_bookmark' strings; stock slots 337-340 are
	// prev/next/scrub prev/scrub next calling one-bool helpers 0x1fe500/0x1fe5a0)
	void OnKBScrubPrevHalfBookmark();
	void OnKBScrubNextHalfBookmark();

	void OnPrevBookmarkHelper( bool bStepping, bool bHalfBookmark = false );
	void OnNextBookmarkHelper( bool bStepping, bool bHalfBookmark = false );

	KEYBINDING_FUNC( kbdelete, KEY_DELETE, 0, OnKBDelete, "#delete_help", 0 );
	KEYBINDING_ADDBINDING( kbdelete, KEY_PAD_DECIMAL, 0 );
	KEYBINDING_FUNC( backspace, KEY_BACKSPACE, 0, OnKBBackspace, "#backspace_help", 0 );

	void				DrawFrame( int nOx1, int nOy1, int nOx2, int nOy2, int nIx1, int nIy1, int nIx2, int nIy2 );

	virtual void		OnKBFrameClips();

	MESSAGE_FUNC( OnCreateTrackGroup, "CreateTrackGroup" );
	MESSAGE_FUNC_PARAMS( OnHideTrackGroup, "HideTrackGroup", params );
	MESSAGE_FUNC( OnShowHideTrackGroup, "ShowHideTrackGroup" );
	MESSAGE_FUNC( OnTrackGroupVisibilityChanged, "TrackGroupVisibilityChanged" );
	MESSAGE_FUNC_PARAMS( OnRenameTrackGroup, "RenameTrackGroup", params );
	MESSAGE_FUNC_PARAMS( OnRemoveTrackGroup, "RemoveTrackGroup", params );

	MESSAGE_FUNC( OnCut, "OnCut" );
	MESSAGE_FUNC( OnCopy, "OnCopy" );
	MESSAGE_FUNC( OnPaste, "OnPaste" );
	MESSAGE_FUNC( OnPasteReference, "OnPasteReference" );
	MESSAGE_FUNC( OnDelete, "OnDelete" );
	MESSAGE_FUNC( OnEditDelete, "OnEditDelete" );

	MESSAGE_FUNC( OnToggleBookmarksAttached, "ToggleBookmarksAttached" );
	MESSAGE_FUNC( OnToggleModificationLayer, "ToggleModificationLayer" );
	MESSAGE_FUNC( OnToggleAutoKeyBookmarks,  "ToggleAutoKeyBookmarks" );
	MESSAGE_FUNC( OnToggleAutoFalloffToBookmarks,  "ToggleAutoFalloffToBookmarks" );
	MESSAGE_FUNC_INT( OnSwitchBookmarkSet, "SwitchBookmarkSet", bookmarkSet );
	MESSAGE_FUNC( OnCreateBookmarkSet, "CreateBookmarkSet" );
	MESSAGE_FUNC( OnScrollBarSliderMoved, "ScrollBarSliderMoved" );
	MESSAGE_FUNC( OnScrollBarSliderReleased, "ScrollBarSliderReleased" );

	// Creates, destroys the various timeline pages
	void CleanupTimelinePages();
	void UpdateTimeLinePages( CUtlVector<CClipTimeline*> *pUpdatedTimelines = 0 );
	void AddPageMenuItem( vgui::Menu *contextMenu, char const *name, int whichPage, char const *msg );
	CClipTimeline *GetTimeLine( CDmeTrackGroup *pTrackGroup );
	void DrawPreviewTime();
	void DrawBookmark( DmeTime_t time, Color color, const DmeClipStack_t &bookmarkClipStack );
	void DeleteSelectedBookmarks( CDmaElementArray< CDmeBookmark > &bookmarks );
	CDmeBookmark *GetBookmarkAtPixel	( CDmaElementArray< CDmeBookmark > &bookmarks, CDmeFilmClip *pFilmClip, int pixel, int maxDiff = 4 );
	CDmeBookmark* AddBookmarkAtTime		( CDmaElementArray< CDmeBookmark > *pBookmarks, CDmeFilmClip *pFilmClip, DmeTime_t time );

	void RetimeBookmark( CDmeBookmark *pBookmark, const DmeTime_t oldtimes[ TS_TIME_COUNT ], const DmeTime_t newtimes[ TS_TIME_COUNT ] );

	void FinishBookmarkDrag( bool bAbort );

	void JumpToClosestBookmark( DmeTime_t time );
	// these all add the appropriate undo scope guard, and return whether or not they did anything
	bool OnDeleteBookmarks();
	bool OnCopyBookmarks( bool bCut = false );
	bool OnPasteBookmarks( bool bCopy = true );

	void PlaySoundClips( DmeTime_t curtime );
	void AdvanceBookMark( bool bForward, bool bStepping, bool bHalfBookmark, CDmaElementArray< CDmeBookmark > *pBookmarks, CDmeFilmClip *pFilmClip );

	void ActivatePreviewMode( bool bEnable, bool bSetHeadPosition );

	// SFM: stock m_Font is at +0x300 (ctor 0x208c50 +0x5b0): the ITimeHelperListener vptr (+0x2d0) plus the
	// message/key-binding member bytes fill +0x2d0..+0x300.
	vgui::HFont			m_Font;

	// SFM: no m_flScale: every field after m_Font sits 4 bytes lower in stock (PerformLayout 0x2058b0,
	// CleanupTimelinePages 0x205830, PlaySoundClips 0x207940); SFM keeps the scale in a time helper (0x165ad0).

	vgui::DHANDLE< vgui::Menu >	m_hContextMenu;
	Color				m_tickColorMinor;
	Color				m_tickColorMajor;
	Color				m_tickLabelColor;
	Color				m_PreviewTimeColor;
	Color				m_PreviewTimeModifyColor;

	CTimelineScalerPanel	*m_pScaler[2];
	vgui::Panel				*m_pClientArea;
	vgui::ScrollBar			*m_pScrollBar;
	CTrackGroupSplitter		*m_pSplitter;
	vgui::EditablePanel		*m_pActiveToolPanel;
	CGraphEditorPanel		*m_pGraphEditorPanel;	
	CAnimSetTimelineOverlayPanel *m_pAnimSetOverlay;
	CDmeHandleMap< CDmeTrackGroup, vgui::PHandle > m_TimeLinePages;

	CPivotedSelection< CDmeHandle< CDmeBookmark > >	m_selectedBookmarks;
	DmeTime_t			m_bookmarkDragStartTime;
	DmeTime_t			m_bookmarkDragOffset;
	DmeTime_t			m_bookmarkDragDeltaTime;

	bool				m_bAutoFalloffToBookmarks;
	bool				m_bBookmarksAttachedToData;
	bool				m_bInPreviewMode;

	DmeTime_t			m_SavedTimeSelection[ TS_TIME_COUNT ];

	struct SoundClipTrackInfo_t
	{
		CDmeHandle< CDmeSoundClip > m_hSoundClip;
		DmeTime_t m_timeOffset;
		int m_guid;
		SoundClipTrackInfo_t( CDmeSoundClip *pSoundClip = NULL, DmeTime_t timeOffset = DMETIME_INVALID, int guid = -1 )
			: m_hSoundClip( pSoundClip ), m_timeOffset( timeOffset ), m_guid( guid ) {}

		static bool StartTimeLessFunc( const SoundClipTrackInfo_t &a, const SoundClipTrackInfo_t &b )
		{
			return a.m_hSoundClip->GetStartTime() < b.m_hSoundClip->GetStartTime();
		}
		static bool EndTimeLessFunc( const SoundClipTrackInfo_t &a, const SoundClipTrackInfo_t &b )
		{
			return a.m_hSoundClip->GetEndTime() < b.m_hSoundClip->GetEndTime();
		}
	};
	CUtlRBTree< SoundClipTrackInfo_t > m_soundsToStart;
	CUtlRBTree< SoundClipTrackInfo_t > m_soundsToStop;
	// SFM: new bool at +0x3d4 (OnThink 0x2083d0 +0x1ad: set once, then the time-helper listener slot is called)
	bool				m_bSFMUnknown3d4;

	friend class CAnimSetTimelineOverlayPanel;
	friend class CGraphEditorPanel;
	friend class CIFMTool;
};


#endif // BXCLIPEDITORTIMELINEPAGE_H
