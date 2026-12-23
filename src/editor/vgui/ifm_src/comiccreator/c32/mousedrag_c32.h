// c32 soft view: CMouseDraggablePanel as declared in panels/panels_panels.h (generated, read-only) plus its
// (parent, name) constructor, which the generated declaration lacks. The generated class is renamed away
// (like comicview_panels.h does for the comicview classes); include this before any comicview header.
#ifndef C32_MOUSEDRAG_H
#define C32_MOUSEDRAG_H
#define CMouseDraggablePanel CMouseDraggablePanel_GeneratedDecl
#include "comicview/comicview_panels.h"
#undef CMouseDraggablePanel

// DECOMP: soft
class CMouseDraggablePanel : public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CMouseDraggablePanel, vgui::Panel );	// 3 bytes of empty members after the base
public:
	CMouseDraggablePanel( vgui::Panel *parent, const char *panelName );	// stock 0x2747b0 (c32)
	virtual ~CMouseDraggablePanel();	// added by bulk.py (implicit in stock)

	// slot 33 GetMessageMap (0x274460): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
	// slot 34 GetAnimMap (0x274490): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
	// slot 35 GetKBMap (0x2744a0): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
public:
	// slot 37, stock 0x10274910, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (OnMove, ~)
	// DECOMP: soft
	// (bulk.py: this declaration did not land in slot 37; dropped) virtual void OnMove();
	// DECOMP: endsoft
	// slot 69, stock 0x10273150, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (GetCursor, GetBorder)
	// DECOMP: soft
	virtual unsigned long GetCursor();
	// DECOMP: endsoft
	// slot 104, stock 0x10273c10, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (OnMouseCaptureLost, OnMousePressed)
	// DECOMP: soft
	virtual void OnMouseCaptureLost();
	// DECOMP: endsoft
	// slot 108, stock 0x10273ba0, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (OnMouseWheeled, OnThink)
	// DECOMP: soft
	// (bulk.py: slot 108 declared with its folded name #1)
	virtual void OnThink();
	// DECOMP: endsoft
	// slot 109, stock 0x10273be0, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (SetTriplePressAllowed, OnCursorMoved)
	// DECOMP: soft
	// (bulk.py: slot 109 declared with its folded name #1)
	virtual void OnCursorMoved( int, int );
	// DECOMP: endsoft
	// slot 114, stock 0x102744d0, override, name: ambiguous: base vgui::Panel slot target carries 35 folded names (IsValidKeyBindingsContext, RequestFocus, GetDropTarget, GetDragPanel, ...)
	// DECOMP: soft
	// (bulk.py: this declaration did not land in slot 114; dropped) virtual bool IsValidKeyBindingsContext() const;
	// DECOMP: endsoft
	// slot 116, stock 0x10273c30, override, PLACEHOLDER (ret 4, this yes, return void guessed); ?IsValidKeyBindingsContext@Panel@vgui@@UBE_NXZ already declared for this+0x0 slot 114
	// (bulk.py: this declaration did not land in slot 116; dropped) virtual void Slot116_273c30( int a1 );
	// slot 117, stock 0x109e3670, [replaced], ICF with 6 other classes, override, PLACEHOLDER (ret [0, 4], this yes, return int guessed); ?OnMouseWheeled@Panel@vgui@@UAEXH@Z already declared for this+0x0 slot 108
	// (bulk.py: this declaration did not land in slot 117; dropped) virtual int Slot117_9e3670();
	// slot 182, stock 0x10272c10, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (NavigateFrom, CanStartDragging)
	// DECOMP: soft
	// (bulk.py: slot 182 declared with its folded name #1)
	virtual bool CanStartDragging( int, int, int, int );
	// DECOMP: endsoft
	// slot 231, stock 0x106d6c60, [replaced], ICF with 811 other classes, new, PLACEHOLDER (ret 0, this no, return void guessed)
	virtual void Slot231_6d6c60();
	// slot 232, stock 0x106d6c60, [replaced], ICF with 811 other classes, new, PLACEHOLDER (ret 0, this no, return void guessed)
	virtual void Slot232_6d6c60();
	// slot 233, stock 0x106d6c60, [replaced], ICF with 811 other classes, new, PLACEHOLDER (ret 0, this no, return void guessed)
	virtual void Slot233_6d6c60();

public:	// ---- fields (offsets from stock; names/types of non-attribute fields are GUESSES) ----
	// 1 constructor stores below 0x183 belong to base subobjects (not listed)
	char m_pad183[ 0x188 - 0x183 ];
	int m_unk188;	// +0x188 GUESS from "mov dword ptr [esi + 0x188], eax" in 0x2747b0
	void * m_unk18c;	// +0x18c GUESS from "mov dword ptr [esi + 0x18c], 0x10ae27b8" in 0x2747b0 (vftable of CMouseDragOperationsMgr: an embedded object)
	char m_unk190;	// +0x190 GUESS from "mov byte ptr [esi + 0x190], dl" in 0x2747b0
	char m_pad191[ 0x194 - 0x191 ];
	int m_unk194;	// +0x194 GUESS from "mov dword ptr [esi + 0x194], ebx" in 0x2747b0
	int m_unk198;	// +0x198 GUESS from "mov dword ptr [esi + 0x198], eax" in 0x2747b0
	int m_unk19c;	// +0x19c GUESS from "mov dword ptr [esi + 0x19c], ebx" in 0x2747b0
	int m_unk1a0;	// +0x1a0 GUESS from "mov dword ptr [esi + 0x1a0], ebx" in 0x2747b0
	int m_unk1a4;	// +0x1a4 GUESS from "mov dword ptr [esi + 0x1a4], ecx" in 0x2747b0
	int m_unk1a8;	// +0x1a8 GUESS from "mov dword ptr [esi + 0x1a8], ecx" in 0x2747b0
	int m_unk1ac;	// +0x1ac GUESS from "mov dword ptr [esi + 0x1ac], eax" in 0x2747b0
	int m_unk1b0;	// +0x1b0 GUESS from "mov dword ptr [esi + 0x1b0], eax" in 0x2747b0
	int m_unk1b4;	// +0x1b4 GUESS from "mov dword ptr [esi + 0x1b4], ecx" in 0x2747b0
	int m_unk1b8;	// +0x1b8 GUESS from "mov dword ptr [esi + 0x1b8], ebx" in 0x2747b0
	int m_unk1bc;	// +0x1bc GUESS from "mov dword ptr [esi + 0x1bc], ebx" in 0x2747b0
	int m_unk1c0;	// +0x1c0 GUESS from "mov dword ptr [esi + 0x1c0], ebx" in 0x2747b0
	int m_unk1c4;	// +0x1c4 GUESS from "mov dword ptr [esi + 0x1c4], ebx" in 0x2747b0
	int m_unk1c8;	// +0x1c8 GUESS from "mov dword ptr [esi + 0x1c8], ebx" in 0x2747b0

	// ---- message map registrations (bulk.py; InitVar is defined in the emitter source) ----
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot231_6d6c60 );	// stock 0x10274520: "MouseDragFinished", 0 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot232_6d6c60 );	// stock 0x102745b0: "MouseDragStarted", 0 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot233_6d6c60 );	// stock 0x10274640: "MouseDragContinued", 0 param(s)
};
// DECOMP: endsoft
#endif
