// animation_logic: the two record types of the SFM sfmanimationsetutils.cpp TU (stock 0x723e50-0x72f3e0)
// that the rig attach / detach code collects. Names are guesses; layouts are from stock.
#ifndef SFM_ANIMATION_LOGIC_ANIMSETENTRIES_SOFT_H
#define SFM_ANIMATION_LOGIC_ANIMSETENTRIES_SOFT_H
#pragma once

#include "mathlib/mathlib.h"

class CDmeDag;

// DECOMP: soft
// 0x48-byte record filled by 0x729980 / 0x729740 and appended by 0x72ba10 (CUtlVector InsertBefore 0x728300):
// filled by 0x729740 (indices of the animation set, dag, channels clips and rigs in an element list) and the
// dag world matrix.
struct SoftAnimSetEntry48_t
{
	int m_nAnimSetIndex;			// indices into the CUtlVector< CDmElement * > the records refer to (-1 = none)
	int m_nDagIndex;
	int m_nChannelsClipIndex;
	int m_nOtherChannelsClipIndex;	// the channels clip of the "simulating" channel when it is another one
	int m_nFirstRigIndex;
	int m_nRigCount;
	matrix3x4_t m_Matrix;			// +0x18 the dag's world matrix (0x4c6100)
};

// 12-byte override-parent record of 0x72b8c0 (CUtlVector InsertBefore( int ) 0x728f80, zero-initialising ctor).
struct SoftAnimSetEntry12_t
{
	SoftAnimSetEntry12_t() : m_pDag( 0 ), m_pOverrideParent( 0 ), m_bPosition( false ), m_bRotation( false ) {}
	CDmeDag *m_pDag;
	const CDmeDag *m_pOverrideParent;
	bool m_bPosition;
	bool m_bRotation;
};
// DECOMP: endsoft

#endif // SFM_ANIMATION_LOGIC_ANIMSETENTRIES_SOFT_H
