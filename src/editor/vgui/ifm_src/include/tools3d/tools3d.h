//====== SFM 3D transform tools and manipulators (reconstructed, tools3d lane) ======
//
// Hand-maintained copy of the CBase3DViewportTool / C3DCameraTool / C3DMoveTransformTool /
// CIFMTransformManipulator declarations of viewport/viewport_panels.h (bulk.py generated), with
// slot signatures and layouts corrected from the stock code. Never include both headers in one TU.
// Slot<N>_<rva> names are placeholders (soft); names between DECOMP: soft markers are guesses.
//==============================================================================
#ifndef SFM_TOOLS3D_H
#define SFM_TOOLS3D_H
#pragma once

#include "sfmbase/sfm_messagemap.h"
#include "vgui_controls/EditablePanel.h"
#include "panels/panels_classes.h"
#include "timeline/timeline_classes.h"
#include "mathlib/mathlib.h"
#include "Color.h"
#include "datamodel/dmelement.h"
#include "tools3d/tools3d_types.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/Menu.h"

class KeyValues;

class C3DCameraTool;
class C3DMoveTransformTool;

// Stand-ins for the SFM interfaces IPreviewChangedListener / ITimeSelectionOperationPanel
// (panels/panels_classes.h, timeline/timeline_classes.h declare them with Slot<N>_a0e289 names and
// no parameters, so C3DMoveTransformTool's overrides would not override them). Layout-equivalent:
// one vfptr each. The real RTTI names are the ones without _T3D; never emit their vftables here.
// DECOMP: soft
class IPreviewChangedListener_T3D
{
public:
	virtual void Slot0_2f7560( int a1, int a2 ) = 0;
};
class ITimeSelectionOperationPanel_T3D
{
public:
	virtual void Slot0_2f7670() = 0;
	virtual class CDmeTimeSelection *Slot1_2fbfa0() = 0;
	virtual class CDmeTimeSelection *Slot2_2fbfa0() = 0;
	virtual CToolTimelinePage_Unknown *Slot3_2f7680() = 0;
	virtual void Slot4_2f7690() = 0;
	virtual void Slot5_2f76b0( int a1 ) = 0;
	virtual DmeTime_t Slot6_2f7390( int x ) = 0;	// pixel -> time
	virtual int Slot7_2f76e0( DmeTime_t t, int a2 ) = 0;	// time -> pixel
	virtual void Slot8_2f7760( int a1, int a2 ) = 0;
	virtual int Slot9_2d3870( int a1 ) = 0;
};
// Free helpers (cdecl) of the transform tools TU.
bool Sub_30b900( CTransformToolState_Unknown *pState, const Vector &v, Vector &screen );	// world -> normalized screen; true when behind
void Sub_2fdfd0( CTransformToolState_Unknown *pState, float x, float y, Vector &org, Vector &dir );	// pixel -> ray
// DECOMP: endsoft
class CBase3DViewportTool;
class CIFMTransformManipulator;

//
// RTTI .?AVCBase3DViewportTool@@  (??_7CBase3DViewportTool@@6B@)
//   base vgui::EditablePanel                      mdisp 0x0  (direct)
//   base vgui::Panel                              mdisp 0x0
//   base vgui::IClientPanel                       mdisp 0x0
//   base vgui::IForceVirtualInheritancePanel      mdisp 0x0 pdisp 4 vdisp 4 (virtual)
//   vftable 0xaf25ac this+0x0: 283 slots (no relocation); base vgui::EditablePanel: 248 inherited, 10 overridden, 25 new; 3 pure
//   size: 
//   own fields start at 0x247 (direct bases: vgui::EditablePanel @0x0 (sizeof from donor headers; virtual bases ['vgui::IForceVirtualInheritancePanel'] placed last; DECLARE_CLASS_SIMPLE adds 3))
//   constructors: 0x2fed60; destructors: 0x2fd370, 0x2fe2b0
class CBase3DViewportTool : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CBase3DViewportTool, vgui::EditablePanel );	// 3 bytes of empty members after the base

	// slot 33 GetMessageMap (0x2fe240 [replaced]): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
	// slot 34 GetAnimMap (0x2fe270 [replaced]): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
	// slot 35 GetKBMap (0x2fe280 [replaced]): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
public:
	// slot 37, stock 0x102fe2b0, override
	virtual ~CBase3DViewportTool();
	// slot 69, stock 0x102fd610, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (GetCursor, GetBorder)
	// DECOMP: soft
	virtual unsigned long GetCursor();
	// DECOMP: endsoft
	// slot 94, stock 0x102fd3b0, override, name: base vgui::Panel
	virtual void ApplySchemeSettings( class vgui::IScheme * );
	// slot 114, stock 0x102fd520, override, name: ambiguous: base vgui::EditablePanel slot target carries 2 folded names (RequestFocus, LoadControlSettings)
	virtual void OnMousePressed( vgui::MouseCode code );
	// slot 117, stock 0x101f3e50, [replaced], ICF with 781 other classes, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (OnMouseWheeled, AddKeyBinding)
	// DECOMP: soft
	virtual void OnMouseWheeled( int );
	// DECOMP: endsoft
	// slot 131, stock 0x101f3e50, [replaced], ICF with 781 other classes, override, name: base vgui::EditablePanel
	virtual void OnKeyCodeTyped( enum ButtonCode_t );
protected:
	// slot 137, stock 0x102fe590, override, name: base vgui::EditablePanel
	virtual void Paint();
public:
	// slot 258, stock 0x102fd440, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot258_2fd440();
	// slot 259, stock 0x102fd4f0, new, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual void Slot259_2fd4f0();
	// slot 260, stock 0x106d6c60, [replaced], ICF with 826 other classes, new, PLACEHOLDER (ret 0, this no, return void guessed)
	virtual void Slot260_6d6c60();
	// slot 261, stock 0x106d6c60, [replaced], ICF with 826 other classes, new, PLACEHOLDER (ret 0, this no, return void guessed)
	virtual void Slot261_6d6c60();
	// slot 262, stock 0x102fe300, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot262_2fe300();
	// slot 263, stock 0x103a2420, [replaced], ICF with 1 other classes, new, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual int Slot263_3a2420();
	// slot 264, stock 0x10a0e289, [replaced], _purecall, ICF with 109 other classes, new, PLACEHOLDER (ret tail jmp 0xa1829c, this passed, return void guessed)
	virtual const char *Slot264_a0e289() = 0;
	// slot 265, stock 0x10a0e289, [replaced], _purecall, ICF with 109 other classes, new, PLACEHOLDER (ret tail jmp 0xa1829c, this passed, return void guessed)
	virtual const char *Slot265_a0e289() = 0;
	// slot 266, stock 0x105f2410, [replaced], ICF with 475 other classes, new, PLACEHOLDER (ret 8, this no, return void guessed)
	virtual void Slot266_5f2410( int a1, bool a2 );
	// slot 267, stock 0x102f5300, new, PLACEHOLDER (ret 8, this yes, return void guessed)
	virtual void Slot267_2f5300( char *pBuf, int nLen );
	// slot 268, stock 0x10a0e289, [replaced], _purecall, ICF with 109 other classes, new, PLACEHOLDER (ret tail jmp 0xa1829c, this passed, return void guessed)
	virtual bool Slot268_a0e289() = 0;
	// slot 269, stock 0x1097c360, [replaced], ICF with 729 other classes, new, PLACEHOLDER (ret 0, this no, return bool guessed)
	virtual bool Slot269_97c360();
	// slot 270, stock 0x106d6c60, [replaced], ICF with 826 other classes, new, PLACEHOLDER (ret 0, this no, return void guessed)
	virtual void Slot270_6d6c60();
	// slot 271, stock 0x102fd750, new, PLACEHOLDER (ret 4, this yes, return void guessed)
	virtual void Slot271_2fd750( int a1 );
	// slot 272, stock 0x102fdcd0, new, PLACEHOLDER (ret 4, this yes, return void guessed)
	virtual void Slot272_2fdcd0( int a1 );
	// slot 273, stock 0x102fd6f0, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot273_2fd6f0();
	// slot 274, stock 0x102fdf20, new, PLACEHOLDER (ret 4, this yes, return void guessed)
	virtual void Slot274_2fdf20( int nItem );
	// slot 275, stock 0x102fddd0, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot275_2fddd0();
	// slot 276, stock 0x102fde00, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot276_2fde00();
	// slot 277, stock 0x102fde30, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot277_2fde30();
	// slot 278, stock 0x102fde60, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot278_2fde60();
	// slot 279, stock 0x102fde90, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot279_2fde90();
	// slot 280, stock 0x102fded0, new, PLACEHOLDER (ret 4, this yes, return void guessed)
	virtual void Slot280_2fded0( int a1 );
	// slot 281, stock 0x102fdef0, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot281_2fdef0();
	// slot 282, stock 0x102fdec0, new, PLACEHOLDER (ret tail jmp 0x3135e0, this yes, return void guessed)
	virtual void Slot282_2fdec0( int nDuration );

	// ---- non-virtual members (names unknown) ----
	// DECOMP: soft
	class CManipSettings_Unknown *Sub_2fdf80();	// the transform manipulator settings element
	void Sub_2fdf90();
	void Sub_2fdfa0();
	bool Sub_2fdfb0();
	void Sub_2fe4f0( int x, int y, Vector &a, Vector &b );	// screen point -> ray
	DmeTime_t Sub_2fd590( int x );	// pixel -> time
	bool Sub_2fd630( const Vector &v, int &x, int &y );	// world -> pixel; true when behind
	// DECOMP: endsoft

public:	// ---- fields (offsets from stock; names/types of non-attribute fields are GUESSES) ----
	// 1 constructor stores below 0x247 belong to base subobjects (not listed)
	char m_pad247[ 0x258 - 0x247 ];
	CTransformToolState_Unknown *m_pState;	// +0x258 (ctor 0x2fed60 stores ecx)
	vgui::TextImage *m_pNameText;	// +0x25c
	vgui::TextImage *m_pInfoText;	// +0x260
	vgui::IImage *m_pIcon;	// +0x264
	char m_unk268;	// +0x268 GUESS from "mov byte ptr [esi + 0x268], dl" in 0x2fed60
	bool m_unk269;	// +0x269
	char m_pad26a[ 0x26c - 0x26a ];
	int m_unk26c;	// +0x26c GUESS from "mov dword ptr [esi + 0x26c], ebx" in 0x2fed60
	int m_unk270;	// +0x270 GUESS from "mov dword ptr [esi + 0x270], ebx" in 0x2fed60
	int m_unk274;	// +0x274 GUESS from "mov dword ptr [esi + 0x274], ebx" in 0x2fed60
	DmeTime_t m_unk278;	// +0x278
	int m_unk27c;	// +0x27c GUESS from "mov dword ptr [esi + 0x27c], eax" in 0x2fed60

	// ---- message map registrations (bulk.py; InitVar is defined in the emitter source) ----
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot273_2fd6f0 );	// stock 0x102fe790: "OpenContextMenu", 0 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot274_2fdf20 );	// stock 0x102fe820: "OnTransformPathMenuItem", 1 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot275_2fddd0 );	// stock 0x102fe8c0: "OnShowTransformLabels", 0 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot276_2fde00 );	// stock 0x102fe950: "OnShowTransformLocators", 0 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot277_2fde30 );	// stock 0x102fe9e0: "OnShowTransformPath", 0 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot278_2fde60 );	// stock 0x102fea70: "OnShowBumpers", 0 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot279_2fde90 );	// stock 0x102feb00: "OnShowBookmarks", 0 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot280_2fded0 );	// stock 0x102feb90: "OnPlotPointRelative", 1 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot281_2fdef0 );	// stock 0x102fec30: "OnShowPulse", 0 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot282_2fdec0 );	// stock 0x102fecc0: "OnSetTransformPathDuration", 1 param(s)
};

//
// RTTI .?AVC3DCameraTool@@  (??_7C3DCameraTool@@6B@)
//   base CBase3DViewportTool                      mdisp 0x0  (direct)
//   base vgui::EditablePanel                      mdisp 0x0
//   base vgui::Panel                              mdisp 0x0
//   base vgui::IClientPanel                       mdisp 0x0
//   base vgui::IForceVirtualInheritancePanel      mdisp 0x0 pdisp 4 vdisp 4 (virtual)
//   vftable 0xaf197c this+0x0: 283 slots (no relocation); base CBase3DViewportTool: 264 inherited, 19 overridden, 0 new; 0 pure
//   size: alloc [824]
//   own fields start: unknown (sizeof(CBase3DViewportTool) unknown)
//   constructors: 0x2f5590; destructors: 0x2f56d0
class C3DCameraTool : public CBase3DViewportTool
{
	DECLARE_CLASS_SIMPLE( C3DCameraTool, CBase3DViewportTool );	// added by bulk.py: the stock GetMessageMap/InitVar code names this class
public:
	// slot 33, stock 0x102f5520, [replaced], override, name: known
	// (declared by DECLARE_CLASS_SIMPLE) virtual struct vgui::PanelMessageMap * GetMessageMap();
	// slot 34, stock 0x102f5550, [replaced], override, name: known
	// (declared by DECLARE_CLASS_SIMPLE) virtual struct PanelAnimationMap * GetAnimMap();
	// slot 35, stock 0x102f5560, [replaced], override, name: known
	// (declared by DECLARE_CLASS_SIMPLE) virtual struct vgui::PanelKeyBindingMap * GetKBMap();
	// slot 37, stock 0x102f56d0, override
	virtual ~C3DCameraTool();
	// slot 69, stock 0x102f5960, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (GetCursor, GetBorder)
	// DECOMP: soft
	virtual unsigned long GetCursor();
	// DECOMP: endsoft
	// slot 94, stock 0x102f5710, override, name: base vgui::Panel
	virtual void ApplySchemeSettings( class vgui::IScheme * );
	// slot 106, stock 0x102f6600, override, name: ambiguous: base vgui::Panel slot target carries 4 folded names (OnMouseReleased, OnMouseDoublePressed, OnKillFocus, OnSetFocus)
	// DECOMP: soft
	// (bulk.py: slot 106 declared with its folded name #2)
	virtual void OnKillFocus();
	// DECOMP: endsoft
	// slot 114, stock 0x102f6090, override, name: ambiguous: base vgui::EditablePanel slot target carries 2 folded names (RequestFocus, LoadControlSettings)
	virtual void OnMousePressed( vgui::MouseCode code );
	// slot 115, stock 0x102f65c0, override, PLACEHOLDER (ret 4, this yes, return void guessed); ?RequestFocus@EditablePanel@vgui@@UAEXH@Z already declared for this+0x0 slot 114
	virtual void OnMouseDoublePressed( vgui::MouseCode code );
	// slot 116, stock 0x102f65e0, override, PLACEHOLDER (ret 4, this yes, return void guessed); ?RequestFocus@EditablePanel@vgui@@UAEXH@Z already declared for this+0x0 slot 114
	virtual void OnMouseReleased( vgui::MouseCode code );
	// slot 117, stock 0x102f7180, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (OnMouseWheeled, AddKeyBinding)
	// DECOMP: soft
	virtual void OnMouseWheeled( int );
	// DECOMP: endsoft
	// slot 131, stock 0x102f71a0, override, name: base vgui::EditablePanel
	virtual void OnKeyCodeTyped( enum ButtonCode_t );
protected:
	// slot 137, stock 0x102f6000, override, name: base vgui::EditablePanel
	virtual void Paint();
public:
	// slot 258, stock 0x102f5330, thunk -> 0x102fd440 (this+0), override, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot258_2fd440();
	// slot 259, stock 0x102f5340, thunk -> 0x102fd4f0 (this+0), override, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual void Slot259_2fd4f0();
	// slot 262, stock 0x102f7060, override, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot262_2fe300();
	// slot 264, stock 0x102f5360, override, PLACEHOLDER (ret 0, this no, return int guessed)
	virtual const char *Slot264_a0e289();
	// slot 265, stock 0x102f5350, override, PLACEHOLDER (ret 0, this no, return int guessed)
	virtual const char *Slot265_a0e289();
	// slot 268, stock 0x102f57b0, override, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual bool Slot268_a0e289();

public:	// ---- fields (offsets from stock; names/types of non-attribute fields are GUESSES) ----
	// +0x280: DECLARE_CLASS_SIMPLE's empty members (sizeof(CBase3DViewportTool) == 0x280)
	CToolDragHelper_Unknown m_Drag;	// +0x284 (ctor 0x2f5370, 0xa0 bytes)
	bool m_unk324;	// +0x324 GUESS from "mov byte ptr [esi + 0x324], 0" in 0x2f5590
	char m_pad325[ 0x328 - 0x325 ];
	CToolElementRef_Unknown *m_unk328;	// +0x328
	// DECOMP: soft
	void Sub_2f5be0( CToolElementRef_Unknown *pElement, const Color &color, bool b );
	bool Sub_2f5a40( CToolElementRef_Unknown *pElement, int &x, int &y );	// element's screen position (false when hidden/behind)
	CToolElementRef_Unknown *Sub_2f5b10( int x, int y, float flMaxDist );	// nearest element to a pixel
	// DECOMP: endsoft
	vgui::TextImage *m_pOverlay;	// +0x32c
	Color m_SelectPreviewColor;	// +0x330 "SFM.TransformToolSelectPreviewColor"
	Color m_AddSelectionColor;	// +0x334 "SFM.TransformToolAddSelectionColor"
};

//
// RTTI .?AVC3DMoveTransformTool@@  (??_7C3DMoveTransformTool@@6B@)
//   base CBase3DViewportTool                      mdisp 0x0  (direct)
//   base vgui::EditablePanel                      mdisp 0x0
//   base vgui::Panel                              mdisp 0x0
//   base vgui::IClientPanel                       mdisp 0x0
//   base vgui::IForceVirtualInheritancePanel      mdisp 0x0 pdisp 4 vdisp 4 (virtual)
//   base IPreviewChangedListener                  mdisp 0x280  (direct)
//   base ITimeSelectionOperationPanel             mdisp 0x284  (direct)
//   vftable 0xaf1ffc this+0x0: 290 slots (no relocation); base CBase3DViewportTool: 258 inherited, 25 overridden, 7 new; 0 pure
//   vftable 0xaf1ff4 this+0x280: 1 slots (next vftable/COL); base IPreviewChangedListener: 0 inherited, 1 overridden, 0 new; 0 pure
//   vftable 0xaf1fc8 this+0x284: 10 slots (next vftable/COL); base ITimeSelectionOperationPanel: 0 inherited, 10 overridden, 0 new; 0 pure
//   size: alloc [1208]
//   own fields start: unknown (sizeof(CBase3DViewportTool) unknown)
//   constructors: 0x2fa270; destructors: 0x2f94c0
class C3DMoveTransformTool : public CBase3DViewportTool, public IPreviewChangedListener_T3D, public ITimeSelectionOperationPanel_T3D
{
	DECLARE_CLASS_SIMPLE( C3DMoveTransformTool, CBase3DViewportTool );	// added by bulk.py: the stock GetMessageMap/InitVar code names this class
	// ---- vftable this+0x0 (CBase3DViewportTool) ----
public:
	// slot 33, stock 0x102f96b0, [replaced], override, name: known
	// (declared by DECLARE_CLASS_SIMPLE) virtual struct vgui::PanelMessageMap * GetMessageMap();
	// slot 34, stock 0x102f96e0, [replaced], override, name: known
	// (declared by DECLARE_CLASS_SIMPLE) virtual struct PanelAnimationMap * GetAnimMap();
	// slot 35, stock 0x102f96f0, [replaced], override, name: known
	// (declared by DECLARE_CLASS_SIMPLE) virtual struct vgui::PanelKeyBindingMap * GetKBMap();
	// slot 37, stock 0x102faa30, override
	virtual ~C3DMoveTransformTool();
	// slot 69, stock 0x102f9090, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (GetCursor, GetBorder)
	// DECOMP: soft
	virtual unsigned long GetCursor();
	// DECOMP: endsoft
	// slot 94, stock 0x102f71d0, override, name: base vgui::Panel
	virtual void ApplySchemeSettings( class vgui::IScheme * );
	// slot 109, stock 0x102fbdd0, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (SetTriplePressAllowed, OnCursorMoved)
	// DECOMP: soft
	// (bulk.py: slot 109 declared with its folded name #1)
	virtual void OnCursorMoved( int, int );
	// DECOMP: endsoft
	// slot 114, stock 0x102fbcb0, override, name: ambiguous: base vgui::EditablePanel slot target carries 2 folded names (RequestFocus, LoadControlSettings)
	virtual void OnMousePressed( vgui::MouseCode code );
	// slot 115, stock 0x102fc410, override, PLACEHOLDER (ret 4, this yes, return void guessed); ?RequestFocus@EditablePanel@vgui@@UAEXH@Z already declared for this+0x0 slot 114
	virtual void OnMouseDoublePressed( vgui::MouseCode code );
	// slot 116, stock 0x102fc430, override, PLACEHOLDER (ret 4, this yes, return void guessed); ?RequestFocus@EditablePanel@vgui@@UAEXH@Z already declared for this+0x0 slot 114
	virtual void OnMouseReleased( vgui::MouseCode code );
	// slot 117, stock 0x102fd280, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (OnMouseWheeled, AddKeyBinding)
	// DECOMP: soft
	virtual void OnMouseWheeled( int );
	// DECOMP: endsoft
	// slot 124, stock 0x102f7370, [replaced], override, name: known
	virtual bool IsKeyRebound( enum ButtonCode_t, int );
	// slot 125, stock 0x102f7340, override, name: ambiguous: base vgui::Panel slot target carries 4 folded names (OnKeyFocusTicked, IsKeyOverridden, GetDropContextMenu, OnPanelExitedDroppablePanel)
	// DECOMP: soft
	// (bulk.py: slot 125 declared with its folded name #1)
	virtual bool IsKeyOverridden( enum ButtonCode_t, int );
	// DECOMP: endsoft
	// slot 130, stock 0x102f7c50, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (PaintBuildOverlay, OnKeyCodePressed)
	// DECOMP: soft
	// (bulk.py: slot 130 declared with its folded name #1)
	virtual void OnKeyCodePressed( enum ButtonCode_t );
	// DECOMP: endsoft
	// slot 131, stock 0x102fd2d0, override, name: base vgui::EditablePanel
	virtual void OnKeyCodeTyped( enum ButtonCode_t );
	// slot 133, stock 0x102f7c70, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (OnKeyCodeReleased, GetPanelMap)
	// DECOMP: soft
	virtual void OnKeyCodeReleased( enum ButtonCode_t );
	// DECOMP: endsoft
protected:
	// slot 137, stock 0x102facd0, override, name: base vgui::EditablePanel
	virtual void Paint();
public:
	// slot 262, stock 0x102fcf40, override, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot262_2fe300();
	// slot 264, stock 0x102f72c0, override, PLACEHOLDER (ret 0, this no, return int guessed)
	virtual const char *Slot264_a0e289();
	// slot 265, stock 0x102f7290, override, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual const char *Slot265_a0e289();
	// slot 266, stock 0x102f7530, override, PLACEHOLDER (ret 8, this yes, return int guessed)
	virtual void Slot266_5f2410( int a1, bool a2 );
	// slot 267, stock 0x102f75c0, override, PLACEHOLDER (ret 8, this yes, return void guessed)
	virtual void Slot267_2f5300( char *pBuf, int nLen );
	// slot 268, stock 0x102f7d70, override, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual bool Slot268_a0e289();
	// slot 269, stock 0x102f7230, override, PLACEHOLDER (ret 0, this yes, return bool guessed)
	virtual bool Slot269_97c360();
	// slot 270, stock 0x102f7280, override, PLACEHOLDER (ret tail jmp 0x30c010, this yes, return void guessed)
	virtual void Slot270_6d6c60();
	// slot 283, stock 0x102f87f0, new, PLACEHOLDER (ret 0, this passed, return void guessed)
	virtual void Slot283_2f87f0();
	// slot 284, stock 0x102f8800, new, PLACEHOLDER (ret 0, this passed, return void guessed)
	virtual void Slot284_2f8800();
	// slot 285, stock 0x102f8810, new, PLACEHOLDER (ret 0, this passed, return void guessed)
	virtual void Slot285_2f8810();
	// slot 286, stock 0x102f8820, new, PLACEHOLDER (ret 0, this passed, return void guessed)
	virtual void Slot286_2f8820();
	// slot 287, stock 0x102f9720, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot287_2f9720();
	// slot 288, stock 0x102f9780, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot288_2f9780();
	// slot 289, stock 0x102f7360, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot289_2f7360();
	// ---- non-virtual members (names unknown) ----
	// DECOMP: soft
	bool Sub_2f7210();
	CToolDragHelper_Unknown *Sub_2f7c90();
	void Sub_2f8760( int nMode );
	int Sub_2f72d0();
	void Sub_2f8df0();
	int Sub_2f9150( int x, int y, float *pDist );	// pick under cursor
	void Sub_2f97e0();
	void Sub_2f7410();
	void Sub_2f8720();
	int Sub_2f8410( int a1, int a2, float f3, float *pBest, bool b5, int a6, int a7, int a8 );
	int Sub_2f9100( int a1, int a2, float f3, int a4, int a5, int a6 );
	void Sub_2faa60();
	void Sub_2fb470();
	void Sub_2fb600( int x, int y );
	void Sub_2f9970();
	bool Sub_2f8830( int x, int y );	// pixel inside the marquee
	void Sub_2f78a0( int nPart );
	void Sub_2f7900( int nPart );
	void Sub_2f79e0( int nPart );
	void Sub_2f9840( int nPart );
	// DECOMP: endsoft
	// ---- vftable this+0x280 (IPreviewChangedListener) ----
	// slot 0, stock 0x102f7560, override, PLACEHOLDER (ret 8, this yes, return void guessed) strings name: OnPreviewChanged
	virtual void Slot0_2f7560( int a1, int a2 );
	// ---- vftable this+0x284 (ITimeSelectionOperationPanel) ----
	// slot 0: adjustor thunk 0x2f96a0 -> 0x2f7670
	virtual void Slot0_2f7670();
	// slot 1, stock 0x102fbfa0, override, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual class CDmeTimeSelection *Slot1_2fbfa0();
	// slot 2, stock 0x102fbfa0, override, PLACEHOLDER (ret 0, this yes, return int guessed)
	virtual class CDmeTimeSelection *Slot2_2fbfa0();
	// slot 3, stock 0x102f7680, override, PLACEHOLDER (ret [], this no, return void guessed)
	virtual CToolTimelinePage_Unknown *Slot3_2f7680();
	// slot 4, stock 0x102f7690, override, PLACEHOLDER (ret 0, this no, return void guessed)
	virtual void Slot4_2f7690();
	// slot 5, stock 0x102f76b0, override, PLACEHOLDER (ret 4, this no, return void guessed)
	virtual void Slot5_2f76b0( int a1 );
	// slot 6, stock 0x102f7390, override, PLACEHOLDER (ret 8, this yes, return int guessed)
	virtual DmeTime_t Slot6_2f7390( int x );
	// slot 7, stock 0x102f76e0, override, PLACEHOLDER (ret 8, this yes, return int guessed)
	virtual int Slot7_2f76e0( DmeTime_t t, int a2 );
	// slot 8, stock 0x102f7760, ICF with 1 other classes, override, PLACEHOLDER (ret 8, this yes, return void guessed)
	virtual void Slot8_2f7760( int a1, int a2 );
	// slot 9, stock 0x102d3870, [replaced], ICF with 139 other classes, override, PLACEHOLDER (ret 4, this no, return int guessed)
	virtual int Slot9_2d3870( int a1 );

public:	// ---- fields (offsets from stock; names/types of non-attribute fields are GUESSES) ----
	// +0x280 IPreviewChangedListener, +0x284 ITimeSelectionOperationPanel
	// +0x288: DECLARE_CLASS_SIMPLE's empty members
	char m_pad28c[ 0x294 - 0x28c ];
	int m_unk294;	// +0x294 GUESS from "mov dword ptr [esi + 0x294], 0" in 0x2fa270
	int m_unk298;	// +0x298 GUESS from "mov dword ptr [esi + 0x298], edi" in 0x2fa270
	int m_unk29c;	// +0x29c GUESS from "mov dword ptr [esi + 0x29c], edi" in 0x2fa270
	int m_unk2a0;	// +0x2a0 GUESS from "mov dword ptr [esi + 0x2a0], edi" in 0x2fa270
	int m_unk2a4;	// +0x2a4 GUESS from "mov dword ptr [esi + 0x2a4], edi" in 0x2fa270
	int m_unk2a8;	// +0x2a8 GUESS from "mov dword ptr [esi + 0x2a8], edi" in 0x2fa270
	int m_unk2ac;	// +0x2ac GUESS from "mov dword ptr [esi + 0x2ac], edi" in 0x2fa270
	int m_unk2b0;	// +0x2b0 GUESS from "mov dword ptr [esi + 0x2b0], edi" in 0x2fa270
	int m_unk2b4;	// +0x2b4 GUESS from "mov dword ptr [esi + 0x2b4], edi" in 0x2fa270
	char m_unk2b8;	// +0x2b8 GUESS from "mov byte ptr [esi + 0x2b8], bl" in 0x2fa270
	char m_pad2b9[ 0x2bc - 0x2b9 ];
	CIFMTransformManipulator *m_pManipulator;	// +0x2bc
	CToolDragHelper_Unknown m_Drag;	// +0x2c0
	vgui::TextImage *m_pOverlay;	// +0x360
	int m_unk364;	// +0x364 GUESS from "mov dword ptr [esi + 0x364], ebx" in 0x2fa270
	float m_unk368;	// +0x368 GUESS from "movss dword ptr [esi + 0x368], xmm0" in 0x2fa270
	float m_unk36c;	// +0x36c GUESS from "movss dword ptr [esi + 0x36c], xmm0" in 0x2fa270
	float m_unk370;	// +0x370 GUESS from "movss dword ptr [esi + 0x370], xmm0" in 0x2fa270
	float m_unk374;	// +0x374 GUESS from "movss dword ptr [esi + 0x374], xmm0" in 0x2fa270
	float m_unk378;	// +0x378 GUESS from "movss dword ptr [esi + 0x378], xmm0" in 0x2fa270
	float m_unk37c;	// +0x37c GUESS from "movss dword ptr [esi + 0x37c], xmm0" in 0x2fa270
	float m_unk380;	// +0x380 GUESS from "movss dword ptr [esi + 0x380], xmm0" in 0x2fa270
	float m_unk384;	// +0x384 GUESS from "movss dword ptr [esi + 0x384], xmm0" in 0x2fa270
	float m_unk388;	// +0x388 GUESS from "movss dword ptr [esi + 0x388], xmm0" in 0x2fa270
	float m_unk38c;	// +0x38c GUESS from "movss dword ptr [esi + 0x38c], xmm0" in 0x2fa270
	float m_unk390;	// +0x390 GUESS from "movss dword ptr [esi + 0x390], xmm0" in 0x2fa270
	float m_unk394;	// +0x394 GUESS from "movss dword ptr [esi + 0x394], xmm0" in 0x2fa270
	float m_unk398;	// +0x398 GUESS from "movss dword ptr [esi + 0x398], xmm0" in 0x2fa270
	int m_unk39c;	// +0x39c GUESS from "mov dword ptr [esi + 0x39c], ebx" in 0x2fa270
	int m_unk3a0;	// +0x3a0 GUESS from "mov dword ptr [esi + 0x3a0], ebx" in 0x2fa270
	int m_unk3a4;	// +0x3a4 GUESS from "mov dword ptr [esi + 0x3a4], ebx" in 0x2fa270
	int m_unk3a8;	// +0x3a8 GUESS from "mov dword ptr [esi + 0x3a8], ebx" in 0x2fa270
	int m_unk3ac;	// +0x3ac GUESS from "mov dword ptr [esi + 0x3ac], ebx" in 0x2fa270
	int m_unk3b0;	// +0x3b0 GUESS from "mov dword ptr [esi + 0x3b0], eax" in 0x2fa270
	int m_unk3b4;	// +0x3b4 GUESS from "mov dword ptr [esi + 0x3b4], ebx" in 0x2fa270
	bool m_b3b8;	// +0x3b8 (ctor stores 0x3b8/0x3b9 as one word)
	bool m_b3b9;	// +0x3b9
	char m_pad3ba[ 0x3bc - 0x3ba ];
	int m_unk3bc;	// +0x3bc GUESS from "mov dword ptr [esi + 0x3bc], ebx" in 0x2fa270
	int m_unk3c0;	// +0x3c0 GUESS from "mov dword ptr [esi + 0x3c0], ebx" in 0x2fa270
	CUtlVector< Vector2D > m_Marquee;	// +0x3c4 marquee polygon (screen points)
	int m_unk3d8;	// +0x3d8 GUESS from "mov dword ptr [esi + 0x3d8], ebx" in 0x2fa270
	int m_unk3dc;	// +0x3dc GUESS from "mov dword ptr [esi + 0x3dc], edi" in 0x2fa270
	int m_unk3e0;	// +0x3e0 GUESS from "mov dword ptr [esi + 0x3e0], eax" in 0x2fa270
	int m_unk3e4;	// +0x3e4 GUESS from "mov dword ptr [esi + 0x3e4], ebx" in 0x2fa270
	int m_unk3e8;	// +0x3e8 GUESS from "mov dword ptr [esi + 0x3e8], ebx" in 0x2fa270
	char m_unk3ec;	// +0x3ec GUESS from "mov byte ptr [esi + 0x3ec], bl" in 0x2fa270
	char m_pad3ed[ 0x3f0 - 0x3ed ];
	int m_unk3f0;	// +0x3f0 GUESS from "mov dword ptr [esi + 0x3f0], ebx" in 0x2fa270
	int m_unk3f4;	// +0x3f4 GUESS from "mov dword ptr [edi - 0x30], eax" in 0x2fa270
	char m_pad3f8[ 0x404 - 0x3f8 ];
	int m_unk404;	// +0x404 GUESS from "mov dword ptr [edi - 0x20], eax" in 0x2fa270
	char m_pad408[ 0x414 - 0x408 ];
	int m_unk414;	// +0x414 GUESS from "mov dword ptr [edi - 0x30], eax" in 0x2fa270
	char m_pad418[ 0x424 - 0x418 ];
	int m_unk424;	// +0x424 GUESS from "mov dword ptr [edi], eax" in 0x2fa270
	char m_pad428[ 0x434 - 0x428 ];
	int m_unk434;	// +0x434 GUESS from "mov dword ptr [edi + 0x10], eax" in 0x2fa270
	char m_pad438[ 0x444 - 0x438 ];
	int m_unk444;	// +0x444 GUESS from "mov dword ptr [edi], eax" in 0x2fa270
	char m_pad448[ 0x454 - 0x448 ];
	int m_unk454;	// +0x454 GUESS from "mov dword ptr [edi - 8], eax" in 0x2fa270
	char m_pad458[ 0x45c - 0x458 ];
	int m_unk45c;	// +0x45c GUESS from "mov dword ptr [edi], eax" in 0x2fa270
	char m_pad460[ 0x464 - 0x460 ];
	void * m_unk464;	// +0x464 GUESS from "mov dword ptr [esi + 0x464], 0x10af1ef0" in 0x2fa270 (vftable of C3dMoveMouseDragOperationsMgr: an embedded object)
	char m_pad468[ 0x4a4 - 0x468 ];
	int m_unk4a4;	// +0x4a4 GUESS from "mov dword ptr [esi + 0x4a4], esi" in 0x2fa270
	int m_unk4a8;	// +0x4a8 GUESS from "mov dword ptr [esi + 0x4a8], 0xffffffff" in 0x2fa270
	int m_unk4ac;	// +0x4ac GUESS from "mov dword ptr [esi + 0x4ac], eax" in 0x2fa270
	int m_unk4b0;	// +0x4b0 GUESS from "mov dword ptr [esi + 0x4b0], eax" in 0x2fa270
	int m_unk4b4;	// +0x4b4 GUESS from "mov dword ptr [esi + 0x4b4], eax" in 0x2fa270
};

//
// RTTI .?AVCIFMTransformManipulator@@  (??_7CIFMTransformManipulator@@6B@)
//   base vgui::EditablePanel                      mdisp 0x0  (direct)
//   base vgui::Panel                              mdisp 0x0
//   base vgui::IClientPanel                       mdisp 0x0
//   base vgui::IForceVirtualInheritancePanel      mdisp 0x0 pdisp 4 vdisp 4 (virtual)
//   vftable 0xaf437c this+0x0: 265 slots (no relocation); base vgui::EditablePanel: 243 inherited, 15 overridden, 7 new; 0 pure
//   size: alloc [1012]
//   own fields start at 0x247 (direct bases: vgui::EditablePanel @0x0 (sizeof from donor headers; virtual bases ['vgui::IForceVirtualInheritancePanel'] placed last; DECLARE_CLASS_SIMPLE adds 3))
//   constructors: 0x30eb00; destructors: 0x30eee0
//   strings naming other methods (non-virtual, or virtual via a callee):
//     CIFMTransformManipulator::OnContinueDrag                   in 0x311030  'CIFMTransformManipulator::OnContinueDrag\n'
class CIFMTransformManipulator : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CIFMTransformManipulator, vgui::EditablePanel );	// 3 bytes of empty members after the base

	// slot 33 GetMessageMap (0x30e4a0 [replaced]): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
	// slot 34 GetAnimMap (0x30e4d0 [replaced]): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
	// slot 35 GetKBMap (0x30e4e0 [replaced]): DECLARE_CLASS_SIMPLE declares it inline; define it out of line to emit it
public:
	// slot 37, stock 0x1030eee0, override
	virtual ~CIFMTransformManipulator();
	// slot 69, stock 0x1030cb20, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (GetCursor, GetBorder)
	// DECOMP: soft
	virtual unsigned long GetCursor();
	// DECOMP: endsoft
	// slot 94, stock 0x1030ca20, override, name: base vgui::Panel
	virtual void ApplySchemeSettings( class vgui::IScheme * );
	// slot 108, stock 0x10312e80, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (OnMouseWheeled, OnThink)
	// DECOMP: soft
	// (bulk.py: slot 108 declared with its folded name #1)
	virtual void OnThink();
	// DECOMP: endsoft
	// slot 109, stock 0x1030beb0, override, name: ambiguous: base vgui::Panel slot target carries 2 folded names (SetTriplePressAllowed, OnCursorMoved)
	// DECOMP: soft
	// (bulk.py: slot 109 declared with its folded name #1)
	virtual void OnCursorMoved( int, int );
	// DECOMP: endsoft
	// slot 114, stock 0x10310690, override, name: ambiguous: base vgui::EditablePanel slot target carries 2 folded names (RequestFocus, LoadControlSettings)
	virtual void OnMousePressed( vgui::MouseCode code );
	// slot 115, stock 0x1030d420, override, PLACEHOLDER (ret 4, this yes, return void guessed); ?RequestFocus@EditablePanel@vgui@@UAEXH@Z already declared for this+0x0 slot 114
	virtual void OnMouseDoublePressed( vgui::MouseCode code );
	// slot 116, stock 0x10310e60, override, PLACEHOLDER (ret 4, this yes, return void guessed) strings name: OnFinishDrag; ?RequestFocus@EditablePanel@vgui@@UAEXH@Z already declared for this+0x0 slot 114
	virtual void OnMouseReleased( vgui::MouseCode code );
	// slot 117, stock 0x109e3670, [replaced], ICF with 21 other classes, override, PLACEHOLDER (ret [0, 4], this yes, return int guessed); ?OnMouseWheeled@Panel@vgui@@UAEXH@Z already declared for this+0x0 slot 108
	// (bulk.py: this declaration did not land in slot 117; dropped) virtual int Slot117_9e3670();
	// slot 131, stock 0x1030bf10, override, name: base vgui::EditablePanel
	virtual void OnKeyCodeTyped( enum ButtonCode_t );
protected:
	// slot 137, stock 0x1030d560, override, name: base vgui::EditablePanel
	virtual void PaintBackground();
public:
	// slot 143, stock 0x1030cad0, override, name: base vgui::EditablePanel
	virtual void PerformLayout();
	// slot 258, stock 0x1030e510, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot258_30e510();
	// slot 259, stock 0x1030b7d0, new, PLACEHOLDER (ret 4, this yes, return void guessed)
	virtual void Slot259_30b7d0( KeyValues *pParams );
	// slot 260, stock 0x1030c800, new, PLACEHOLDER (ret 4, this passed, return void guessed)
	virtual void Slot260_30c800( int a1 );
	// slot 261, stock 0x1030c830, new, PLACEHOLDER (ret 4, this yes, return void guessed)
	virtual void Slot261_30c830( int a1 );
	// slot 262, stock 0x1030d020, new, PLACEHOLDER (ret 0, this yes, return void guessed)
	virtual void Slot262_30d020();
	// slot 263, stock 0x1030c760, new, PLACEHOLDER (ret 4, this no, return void guessed)
	virtual void Slot263_30c760( KeyValues *pParams );
	// slot 264, stock 0x1030c7b0, new, PLACEHOLDER (ret 0, this no, return void guessed)
	virtual void Slot264_30c7b0();

public:	// ---- fields (offsets from stock; names/types of non-attribute fields are GUESSES) ----
	// 1 constructor stores below 0x247 belong to base subobjects (not listed)
	char m_pad247[ 0x250 - 0x247 ];
	vgui::Panel *m_unk250;	// +0x250
	int m_unk254;	// +0x254 GUESS from "mov dword ptr [esi + 0x254], ebx" in 0x30eb00
	int m_unk258;	// +0x258 GUESS from "mov dword ptr [esi + 0x258], ebx" in 0x30eb00
	int m_unk25c;	// +0x25c GUESS from "mov dword ptr [esi + 0x25c], ebx" in 0x30eb00
	int m_unk260;	// +0x260 GUESS from "mov dword ptr [esi + 0x260], ebx" in 0x30eb00
	int m_unk264;	// +0x264 GUESS from "mov dword ptr [esi + 0x264], ebx" in 0x30eb00
	int m_unk268;	// +0x268 GUESS from "mov dword ptr [esi + 0x268], ebx" in 0x30eb00
	int m_unk26c;	// +0x26c GUESS from "mov dword ptr [esi + 0x26c], ebx" in 0x30eb00
	float m_unk270;	// +0x270 GUESS from "movss dword ptr [esi + 0x270], xmm0" in 0x30eb00
	float m_unk274;	// +0x274 GUESS from "movss dword ptr [esi + 0x274], xmm0" in 0x30eb00
	int m_unk278;	// +0x278 GUESS from "mov dword ptr [esi + 0x278], ebx" in 0x30eb00
	int m_unk27c;	// +0x27c GUESS from "mov dword ptr [esi + 0x27c], ebx" in 0x30eb00
	int m_unk280;	// +0x280 GUESS from "mov dword ptr [esi + 0x280], 0x64" in 0x30eb00
	char m_pad284[ 0x2b4 - 0x284 ];
	float m_unk2b4;	// +0x2b4 GUESS from "movss dword ptr [esi + 0x2b4], xmm0" in 0x30eb00
	float m_unk2b8;	// +0x2b8 GUESS from "movss dword ptr [esi + 0x2b8], xmm1" in 0x30eb00
	float m_unk2bc;	// +0x2bc GUESS from "movss dword ptr [esi + 0x2bc], xmm0" in 0x30eb00
	char m_pad2c0[ 0x2e4 - 0x2c0 ];
	float m_unk2e4;	// +0x2e4 GUESS from "movss dword ptr [esi + 0x2e4], xmm1" in 0x30eb00
	CIFMDocument_Unknown *m_pDocument;	// +0x2e8 (DocumentChanged "document")
	CIFMToolView_Unknown *m_pTool;	// +0x2ec
	char m_pad2f0[ 0x2f8 - 0x2f0 ];
	short m_unk2f8;	// +0x2f8 GUESS from "mov word ptr [esi + 0x2f8], bx" in 0x30eb00
	char m_pad2fa[ 0x2fc - 0x2fa ];
	int m_unk2fc;	// +0x2fc GUESS from "mov dword ptr [esi + 0x2fc], ebx" in 0x30eb00
	int m_unk300;	// +0x300 GUESS from "mov dword ptr [esi + 0x300], ebx" in 0x30eb00
	int m_unk304;	// +0x304 GUESS from "mov dword ptr [esi + 0x304], ebx" in 0x30eb00
	int m_unk308;	// +0x308 GUESS from "mov dword ptr [esi + 0x308], ebx" in 0x30eb00
	int m_unk30c;	// +0x30c GUESS from "mov dword ptr [esi + 0x30c], ebx" in 0x30eb00
	float m_unk310;	// +0x310 GUESS from "movss dword ptr [esi + 0x310], xmm1" in 0x30eb00
	float m_unk314;	// +0x314 GUESS from "movss dword ptr [esi + 0x314], xmm0" in 0x30eb00
	float m_unk318[2];	// +0x318 GUESS from "movq qword ptr [esi + 0x318], xmm1" in 0x30eb00
	int m_unk320;	// +0x320 GUESS from "mov dword ptr [esi + 0x320], ecx" in 0x30eb00
	float m_unk324[2];	// +0x324 GUESS from "movq qword ptr [esi + 0x324], xmm1" in 0x30eb00
	int m_unk32c;	// +0x32c GUESS from "mov dword ptr [esi + 0x32c], edx" in 0x30eb00
	unsigned char m_bf330_0 : 1;	// +0x330 bit flags (ctor clears the low 5 bits)
	unsigned char m_bf330_1 : 1;
	unsigned char m_bf330_2 : 1;
	unsigned char m_bf330_3 : 1;
	unsigned char m_bf330_4 : 1;
	char m_pad331[ 0x334 - 0x331 ];
	CManipSub334_Unknown *m_p334;	// +0x334
	char m_pad338[ 0x368 - 0x338 ];
	char m_unk368;	// +0x368 GUESS from "mov byte ptr [esi + 0x368], bl" in 0x30eb00
	char m_pad369[ 0x36c - 0x369 ];
	bool m_unk36c;	// +0x36c GUESS from "mov byte ptr [esi + 0x36c], 1" in 0x30eb00
	char m_pad36d[ 0x370 - 0x36d ];
	int m_unk370;	// +0x370 GUESS from "mov dword ptr [esi + 0x370], ebx" in 0x30eb00
	int m_unk374;	// +0x374 GUESS from "mov dword ptr [esi + 0x374], ebx" in 0x30eb00
	int m_unk378;	// +0x378 GUESS from "mov dword ptr [esi + 0x378], ebx" in 0x30eb00
	char m_pad37c[ 0x3ac - 0x37c ];
	float m_unk3ac;	// +0x3ac GUESS from "movss dword ptr [esi + 0x3ac], xmm0" in 0x30eb00
	float m_unk3b0;	// +0x3b0 GUESS from "movss dword ptr [esi + 0x3b0], xmm0" in 0x30eb00
	float m_unk3b4;	// +0x3b4 GUESS from "movss dword ptr [esi + 0x3b4], xmm0" in 0x30eb00
	int m_unk3b8;	// +0x3b8 GUESS from "mov dword ptr [esi + 0x3b8], ebx" in 0x30eb00
	vgui::TextImage *m_pStatusText;	// +0x3bc
	CManipButton_Unknown *m_pButton;	// +0x3c0
	char m_pad3c4[ 0x3dc - 0x3c4 ];
	int m_unk3dc;	// +0x3dc GUESS from "mov dword ptr [esi + 0x3dc], 0xffffffff" in 0x30eb00
	int m_unk3e0;	// +0x3e0 GUESS from "mov dword ptr [esi + 0x3e0], ebx" in 0x30eb00
	int m_unk3e4;	// +0x3e4 GUESS from "mov dword ptr [esi + 0x3e4], ebx" in 0x30eb00
	int m_unk3e8;	// +0x3e8 GUESS from "mov dword ptr [esi + 0x3e8], ebx" in 0x30eb00
	int m_unk3ec;	// +0x3ec GUESS from "mov dword ptr [esi + 0x3ec], ebx" in 0x30eb00
	int m_unk3f0;	// +0x3f0 GUESS from "mov dword ptr [esi + 0x3f0], ebx" in 0x30eb00

	// ---- non-virtual members (names unknown) ----
	// DECOMP: soft
	bool Sub_30b7a0();
	bool Sub_30b7c0();
	bool Sub_30bf60( int x, int y );
	float Sub_30bfc0( int x, int y );
	bool Sub_30c680();
	bool Sub_30c4a0();
	void Sub_30c6e0( vgui::Menu *pMenu, const char *pLabel, int nMode );
	Quaternion Sub_30c9a0( const Quaternion &q, int nMode, int nUnused );
	int Sub_30cb80( int x, int y );
	void Sub_30cca0( int a1, int a2 );
	int Sub_30cdf0( int a1 );
	void Sub_30c690( bool b );
	void Sub_30c010();
	int Sub_30d4f0();
	void Sub_30ef40( bool b1, bool b2 );
	void Sub_30be20( float fx, float fy );	// place the panel at a normalized parent point
	int Sub_30cf70( struct CAnimSetOp_Unknown *pOp );	// LogComponents-style mask (1 pos, 2 rot) the control contributes
	int Sub_30e1d0();
	void Sub_30cd10( Color &color, int nPart );	// dims/greys a handle colour
	void Sub_30fde0();	// writes the manipulated work camera back to the shot camera
	void Sub_310f70( float dx, float dy );	// camera rotate by mouse delta (sfm_rotatespeed)
	// DECOMP: endsoft

	// ---- message map registrations (bulk.py; InitVar is defined in the emitter source) ----
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot259_30b7d0 );	// stock 0x1030e760: "DocumentChanged", 1 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot260_30c800 );	// stock 0x1030e800: "SetRotationMode", 1 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot261_30c830 );	// stock 0x1030e8a0: "SetFalloffRotation", 1 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot262_30d020 );	// stock 0x1030e940: "OpenContextMenu", 0 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot263_30c760 );	// stock 0x1030e9d0: "SetTransformWriteMode", 1 param(s)
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot264_30c7b0 );	// stock 0x1030ea70: "ToggleTransformMode", 0 param(s)
};

#endif // SFM_TOOLS3D_H
