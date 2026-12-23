// document lane: copy of ifm_sfm/comic/comicbookcontroller.h (SFM vftable: OnMovieMakerShotGotRemoved is +0x28, RemoveClipFromMovie 0x2a7e60 +0x70)
//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef COMICBOOKCONTROLLER_H
#define COMICBOOKCONTROLLER_H
#ifdef _WIN32
#pragma once
#endif

#include "comiccreator/comicmodes.h"	// document lane: donor copy, via the ifm_donor /I
#include "comiccreator/comicbookdefines.h"	// document lane: donor copy, via the ifm_donor /I

#ifdef CCTESTBED
#include "cctestbedenvironment.h"
#else
#include "MovieMaker.h"
#include "MovieDoc.h"
#endif

class CDmeComicSettings;
class CComicEditorPage;
class CComicPageTransportPage;
class CComicTemplatesPage;
class CDmeComicPage;
class IWindowPositionMgr;
class CIFMTool;
class CMovieDoc;
class CDmElement;
class CDmeComicBook;
class CDmeComicPage;
class CDmeComicPanel;
class CDmeComicBalloon;
class CCairoContext;
class CDmeFilmClip;
class IDataModel;
class CDmeClip;
class CDmeComicSettings;
class CComicBookPasteboard;
class CComicCustomPageDialog;

// SFM: stock CComicBookController (RTTI) derives from IRenderListener (vftable 0xa8a500, 9 base slots) and
// IMovieDocumentChangedListener (+0x4, vftable 0xa8a4f8); own fields start at +0x8. Placeholder interfaces:
// DECOMP: soft
class IRenderListener
{
public:
	virtual int Slot0_335830() = 0;
	virtual int Slot1_03040() = 0;
	virtual void Slot2_030d0() = 0;
	virtual void Slot3_030f0() = 0;
	virtual void Slot4_6d6c60() = 0;
	virtual void Slot5_6d6c60() = 0;
	virtual void OnLDRResultWritten( int nCurrentSample, int nTotalSamples ) = 0;	// slot 6 (0x3110, ret 8)
	virtual void Slot7_031b0() = 0;
	virtual void Slot8_031c0() = 0;
};
class IMovieDocumentChangedListener
{
public:
	virtual void OnMovieMakerDocumentHasChanged() = 0;	// +0x4 slot 0 (0x3380)
};
// DECOMP: endsoft

class CComicBookController : public IRenderListener, public IMovieDocumentChangedListener
{
public:
	// SFM: IRenderListener overrides (stock slots 0-5, 7, 8)
	// DECOMP: soft
	virtual int Slot0_335830();
	virtual int Slot1_03040();
	virtual void Slot2_030d0();
	virtual void Slot3_030f0();
	virtual void Slot4_6d6c60();
	virtual void Slot5_6d6c60();
	virtual void Slot7_031b0();
	virtual void Slot8_031c0();
	// DECOMP: endsoft
	static CComicBookController *SharedController();
	void Unk_TextSelectionChanged_11b0( int nSelectionStart, int nSelectionEnd );	// SFM: 0x11b0, called by CDmeComicTextBox 0x1df10 (name placeholder)
	~CComicBookController();


	// Pasteboard
	static CComicBookPasteboard *GeneralPasteboard();
	void ActionPasteUnicodeStringFromPasteboard( bool ignoreFirstBalloon = false );

	// Data
	DmFileId_t GetActiveFileId();
	CDmeComicBook *GetActiveComicBook();
	CDmeComicPage *GetSelectedComicPage();
	CDmeComicSettings *GetComicSettings();

	// Notification from MovieMaker
	virtual void OnLDRResultWritten( int nCurrentSample, int nTotalSamples );
	virtual void OnMovieMakerDocumentHasChanged();
	virtual void OnMovieMakerGotDirty();
	virtual void OnMovieMakerShotGotRemoved( CDmeClip *aShot );
	// SFM: stock slot 11 (0x31f0) is new
	virtual int Slot11_031f0();

	// Pages
	void CreatePages();
	bool IsDuringPagesCreation();
	void DestroyPages();

	void SetEditorPage( CComicEditorPage *pPage );
	CComicEditorPage *GetEditorPage();
	
	void SetPageTransportPage( CComicPageTransportPage *pPage );
	CComicPageTransportPage *GetPageTransportPage();
	void UpdatePageTransportPageWithContext( CDmeComicPage *page, CCairoContext *sourceContext, float scaleFactor );
	void UpdatePageTransportPageContent( bool performRelayout );

	void SetTemplatesPage( CComicTemplatesPage *pPage );
	CComicTemplatesPage *GetTemplatesPage();

	// Actions
	void ActionCreateNewComic( int pageWidth = 0, int pageHeight = 0 );
	CDmeComicPage *ActionAddNewPage( int pageWidth = 0, int pageHeight = 0, bool withBalloon = false );
	void ActionDeletePage( CDmeComicPage *pPage );
	void ActionSelectPage( CDmeComicPage *pPage );
	CDmeComicPanel *ActionAddNewPanel( float x = UNKNOWN_COORDINATE, float y = UNKNOWN_COORDINATE,
		CDmeFilmClip *aShot = NULL, DmeTime_t globalShotTime = DmeTime_t(0), bool ensureNoOverlapping = false );
	CDmeComicBalloon *ActionAddNewBalloon( float x = UNKNOWN_COORDINATE, float y = UNKNOWN_COORDINATE );
	// SFM: both take a wrap-around flag (stock 0x2310/0x2270 ret 4; GotoFirstPage/GotoLastPage when it is set)
	void ActionGotoNextPage( bool bWrapAround = false );
	void ActionGotoPreviousPage( bool bWrapAround = false );
	void ActionGotoFirstPage( );
	void ActionGotoLastPage( );
	void ActionGotoSelectedPage( );
	void ActionGoVisiblePagesForward();
	void ActionGoVisiblePagesBackward();
	void ActionOpenElementInMovieMaker( CDmElement *element, bool bringToFront );
	void ActionOpenComicSettingsInMovieMaker( bool bringToFront );
	void ActionToggleEditorOverlayVisibility();

	bool CComicBookController::GetEditorOverlayIsVisible();

	// Mode
	void EnterMode( ComicEditorMode_t newMode );
	ComicEditorMode_t GetMode( );
	static ComicEditorMode_t Mode( );
	bool CanSelectPanelsInLayoutMode();
	void SetCanSelectPanelsInLayoutMode( bool newValue );
	bool CanSelectBalloonsInLayoutMode();
	void SetCanSelectBalloonsInLayoutMode( bool newValue );

	// Database for Page preview
	CCairoContext *GetPreviewContextForPage( CDmeComicPage *page );
	void UpdatePagePreviewDatabaseWithPageAndContext( CDmeComicPage *page, CCairoContext *sourceContext, float scaleFactor, bool createEmptyPage = false );
	int GetPagePreviewMaximumWidth();
	int GetPagePreviewMaximumHeight();

	// MISC
	void DefaultPageWidthAndHeightHasChanged( int pageWidth, int pageHeight );
	
private:
	CComicBookController();

	vgui::DHANDLE< CComicEditorPage > m_pComicEditorPage;
	vgui::DHANDLE< CComicPageTransportPage > m_pComicPageTransportPage;
	vgui::DHANDLE< CComicTemplatesPage > m_pComicTemplatesPage;
	bool m_bIsDuringPagesCreation;

	DmeTime_t m_LastPanelTime;
	
	CComicBookPasteboard *m_GeneralPasteboard;
	int m_SFMUnk20;	// SFM: stock m_nMode is at +0x24 (EnterMode 0x10b0), m_LastPanelTime at +0x18 (0x31d0): one 4-byte field added (position GUESS)

	ComicEditorMode_t m_nMode;
	bool m_bCanSelectPanelsInLayoutMode;
	bool m_bCanSelectBalloonsInLayoutMode;

	// databases
	CUtlMap< CDmeComicPage*, CCairoContext* > m_PagePreviewToCairoContextDatabase;
	int m_nPagePreviewMaximumWidth;
	int m_nPagePreviewMaximumHeight;

};

#endif // COMICBOOKCONTROLLER_H
