#pragma once
// Soft view for 0x7570a0 CGraphEditorView::ComputeSelectionBounds (SFM VGUI graph editor).
// Uses the animset lane copy of grapheditor_vgui.h (read-only), which declares ComputeSelectionBounds_7570a0.
#include "tier1/utlvector.h"
#include "mathlib/vector4d.h"
#include "../../animset/graphsfm/grapheditor_vgui_animset.h"

// DECOMP: soft
class SoftGraphEditor_7570a0 : public CGraphEditor
{
public:
	int GetSelectedKeysByCurve_71e6c0( CUtlVector< CUtlVector< SoftGraphKeyRef_10 > > &keys, bool bFlag );	// 0x71e6c0
};

class SoftCurve_7570a0
{
public:
	char m_pad0[ 0x564 ];
	Vector4D m_flMinValue;		// +0x564 per-component value minima (CDmeGraphEditorCurve::m_flMinValue)
	Vector4D m_flMaxValue;		// +0x574 maxima


	void GetNeighborKeys_734740( const SoftGraphKeyRef_10 &key, SoftGraphKeyRef_10 &prev, SoftGraphKeyRef_10 &next );	// 0x734740
	void GetKeyTimes_738fe0( const CGraphCurveKey &key, DmeTime_t &time, DmeTime_t &inTime, DmeTime_t &outTime ) const;	// 0x738fe0
	void Unk_73ba30( DmeTime_t tStart, DmeTime_t tEnd );	// 0x73ba30
	DmeTime_t GetKeyTime_738f80( const SoftGraphKeyRef_10 &key );	// 0x738f80
	void GetValueRange_73bb80( DmeTime_t tStart, DmeTime_t tEnd, float *pMin, float *pMax, bool bNormalized );	// 0x73bb80
};
// DECOMP: endsoft
