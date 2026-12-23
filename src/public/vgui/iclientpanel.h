//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef ICLIENTPANEL_H
#define ICLIENTPANEL_H

#ifdef _WIN32
#pragma once
#endif

#include <vgui/vgui.h>
#include <vgui/MouseCode.h> // SFM: for HandleMouseCode (Alien Swarm-era IClientPanel)

#ifdef GetClassName
#undef GetClassName
#endif

class KeyValues;

namespace vgui
{

class Panel;
class SurfaceBase;

enum EInterfaceID
{
	ICLIENTPANEL_STANDARD_INTERFACE = 0,
};

//-----------------------------------------------------------------------------
// Purpose: Interface from vgui panels -> Client panels
//			This interface cannot be changed without rebuilding all vgui projects
//			Primarily this interface handles dispatching messages from core vgui to controls
//			The additional functions are all their for debugging or optimization reasons
//			To add to this later, use QueryInterface() to see if they support new interfaces
//-----------------------------------------------------------------------------
class IClientPanel
{
public:
	virtual VPANEL GetVPanel() = 0;

	// straight interface to Panel functions
	virtual void Think() = 0;
	virtual void PerformApplySchemeSettings() = 0;
	virtual void PaintTraverse(bool forceRepaint, bool allowForce) = 0;
	virtual void Repaint() = 0;
	virtual VPANEL IsWithinTraverse(int x, int y, bool traversePopups) = 0;
	virtual void GetInset(int &top, int &left, int &right, int &bottom) = 0;
	// SFM (all four additions): non-pure with stub bodies so code that still sees a donor Panel.h (ControllerMap.h includes "Panel.h" by bare name) stays concrete.
	// SFM: two extra 4-int-argument slots between GetInset and GetClipRect; Panel forwards each to an IPanel slot
	// (stock evidence: Panel vtable 0x10de14c4 slots 7/8 = 0x10995940 -> IPanel+0x30, 0x10995980 -> IPanel+0x34;
	//  slot 6 = 0x10995e90 -> IPanel+0x40 (GetInset), slot 9 = 0x109959c0 -> IPanel+0x38 (GetClipRect)). Real names unknown.
	virtual void SFM_Unknown_ClientSlot7(int &a, int &b, int &c, int &d) {}
	virtual void SFM_Unknown_ClientSlot8(int &a, int &b, int &c, int &d) {}
	virtual void GetClipRect(int &x0, int &y0, int &x1, int &y1) = 0;
	virtual void OnChildAdded(VPANEL child) = 0;
	virtual void OnSizeChanged(int newWide, int newTall) = 0;

	virtual void InternalFocusChanged(bool lost) = 0;
	virtual bool RequestInfo(KeyValues *outputData) = 0;
	virtual void RequestFocus(int direction) = 0;
	virtual bool RequestFocusPrev(VPANEL existingPanel) = 0;
	virtual bool RequestFocusNext(VPANEL existingPanel) = 0;
	virtual void OnMessage(const KeyValues *params, VPANEL ifromPanel) = 0;
	virtual VPANEL GetCurrentKeyFocus() = 0;
	virtual int GetTabPosition() = 0;

	// for debugging purposes
	virtual const char *GetName() = 0;
	virtual const char *GetClassName() = 0;

	// get scheme handles from panels
	virtual HScheme GetScheme() = 0;
	// SFM: extra slot after GetScheme: returns GetParent()->same slot, else ISchemeManager slot 19 (+0x4c)
	// (stock evidence: Panel vtable 0x10de14c4 slot 23 = 0x109969e0). Real name/return type unknown.
	virtual int SFM_Unknown_ClientSlot23() { return 0; }
	// gets whether or not this panel should scale with screen resolution
	virtual bool IsProportional() = 0;
	// auto-deletion
	virtual bool IsAutoDeleteSet() = 0;
	// deletes this
	virtual void DeletePanel() = 0;

	// SFM: HandleMouseCode as in the Alien Swarm IClientPanel (stock evidence: Panel vtable 0x10de14c4 slot 27 = 0x1022eb20 "mov al,1; ret 4")
	virtual bool HandleMouseCode( MouseCode code ) { return true; }

	// interfaces
	virtual void *QueryInterface(EInterfaceID id) = 0;

	// returns a pointer to the vgui controls baseclass Panel *
	virtual Panel *GetPanel() = 0;

	// returns the name of the module this panel is part of
	virtual const char *GetModuleName() = 0;

	virtual void OnTick() = 0;

	// SFM: one more slot after OnTick (could equally be Panel's first new virtual; vtable position is the same): zeroes the
	// 8-byte Panel member at +0x18, ret 8 (stock evidence: Panel vtable 0x10de14c4 slot 32 = 0x109946d0). Real name unknown.
	virtual void SFM_Unknown_PanelSlot32(int a, int b) {}
};

} // namespace vgui


#endif // ICLIENTPANEL_H
