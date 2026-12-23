#pragma once
// SFM Qt dialogs lane: CPosterLayoff, the vgui poster layoff frame (stock 0x148a10..0x14aae0; vftable 0xabe98c, 304
// slots, 0x368 bytes). Mirror of the bulk declaration in misc/misc_panels.h (same placeholder slot names, so the
// mangling agrees) with the slot-31 override and the non-virtual helpers that header lacks; never include both.
#include "vgui_controls/frame.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/Label.h"

class KeyValues;

class CPosterLayoff : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CPosterLayoff, vgui::Frame );
public:
	virtual ~CPosterLayoff();

	virtual void OnKeyFocusTicked();		// slot 31, 0x1490e0: enables the layoff button while the file name is non-empty
	virtual void OnCommand( const char *pCommand );	// slot 103, 0x1499b0
protected:
	virtual void OnClose();					// slot 257 (thunk to vgui::Frame::OnClose)
public:
	virtual void DoModal();					// slot 289, 0x148a10
	virtual void Slot137_148c30();			// slot 137, 0x148c30: clamps the duration entry against the movie (result unused)
	virtual void Slot301_148c10( KeyValues *pParams );	// slot 301, 0x148c10: "DocumentChanged" -> m_pDocument
	virtual void Slot302_149570( KeyValues *pParams );	// slot 302, 0x149570: "TextChanged"
	virtual void Slot303_149e70( KeyValues *pParams );	// slot 303, 0x149e70: "CheckButtonChecked"

// DECOMP: soft
	void OnFileNameTextChanged_148e80( KeyValues *pParams );	// 0x148e80
	void OnUnitsChanged_148d30( KeyValues *pParams, vgui::TextEntry *pEntry, bool *pbPixels );	// 0x148d30: "pixels"/"inches" combo text
	void UpdateAspectRatio_1494f0();	// 0x1494f0: remembers height/width when the constrain check box turns on
	int GetWidthPixels_149180();		// 0x149180: width entry -> pixels (inches * DPI when not in pixels)
	void SetWidthPixels_149250( int nPixels );	// 0x149250
	int GetHeightPixels_149410();		// 0x149410
	void SetHeightPixels_149330( int nPixels );	// 0x149330
// DECOMP: endsoft

public:
	char m_pad2db[ 0x2e0 - 0x2db ];
	void *m_pDocument;					// +0x2e0 ("document" of the DocumentChanged message)
	vgui::Label *m_pDurationLabel;		// +0x2e4 ("Time" / "Frame")
	vgui::TextEntry *m_pFileNameEntry;	// +0x2e8
	int m_n2ec;
	vgui::Panel *m_pLayoffButton;		// +0x2f0 (enabled while the file name is non-empty)
	int m_n2f4;
	vgui::TextEntry *m_pDurationEntry;	// +0x2f8 (seconds or frames, see m_bDurationInSeconds)
	vgui::Panel *m_pFileNamePanel;		// +0x2fc (TextChanged sender -> OnFileNameTextChanged_148e80)
	vgui::Panel *m_pWidthUnitsCombo;	// +0x300 (TextChanged sender -> OnUnitsChanged_148d30 for the width)
	vgui::Panel *m_pHeightUnitsCombo;	// +0x304
	vgui::TextEntry *m_pWidthEntry;		// +0x308
	vgui::TextEntry *m_pHeightEntry;	// +0x30c
	vgui::TextEntry *m_pDPIEntry;		// +0x310 (default 300)
	vgui::CheckButton *m_pGameMaskChecks[ 8 ];	// +0x314 (drawGameRenderablesMask bits 1<<0..1<<7)
	vgui::CheckButton *m_pToolMaskChecks[ 4 ];	// +0x334 (drawToolRenderablesMask bits 1<<0..1<<3)
	vgui::CheckButton *m_pConstrainAspectCheck;	// +0x344
	char m_pad348[ 0x350 - 0x348 ];
	bool m_bDurationInSeconds;			// +0x350 (else frames)
	bool m_bWidthInPixels;				// +0x351 (else inches)
	bool m_bHeightInPixels;				// +0x352
	char m_pad353[ 0x358 - 0x353 ];
	int m_nLastWidth;					// +0x358 (pixels at the last TextChanged)
	int m_nLastHeight;					// +0x35c
	float m_flAspectRatio;				// +0x360 (height / width)
	bool m_bConstrainAspect;			// +0x364 (check box state at the last update)
	char m_pad365[ 0x368 - 0x365 ];
};
