//====== CIFMTool lane: SFMToolManager (ifm_donor/moviemaker.cpp; SFM's copy is in ifm_sfm/document/moviemaker.cpp) ======
#ifndef SFM_IFMTOOL_CLS_SFMTOOLMANAGER_H
#define SFM_IFMTOOL_CLS_SFMTOOLMANAGER_H
#pragma once

#include "tier1/utlstring.h"
#include "vgui_controls/PHandle.h"

class SFMToolManager
{
public:
	struct SFMToolInfo_t
	{
		int				m_nMenuGroup;				// +0x00
		CUtlString		m_ShortName;				// +0x04
		CUtlString		m_ToolName;					// +0x14
		int				m_nDefaultLayoutGroup;		// +0x24
		int				m_nDefaultLayoutPosition;	// +0x28
		bool			m_bContextMenu;				// +0x2c
		int				m_nMenuID;					// +0x30
		vgui::PHandle	m_hToolInstance;			// +0x34
	};
	SFMToolInfo_t *FindSFMToolByPanel( vgui::Panel *pPanel );	// 0x2bdef0
	SFMToolInfo_t *FindSFMToolByName( const char *pToolName );	// 0x2bdf40
};

// DECOMP: soft
extern SFMToolManager g_ToolMgr_f326a0;	// 0xf326a0 (static g_ToolMgr in moviemaker.cpp)
// DECOMP: endsoft

#endif
