// CComicEditorPage (vgui::EditablePanel + IDmeUserSettingsChangedListener @0x244, ctor 0x26790, ??_G 0x260a0,
// vftable 0xa8d85c (270 slots), size 0x280): the comic editor tab page holding the content view, the page view,
// the status overlay, the mode toggle buttons and the 3D viewport. The generated declaration
// (comic/comic_panels.h) is hidden via comicview_comicpanels.h and redeclared with fields. Whole class soft;
// slot names kept from the generated header (the message-map InitVar entries bind them).
#ifndef COMICVIEW_COMICEDITORPAGE_H
#define COMICVIEW_COMICEDITORPAGE_H

#include "comicview/comicview_comicpanels.h"
#include "comicview/comicpageview.h"
#include "comicview/comicoverlayview.h"
#include "comicview/comicviewportarea.h"
#include "comicview/comictogglebutton.h"
#include "movieobjects/idmeusersettingschangedlistener.h"

class KeyValues;

// DECOMP: soft
// CComicEditorContentView (ctor 0x249e0, "AAA")
class CComicEditorContentView;

// CDmeComicPage slot 21: page aspect ratio (the generated header guesses void)
class CSoftComicPageAspect : public CSoftVPad_21
{
public:
	virtual float Unk21();
};
// the object passed to CComicEditorPage slot 261 (page list owner): slot 14 -> list (slot 19 count), slot 15 index
class CSoftComicPageCount : public CSoftVPad_19
{
public:
	virtual int Unk19();
};
class CSoftComicPageSource : public CSoftVPad_14
{
public:
	virtual CSoftComicPageCount *Unk14();
	virtual int Unk15();
};

class CComicEditorPage : public vgui::EditablePanel, public IDmeUserSettingsChangedListener
{
	DECLARE_CLASS_SIMPLE( CComicEditorPage, vgui::EditablePanel );
protected:
	virtual void OnSizeChanged( int, int );	// slot 11 (folded)
public:
	virtual ~CComicEditorPage();	// slot 37, ??_G 0x260a0
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );	// slot 94 (folded)
	virtual void OnSetFocus();	// slot 105, 0x25fb0
	virtual void PerformLayout();	// slot 143, 0x25c00
	virtual void Slot258_25660();	// slot 258
	virtual bool Slot259_5c8c90();	// slot 259 (folded)
	virtual void Slot260_25dd0( int a1 );	// slot 260
	virtual void Slot261_25e30( CSoftComicPageSource *pSource );	// slot 261: updates buttons/overlay
	virtual void Slot262_25f90( CSoftComicObject *pObject );	// slot 262: forwards to page view slot 252
	virtual int Slot263_25fd0();	// slot 263
	virtual int Slot264_9fa9f0();	// slot 264 (folded)
	virtual void Slot265_26140();	// slot 265
	virtual void Slot266_25b40( KeyValues *pParams );	// slot 266 "ButtonToggled"
	virtual void Slot267_25690();	// slot 267 "OpenContextMenu"
	virtual void Slot268_256b0();	// slot 268 "CancelExportComic"
	virtual void Slot269_256c0();	// slot 269: creates the children
	virtual void OnUserSettingsChanged( KeyValues *pParams );	// listener slot 0, 0x260e0

public:
	char m_pad24b[ 0x254 - 0x24b ];
	int m_unk254;	// +0x254 (ctor: -1)
	vgui::Panel *m_pContentView;	// +0x258 "AAA"
	CComicEditorOverlayView *m_pOverlay;	// +0x25c "BBB"
	CComicPageView *m_pPageView;	// +0x260 "CCC"
	CComicToggleButton *m_pModeButtons[ 3 ];	// +0x264 layout / text / content mode
	vgui::Panel *m_pButtons[ 2 ];	// +0x270
	CComicViewPortArea *m_pViewport;	// +0x278 "ComicViewPort"
	char m_pad27c[ 0x280 - 0x27c ];
};
// DECOMP: endsoft

#endif // COMICVIEW_COMICEDITORPAGE_H
