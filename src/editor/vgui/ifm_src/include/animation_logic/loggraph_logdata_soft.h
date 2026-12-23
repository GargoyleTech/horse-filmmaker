// The log data CLogGraph draws (soft reconstruction, animation_logic lane): the per-layer key vectors at +0x78
// (stride 0x18, 4 layers), its key reference struct (0x3c bytes, ctor 0x743f70, invalid key 0xfbe070,
// GetKey 0xbfad0) and the CLogGraph drawing helpers that take them (0x75b7b0, 0x75be40).
#ifndef ANIMLOGIC_LOGGRAPH_LOGDATA_SOFT_H
#define ANIMLOGIC_LOGGRAPH_LOGDATA_SOFT_H
#pragma once
#include "animation_logic/loggraph_sfm.h"
#include "datamodel/dmehandle.h"

// DECOMP: soft
class SoftLogData_t;

// A key reference: index into a log layer's parallel vectors.
struct SoftLogGraphKey2_t
{
	SoftLogGraphKey2_t() {}
	SoftLogGraphKey2_t( SoftLogData_t *pData, int nLayer, int nIndex, int nHandle );	// 0x743f70

	void *m_pData;							// +0x0
	int m_nLayer;							// +0x4
	int m_nUnk8;							// +0x8
	int m_nIndex;							// +0xc
	int m_nUnk10;							// +0x10
	CUtlVector< int > *m_pFlags;			// +0x14 (bit 0: selected / drawn)
	int m_nUnk18;
	int m_nUnk1c;
	CUtlVector< int > *m_pCurveTypes;		// +0x20
	CUtlVector< DmeTime_t > *m_pTimes;		// +0x24
	CUtlVector< float > *m_pValues;			// +0x28
	CUtlVector< int > *m_pUnk2c;			// +0x2c
	int m_nUnk30;
	CUtlVector< int > *m_pUnk34;			// +0x34
	int m_nUnk38;
};

// stock 0xfbe070: the key GetKey returns for an invalid layer / index
extern SoftLogGraphKey2_t g_InvalidLogGraphKey;

struct SoftLogLayerData_t
{
	CUtlVector< int > m_Keys;				// +0x0 (key handles)
	int m_nUnk14;							// +0x14
};

class SoftLogData_t
{
public:
	int Unk_735f90();						// layer count
	bool Unk_7349b0( int nLayer );			// is the layer drawn
	bool Unk_734a10( int nLayer );			// draw the whole log when the layer has no keys
	SoftLogGraphKey2_t Unk_bfad0( int nLayer, int nIndex );	// GetKey

	char m_pad0[ 0x5c ];
	CDmeHandle< CDmeLog > m_hLog;			// +0x5c
	char m_pad60[ 0x78 - 0x60 ];
	SoftLogLayerData_t m_Layers[ 4 ];		// +0x78
	char m_padd8[ 0x564 - 0xd8 ];
	float m_flMins[ 4 ];					// +0x564 (per layer value range)
	float m_flMaxs[ 4 ];					// +0x574
};

// A cubic segment: end points and tangent points (an array, so the function gets a /GS cookie).
struct SoftCurveSegment_t
{
	Vector m_vPoints[ 4 ];		// start, start tangent, end tangent, end
};
// 0x759c20 takes a 12-float curve built from the segment by the converting constructor 0xdb740 (out of line).
struct SoftCurve_t
{
	SoftCurve_t( const SoftCurveSegment_t &segment );
	float m_fl[ 12 ];
};

// stock 0xfbe06c: key time tolerance for a straight segment
extern DmeTime_t g_LogGraphKeyTimeTolerance;

class CLogGraph_Seg : public CLogGraph
{
public:
	void Unk_75b380( const SoftLogGraphKey2_t *pKey, DmeTime_t tMin, DmeTime_t tMax, Vector *pPos, Vector *pInTangent, Vector *pOutTangent, float f7, float f8, int p9, bool b10, float flPointSize );
	void Unk_759970( const Vector &vStart, const Vector &vEnd, IMesh *pMesh );
	void Unk_759620( const Vector &vStart, const Vector &vEnd, IMesh *pMesh );
	void Unk_759c20( const SoftCurve_t &curve, IMesh *pMesh );
	void Unk_75b7b0( const SoftLogGraphKey2_t *pKey1, const SoftLogGraphKey2_t *pKey2, DmeTime_t tMin, DmeTime_t tMax, float f5, float f6, IMesh *pMesh );
};
// DECOMP: endsoft

#endif // ANIMLOGIC_LOGGRAPH_LOGDATA_SOFT_H
