// c9: SFM mocap TU (stock 0x25eff0..0x262c90): sixense controller input, the mocap socket server thread
// (CSfmMocapServer, RTTI) and its controller (CIFMMocapCtrl, RTTI, global at 0xf31d28). New SFM code, no donor.
#ifndef MOCAP_C9_H
#define MOCAP_C9_H
#pragma once

#include "tier0/threadtools.h"
#include "tier0/logging.h"
#include "tier1/utlvector.h"
#include "tier1/utlstring.h"
#include "tier1/utlstack.h"
#include "mathlib/mathlib.h"
#include "datamodel/idatamodel.h"
#include "datamodel/dmelement.h"
#include "movieobjects/dmeanimationset.h"
#include "socketlib/socketlib.h"
#include "Color.h"
#include "tier0/icommandline.h"

extern "C" __declspec(dllimport) void __stdcall Sleep( unsigned long dwMilliseconds );

// SFM's tier0 CThreadMutex::Lock/Unlock are out-of-line imports (stock calls __imp_?Lock@CThreadMutex@@QAEXXZ);
// the portal2 header defines them inline, so they are called through a member pointer here.
#define MOCAP_LOCK( m ) ( m ).Lock()
#define MOCAP_UNLOCK( m ) ( m ).Unlock()

// sixense SDK (static import stubs at 0x761072..)
extern "C"
{
	int sixenseInit( void );
	int sixenseExit( void );
	int sixenseGetMaxControllers( void );
	int sixenseGetNumActiveControllers( void );
	int sixenseIsControllerEnabled( int which );
	int sixenseGetNewestData( int which, struct _sixenseControllerData *pData );
	int sixenseSetBaseColor( unsigned char red, unsigned char green, unsigned char blue );
	int sixenseGetBaseColor( unsigned char *red, unsigned char *green, unsigned char *blue );
	int sixenseTriggerVibration( int controller_id, int duration_100ms, int pattern_id );
}

// DECOMP: soft
// 0x98 bytes: the bone record (templates/utlvector_records_r6.cpp names it SoftMemRecord_260ab0, utlvector_mocap_r7.cpp SoftMocapBoneRecord_2609e0)
struct SoftMemRecord_260ab0
{
	SoftMemRecord_260ab0() : m_b2c( false ), m_n90( 0 ), m_n94( 0 )
	{
		SetIdentityMatrix( m_Mat30 );
		SetIdentityMatrix( m_Mat60 );
	}
	int m_n0[ 7 ];
	CUtlString m_Name;		// +0x1c
	bool m_b2c;				// +0x2c
	matrix3x4_t m_Mat30;	// +0x30
	matrix3x4_t m_Mat60;	// +0x60
	int m_n90;
	int m_n94;
};

// 0x18 bytes, plain data (copied with movq).
struct SoftMocapRecord_260980
{
	int m_n[ 6 ];
};

struct SoftMocapBuffer_c9		// 0x20
{
	int64 m_nTime;									// +0x00
	CUtlVector< SoftMocapRecord_260980 > m_Records;	// +0x08
};

class CMocapAnimationSet_c9		// 0x118 (new CMocapAnimationSet, 0x2613d0)
{
public:
	CMocapAnimationSet_c9();
	~CMocapAnimationSet_c9();
	void Reset();
	bool SetData( int64 nTime, const SoftMocapRecord_260980 *pData, int nCount );
	bool Bind_2623e0( CDmeAnimationSet *pAnimSet );
	float GetScale_25f900();
	void SetScale_25f960( float flScale );
	void Apply_260640();

	DmElementHandle_t m_hAnimSet;					// +0x00
	CUtlString m_Path;								// +0x04
	CUtlString m_Name;								// +0x14
	CUtlVector< SoftMemRecord_260ab0 > m_Bones;	// +0x24
	bool m_bNewData;								// +0x38
	int m_nWriteBuffer;								// +0x3c
	CThreadMutex m_Mutex;							// +0x40
	SoftMocapBuffer_c9 m_Buffers[ 2 ];				// +0x60
	CThreadMutex m_BufferMutex[ 2 ];				// +0xa0
	CUtlVector< int > m_Unk_e0;						// +0xe0
	int m_nSixenseIndex;							// +0xf4
	int m_nEndPoint;								// +0xf8
	int m_nUnk_fc;									// +0xfc
	double m_flTime100;								// +0x100
	double m_flTime108;								// +0x108
	bool m_bUnk110;									// +0x110
	DmAttributeHandle_t m_hScaleAttr;				// +0x114
};


#if defined( C9_US )
struct MocapSetHandle_c9
{
	unsigned short m_nIndex : 15;
	unsigned short m_bExternal : 1;
	unsigned short m_nPad;
};
#elif defined( C9_UC )
struct MocapSetHandle_c9
{
	unsigned int m_nIndex : 15;
	bool m_bExternal : 1;
};
#else
struct MocapSetHandle_c9
{
	unsigned int m_nIndex : 15;
	unsigned int m_bExternal : 1;
};
#endif

class CSfmMocapServer : public CThread
{
public:
	CSfmMocapServer( unsigned short nPort );
	virtual ~CSfmMocapServer();
	virtual int Run();
	CMocapAnimationSet_c9 *GetAnimSet_25f1b0( int i );
#if !defined( C9_B ) && !defined( C9_C ) && !defined( C9_D )
	__forceinline CMocapAnimationSet_c9 *FromHandle( MocapSetHandle_c9 h )
	{
		int nIndex = h.m_nIndex;
		bool bExternal = h.m_bExternal != 0;
		if ( bExternal )
			return m_ExtSets[ nIndex ];
		return m_pEndPointSets[ nIndex ];
	}
#elif defined( C9_B )
	__forceinline CMocapAnimationSet_c9 *FromHandle( MocapSetHandle_c9 h )
	{
		if ( h.m_bExternal )
			return m_ExtSets[ h.m_nIndex ];
		return m_pEndPointSets[ h.m_nIndex ];
	}
#elif defined( C9_C )
	__forceinline CMocapAnimationSet_c9 *FromHandle( MocapSetHandle_c9 h )
	{
		return h.m_bExternal ? m_ExtSets[ h.m_nIndex ] : m_pEndPointSets[ h.m_nIndex ];
	}
#elif defined( C9_D )
	__forceinline CMocapAnimationSet_c9 *FromHandle( MocapSetHandle_c9 h )
	{
		int nIndex = h.m_nIndex;
		if ( h.m_bExternal )
			return m_ExtSets[ nIndex ];
		return m_pEndPointSets[ nIndex ];
	}
#endif
	bool IsExternal( int i )
	{
#if defined( C9_X1_UNUSED )
		if ( !m_Handles.IsValidIndex( i ) )
			return false;
		MocapSetHandle_c9 h = m_Handles[ i ];
		return h.m_bExternal != 0;
#elif defined( C9_X2 )
		return m_Handles.IsValidIndex( i ) && ( ( *(unsigned int *)&m_Handles[ i ] >> 15 ) & 1 );
#elif 1 // C9_X3: the stock shape (matches 0x260de0)
		if ( m_Handles.IsValidIndex( i ) )
		{
			bool b = m_Handles[ i ].m_bExternal;
			return b;
		}
		return false;
#else
		return m_Handles.IsValidIndex( i ) && m_Handles[ i ].m_bExternal;
#endif
	}
	int GetEndPoint( int i )
	{
		return m_Handles.IsValidIndex( i ) ? (int)m_Handles[ i ].m_nIndex : -1;
	}
	__forceinline CMocapAnimationSet_c9 *GetAnimSetInl( int i )
	{
		if ( i >= 0 && i < m_Handles.Count() )
		{
			int nIndex = m_Handles[ i ].m_nIndex;
			if ( IsExternal( i ) )
				return m_ExtSets[ nIndex ];
			return m_pEndPointSets[ nIndex ];
		}
		return NULL;
	}
	int FindAnimationSet_25f760( CDmeAnimationSet *pAnimSet );
	bool SendSetupInfo_25f200( int nEndPoint );
	void HandleSetupRequest_25f810( int nEndPoint );
	bool RemoveAnimationSet_260c30( CDmeAnimationSet *pAnimSet );
	void RemoveAllAnimationSets_260de0();

	unsigned short m_nPort;								// +0x68
	CSocketConnection *m_pConnection;					// +0x6c
	CMocapAnimationSet_c9 *m_pEndPointSets[ 4 ];		// +0x70
	CSocketMessageBuilder m_Sockets[ 4 ];				// +0x80
	CUtlVector< CMocapAnimationSet_c9 * > m_ExtSets;	// +0x1f0
	CUtlVector< MocapSetHandle_c9 > m_Handles;			// +0x204
	CThreadMutex m_Mutex;								// +0x218
	CInterlockedInt m_bQuit;							// +0x238
};

class CIFMMocapCtrl : public IDmElementChangedListener
{
public:
	CIFMMocapCtrl();
	~CIFMMocapCtrl();
	virtual void OnElementChanged( CDmElement *pElement, int nChangeFlags );

	int GetAnimationSetCount_25f150();
	bool HasNewData_25f160();
	CDmeAnimationSet *GetAnimationSet_25f5b0( int i );
	CMocapAnimationSet_c9 *GetSource_25f610( int i );
	int FindAnimationSet_25fa30( CDmeAnimationSet *pAnimSet );
	void Unbind_261340( CDmeAnimationSet *pAnimSet );
	bool SetAnimationSet_262c60( int i, CDmeAnimationSet *pAnimSet );
	void ApplySamples_2608c0();
	void SetNewData_c9() { AUTO_LOCK( m_Mutex ); m_bNewData = true; }

	CSfmMocapServer *m_pServer;		// +0x04
	CThreadMutex m_Mutex;			// +0x08
	bool m_bNewData;				// +0x28
	bool m_bUnk29;					// +0x29
};

class CSixenseInput_c9		// 0xdc
{
public:
	CSixenseInput_c9();
	~CSixenseInput_c9();
	void PushBaseColor_25fcd0();
	void PopBaseColor()
	{
		if ( m_ColorStack.Count() )
		{
			uint32 nColor = m_ColorStack.Top();
			m_ColorStack.Pop();
			sixenseSetBaseColor( nColor, nColor >> 8, nColor >> 16 );
		}
	}
	void Identify_25fd40( int nController );

	bool m_bInitialized;			// +0x00
	float m_flScale;				// +0x04
	matrix3x4_t m_Mat[ 4 ];			// +0x08
	CUtlStack< uint32 > m_ColorStack;	// +0xc8
};

class SoftListenerElement_35ef90 : public CDmElement
{
public:
	void RemoveElementChangedListener_35ef90( IDmElementChangedListener *pListener );
};

struct MocapMsgContext_c9
{
	CSfmMocapServer *m_pServer;
	int m_nEndPoint;
};

struct MocapSampleMsg_c9
{
	int m_nType;		// 3 = setup request, 8 = sample
	int m_nCount;
	int m_nTime;
	int m_nPad;
	SoftMocapRecord_260980 m_Records[ 1 ];
};

void MocapMessageHandler_25fb10( const MessageHeader_t &header, const byte *pMessage, void *pUserContext );

extern const unsigned char s_ControllerColors[ 4 ][ 3 ];	// 0xae1708
extern CIFMMocapCtrl *g_pMocapCtrl_f31d28;
extern CSixenseInput_c9 *g_pSixense_f31d2c;
extern LoggingChannelID_t LOG_Mocap_f31d34;

void MocapInit_2622d0();
void MocapShutdown_260290();
int SixenseGetMaxControllers_25eff0();
bool SixenseIsControllerEnabled_25f000( int i );
bool SixenseIsControllerInUse_25f660( int i );
// DECOMP: endsoft

#endif
