// animset lane: soft SFM-only declarations used by the lane grapheditorpanel.cpp (SFM graph editor API).
#pragma once
#include "grapheditor_vgui_animset.h"

// DECOMP: soft
// CGraphEditor methods the grapheditor_vgui header does not declare (or declares with another return type).
class SoftGraphEditorPanelGE_SFM : public CGraphEditor
{
public:
	bool DeleteSelectedKeys_71ef10( int nMode );	// 0x71ef10 (callers test al)
	void RemoveAllCurves_71bb70();					// 0x71bb70: if ( m_pState ) m_pState->RemoveAllCurves_7219e0()
	void SetStateElement_71ba50( CDmeGraphEditorState *pState );	// 0x71ba50 (mov [ecx], arg; folded)
	void SetFramerate_5d700( DmeFramerate_t framerate );			// 0x5d700 (mov [ecx+4], arg; folded)
	void CopyKeysAtTime_71cb90( DmeTime_t time );					// 0x71cb90 (OnCut/OnCopy when 0x71c160 is false)
	void PasteKeysFromClipboard_71f740( DmeTime_t time, int nPasteMode, bool bConnect );	// 0x71f740
	bool SetKeyTimeFromString_71f030( const char *pString, bool bFrames, DmeTime_t startTime );	// 0x71f030
	void ApplyKeyEdit_71ee10();										// 0x71ee10
	int GetNewKeyMode_252f20();										// 0x252f20 (folded getter)
	void SetNewKeyMode_e1cc0( int nMode );							// 0xe1cc0 (folded setter)
	void SelectKeysAtTimes_71d970( const CUtlVector< DmeTime_t > &times, bool bAdd );	// 0x71d970 (0x24eca0 +0xda)
};

// CMovieDoc::GetTimeDisplayMode is out of line in SFM (0x277820; inline in the donor moviedoc.h)
class SoftMovieDocGE_SFM : public CMovieDoc
{
public:
	int GetTimeDisplayMode_277820();
};

// The panel at CGraphEditorPanel +0x288 (created by the ctor 0x24da70 through 0x249f90): an EditablePanel with an
// IGraphEditorStateSelectionListener base at +0x248 (OnDocumentChanged 0x24d2e0 registers it).
class CGraphPanel288Iface_Soft
{
public:
	virtual void Slot0_Soft();
};
class CGraphPanel288_Soft : public vgui::EditablePanel, public CGraphPanel288Iface_Soft, public IGraphEditorStateSelectionListener
{
public:
	void SetAutoFrame_2483c0( bool bEnable );		// 0x2483c0
	char	m_pad24c[ 0x261 - 0x24c ];
	bool	m_bAutoFrame;							// +0x261 (ToggleAutoFrame 0x24ace0)
};

// CGraphEditorToolbar method used for the new-key-mode button (0x24fcc0)
class SoftGraphToolbar_SFM : public CGraphEditorToolbar
{
public:
	void SetButtonMode_24fcc0( int nButtonId, int nMode );
};

void FormatGraphTime_751530( DmeTime_t time, DmeFramerate_t framerate, bool b1, bool b2, wchar_t *pBuf, int nBufLen );
// DECOMP: endsoft
