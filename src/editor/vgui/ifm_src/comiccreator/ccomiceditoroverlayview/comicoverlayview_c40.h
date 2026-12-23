// c40 copy of retry/c32/comicoverlayview_c32.h: +0x3a0 is a vgui::PHandle, Paint override (slot 137).
// c32 local copy of include/comicview/comicoverlayview.h (read-only lane header) adding the (parent, name)
// constructor (stock 0x25520). Same include guard: include INSTEAD of the lane header.
// CComicEditorOverlayView (stock ctor 0x25520, ??_G 0x24e40, vftable 0xa8d3ac, 238 slots, size 0x3a4):
// the status overlay on top of the comic page view (page "%d / %d", zoom "%d %%", font, cursor). Its input
// slots forward to the panel its parent returns from slot 263. Whole class soft (names are guesses).
#ifndef COMICVIEW_COMICOVERLAYVIEW_H
#define COMICVIEW_COMICOVERLAYVIEW_H

#include "comicview/comicview_panels.h"
#include "comicview/comicview_types.h"
#include "vgui_controls/PHandle.h"

// DECOMP: soft
// the overlay's parent: slot 263 returns the panel that receives the forwarded input
class CSoftComicOverlayHost : public CSoftVPad_263
{
public:
	virtual vgui::Panel *Unk263();
};

class CComicEditorOverlayView : public CMouseDraggablePanel
{
	DECLARE_CLASS_SIMPLE( CComicEditorOverlayView, CMouseDraggablePanel );
public:
	CComicEditorOverlayView( vgui::Panel *parent, const char *panelName );	// stock 0x25520 (c32)
	virtual ~CComicEditorOverlayView();	// slot 37, ??_G 0x24e40

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );	// slot 94, 0x24b10
	virtual void OnMouseCaptureLost();	// slot 104, 0x24c40
	virtual void Paint();	// slot 137, 0x250e0
	virtual void OnMousePressed( vgui::MouseCode code );	// slot 114, 0x252f0
	virtual void OnMouseDoublePressed( vgui::MouseCode code );	// slot 115, 0x24bb0
	virtual void OnMouseReleased( vgui::MouseCode code );	// slot 116, 0x24c10
	virtual void OnMouseWheeled( int delta );	// slot 117, 0x24c70
	virtual void OnMouseTriplePressed( vgui::MouseCode code );	// slot 120, 0x24be0
	virtual void OnKeyCodePressed( vgui::KeyCode code );	// slot 130, 0x24d00
	virtual void OnKeyCodeTyped( vgui::KeyCode code );	// slot 131, 0x24ca0
	virtual void OnKeyTyped( wchar_t unichar );	// slot 132, 0x24cd0
	virtual void OnKeyCodeReleased( vgui::KeyCode code );	// slot 133, 0x24d30

	// ---- new slots 234..237 ----
	virtual void SetPageText( int nPage, int nPageCount );	// slot 234, 0x24e70
	virtual void SetZoomText( int nPercent );	// slot 235, 0x24ef0
	virtual void SetFontText( const char *pFontName, float flSize );	// slot 236, 0x24f60
	virtual void SetCursorText( int nCursor, int nCursorEnd );	// slot 237, 0x25070

	vgui::Panel *GetInputTarget();	// 0x24b90

public:
	// ---- fields (0x1cc = sizeof( CMouseDraggablePanel ), +3 from DECLARE_CLASS_SIMPLE) ----
	char m_pad1cf[ 0x1d0 - 0x1cf ];
	vgui::HFont m_hLargeFont;	// +0x1d0 "DmePropertyVeryLarge"
	vgui::HFont m_hFont;	// +0x1d4 "DmeProperty"
	wchar_t m_wszPage[ 64 ];	// +0x1d8
	int m_nPageWide, m_nPageTall;	// +0x258
	wchar_t m_wszZoom[ 10 ];	// +0x260
	int m_nZoomWide, m_nZoomTall;	// +0x274
	char m_szFontName[ 0x34 ];	// +0x27c
	float m_flFontSize;	// +0x2b0
	wchar_t m_wszFontName[ 50 ];	// +0x2b4
	int m_nFontNameWide, m_nFontNameTall;	// +0x318
	wchar_t m_wszFontSize[ 10 ];	// +0x320
	int m_nFontSizeWide, m_nFontSizeTall;	// +0x334
	wchar_t m_wszCursor[ 50 ];	// +0x33c
	vgui::PHandle m_hInputTarget;	// +0x3a0 (PHandle: ctor stores INVALID_PANEL = -1; OnMousePressed 0x252f0 Get/Set)
};
// DECOMP: endsoft

#endif // COMICVIEW_COMICOVERLAYVIEW_H
