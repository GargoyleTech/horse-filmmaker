// SFM CDmeGraphEditorCurve for the grapheditor_vgui lane: the layout of
// include/grapheditor/dmegrapheditorcurve_sfm.h (pilot1) plus the methods recovered here.
// Do not include it together with that header or public/sfmobjects/dmegrapheditorcurve.h.
//
// SFM: stock vftable .?AVCDmeGraphEditorCurve@@ at 0xbc2724 (14 slots, base CDmElement);
// AllocatedSize (0x740b30) returns 0x584. Keys are stored per component as parallel arrays.
#ifndef DMEGRAPHEDITORCURVE_VGUI_H
#define DMEGRAPHEDITORCURVE_VGUI_H
#pragma once

#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"
#include "movieobjects/dmelog.h"
#include "tier1/timeutils.h"
#include "movieobjects/dmeclip.h"
#include "mathlib/vector4d.h"

class CDmeLog;
class CDmeChannelsClip;
class CDmeChannel;

#ifndef GRAPHEDITOR_SELECTIONMODE_DEFINED
#define GRAPHEDITOR_SELECTIONMODE_DEFINED
enum SelectionMode_t
{
	SELECT_SET,
	SELECT_ADD,
	SELECT_REMOVE,
	SELECT_TOGGLE,
};
#endif

// The object at CDmeGraphEditorCurve+0x4ec (name unknown).
struct GraphCurveDirtyState_t
{
	char	m_pad0[0xd4];
	bool	m_bKeyTimesDirty;		// 0xd4
	bool	m_bKeyValuesDirty;		// 0xd5
	char	m_padD6[2];
	bool	m_bSelectionDirty;		// 0xd8
};

class CDmeGraphEditorCurve;

// DECOMP: soft
// Per-key cached (modified) values, CDmeGraphEditorCurve+0x498 per component (0x28 bytes).
struct GraphCurveKeyCache_t
{
	int				m_nUnk0;			// +0x00
	bool			m_bModified;		// +0x04
	int				m_nInMode;			// +0x08
	int				m_nOutMode;			// +0x0c
	DmeTime_t		m_Time;				// +0x10
	float			m_flValue;			// +0x14
	DmeTime_t		m_InTime;			// +0x18
	float			m_flInDelta;		// +0x1c
	DmeTime_t		m_OutTime;			// +0x20
	float			m_flOutDelta;		// +0x24
};

// A key reference into a curve's parallel per-component arrays (0x3c bytes, ctor 0x743f70,
// invalid key 0xfbe070).
class CGraphCurveKey
{
public:
	CGraphCurveKey( CDmeGraphEditorCurve *pCurve, int nComponent, int nOrder, int nIndex );
	explicit CGraphCurveKey( const struct SoftGraphKeyRef_10 &ref );	// 0x744060
	CDmeGraphEditorCurve *GetCurve_71ba60() const;	// 0x71ba60 (folded)
	bool IsValid() const { return m_nComponent >= 0 && m_pCurve != NULL; }
	int GetFlags() const { return (*m_pSelection)[ m_nIndex ]; }

	bool IsOutStepped_733ef0() const;
	DmeTime_t GetTime_733f20() const;
	DmeTime_t GetInTime_733f60() const;
	DmeTime_t GetOutTime_733fa0() const;
	float GetValue_734d60() const;
	float GetInDelta_734da0() const;
	float GetOutDelta_734de0() const;
	void SetFlag2_720e80( bool bSet );
	void SetTimeAndValue_743dd0( DmeTime_t time, float flValue );
	void SetFlag4_720ec0( bool bSet );
	void LoadCache_744ba0();
	void ClearSelection_743f10();
	void SetFlag2_7448c0( bool bSet );
	void SetOutStepped_744900();
	void ComputeTangents_7457b0( bool bWeighted, const CGraphCurveKey &prevKey, const CGraphCurveKey &nextKey );
	void Unk_744950( const CGraphCurveKey &prevKey, const CGraphCurveKey &nextKey );
	void Unk_744200( const CGraphCurveKey &prevKey, const CGraphCurveKey &nextKey, bool bIn, bool bOut );
	void Unk_744c40( const CGraphCurveKey &prevKey, const CGraphCurveKey &nextKey, bool bIn, bool bOut );
	void Unk_744ea0( const CGraphCurveKey &prevKey, const CGraphCurveKey &nextKey, bool bIn, bool bOut );
	void SetModes1_744480( const CGraphCurveKey &prevKey, const CGraphCurveKey &nextKey, bool bIn, bool bOut );
	void SetModes0_745300( const CGraphCurveKey &prevKey, const CGraphCurveKey &nextKey, bool bIn, bool bOut );
	void SetModes2_745380( const CGraphCurveKey &prevKey, const CGraphCurveKey &nextKey, bool bIn, bool bOut );
	void UpdateTangents_745820( const CGraphCurveKey &prevKey, const CGraphCurveKey &nextKey );

	CDmeGraphEditorCurve		*m_pCurve;		// +0x00
	int							m_nComponent;	// +0x04
	int							m_nOrder;		// +0x08 (position in m_KeyOrdering)
	int							m_nIndex;		// +0x0c (index into the key arrays)
	GraphCurveKeyCache_t		*m_pCache;		// +0x10
	CDmaArray< int >			*m_pSelection;	// +0x14
	CDmaArray< int >			*m_pStateFlags;	// +0x18
	CDmaArray< int >			*m_pInMode;		// +0x1c
	CDmaArray< int >			*m_pOutMode;	// +0x20
	CDmaArray< DmeTime_t >		*m_pTime;		// +0x24
	CDmaArray< float >			*m_pValue;		// +0x28
	CDmaArray< DmeTime_t >		*m_pInTime;		// +0x2c
	CDmaArray< float >			*m_pInDelta;	// +0x30
	CDmaArray< DmeTime_t >		*m_pOutTime;	// +0x34
	CDmaArray< float >			*m_pOutDelta;	// +0x38
};
extern CGraphCurveKey g_InvalidGraphCurveKey;

// A compact key reference (0x10 bytes).
struct GraphCurveKeyRef_t
{
	int		m_nComponent;	// +0x0
	int		m_nOrder;		// +0x4
	int		m_nIndex;		// +0x8
	int		m_nId;			// +0xc (-1: invalid)
};

// Resize a curve key array, filling every entry with one value (0x739510 int, 0x7394a0 float,
// 0x736230 DmeTime_t).
template< class T > void SetArrayCount_739510( CDmaArray< T > &array, int nCount, const T &value );
// DECOMP: endsoft

class CDmeGraphEditorCurve : public CDmElement
{
	DEFINE_ELEMENT( CDmeGraphEditorCurve, CDmElement );

public:
	static const int MAX_COMPONENTS = 4;

	virtual void OnAttributeChanged( CDmAttribute *pAttribute );
	virtual void Resolve();
	virtual void OnElementUnserialized();
	virtual void OnElementSerialized();

// DECOMP: soft
	LogComponents_t GetVisibleComponents_734970() const;
	bool IsComponentVisible( int nComponent ) const;
	bool IsComponentSelected( int nComponent ) const;
	void SetComponentSelection( LogComponents_t nComponentFlags, SelectionMode_t selectionMode );
	void ClearComponentSelection();
	void ResetComponentVisibility_734920();
	void ClearComponentKeys_734e20( int nComponent );
	bool HasSelectedKeys_735ff0();
	void ClearKeySelection_736090();
	void Finalize();
	void SetComponentVisibility_735f10( LogComponents_t nComponents );

	void Unk_743be0();
	void Unk_7356d0();
	int GetComponentCount_735f90() const;
	void Unk_73f580( DmeFramerate_t framerate, const DmeClipStack_t &clipstack );
	void Unk_741080( int nComponent, DmeFramerate_t framerate, bool bFlag, const DmeClipStack_t &clipstack );
	void Unk_73ba30( DmeTime_t startTime, DmeTime_t endTime );
	int ComputeLogCRC_7361b0() const;
	CDmeChannelsClip *GetChannelsClip_735eb0() const;
	DmeTime_t GetKeyTime_738f80( const GraphCurveKeyRef_t &ref ) const;
	int FindKeyOrder_7350f0( const CGraphCurveKey &key ) const;
	void CopyKeyOrdering_73b9e0( int nComponent );
	float GetComponentValue_736120( DmeTime_t time, int nComponent ) const;
	bool IsLogUnchanged_737d70() const;
	CGraphCurveKey GetKey_bfad0( int nComponent, int nOrder ) const
	{
		if ( nComponent < MAX_COMPONENTS && nOrder >= 0 && nOrder < m_KeyOrdering[ nComponent ].Count() )
			return CGraphCurveKey( const_cast< CDmeGraphEditorCurve * >( this ), nComponent, nOrder, m_KeyOrdering[ nComponent ][ nOrder ] );
		return g_InvalidGraphCurveKey;
	}
	void AddKey_73c9c0( DmeTime_t time, int nMode, int nTangentMode, bool bFlag );
	void Unk_743c20( DmeFramerate_t framerate, const DmeClipStack_t &clipstack, bool b1, bool b2, bool b3 );
	void Unk_73ce70( const CUtlVector< struct SoftGraphKeyRef_10 > &keys, float flValue, int nMode );
	void ComputeKeyTangents_734470( const struct SoftGraphKeyRef_10 &ref, bool bWeighted );
	void Unk_7358e0();
	void SetKeyValue_73adc0( const CUtlVector< struct SoftGraphKeyRef_10 > &keys, Vector4D value, DmAttributeType_t type, float flBlend );
	void SetKeysFromLog_73b000( const CUtlVector< struct SoftGraphKeyRef_10 > &keys, DmeTime_t time, float flBlend );
	int Unk_731780( const CGraphCurveKey &key );
	int FindKeyBeforeTime_734810( DmeTime_t time, int nComponent );
	void ComputeValueRange_738e00( DmeTime_t startTime, DmeTime_t endTime, float *pMin, float *pMax, bool *pValid );
	void UpdateSortedKeys_73b8a0();
	bool Unk_73c540( int nComponent );
	void Init_743b00( GraphCurveDirtyState_t *pDirtyState, CDmeChannel *pChannel, DmeFramerate_t framerate, bool bFlag, const DmeClipStack_t &clipstack, bool bForce );
	void Unk_73c770( const struct SoftGraphKeyRef_10 &ref, bool bFlag );
	void GetSelectedKeys_7390d0( CUtlVector< struct SoftGraphKeyRef_10 > &keys );
	template< class T > void InitFromLog_731e90( CDmeTypedLog< T > *pLog );
	void InitFromEditLog_734550();
	void GetNeighborKeys_734740( const struct SoftGraphKeyRef_10 &key, struct SoftGraphKeyRef_10 &prev, struct SoftGraphKeyRef_10 &next );
	void GetKeyTimes_738fe0( const CGraphCurveKey &key, DmeTime_t &time, DmeTime_t &inTime, DmeTime_t &outTime ) const;
	int AddKeyEntry_737d90( int nComponent, int nOrder, DmeTime_t time, float flValue );
	void Unk_741280( DmeTime_t startTime, DmeTime_t duration, int nMode );
	void Unk_736290( DmeTime_t startTime, DmeTime_t duration, int nMode );
	void Unk_739570( DmeTime_t startTime, DmeTime_t duration, int nMode );
	void Unk_73f430( bool bFlag );
	void SetValueFromAttribute_73ad20( DmeTime_t time, int nMode, const CDmAttribute *pAttr );
	struct SoftGraphKeyRef_10 SetFloatKey_73a780( DmeTime_t time, int nComponent, float flValue );
	void SetVectorKey_73a930( DmeTime_t time, int nMode, const Vector &value );
	void SetQuaternionKey_73aa00( DmeTime_t time, int nMode, const Quaternion &value );
	void EnsureKeyCapacity_735820( int nComponent, int nCount );
	void AddKeyFromLog_7380a0( DmeTime_t time, int nComponent, int nMode );
	void InsertKey_737e70( DmeTime_t time, float flValue, int nComponent, int nMode );
	int FindKeyAtTime_7345e0( DmeTime_t time, int nComponent ) const;
	CGraphCurveKey GetKeyBeforePos_734650( int nComponent, int nPos ) const;
	CGraphCurveKey GetKeyAfterPos_7346c0( int nComponent, int nPos ) const;
	CGraphCurveKey GetPrevKey_733fe0( const CGraphCurveKey &key ) const;
	CGraphCurveKey GetNextKey_734040( const CGraphCurveKey &key ) const;
// DECOMP: endsoft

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
	CUtlVector< GraphCurveKeyCache_t > m_Vec498[ MAX_COMPONENTS ];		// 0x498
	void						*m_pUnknown4e8;							// 0x4e8
	GraphCurveDirtyState_t		*m_pDirtyState;							// 0x4ec
	int							m_nLogCRC;								// 0x4f0
	CUtlVector< int >			m_Vec4f4[ MAX_COMPONENTS ];				// 0x4f4
	DmeTime_t					m_FirstKeyTime[ MAX_COMPONENTS ];		// 0x544
	DmeTime_t					m_LastKeyTime[ MAX_COMPONENTS ];		// 0x554
	float						m_flMinValue[ MAX_COMPONENTS ];			// 0x564
	float						m_flMaxValue[ MAX_COMPONENTS ];			// 0x574
};

#endif // DMEGRAPHEDITORCURVE_VGUI_H
