//====== shell_qt lane: CDmDataRef (attribute/element reference used by the property editor) ======
// Real class (RTTI .?AVCDmDataRef@@, vftable 0xaaba90 with one slot: ??_G 0xaf760), size 0x10.
#ifndef SFM_SHELL_QT_DMDATAREF_H
#define SFM_SHELL_QT_DMDATAREF_H
#pragma once

#include "datamodel/idatamodel.h"
#include "tier1/utlsymbollarge.h"

class KeyValues;

class CDmDataRef
{
public:
	CDmDataRef( DmElementHandle_t hElement, CUtlSymbolLarge attribute, int nArrayIndex );	// 0xaf580
	CDmDataRef( KeyValues *pKeyValues );		// 0xaf5b0
	virtual ~CDmDataRef() {}				// ??_G 0xaf760

// DECOMP: soft
	bool IsEqual_af650( const CDmDataRef *pOther ) const;	// 0xaf650
	DmElementHandle_t GetElementHandle_afa50();			// 0xafa50 (handle of GetElement_af990, or -1)
	CDmAttribute *GetAttribute_af930();					// 0xaf930
	CDmElement *GetElement_af990();						// 0xaf990
	bool GetElementHandle_b3c30( DmElementHandle_t *pHandle );	// 0xb3c30 (element attribute value or element array entry)
	int GetRefKind_af840();								// 0xaf840 (1..6 attribute kinds, 0 file root element, 7 other)
	class CDmeClip *GetClip_13eb00();					// 0x13eb00 (element or array entry)
// DECOMP: endsoft

	DmElementHandle_t m_hElement;		// +4 (owner element when m_attribute is set)
	CUtlSymbolLarge m_attribute;		// +8
	int m_nArrayIndex;					// +0xc
};

#endif // SFM_SHELL_QT_DMDATAREF_H
