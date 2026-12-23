// Reconstructed SFM header (rebuild/sfm_ifm/decomp, pilot1): the SFM build's CDmeGraphEditorCurve.
// The Portal 2 public/sfmobjects/dmegrapheditorcurve.h is an older, different layout.
//
// SFM: stock vftable .?AVCDmeGraphEditorCurve@@ at 0xbc2724 (14 slots, base CDmElement);
// AllocatedSize (0x740b30) returns 0x584. OnConstruction (0x7340a0) adds editLog (CDmeLog element,
// 0x5c), then for each of the 4 components the arrays keyOrdering_%i (0x78), keysSelection_%i
// (0xd8), keysStateFlags_%i (0x138), keysInMode_%i (0x198), keysOutMode_%i (0x1f8), keysTime_%i
// (0x258), keysValue_%i (0x2b8), keysInTime_%i (0x318), keysInDelta_%i (0x378), keysOutTime_%i
// (0x3d8), keysOutDelta_%i (0x438) (stride 0x18 each), then componentSelection (0x68) and
// componentVisibility (0x70), and clears the pointers at 0x4e8/0x4ec/0x4f0.
#ifndef DMEGRAPHEDITORCURVE_SFM_H
#define DMEGRAPHEDITORCURVE_SFM_H
#ifdef _WIN32
#pragma once
#endif

#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"
#include "tier1/timeutils.h"

class CDmeLog;

// SFM: the object at CDmeGraphEditorCurve+0x4ec; OnAttributeChanged (0x733a20) raises its
// flags at 0xd4 (key times changed), 0xd5 (key values changed), 0xd8 (selection changed).
// Name unknown.
struct GraphCurveDirtyState_t
{
	char	m_pad0[0xd4];
	bool	m_bKeyTimesDirty;		// 0xd4
	bool	m_bKeyValuesDirty;		// 0xd5
	char	m_padD6[2];
	bool	m_bSelectionDirty;		// 0xd8
};

class CDmeGraphEditorCurve : public CDmElement
{
	DEFINE_ELEMENT( CDmeGraphEditorCurve, CDmElement );

public:
	static const int MAX_COMPONENTS = 4;

	virtual void OnAttributeChanged( CDmAttribute *pAttribute );

private:
	CDmaElement< CDmeLog >		m_EditLog;								// 0x5c
	CDmaVar< int >				m_ComponentSelection;					// 0x68
	CDmaVar< int >				m_ComponentVisibility;					// 0x70
	CDmaArray< int >			m_KeyOrdering[ MAX_COMPONENTS ];		// 0x78
	CDmaArray< int >			m_KeysSelection[ MAX_COMPONENTS ];		// 0xd8
	CDmaArray< int >			m_KeysStateFlags[ MAX_COMPONENTS ];		// 0x138
	CDmaArray< int >			m_KeysInMode[ MAX_COMPONENTS ];			// 0x198
	CDmaArray< int >			m_KeysOutMode[ MAX_COMPONENTS ];		// 0x1f8
	CDmaArray< DmeTime_t >		m_KeysTime[ MAX_COMPONENTS ];			// 0x258
	CDmaArray< float >			m_KeysValue[ MAX_COMPONENTS ];			// 0x2b8
	CDmaArray< DmeTime_t >		m_KeysInTime[ MAX_COMPONENTS ];			// 0x318
	CDmaArray< float >			m_KeysInDelta[ MAX_COMPONENTS ];		// 0x378
	CDmaArray< DmeTime_t >		m_KeysOutTime[ MAX_COMPONENTS ];		// 0x3d8
	CDmaArray< float >			m_KeysOutDelta[ MAX_COMPONENTS ];		// 0x438
	char						m_pad498[ 0x4e8 - 0x498 ];
	void						*m_pUnknown4e8;							// 0x4e8
	GraphCurveDirtyState_t		*m_pDirtyState;							// 0x4ec
	void						*m_pUnknown4f0;							// 0x4f0
	char						m_pad4f4[ 0x584 - 0x4f4 ];
};

#endif // DMEGRAPHEDITORCURVE_SFM_H
