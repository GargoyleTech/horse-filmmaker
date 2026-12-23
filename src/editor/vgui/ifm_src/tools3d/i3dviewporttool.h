//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef I3DVIEWPORTTOOL_H
#define I3DVIEWPORTTOOL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui/KeyCode.h"
#include "vgui/MouseCode.h"
#include "vgui_controls/EditablePanel.h"

namespace vgui
{ 
	class Panel;
	class IImage;
}

// All 3d Viewport tools should derive from this
class I3DViewportTool : public vgui::EditablePanel
{
	// SFM: no DECLARE_CLASS_SIMPLE here -- its empty member would put CBase3DViewportTool's first field at +0x258,
	// stock has CBase3DViewportTool::m_pWhite at +0x254 (dtor 0x2fe2b0, ctor 0x2fed60 +0xf3); CBase3DViewportTool
	// names vgui::EditablePanel as its base (ctor 0x2fed60 +0x42 class-name string)
	typedef vgui::EditablePanel BaseClass;
public:
	I3DViewportTool( vgui::Panel *parent, char const *panelName ) : BaseClass( parent, panelName ) {}
	// SFM: no user-declared virtual dtor (??_GCBase3DViewportTool 0x2fe2b0 goes straight to ~EditablePanel)

	// Tool name
	// SFM: GetToolName is not declared here: stock CBase3DViewportTool vftable 0xaf25ac slot 258 is Init
	// (0x2fd440), GetToolName is slot 265 (called by GetDisplayName 0x2f5300 through +0x424)

	// Called at startup/shutdown
	virtual void Init() = 0;
	virtual void Shutdown() = 0;

	// Called when tool becomes active/inactive
	virtual void ActivateTool() = 0;
	virtual void DeactivateTool() = 0;

	virtual void ToolThink() = 0;
	virtual vgui::IImage *GetButtonIcon() = 0;

	// vgui::Panel overrides
	virtual void OnMousePressed( vgui::MouseCode code ) = 0;
	virtual void OnMouseDoublePressed( vgui::MouseCode code ) = 0;
	virtual void OnMouseReleased( vgui::MouseCode code ) = 0;
	virtual void OnCursorMoved( int mx, int my ) = 0;
	virtual void OnMouseWheeled( int delta ) = 0;
	virtual void OnKeyCodeTyped( vgui::KeyCode code ) = 0;

	virtual void Paint() = 0;
	virtual vgui::HCursor GetCursor() = 0;

	// SFM: AlterContextMenu is not declared here (stock slot 266, after IconFile 264 / GetToolName 265;
	// CViewPortArea::AlterContextMenu 0x314590 calls +0x428)
};

#endif // I3DVIEWPORTTOOL_H
