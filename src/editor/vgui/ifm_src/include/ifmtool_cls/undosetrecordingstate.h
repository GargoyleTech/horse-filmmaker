//====== CIFMTool lane: CUndoSetRecordingState (RTTI .?AVCUndoSetRecordingState@@, vftable 0xae76a0) ======
// Undo element pushed by CIFMTool::SetRecordingState_2ce190 (0x2ce190); 0x1c bytes, ctor 0x2bcc00.
#ifndef SFM_IFMTOOL_UNDOSETRECORDINGSTATE_H
#define SFM_IFMTOOL_UNDOSETRECORDINGSTATE_H
#pragma once

#include "datamodel/idatamodel.h"
#include "dme_controls/recordingstate.h"

class CUndoSetRecordingState : public CUndoElement
{
	typedef CUndoElement BaseClass;
public:
	CUndoSetRecordingState( RecordingState_t newState, RecordingState_t oldState );	// 0x2bcc00

	virtual void Undo();
	virtual void Redo();

private:
	RecordingState_t m_OldState;	// +0x14
	RecordingState_t m_NewState;	// +0x18
};

#endif
