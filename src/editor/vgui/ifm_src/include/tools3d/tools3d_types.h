//====== SFM 3D tools: shared helper types (reconstructed, tools3d lane) ======
#ifndef SFM_TOOLS3D_TYPES_H
#define SFM_TOOLS3D_TYPES_H
#pragma once

#include "mathlib/mathlib.h"
#include "vgui/MouseCode.h"
#include "vgui/KeyCode.h"
#include "vgui/VGUI.h"
#include "datamodel/idatamodel.h"
#include "tier1/utlmap.h"
#include "tier1/utllinkedlist.h"
#include "vgui_controls/EditablePanel.h"

class CDmElement;
class CToolTimelinePage_Unknown;

// DECOMP: soft
// Embedded object of CIFMTool (+0x244): slot 0 logs preview-update reasons.
class CToolPreviewLog_Unknown
{
public:
	virtual void Slot0_00000( int nLevel, const char *pMsg );
};
// Panel at CIFMTransformManipulator +0x3c0 (a button: slots past EditablePanel's 258).
class CManipButton_Unknown : public vgui::EditablePanel
{
public:
	virtual void Slot258_00000(); virtual void Slot259_00000(); virtual void Slot260_00000(); virtual void Slot261_00000();
	virtual void Slot262_00000(); virtual void Slot263_00000(); virtual void Slot264_00000(); virtual void Slot265_00000();
	virtual void Slot266_00000(); virtual void Slot267_00000(); virtual void Slot268_00000(); virtual void Slot269_00000();
	virtual void Slot270_00000(); virtual void Slot271_00000(); virtual void Slot272_00000(); virtual void Slot273_00000();
	virtual void Slot274_00000(); virtual void Slot275_00000(); virtual void Slot276_00000(); virtual void Slot277_00000();
	virtual void Slot278_00000(); virtual void Slot279_00000(); virtual void Slot280_00000(); virtual void Slot281_00000();
	virtual void Slot282_00000(); virtual void Slot283_00000(); virtual void Slot284_00000(); virtual void Slot285_00000();
	virtual void Slot286_00000(); virtual void Slot287_00000(); virtual void Slot288_00000(); virtual void Slot289_00000();
	virtual void Slot290_00000(); virtual void Slot291_00000();
	virtual void Slot292_00490( int a1 );
	virtual void Slot293_00000(); virtual void Slot294_00000(); virtual void Slot295_00000(); virtual void Slot296_00000();
	virtual void Slot297_00000(); virtual void Slot298_00000();
	virtual void Slot299_004ac( int a1 );
	virtual void Slot300_004b0( int a1 );
};
// DECOMP: endsoft

namespace vgui { class Panel; }

// Mouse-drag/camera helper embedded in C3DCameraTool (+0x284) and C3DMoveTransformTool (+0x2c0),
// 0xa0 bytes; constructor 0x2f5370 takes the owning panel. Real name unknown.
// DECOMP: soft
class CToolDragHelper_Unknown
{
public:
	CToolDragHelper_Unknown( vgui::Panel *pOwner );			// 0x2f5370
	void Sub_2f5420( int &dx, int &dy );					// cursor delta since the last call, recenters the cursor
	void Sub_2f5490( const matrix3x4_t &m, float flFovX, float flFovY );	// sets the camera transform and fov attrs
	bool Sub_2f81f0();
	void Sub_2f61d0();
	bool Sub_2fb6b0( vgui::MouseCode code );
	bool Sub_2fc210( vgui::MouseCode code );
	bool Sub_2f6550( vgui::MouseCode code );
	bool Sub_2fc500( int delta );
	bool Sub_2f6640( vgui::KeyCode code );
	void Sub_2f5990( matrix3x4_t &m, float &flFovX, float &flFovY );	// current camera transform + fovs
	void Sub_2f6100();	// finish camera recording
	void Sub_2f5d60( bool b );
	void Sub_2f82e0( float flScale, bool bForward );
	void Sub_2f9ba0( bool b );
	void Sub_2fc000( float f0, float f1, float f2, float f3, float f4, float f5, float f6 );
	void Sub_2fc320( int nAxis, bool bShift );
	void Sub_2f8f10( float f0, float f1, float f2 );
	void Sub_2f7cc0( QAngle &angles, float f0, float f1, float f2 );
	void Sub_2fbe70( const matrix3x4_t &local, float flFov );
	void Sub_2f8ec0( const Vector &v );
	float Sub_2f8260( vgui::KeyCode code, float *pValue, float flDelta );	// key-held ramp 0..1, eased

	bool m_b0;
	bool m_b1;
	bool m_b2;
	bool m_b3;
	int m_n4;
	bool m_b8;
	bool m_b9;
	float m_flC[4];
	char m_pad1c[0x2c - 0x1c];
	int m_nLastX;		// +0x2c
	int m_nLastY;		// +0x30
	float m_fl34[6];
	float m_fl4c;		// 90
	float m_fl50;		// 90
	matrix3x4_t m_Mat;	// +0x54
	bool m_b84;
	int m_n88[5];
	vgui::Panel *m_pOwner;	// +0x9c
};

// Object held by C3DCameraTool (+0x328): an element handle at +0x2c. Real type unknown.
struct CToolElementRef_Unknown
{
	char m_pad0[ 0x2c ];
	DmElementHandle_t m_hElement;	// +0x2c
};

// The SFM document as the manipulator sees it (CIFMTransformManipulator +0x2e8, CIFMTool +0x344).
struct SoftTreeVal_f2d110;	// values of the map at +0x4ec (see templates/utlrbtree_softpayloads.cpp)
class CIFMDocument_Unknown
{
public:
	char m_pad0[ 0x4ec ];
	CUtlMap< int, SoftTreeVal_f2d110 *, unsigned short > m_Map4ec;	// +0x4ec

	void Sub_296280( vgui::Panel *pPanel );
	class CDmeCamera *Sub_278a40();	// the current (shot) camera
	bool Sub_276320();	// enginetools slot 29 (thiscall wrapper)
	void Sub_2b89e0();	// KEY_SPACE in the camera tools
	void Sub_278cc0();
	bool Sub_278f50();	// +0x47c != 0 or any of +0x480..+0x490 == 2
	void Sub_2b2de0( DmeTime_t t, int a2, int a3, int a4, int a5 );	// set the head time
	bool Sub_27c530();
	bool Sub_2762f0();
	bool Sub_276310();
	bool Sub_2763d0();
};

class CManipSub334_Unknown
{
public:
	void Sub_228a90( bool b );
};

// Session command target (CQSFMController) and the motion editor controller it hands out.
class SessionCommandTarget;
SessionCommandTarget *GetSessionCommandTarget_000a6250();
class CMotionEditorController_Unknown
{
public:
	void Sub_119200( int nMode );	// SetTransformWriteMode
	void Sub_119220( bool b );
	void Sub_2e71f0( int nMode );	// SetRotationMode (ICF getter-shaped setter)
};
class CSessionTarget_Unknown
{
public:
	CMotionEditorController_Unknown *Sub_9a7b0();
	void Sub_9bb50( bool b );
};
inline CSessionTarget_Unknown *SessionTarget_Unknown()
{
	return reinterpret_cast< CSessionTarget_Unknown * >( GetSessionCommandTarget_000a6250() );
}
extern int Unk_00f33400;
extern int Unk_00e951a0[];	// transform path durations (stock 0x10e951a0)	// rotation mode global (stock 0x10f33400)

// Shared transform-tool display state (CBase3DViewportTool +0x258). Real name unknown.
class CTransformToolState_Unknown : public vgui::EditablePanel
{
public:
	virtual void Slot258_408( int &x, int &y, int &w, int &h );	// slot 258, +0x408: viewport rect
	virtual void Slot259_00000(); virtual void Slot260_00000(); virtual void Slot261_00000();
	virtual bool Slot262_418();	// slot 262, +0x418
	void Sub_317db0();
	class CDmeDag *Sub_3151f0();	// the camera dag
	struct CTimeSelHolder_Unknown *Sub_313220();
	void Sub_317100( float fx, float fy );	// normalized viewport point (ctrl-click)
	void Sub_315c50( bool b );
	void Sub_3133f0( char *pBuf, int nLen );
	void Sub_313330( bool b );
	void Sub_313390( float f );
	void Sub_3135e0( int n );
	class CManipSettings_Unknown *Sub_313470();
	void Sub_3178f0();
	void Sub_315e80();
	bool Sub_313450();
	bool Sub_313690();
	void Sub_313670( bool b );
	class CDmeDag *Sub_315240( class CDmAttribute **ppA, class CDmAttribute **ppB );	// camera dag + two bool attrs
	bool Sub_313710();
	void Sub_317700( bool b );
};
// Object returned by CTransformToolState_Unknown::Sub_313220: element handle at +0x80 (the clip/shot)
struct CTimeSelHolder_Unknown
{
	char m_pad0[ 0x80 ];
	DmElementHandle_t m_h80;

	void Sub_2b0440( const Vector &a, const Vector &b, float *pOut );
};
// Manipulator settings element (returned by CTransformToolState_Unknown::Sub_313470). Partial layout.
class CManipSettings_Unknown
{
public:
	struct VecAttr_t { CDmAttribute *m_pAttr; Vector m_Value; };	// a CDmaVar<Vector>
	char m_pad0[ 0x128 ];
	bool m_b128;
	char m_pad129[ 0x13c - 0x129 ];
	VecAttr_t m_Vecs[ 6 ];		// +0x13c
	char m_pad19c[ 0x1c8 - 0x19c ];
	int m_n1c8;			// +0x1c8 current axis (index into m_Vecs)
	CDmAttribute *m_pAxisAttr;	// +0x1cc (int)
	void Sub_4cab60();	// ICF-folded (CDmeCamera::OrthoUpdate's address)
};
struct CAnimSetOpState_Unknown
{
	char m_pad0[ 0x10 ];
	bool m_bActive : 1;	// +0x10 bit 0
	bool m_b10_1 : 1;
	bool m_b10_2 : 1;	// +0x10 bit 2
	char m_pad11[ 0x14 - 0x11 ];
	DmElementHandle_t m_hDag;	// +0x14
	char m_pad18[ 0xa8 - 0x18 ];
	Vector m_vPos;	// +0xa8 (world position used for picking)
};
struct CAnimSetOp_Unknown
{
	int m_n0;
	DmElementHandle_t m_hControl;	// +4
	int m_nComponents;		// +8 (LogComponents_t bits: 0x7 position, 0x38 orientation)
	char m_padc[ 0x1c - 0xc ];
	CAnimSetOpState_Unknown *m_p1c;
};
// Animation set controller as the 3D tools see it (CIFMTool::Sub_2bc6c0)
class CAnimSetCtl_Unknown
{
public:
	const Vector &Sub_1defa0();	// getter of +0xbc (ICF-folded)
	CUtlVector< struct CAnimSetOp_Unknown * > &Sub_1ded60();	// array getter (ICF-folded)
	CUtlLinkedList< struct CAnimSetOp_Unknown *, unsigned short > &Sub_4cc370();	// selected controls (ICF-folded getter)
};
// CDmeDag as the helper sees it (methods missing from the SDK header)
class CDmeDagView_Unknown
{
public:
	void AbsMatToLocalMat( const matrix3x4_t &abs, matrix3x4_t &local ) const;	// 0x4c6ad0
};
// The drag helper's owner as the helper sees it (a 3D viewport tool; getter of +0x258, ICF-folded at 0x9f8880)
class CDragOwner_Unknown
{
public:
	CTransformToolState_Unknown *Sub_9f8880();
};
// The clip editor timeline page returned by CIFMTool slot 283 (a panel: own slots start at 258)
class CToolTimelinePage_Unknown : public vgui::EditablePanel
{
public:
	virtual void Slot258_00000();
	virtual void Slot259_00000();
	virtual void Slot260_00000();
	virtual void Slot261_00000();
	virtual void Slot262_00000();
	virtual void Slot263_00000();
	virtual void Slot264_00000();
	virtual int Slot265_424( DmeTime_t t, int a2, bool b );	// slot 265, +0x424: time -> pixel
	virtual void Slot266_00000();
	virtual void Slot267_00000();
	virtual void Slot268_00000();
	virtual void Slot269_00000();
	virtual void Slot270_00000();
	virtual void Slot271_00000();
	virtual void Slot272_00000();
	virtual void Slot273_00000();
	virtual void Slot274_00000();
	virtual void Slot275_00000();
	virtual void Slot276_00000();
	virtual void Slot277_00000();
	virtual void Slot278_00000();
	virtual void Slot279_00000();
	virtual void Slot280_00000();
	virtual void Slot281_00000();
	virtual void Slot282_00000();
	virtual void Slot283_00000();
	virtual void Slot284_00000();
	virtual void Slot285_00000();
	virtual void Slot286_00000();
	virtual void Slot287_00000();
	virtual void Slot288_00000();
	virtual void Slot289_00000();
	virtual void Slot290_00000();
	virtual void Slot291_00000();
	virtual void Slot292_00000();
	virtual void Slot293_00000();
	virtual void Slot294_00000();
	virtual void Slot295_00000();
	virtual void Slot296_00000();
	virtual void Slot297_00000();
	virtual void Slot298_00000();
	virtual void Slot299_00000();
	virtual void Slot300_00000();
	virtual void Slot301_00000();
	virtual void Slot302_00000();
	virtual void Slot303_00000();
	virtual void Slot304_00000();
	virtual void Slot305_00000();
	virtual void Slot306_00000();
	virtual void Slot307_00000();
	virtual void Slot308_00000();
	virtual void Slot309_00000();
	virtual void Slot310_00000();
	virtual void Slot311_00000();
	virtual void Slot312_00000();
	virtual void Slot313_00000();
	virtual void Slot314_00000();
	virtual void Slot315_00000();
	virtual void Slot316_00000();
	virtual void Slot317_00000();
	virtual void Slot318_00000();
	virtual void Slot319_00000();
	virtual void Slot320_00000();
	virtual void Slot321_00000();
	virtual void Slot322_00000();
	virtual void Slot323_00000();
	virtual void Slot324_00000();
	virtual void Slot325_00000();
	virtual void Slot326_00000();
	virtual void Slot327_51c();	// slot 327, +0x51c
	virtual void Slot328_520();	// slot 328, +0x520
	void Unk_001fbcb0();
	void Unk_001fbce0( int a1 );
	void Unk_001fb500( float f );
	void Unk_001fb530( int a1, int a2 );
	DmeTime_t Sub_1f4200( float flFraction );	// pixel fraction -> time
};

// CIFMTool as the 3D tools call it (ifm_g_pIFMTool, stock 0x10f32568)
class CIFMToolView_Unknown
{
public:
	virtual void Slot0_00000(); virtual void Slot1_00000(); virtual void Slot2_00000(); virtual void Slot3_00000(); virtual void Slot4_00000(); virtual void Slot5_00000();
	virtual void Slot6_00000(); virtual void Slot7_00000(); virtual void Slot8_00000(); virtual void Slot9_00000(); virtual void Slot10_00000(); virtual void Slot11_00000();
	virtual void Slot12_00000(); virtual void Slot13_00000(); virtual void Slot14_00000(); virtual void Slot15_00000(); virtual void Slot16_00000(); virtual void Slot17_00000();
	virtual void Slot18_00000(); virtual void Slot19_00000(); virtual void Slot20_00000(); virtual void Slot21_00000(); virtual void Slot22_00000(); virtual void Slot23_00000();
	virtual void Slot24_00000(); virtual void Slot25_00000(); virtual void Slot26_00000(); virtual void Slot27_00000(); virtual void Slot28_00000(); virtual void Slot29_00000();
	virtual void Slot30_00000(); virtual void Slot31_00000(); virtual void Slot32_00000(); virtual void Slot33_00000(); virtual void Slot34_00000(); virtual void Slot35_00000();
	virtual void Slot36_00000(); virtual void Slot37_00000(); virtual void Slot38_00000(); virtual void Slot39_00000(); virtual void Slot40_00000(); virtual void Slot41_00000();
	virtual void Slot42_00000(); virtual void Slot43_00000(); virtual void Slot44_00000(); virtual void Slot45_00000(); virtual void Slot46_00000(); virtual void Slot47_00000();
	virtual void Slot48_00000(); virtual void Slot49_00000(); virtual void Slot50_00000(); virtual void Slot51_00000(); virtual void Slot52_00000(); virtual void Slot53_00000();
	virtual void Slot54_00000(); virtual void Slot55_00000(); virtual void Slot56_00000(); virtual void Slot57_00000(); virtual void Slot58_00000(); virtual void Slot59_00000();
	virtual void Slot60_00000(); virtual void Slot61_00000(); virtual void Slot62_00000(); virtual void Slot63_00000(); virtual void Slot64_00000(); virtual void Slot65_00000();
	virtual void Slot66_00000(); virtual void Slot67_00000(); virtual void Slot68_00000(); virtual void Slot69_00000(); virtual void Slot70_00000(); virtual void Slot71_00000();
	virtual void Slot72_00000(); virtual void Slot73_00000(); virtual void Slot74_00000(); virtual void Slot75_00000(); virtual void Slot76_00000(); virtual void Slot77_00000();
	virtual void Slot78_00000(); virtual void Slot79_00000(); virtual void Slot80_00000(); virtual void Slot81_00000(); virtual void Slot82_00000(); virtual void Slot83_00000();
	virtual void Slot84_00000(); virtual void Slot85_00000(); virtual void Slot86_00000(); virtual void Slot87_00000(); virtual void Slot88_00000(); virtual void Slot89_00000();
	virtual void Slot90_00000(); virtual void Slot91_00000(); virtual void Slot92_00000(); virtual void Slot93_00000(); virtual void Slot94_00000(); virtual void Slot95_00000();
	virtual void Slot96_00000(); virtual void Slot97_00000(); virtual void Slot98_00000(); virtual void Slot99_00000(); virtual void Slot100_00000(); virtual void Slot101_00000();
	virtual void Slot102_00000(); virtual void Slot103_00000(); virtual void Slot104_00000(); virtual void Slot105_00000(); virtual void Slot106_00000(); virtual void Slot107_00000();
	virtual void Slot108_00000(); virtual void Slot109_00000(); virtual void Slot110_00000(); virtual void Slot111_00000(); virtual void Slot112_00000(); virtual void Slot113_00000();
	virtual void Slot114_00000(); virtual void Slot115_00000(); virtual void Slot116_00000(); virtual void Slot117_00000(); virtual void Slot118_00000(); virtual void Slot119_00000();
	virtual void Slot120_00000(); virtual void Slot121_00000(); virtual void Slot122_00000(); virtual void Slot123_00000(); virtual void Slot124_00000(); virtual void Slot125_00000();
	virtual void Slot126_00000(); virtual void Slot127_00000(); virtual void Slot128_00000(); virtual void Slot129_00000(); virtual void Slot130_00000(); virtual void Slot131_00000();
	virtual void Slot132_00000(); virtual void Slot133_00000(); virtual void Slot134_00000(); virtual void Slot135_00000(); virtual void Slot136_00000(); virtual void Slot137_00000();
	virtual void Slot138_00000(); virtual void Slot139_00000(); virtual void Slot140_00000(); virtual void Slot141_00000(); virtual void Slot142_00000(); virtual void Slot143_00000();
	virtual void Slot144_00000(); virtual void Slot145_00000(); virtual void Slot146_00000(); virtual void Slot147_00000(); virtual void Slot148_00000(); virtual void Slot149_00000();
	virtual void Slot150_00000(); virtual void Slot151_00000(); virtual void Slot152_00000(); virtual void Slot153_00000(); virtual void Slot154_00000(); virtual void Slot155_00000();
	virtual void Slot156_00000(); virtual void Slot157_00000(); virtual void Slot158_00000(); virtual void Slot159_00000(); virtual void Slot160_00000(); virtual void Slot161_00000();
	virtual void Slot162_00000(); virtual void Slot163_00000(); virtual void Slot164_00000(); virtual void Slot165_00000(); virtual void Slot166_00000(); virtual void Slot167_00000();
	virtual void Slot168_00000(); virtual void Slot169_00000(); virtual void Slot170_00000(); virtual void Slot171_00000(); virtual void Slot172_00000(); virtual void Slot173_00000();
	virtual void Slot174_00000(); virtual void Slot175_00000(); virtual void Slot176_00000(); virtual void Slot177_00000(); virtual void Slot178_00000(); virtual void Slot179_00000();
	virtual void Slot180_00000(); virtual void Slot181_00000(); virtual void Slot182_00000(); virtual void Slot183_00000(); virtual void Slot184_00000(); virtual void Slot185_00000();
	virtual void Slot186_00000(); virtual void Slot187_00000(); virtual void Slot188_00000(); virtual void Slot189_00000(); virtual void Slot190_00000(); virtual void Slot191_00000();
	virtual void Slot192_00000(); virtual void Slot193_00000(); virtual void Slot194_00000(); virtual void Slot195_00000(); virtual void Slot196_00000(); virtual void Slot197_00000();
	virtual void Slot198_00000(); virtual void Slot199_00000(); virtual void Slot200_00000(); virtual void Slot201_00000(); virtual void Slot202_00000(); virtual void Slot203_00000();
	virtual void Slot204_00000(); virtual void Slot205_00000(); virtual void Slot206_00000(); virtual void Slot207_00000(); virtual void Slot208_00000(); virtual void Slot209_00000();
	virtual void Slot210_00000(); virtual void Slot211_00000(); virtual void Slot212_00000(); virtual void Slot213_00000(); virtual void Slot214_00000(); virtual void Slot215_00000();
	virtual void Slot216_00000(); virtual void Slot217_00000(); virtual void Slot218_00000(); virtual void Slot219_00000(); virtual void Slot220_00000(); virtual void Slot221_00000();
	virtual void Slot222_00000(); virtual void Slot223_00000(); virtual void Slot224_00000(); virtual void Slot225_00000(); virtual void Slot226_00000(); virtual void Slot227_00000();
	virtual void Slot228_00000(); virtual void Slot229_00000(); virtual void Slot230_00000(); virtual void Slot231_00000(); virtual void Slot232_00000(); virtual void Slot233_00000();
	virtual void Slot234_00000(); virtual void Slot235_00000(); virtual void Slot236_00000(); virtual void Slot237_00000(); virtual void Slot238_00000(); virtual void Slot239_00000();
	virtual void Slot240_00000(); virtual void Slot241_00000(); virtual void Slot242_00000(); virtual void Slot243_00000(); virtual void Slot244_00000(); virtual void Slot245_00000();
	virtual void Slot246_00000(); virtual void Slot247_00000(); virtual void Slot248_00000(); virtual void Slot249_00000(); virtual void Slot250_00000(); virtual void Slot251_00000();
	virtual void Slot252_00000(); virtual void Slot253_00000(); virtual void Slot254_00000(); virtual void Slot255_00000(); virtual void Slot256_00000(); virtual void Slot257_00000();
	virtual void Slot258_00000(); virtual void Slot259_00000(); virtual void Slot260_00000(); virtual void Slot261_00000(); virtual void Slot262_00000(); virtual void Slot263_00000();
	virtual void Slot264_00000(); virtual void Slot265_00000(); virtual void Slot266_00000(); virtual void Slot267_00000(); virtual void Slot268_00000(); virtual void Slot269_00000();
	virtual void Slot270_00000(); virtual void Slot271_00000(); virtual void Slot272_00000(); virtual void Slot273_00000(); virtual void Slot274_00000(); virtual void Slot275_00000();
	virtual void Slot276_00000(); virtual void Slot277_00000(); virtual void Slot278_00000(); virtual void Slot279_00000(); virtual void Slot280_00000(); virtual void Slot281_00000();
	virtual void Slot282_00000();
	virtual CToolTimelinePage_Unknown *Slot283_46c();	// slot 283, +0x46c
	virtual void Slot284_00000(); virtual void Slot285_00000(); virtual void Slot286_00000(); virtual void Slot287_00000(); virtual void Slot288_00000(); virtual void Slot289_00000();
	virtual void Slot290_488( CDmElement *pElement, bool b );	// slot 290, +0x488
	CAnimSetCtl_Unknown *Sub_2bc6c0();
	void Sub_2cc060( class DmeLog_TimeSelection_t &ts, int n );	// current time selection
	void Sub_2ce470();
	char m_pad4[ 0x244 - 4 ];
	CToolPreviewLog_Unknown m_PreviewLog;	// +0x244
	char m_pad248[ 0x344 - 0x248 ];
	class CIFMDocument_Unknown *m_p344;	// +0x344
};
extern "C" CIFMToolView_Unknown *ifm_g_pIFMTool;
void ReportGraphEditorUpdate( void *pTool, int nFlags, const char *pFormat, ... );	// 0x2c0ed0
void Sub_2fdfd0( CIFMToolView_Unknown *pTool, float x, float y, int a1, int a2 );	// stock 0x10f32568

// Text/overlay object owned by C3DCameraTool (+0x32c) and C3DMoveTransformTool (+0x360)
class CToolTextOverlay_Unknown
{
public:
	virtual void Slot0_00000(); virtual void Slot1_00000(); virtual void Slot2_00000(); virtual void Slot3_00000(); virtual void Slot4_00000(); virtual void Slot5_00000();
	virtual void Slot6_00000();
	virtual ~CToolTextOverlay_Unknown();	// slot 7, +0x1c
	virtual void Slot8_00000(); virtual void Slot9_00000(); virtual void Slot10_00000(); virtual void Slot11_00000(); virtual void Slot12_00000(); virtual void Slot13_00000();
	virtual void Slot14_00000(); virtual void Slot15_00000(); virtual void Slot16_00000(); virtual void Slot17_00000(); virtual void Slot18_00000(); virtual void Slot19_00000();
	virtual void Slot20_00000(); virtual void Slot21_00000(); virtual void Slot22_00000(); virtual void Slot23_00000(); virtual void Slot24_00000(); virtual void Slot25_00000();
	virtual void Slot26_00000(); virtual void Slot27_00000(); virtual void Slot28_00000(); virtual void Slot29_00000(); virtual void Slot30_00000(); virtual void Slot31_00000();
	virtual void Slot32_00000(); virtual void Slot33_00000(); virtual void Slot34_00000(); virtual void Slot35_00000(); virtual void Slot36_00000(); virtual void Slot37_00000();
	virtual void Slot38_00000(); virtual void Slot39_00000();
	virtual void Slot40_000a0( vgui::HFont hFont );	// slot 40, +0xa0
};
// Embedded drag-operations manager of C3DMoveTransformTool (+0x464, vftable C3dMoveMouseDragOperationsMgr)
class CDragOpsMgr_Unknown
{
public:
	void Sub_273a50( int nCode );
};
int Sub_2e9450();	// hovered transform part (free function)
// DECOMP: endsoft

#endif // SFM_TOOLS3D_TYPES_H
