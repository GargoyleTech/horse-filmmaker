// Soft view of CComicPageView for CameraHelper< CComicPageView >: only the virtual slots the template uses.
// Slots 270-278 (stock 0x2c2b0..0x2c300, 0x27730, 0x5c8c90) forward to the viewport area at +0x414.
#pragma once
#include "vgui_controls/Panel.h"

#define CPV_PAD8(n) virtual void Pad##n##_0(); virtual void Pad##n##_1(); virtual void Pad##n##_2(); virtual void Pad##n##_3(); \
	virtual void Pad##n##_4(); virtual void Pad##n##_5(); virtual void Pad##n##_6(); virtual void Pad##n##_7();
#define CPV_PAD1(n) virtual void Pad##n##_x();

// DECOMP: soft
class CComicPageView : public vgui::Panel
{
public:
	virtual void OnThink();	// Panel slot 108 override, stock 0x2ea80
	// slots 231..269: unrelated CMouseDraggablePanel / CComicPageView virtuals
	CPV_PAD8(a) CPV_PAD8(b) CPV_PAD8(c) CPV_PAD8(d)
	CPV_PAD1(e0) CPV_PAD1(e1) CPV_PAD1(e2) CPV_PAD1(e3) CPV_PAD1(e4) CPV_PAD1(e5) CPV_PAD1(e6)
	virtual void ClearOrtho();	// slot 270
	virtual CViewPortArea *GetArea();	// slot 271
	virtual CViewPortArea *GetViewPortArea272();	// slot 272
	virtual bool IsOrtho();	// slot 273
	virtual CDmeCamera *GetWorkCamera();	// slot 274
	virtual void SetOrthoCamera();	// slot 275
	virtual bool IsUpdatingCamera276();	// slot 276
	virtual float GetOrthoZoomFactor();	// slot 277
	virtual bool IsLassoSelecting();	// slot 278

	char m_padPanel[ 0x418 - sizeof( vgui::Panel ) ];
	CameraHelper< CComicPageView > m_CameraHelper;	// +0x418 (see bigfn/0x2c380)
	bool m_bIsUsingCameraHelper;	// +0x4b8
};
// DECOMP: endsoft
