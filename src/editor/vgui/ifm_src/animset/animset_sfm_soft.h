//========= SFM-era soft declarations for the animset lane =========//
// Members whose SFM signature differs from the pre-Qt IFM SDK headers. All names here are soft.
#ifndef ANIMSET_SFM_SOFT_H
#define ANIMSET_SFM_SOFT_H

#include "tier1/utllinkedlist.h"

struct DmeLog_TimeSelection_t;

// DECOMP: soft
// SFM: CDmeChannelRecordingMgr::SetTimeSelection gained a third bool (stock 0x4d02f0; callers push 0 for it,
// e.g. 0x2e8a40 +0x40). Viewed through a soft class so the SDK header need not change.
class CDmeChannelRecordingMgr_SFMSoft
{
public:
	void SetTimeSelection( const DmeLog_TimeSelection_t &timeSelection, bool bUpdateBaseTime, bool bSFMUnknown );
};
// DECOMP: endsoft

// DECOMP: soft
// SFM: global time-helper singleton (stock 0x165ad0); 0x165300 notifies its listeners
// (called at the end of CMouseDragOperationsMgr::FinishOperation/AbortOperation, 0x273a50/0x272d30).
class SoftTimeHelper_165ad0
{
public:
	void Unk_00165300();
};
SoftTimeHelper_165ad0 *GetTimeHelper_165ad0();
// DECOMP: endsoft

class CDmeAnimationSet;
// DECOMP: soft
// SFM: animation-set deletion is a free cdecl function (stock 0x72bae0), called by
// CAnimationSetEditor::OnDeleteAnimationSet (0x1ce710 +0xfa) instead of the member DeleteAnimationSet.
void DeleteAnimationSet( CDmeAnimationSet *pAnimSet );
// DECOMP: endsoft

class CDmeDag;
// DECOMP: soft
// SFM: a const no-argument CDmeFilmClip scene getter (stock 0x4bc1f0), used where the donor calls
// GetScene() (e.g. CAnimationSetModelPickerFrame::PopulateBrowser 0x1cbb60 +0xce).
class SoftFilmClip_4bc1f0
{
public:
	CDmeDag *Unk_4bc1f0() const;
};
// DECOMP: endsoft

class CDmeClip;
class DmeTime_t;
// DECOMP: soft
// SFM: media-range estimation is a free cdecl function without the document (stock 0x17e680), called by
// CheckForMediaSnap 0x252ae0 +0x1e instead of CMovieDoc::EstimateMediaRange.
bool EstimateMediaRange_17e680( CDmeClip *pClip, DmeTime_t &localStartTime, DmeTime_t &localEndTime );
// DECOMP: endsoft

// DECOMP: soft
// SFM: cdecl helper 0xa75d0 (takes an element pointer, IsA<CDmeFilmClip> test, then session flags); replaces
// CMovieDoc::IsUsingFrameSnapping in CEdgeOperation::ContinueDrag 0x253cf0 +0x15e (called with 0).
bool Unk_a75d0( int a1 );
// DECOMP: endsoft

// DECOMP: soft
// SFM: cdecl getter 0xa7660 (lazily creates the session settings object, returns byte +0x200); replaces
// CMovieDoc::IsUsingSnapping in CEdgeOperation::ContinueDrag 0x253cf0 +0x2c9.
bool Unk_a7660();
// DECOMP: endsoft

// DECOMP: soft
// SFM: CMovieDoc work-camera parent setter/getter used by CAnimationSetControl::Set/GetWorkCameraParent
// (0x1ded20 tail-jumps to 0x284be0, 0x1ded40 to 0x27adc0). Viewed through a soft class.
class SoftMovieDoc_WorkCam
{
public:
	void Unk_284be0( CDmeDag *pDag );
	CDmeDag *Unk_27adc0();
};
// DECOMP: endsoft

// SFM: CAnimationSetControl::FireControlSelectionChangedListeners (0x1e1e30) pushes the selection to the Qt
// animation controller: unless the bool at 0xf2d320 is set, GetSessionCommandTarget_000a6250() -> folded getter
// 0x5c2e60 -> 0x918d0( this + 0xc = m_SelectionHistory ). Names match the animation_qt/controller_qt lanes
// (SoftAnimData_10::RestoreControlFlags_918d0, retail animation controller).
class SessionCommandTarget;
SessionCommandTarget *GetSessionCommandTarget_000a6250();
// DECOMP: soft
struct SoftSavedControlFlags_918d0;
struct SoftAnimData_10
{
	void RestoreControlFlags_918d0( CUtlLinkedList< SoftSavedControlFlags_918d0 *, unsigned short > &list );	// 0x918d0
};
class SoftSessionTarget_a6250
{
public:
	SoftAnimData_10 *GetAnimData_5c2e60();	// 0x5c2e60 (identical-code folded getter)
};
extern bool g_bSoftQtSelectionSync_f2d320;	// 0xf2d320
// DECOMP: endsoft

// SFM: Qt -> vgui selection sync (CAnimationSetControl 0x1df990, called by the Qt controller 0x8d600 +0x1ba with
// its control records). Record: element handle +0, flags +8 (Qt component bits 1..7).
// DECOMP: soft
struct SoftQtControlRec_1df990
{
	int m_hElement;					// +0 (DmElementHandle_t)
	int m_n4;
	int m_nFlags;					// +8
};
struct SoftGraphEditorState_d6
{
	char m_pad[ 0xd6 ];
	bool m_bUnkD6;					// +0xd6
	bool m_bControlsChanged;		// +0xd7
};
class SoftGraphEditor_71e020
{
public:
	void FireEvents_71e020();		// 0x71e020
};
// SFM: mocap queries used by CAnimSetAttributeSliderPanel::ActivateControlSetInMode 0x1e3640 (+0x203..+0x253)
class CDmeAnimationSet;
class SoftAnimsetMocapDoc_276570
{
public:
	bool IsMocapActive_276570();		// 0x276570 (CMovieDoc)
};
class SoftAnimsetMocapSystem_25fa30
{
public:
	int FindAnimationSet_25fa30( CDmeAnimationSet *pAnimSet );	// 0x25fa30 (< 0 when the set is not driven)
	struct SoftMocapSource_25f610 *GetSource_25f610( int nIndex );	// 0x25f610 (GetElementNameSymbol 0x1dfbc0)
};
// SFM: mocap source record returned by 0x25f610 (0x1dfbc0 reads +0xf4 / +0xf8)
struct SoftMocapSource_25f610
{
	char m_pad[ 0xf4 ];
	int m_nSixenseIndex;			// +0xf4 (< 0: not a sixense source)
	int m_nMocapId;					// +0xf8
};
extern SoftAnimsetMocapSystem_25fa30 *g_pAnimsetMocapSystem_f31d28;	// 0xf31d28
// DECOMP: endsoft

#endif
