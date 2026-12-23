//====== animation_logic: soft declarations shared by the lane's sources ======
#ifndef SFM_ANIMATION_LOGIC_SOFT_H
#define SFM_ANIMATION_LOGIC_SOFT_H
#pragma once

#include "tier1/timeutils.h"

class CDmElement;

// DECOMP: soft
// The SFM document reached through ifm_g_pIFMTool (+0x344); names shared with
// src/animation_qt/graph_editor_window.cpp.
class SoftIFMDoc_344
{
public:
	DmeTime_t Unk_29a950();			// 0x29a950 (current time)
	bool Unk_27abd0();				// 0x27abd0
	CDmElement *Unk_2789d0();		// 0x2789d0
};
class SoftIFMTool_Puppet
{
public:
	char m_pad0[ 0x344 ];
	SoftIFMDoc_344 *m_pDoc;			// +0x344
	SoftIFMDoc_344 *GetDoc() { return m_pDoc; }
	class CDmeTimeSelection *GetSessionTimeSelection();	// 0x2cbee0 (CIFMTool method)
};

// DECOMP: endsoft

extern "C" SoftIFMTool_Puppet *ifm_g_pIFMTool;	// stock 0x10f32568

#endif // SFM_ANIMATION_LOGIC_SOFT_H
