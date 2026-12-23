// Comic lane: soft views of the SFM-era CComicPageView / CComicViewPortArea vftables (see NOTES.md round 5).
#ifndef COMIC_PAGEVIEW_OPS_H
#define COMIC_PAGEVIEW_OPS_H
#include "comic_vpad.h"
class CDmeComicPage;
class CDmeComicPanel;
class CDmeComicMetaObject;
class CComicViewPortArea;
// SFM: the stock CComicPageView vftable differs from the donor one (lane header keeps the donor order);
// calls go through a soft slot view. Slots from 0x256c0 / 0x26140: 240 GetPage (+0x3c0), 241 SetViewPortArea
// (+0x3c4), 242 HandleMousePressed (+0x3c8, 0x43810 +0x173), 252 SetSelectedObject (+0x3f0), 255 GetSelectedObjects (+0x3fc), 258 IsSingleSelection (+0x408),
// 262 IsInSingleEditSelectionMode (+0x418), 265 GetSingleEditSelectedObject (+0x424), 281 ViewToPageXY (+0x464).
// DECOMP: soft
class CSoftComicPageViewOps : public CComicLaneVPad_240
{
public:
	virtual CDmeComicPage *GetPage();	// 240
	virtual void SetViewPortArea( CComicViewPortArea *pViewPortArea );	// 241
	virtual void HandleMousePressed( vgui::MouseCode code, bool mousePressedInView, int cursorX, int cursorY );	// 242
	virtual void Pad243(); virtual void Pad244(); virtual void Pad245(); virtual void Pad246();
	virtual void Pad247(); virtual void Pad248(); virtual void Pad249(); virtual void Pad250(); virtual void Pad251();
	virtual void SetSelectedObject( CDmeComicMetaObject *object );	// 252
	virtual void Pad253(); virtual void Pad254();
	virtual CUtlVector< CDmeComicMetaObject * > *GetSelectedObjects();	// 255
	virtual void Pad256(); virtual void Pad257();
	virtual bool IsSingleSelection();	// 258
	virtual void Pad259(); virtual void Pad260(); virtual void Pad261();
	virtual bool IsInSingleEditSelectionMode();	// 262
	virtual void Pad263(); virtual void Pad264();
	virtual CDmeComicMetaObject *GetSingleEditSelectedObject();	// 265
	virtual void Pad266(); virtual void Pad267(); virtual void Pad268(); virtual void Pad269(); virtual void Pad270();
	virtual void Pad271(); virtual void Pad272(); virtual void Pad273(); virtual void Pad274(); virtual void Pad275();
	virtual void Pad276(); virtual void Pad277(); virtual void Pad278(); virtual void Pad279(); virtual void Pad280();
	virtual void ViewToPageXY( int viewX, int viewY, float *pageX, float *pageY );	// 281 (+0x464, 0x95d0 +0x2e)
};
// SFM: CComicViewPortArea::SetPanel is stock slot 287 (+0x47c, 0x26140 +0x17d)
class CSoftComicViewPortOps : public CComicLaneVPad_287
{
public:
	virtual void SetPanel( CDmeComicPanel *panel );	// 287
};
// DECOMP: endsoft
#endif
