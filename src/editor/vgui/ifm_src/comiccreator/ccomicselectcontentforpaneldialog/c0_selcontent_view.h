// retry/c0 round 3: SFM layout view of CComicSelectContentForPanelDialog (vftable 0xa90334, 310 slots).
// Field offsets from the stock ctor 0x3d110 and DoModal 0x3cb40; names are guesses. The class name is hard,
// new-slot method names are placeholders (soft). Replaces the donor-era lane header for these sources only.
#ifndef C0_SELCONTENT_VIEW_H
#define C0_SELCONTENT_VIEW_H
#pragma once

#include "vgui_controls/frame.h"
#include "datamodel/dmehandle.h"
#include "tier1/timeutils.h"

class CViewPortArea;
class CClipScrubber;
class CTimeCode;
class CDmeComicPage;
class CDmeComicPanel;
namespace vgui { class CheckButton; class Button; }

class CComicSelectContentForPanelDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CComicSelectContentForPanelDialog, vgui::Frame );

public:
	CComicSelectContentForPanelDialog( vgui::Panel *pParent, const char *pTitle );
	virtual ~CComicSelectContentForPanelDialog();

	virtual void OnCommand( const char *pCommand );
protected:
	virtual void OnClose();
public:
	// DECOMP: soft
	virtual void Slot301_3cf10();	// "Select": replace the panel content
	virtual void Slot302_3cf60();	// "Add": add a panel
	virtual void Slot303_3c870();	// "Done" (CloseModal)
	virtual void Slot304_3c870();	// "Cancel" (CloseModal)
	virtual void Slot305_3c800( CDmeComicPage *page, float x, float y );
	virtual void Slot306_3c840( CDmeComicPanel *panel );
	MESSAGE_FUNC_PARAMS( Slot307_3c950, "ButtonToggled", kv );
	MESSAGE_FUNC_PARAMS( Slot308_3c9d0, "SliderHasMoved", kv );
	virtual void Slot309_3cb40( int nMode, CDmeComicPage *page, CDmeComicPanel *panel, float x, float y );

	int Unk_3c7d0();	// render-listener query on the viewport (CComicPageView slot 416)
	void Unk_FillActionKeys_3cd70( KeyValues *pKeys );
	// DECOMP: endsoft

	inline void UpdateWorkCameraFromShot();

	bool m_bMotionBlurWasOn;	// +0x2dd
	bool m_bUseStaticCamera;	// +0x2de
	DmeTime_t m_StartTime;		// +0x2e0
	bool m_bHeadWasLocked;		// +0x2e4
	CViewPortArea *m_pViewportArea;	// +0x2e8
	CClipScrubber *m_pScrubber;	// +0x2ec
	CTimeCode *m_pTimeCode;		// +0x2f0
	vgui::CheckButton *m_pUseStaticCameraCheck;	// +0x2f4
	vgui::Button *m_pAddButton;	// +0x2f8
	vgui::Button *m_pAddAndDoneButton;	// +0x2fc
	vgui::Button *m_pDoneButton;	// +0x300
	vgui::Button *m_pCancelButton;	// +0x304
	vgui::Button *m_pSelectButton;	// +0x308
	int m_nCreatedPanelsCounter;	// +0x30c
	float m_flFirstXPosition;	// +0x310
	float m_flFirstYPosition;	// +0x314
	CDmeComicPage *m_PageWhenStarting;	// +0x318
	CDmeHandle< CDmeComicPanel > m_hPanel;	// +0x31c
};

#endif
