// c32 soft view: CViewPortArea as declared in panels/panels_panels.h (generated, read-only) plus its
// (parent, name, bool) constructor, which the generated declaration lacks. The generated class is renamed
// away (as comicview_panels.h does for the comicview classes); include before any comicview header.
#ifndef C32_VIEWPORTAREA_H
#define C32_VIEWPORTAREA_H
#define CViewPortArea CViewPortArea_GeneratedDecl
#include "comicview/comicview_panels.h"
#undef CViewPortArea

// DECOMP: soft
class CViewPortArea : public vgui::EditablePanel, public IPreviewChangedListener, public IAnimationSetControlSelectionChangedListener, public IRenderListener
{
	DECLARE_CLASS_SIMPLE( CViewPortArea, vgui::EditablePanel );	// 3 bytes of empty members after the base

	// ---- vftable this+0x0 (vgui::EditablePanel) ----
	// slot 33 GetMessageMap (0x317cd0 [replaced]): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
	// slot 34 GetAnimMap (0x317d00 [replaced]): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
	// slot 35 GetKBMap (0x317d10 [replaced]): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
public:
	// slot 37, stock 0x103184a0, override
	CViewPortArea( vgui::Panel *parent, const char *panelName, bool b );	// stock 0x3180b0 (c32)
	virtual ~CViewPortArea();
	// slot 94, stock 0x103131c0, override, name: base vgui::Panel
	virtual void ApplySchemeSettings( class vgui::IScheme * );
	// slot 108, stock 0x103142f0, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (OnMouseWheeled, OnThink)
	// DECOMP: soft
	// (bulk.py: slot 108 declared with its folded name #1)
	virtual void OnThink();
	// DECOMP: endsoft
protected:
	// slot 136, stock 0x10318a00, override, name: base vgui::EditablePanel
	virtual void PaintBackground();
public:
	// slot 143, stock 0x10314280, override, name: base vgui::EditablePanel
	virtual void PerformLayout();
	// slot 171, stock 0x10319080, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (IsDroppable, FillRectSkippingPanel)
	// DECOMP: soft
	virtual bool IsDroppable( class CUtlVector<class KeyValues *, class CUtlMemory<class KeyValues *, int> > & );
	// DECOMP: endsoft
	// slot 174, stock 0x10319140, override, name: ambiguous: base vgui::EditablePanel slot target carries 2 folded names (RequestFocus, LoadControlSettings)
	// DECOMP: soft
	virtual void OnPanelDropped( CUtlVector< KeyValues * > &msglist );
	// DECOMP: endsoft
	// slot 258, stock 0x10313230, new, PLACEHOLDER (ret 16, this yes, return void guessed)
	virtual void Slot258_313230( int a1, int a2, int a3, int a4 );
	// slot 259, stock 0x10313cd0, new, PLACEHOLDER (ret 4, this yes, return void guessed)
	virtual void Slot259_313cd0( int a1 );
	// slot 260, stock 0x103170e0, new, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual int Slot260_3170e0();
	// slot 261, stock 0x103170f0, new, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual int Slot261_3170f0();
	// slot 262, stock 0x105c8c90, [replaced], ICF with 813 other classes, new, PLACEHOLDER (ret 0, this no, return bool guessed)
	virtual bool Slot262_5c8c90();
	// ---- vftable this+0x244 (IPreviewChangedListener) ----
	// slot 0, stock 0x103178d0, override, PLACEHOLDER (ret 8, this yes, return void guessed)
	// (IPreviewChangedListener slot 0 collides with IRenderListener Slot0_a0e289 name)
	// ---- vftable this+0x248 (IAnimationSetControlSelectionChangedListener) ----
	// slot 0, stock 0x10317890, override, name: ambiguous: base IAnimationSetControlSelectionChangedListener slot target carries 2 folded names (OnControlSelectionChanged, OnRebuildControlHierarchy)
	// DECOMP: soft
	virtual void OnControlSelectionChanged();
	// DECOMP: endsoft
	// slot 1, stock 0x103178b0, override, PLACEHOLDER (ret 0, this yes, return void guessed); ?OnControlSelectionChanged@IAnimationSetControlSelectionChangedListener@@UAEXXZ already declared for this+0x248 slot 0
	virtual void OnRebuildControlHierarchy();
	// ---- vftable this+0x24c (IRenderListener) ----
	// slot 0, stock 0x100a2b20, [replaced], ICF with 11 other classes, override, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual void Slot0_a0e289();
	// slot 1, stock 0x10317640, override, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual void Slot1_a0e289();
	// slot 2, stock 0x103151c0, override, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual void Slot2_a0e289();
	// slot 3, stock 0x103136c0, override, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot3_a0e289();
	// slot 4, stock 0x10316bf0, override, PLACEHOLDER (ret tail jmp 0x3153e0, this yes, return void guessed)
	virtual void Slot4_a0e289();
	// slot 5, stock 0x10314330, override, PLACEHOLDER (ret [], this yes, return void guessed)
	virtual void Slot5_a0e289();
	// slot 6, stock 0x103136d0, override, PLACEHOLDER (ret 8, this yes, return void guessed)
	virtual void Slot6_a0e289();
	// slot 7, stock 0x10313880, override, PLACEHOLDER (ret tail jmp 0x496870, this yes, return void guessed)
	virtual void Slot7_a0e289();
	// slot 8, stock 0x10313890, override, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual void Slot8_a0e289();

public:	// ---- fields (offsets from stock; names/types of non-attribute fields are GUESSES) ----
	// 1 constructor stores below 0x253 belong to base subobjects (not listed)
	char m_pad253[ 0x258 - 0x253 ];
	int m_unk258;	// +0x258 GUESS from "mov dword ptr [esi + 0x258], eax" in 0x3180b0
	char m_pad25c[ 0x260 - 0x25c ];
	int m_unk260;	// +0x260 GUESS from "mov dword ptr [esi + 0x260], eax" in 0x3180b0
	int m_unk264;	// +0x264 GUESS from "mov dword ptr [esi + 0x264], eax" in 0x3180b0
	int m_unk268;	// +0x268 GUESS from "mov dword ptr [esi + 0x268], ebx" in 0x3180b0
	int m_unk26c;	// +0x26c GUESS from "mov dword ptr [esi + 0x26c], ebx" in 0x3180b0
	int m_unk270;	// +0x270 GUESS from "mov dword ptr [esi + 0x270], ebx" in 0x3180b0
	int m_unk274;	// +0x274 GUESS from "mov dword ptr [esi + 0x274], ebx" in 0x3180b0
	int m_unk278;	// +0x278 GUESS from "mov dword ptr [esi + 0x278], ebx" in 0x3180b0
	int m_unk27c;	// +0x27c GUESS from "mov dword ptr [esi + 0x27c], ebx" in 0x3180b0
	int m_unk280;	// +0x280 GUESS from "mov dword ptr [esi + 0x280], eax" in 0x3180b0
	int m_unk284;	// +0x284 GUESS from "mov dword ptr [esi + 0x284], eax" in 0x3180b0
	int m_unk288;	// +0x288 GUESS from "mov dword ptr [esi + 0x288], 2" in 0x3180b0
	char m_pad28c[ 0x3cc - 0x28c ];
	char m_unk3cc;	// +0x3cc GUESS from "mov byte ptr [esi + 0x3cc], al" in 0x3180b0
	char m_pad3cd[ 0x3d4 - 0x3cd ];
	int m_unk3d4;	// +0x3d4 GUESS from "mov dword ptr [esi + 0x3d4], eax" in 0x3180b0
	int m_unk3d8;	// +0x3d8 GUESS from "mov dword ptr [esi + 0x3d8], eax" in 0x3180b0
	int m_unk3dc;	// +0x3dc GUESS from "mov dword ptr [ecx], 0xffffffff" in 0x3180b0
	short m_unk3e0;	// +0x3e0 GUESS from "mov word ptr [esi + 0x3e0], bx" in 0x3180b0
	char m_unk3e2;	// +0x3e2 GUESS from "mov byte ptr [esi + 0x3e2], bl" in 0x3180b0
	char m_pad3e3[ 0x3e4 - 0x3e3 ];
	int m_unk3e4;	// +0x3e4 GUESS from "mov dword ptr [ecx], 0xffffffff" in 0x3180b0
	short m_unk3e8;	// +0x3e8 GUESS from "mov word ptr [esi + 0x3e8], bx" in 0x3180b0
	char m_unk3ea;	// +0x3ea GUESS from "mov byte ptr [esi + 0x3ea], bl" in 0x3180b0
	char m_pad3eb[ 0x3ec - 0x3eb ];
	float m_unk3ec;	// +0x3ec GUESS from "movss dword ptr [esi + 0x3ec], xmm0" in 0x3180b0
	float m_unk3f0;	// +0x3f0 GUESS from "movss dword ptr [esi + 0x3f0], xmm0" in 0x3180b0
	char m_pad3f4[ 0x434 - 0x3f4 ];
	char m_unk434;	// +0x434 GUESS from "mov byte ptr [esi + 0x434], 1" in 0x3180b0
	char m_pad435[ 0x438 - 0x435 ];
	int m_unk438;	// +0x438 GUESS from "mov dword ptr [esi + 0x438], ebx" in 0x3180b0
	int m_unk43c;	// +0x43c GUESS from "mov dword ptr [esi + 0x43c], 0xa" in 0x3180b0
	int m_unk440;	// +0x440 GUESS from "mov dword ptr [esi + 0x440], ebx" in 0x3180b0
	int m_unk444;	// +0x444 GUESS from "mov dword ptr [esi + 0x444], ebx" in 0x3180b0
	int m_unk448;	// +0x448 GUESS from "mov dword ptr [esi + 0x448], eax" in 0x3180b0
	int m_unk44c;	// +0x44c GUESS from "mov dword ptr [esi + 0x44c], 0xffffffff" in 0x3180b0

	// ---- message map registrations (bulk.py; InitVar is defined in the emitter source) ----
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot259_313cd0 );	// stock 0x10317aa0: "DocumentChanged", 1 param(s)
};
// DECOMP: endsoft
#endif
