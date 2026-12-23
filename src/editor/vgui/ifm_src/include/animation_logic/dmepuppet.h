//====== SFM CDmePuppet (reconstructed, partial) ======
//
// SFM: RTTI in stock ifm.dll: CDmePuppet : IClientUnknown (+0), IClientRenderable (+4).
//   Not a DmElement. vftables 0xadb9b8 (+0, 14 slots) and 0xadb904 (+4, 44 slots).
//   size 0xe4 (operator new at the creator). ctor 0x243220, dtor 0x242490.
// The stock IClientUnknown has 11 slots (portal2 10: Slot10_pad below) and IClientRenderable 44
// (portal2 45: animation_logic/iclientrenderable_sfm.h drops GetClientModelRenderable), so the
// vftables emitted by the ctor / dtor TU (dmepuppet_dtor.cpp) have the stock shape.
// Field names are guesses unless noted; offsets are stock facts.
//==============================================================================
#ifndef SFM_ANIMATION_LOGIC_DMEPUPPET_H
#define SFM_ANIMATION_LOGIC_DMEPUPPET_H
#pragma once

#include "animation_logic/iclientrenderable_sfm.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "mathlib/vector.h"
#include "mathlib/mathlib.h"
#include "iclientunknown.h"
#include "basehandle.h"
#include "engine/ivmodelrender.h"
#include "engine/ivmodelinfo.h"
#include "datamodel/dmelement.h"
#include "datamodel/dmehandle.h"
#include "movieobjects/dmedag.h"
#include "movieobjects/dmecamera.h"
#include "tier0/vprof.h"
#include "tier1/timeutils.h"
#include "tier1/utlvector.h"
#include "tier1/utllinkedlist.h"
#include "animation_logic/animlogic_soft.h"
#include "animation_logic/dmepuppetcollide.h"

class CStudioHdr;
struct studiohdr_t;
class IMDLCache;
struct model_t;

// DECOMP: soft
// SFM's IVModelInfo(Client): one slot fewer than portal2 before IsUsingFBTexture.
class ISFMModelInfo
{
public:
	virtual void Slot0_00000000() = 0;
	virtual void Slot1_00000001() = 0;
	virtual int GetModelIndex( const char *pName ) const = 0;	// 2 (0x8)
	virtual void Slot3_00000003() = 0;
	virtual void Slot4_00000004() = 0;
	virtual void Slot5_00000005() = 0;
	virtual void Slot6_00000006() = 0;
	virtual void Slot7_00000007() = 0;
	virtual void Slot8_00000008() = 0;
	virtual int GetModelType( const model_t *model ) const = 0;			// 9 (0x24)
	virtual void Slot10_0000000a() = 0;
	virtual void Slot11_0000000b() = 0;
	virtual bool IsTranslucent( const model_t *model ) const = 0;			// 12 (0x30)
	virtual bool IsTranslucentTwoPass( const model_t *model ) const = 0;	// 13 (0x34)
	virtual void Slot14_0000000e() = 0;
	virtual RenderableTranslucencyType_t ComputeTranslucencyType( const model_t *model, int nSkin, int nBody ) = 0;	// 15 (0x3c)
	virtual void Slot16_00000010() = 0;
	virtual void Slot17_00000011() = 0;
	virtual void Slot18_00000012() = 0;
	virtual void Slot19_00000013() = 0;
	virtual void Slot20_00000014() = 0;
	virtual void Slot21_00000015() = 0;
	virtual void Slot22_00000016() = 0;
	virtual void Slot23_00000017() = 0;
	virtual void Slot24_00000018() = 0;
	virtual void Slot25_00000019() = 0;
	virtual void Slot26_0000001a() = 0;
	virtual void Slot27_0000001b() = 0;
	virtual void Slot28_0000001c() = 0;
	virtual void Slot29_0000001d() = 0;
	virtual void Slot30_0000001e() = 0;
	virtual void Slot31_0000001f() = 0;
	virtual void Slot32_00000020() = 0;
	virtual void Slot33_00000021() = 0;
	virtual void Slot34_00000022() = 0;
	virtual void Slot35_00000023() = 0;
	virtual void Slot36_00000024() = 0;
	virtual void Slot37_00000025() = 0;
	virtual void Slot38_00000026() = 0;
	virtual bool IsUsingFBTexture( const model_t *model, int nSkin, int nBody, void *pClientRenderable ) const = 0;	// 39 (0x9c)
	virtual const model_t *FindOrLoadModel( const char *name ) const = 0;	// 40 (0xa0)
	virtual MDLHandle_t GetCacheHandle( const model_t *model ) const = 0;	// 41 (0xa4)
};

// SFM's IMDLCache: LockStudioHdr/UnlockStudioHdr at slots 44/45 (portal2 46/47).
class ISFMMDLCache
{
public:
	virtual void Slot0_00000000() = 0;
	virtual void Slot1_00000001() = 0;
	virtual void Slot2_00000002() = 0;
	virtual void Slot3_00000003() = 0;
	virtual void Slot4_00000004() = 0;
	virtual void Slot5_00000005() = 0;
	virtual void Slot6_00000006() = 0;
	virtual void Slot7_00000007() = 0;
	virtual void Slot8_00000008() = 0;
	virtual void Slot9_00000009() = 0;
	virtual void Slot10_0000000a() = 0;
	virtual void Slot11_0000000b() = 0;
	virtual void Slot12_0000000c() = 0;
	virtual void Slot13_0000000d() = 0;
	virtual void Slot14_0000000e() = 0;
	virtual void Slot15_0000000f() = 0;
	virtual void Slot16_00000010() = 0;
	virtual void Slot17_00000011() = 0;
	virtual void Slot18_00000012() = 0;
	virtual void Slot19_00000013() = 0;
	virtual void Slot20_00000014() = 0;
	virtual void Slot21_00000015() = 0;
	virtual void Slot22_00000016() = 0;
	virtual void Slot23_00000017() = 0;
	virtual void Slot24_00000018() = 0;
	virtual void Slot25_00000019() = 0;
	virtual void Slot26_0000001a() = 0;
	virtual void Slot27_0000001b() = 0;
	virtual void Slot28_0000001c() = 0;
	virtual void Slot29_0000001d() = 0;
	virtual void Slot30_0000001e() = 0;
	virtual void Slot31_0000001f() = 0;
	virtual void Slot32_00000020() = 0;
	virtual void Slot33_00000021() = 0;
	virtual void Slot34_00000022() = 0;
	virtual void Slot35_00000023() = 0;
	virtual void Slot36_00000024() = 0;
	virtual void Slot37_00000025() = 0;
	virtual void Slot38_00000026() = 0;
	virtual void Slot39_00000027() = 0;
	virtual void Slot40_00000028() = 0;
	virtual void Slot41_00000029() = 0;
	virtual void Slot42_0000002a() = 0;
	virtual void Slot43_0000002b() = 0;
	virtual studiohdr_t *LockStudioHdr( MDLHandle_t handle ) = 0;	// 44 (0xb0)
	virtual void UnlockStudioHdr( MDLHandle_t handle ) = 0;		// 45 (0xb4)
};

extern ISFMMDLCache *g_pSFMMDLCache;		// stock 0x10f4c7fc
extern ISFMModelInfo *g_pSFMModelInfo;		// stock 0x10fd43a8
extern IVModelRender *g_pSFMModelRender;	// stock 0x10f32558
// 16-byte bone accessor allocated by the ctor (client CBoneAccessor layout)
struct SoftPuppetBoneAccessor
{
	// CBoneAccessor( matrix3x4_t *pBones ) of game/shared/bone_accessor.h: only the two pointers are set
	SoftPuppetBoneAccessor( matrix3x4_t *pBones ) : m_pAnimating( NULL ), m_pBones( pBones ) {}
	void *m_pAnimating;
	matrix3x4_t *m_pBones;
	int m_ReadableBones;
	int m_WritableBones;
	matrix3x4_t &GetBone( int iBone ) { return m_pBones[ iBone ]; }
};

// stock 0x1023ba60: MatrixAngles that also returns the uniform scale
void MatrixAnglesAndScale( const matrix3x4_t &mat, QAngle &angles, Vector &position, float &flScale );

// CDmePuppet +0xd0: per-key cached transform (0x38 bytes); found/added by 0x240ff0.
struct SoftPuppetCachedTransform_t
{
	int m_nKey;
	DmeTime_t m_time;
	matrix3x4_t m_mat;
};

// CDmePuppet +0xcc: heap CUtlLinkedList< SoftPuppetListItem_t, unsigned short > (0x60-byte items)
struct SoftPuppetListItem_t
{
	char m_data[ 0x60 ];
};
typedef CUtlLinkedList< SoftPuppetListItem_t, unsigned short > SoftPuppetList_t;

// stock 0x100d7c80 (ICF with vgui::ListPanel::FirstItem): a bone count read off the game model
// (not CDmeGameModel::NumBones, which is 0x105c2e10)
class SoftGameModelView
{
public:
	int Unk_d7c80() const;
};

// stock 0x1007fdf0 (soft fact from another lane)
float MatrixUniformScale( const matrix3x4_t &mat );
// stock 0x1008bac0 (soft fact from another lane)
void MatrixInvertWithScale( const matrix3x4_t &in, matrix3x4_t &out );

// bone-cache counter bumped by DrawModel (stock 0x10f2e738)
extern unsigned long g_iModelBoneCounter;
// DECOMP: endsoft


class ConVar;
extern ConVar sfm_userootbonefororigin;		// stock 0x10f31758 ('sfm_userootbonefororigin')
extern ConVar sfm_drawpuppetblobbyshadows;	// stock 0x10f319c0 ('sfm_drawpuppetblobbyshadows')
extern ConVar sfm_norescale;				// stock 0x10f317b0 ('sfm_norescale', "0": flex controller rescaling off)

void DefaultRenderBoundsWorldspace( IClientRenderable *pRenderable, Vector &absMins, Vector &absMaxs );	// stock 0x1023b3e0

class CDmePuppet : public IClientUnknown, public IClientRenderable
{
public:
	CDmePuppet( CDmeDag *pDag, CDmeCamera *pCamera, bool bFlag4 );		// 0x243220
	virtual ~CDmePuppet();												// 0x242490 (??_G 0x2434c0)

	// IHandleEntity / IClientUnknown
	virtual void SetRefEHandle( const CBaseHandle &handle );			// 0x23b6e0
	virtual const CBaseHandle &GetRefEHandle() const;					// 0x23b6f0
	virtual IClientRenderable *GetClientRenderable();					// 0x242670
	virtual bool SetupBones( matrix3x4a_t *pBoneToWorldOut, int nMaxBones, int boneMask, float currentTime );	// 0x23ce60

	// IClientRenderable
	virtual IClientUnknown *GetIClientUnknown();						// 0x242660
	virtual const Vector &GetRenderOrigin( void );						// 0x23b6c0
	virtual bool ShouldDraw( void );									// 0x23cf20
	virtual const QAngle &GetRenderAngles( void );						// 0x23b6d0
	virtual int GetRenderFlags( void );									// 0x23b7c0
	virtual ClientShadowHandle_t GetShadowHandle() const;				// 0x2426b0
	virtual const model_t *GetModel() const;
	virtual int GetBody();
	virtual int GetSkin();
	virtual void GetColorModulation( float *color );					// 0x23e4c0
	virtual void GetRenderBounds( Vector &mins, Vector &maxs );			// 0x240520
	virtual void GetRenderBoundsWorldspace( Vector &mins, Vector &maxs );	// 0x2426f0
	virtual bool ShouldReceiveProjectedTextures( int flags );			// 0x2426a0
	virtual bool IsShadowDirty();										// 0x2426c0
	virtual void MarkShadowDirty( bool bDirty );						// 0x2426d0
	virtual ShadowType_t ShadowCastType();								// 0x242720
	virtual void CreateModelInstance();									// 0x23b780
	virtual ModelInstanceHandle_t GetModelInstance();					// 0x23b7b0
	virtual const matrix3x4_t &RenderableToWorldTransform();			// 0x23bc80
	virtual int LookupAttachment( const char *pAttachmentName );		// 0x23c380
	virtual bool GetAttachment( int number, matrix3x4_t &matrix );		// 0x23c3d0 (slot 34)
	virtual bool GetAttachment( int number, Vector &origin, QAngle &angles );	// 0x23d220 (slot 35)

	// The remaining IClientUnknown / IClientRenderable slots (stock bodies are ICF'd stubs; names are
	// soft through the default vtslots=soft of the harness).
	virtual ICollideable *GetCollideable();
	virtual IClientNetworkable *GetClientNetworkable();
	virtual IClientEntity *GetIClientEntity();
	virtual C_BaseEntity *GetBaseEntity();
	virtual IClientThinkable *GetClientThinkable();
	virtual IClientAlphaProperty *GetClientAlphaProperty();
	virtual ClientRenderHandle_t &RenderHandle();
	virtual int DrawModel( int flags, const RenderableInstance_t &instance );	// 0x2436b0
	virtual bool LODTest();
	virtual void SetupWeights( const matrix3x4_t *pBoneToWorld, int nFlexWeightCount, float *pFlexWeights, float *pFlexDelayedWeights );	// 0x240630
	virtual void DoAnimationEvents( void );
	virtual IPVSNotify *GetPVSNotifyInterface();
	virtual void GetShadowRenderBounds( Vector &mins, Vector &maxs, ShadowType_t shadowType );	// 0x22ecc0
	virtual bool GetShadowCastDistance( float *pDist, ShadowType_t shadowType ) const;
	virtual bool GetShadowCastDirection( Vector *pDirection, ShadowType_t shadowType ) const;
	virtual IClientRenderable *GetShadowParent();
	virtual IClientRenderable *FirstShadowChild();
	virtual IClientRenderable *NextShadowPeer();
	virtual void *Slot29_Soft();
	virtual float *GetRenderClipPlane( void );
	virtual void OnThreadedDrawSetup();
	virtual bool UsesFlexDelayedWeights();
	virtual void RecordToolMessage();
	virtual bool ShouldDrawForSplitScreenUser( int nSlot );
	virtual uint8 OverrideAlphaModulation( uint8 nAlpha );
	virtual uint8 OverrideShadowAlphaModulation( uint8 nAlpha );

	// DECOMP: soft
	// New IClientUnknown-side virtuals. The stock IClientUnknown has one slot more than
	// portal2's, so a pad slot keeps 11..13 at their stock positions.
	virtual void Slot10_pad00000a();
	virtual int Slot11_23ff20();					// slot 11
	virtual bool Slot12_241820( int nMaxBones, int boneMask, DmeTime_t time );	// slot 12
	virtual bool Slot13_5c8c90();					// slot 13

	void LockStudioHdr();						// 0x23b810 ('CDmePuppet::LockStudioHdr')
	void UnlockStudioHdr();						// 0x23b900 ('CDmePuppet::UnlockStudioHdr')
	CStudioHdr *GetStudioHdr();					// 0x23bf80
	void SetFlag5( bool bFlag );				// 0x23b9a0 (bit 5 of +0x80)
	bool IsVisible();							// 0x23f6a0
	void GetRelativeTransform( matrix3x4_t &mat );	// 0x23b640 (guess)
	void ComputeRenderBounds( Vector &mins, Vector &maxs );	// 0x23f310 (guess)
	void OnNewModel( const model_t *pModel );	// 0x241f50 ('CDmePuppet::OnNewModel')
	void UpdateModel();							// 0x242760 ('CDmePuppet::UpdateModel')
	void UpdateTransform();						// 0x2402c0 (guess)
	void MarkDirty();							// 0x2405b0 ('CDmePuppet::MarkDirty')
	const char *GetBoneName( int iBone );		// 0x23c630
	void AttachToEngine( bool bAttach );		// 0x2410e0 ('CDmePuppet::AttachToEngine')
	SoftPuppetCachedTransform_t *FindCachedTransform( int nKey );
	SoftPuppetCachedTransform_t *FindOrAddCachedTransform( int nKey );	// 0x240ff0
	void CreateShadow();						// 0x23bdc0 ('CDmePuppet::CreateShadow')
	void DestroyShadow();						// 0x23b700 (guess)
	// stock 0x1023b740: writable bone matrix from the bone accessor at +0x18
	matrix3x4_t &GetBoneForWrite( int iBone );
	void GetEyePosition( Vector &vecEye );		// 0x23bea0 (guess: 'eyes' attachment, +32 forward)
	void UpdateSkinBody();						// 0x23bfb0 (guess)
	void SetupCachedMateralState();				// 0x240950 ('CDmePuppet::SetupCachedMateralState', sic)
	float GetEyeScale();						// 0x23c2c0 (guess)
	void TransformBoundsToRootBone( Vector &mins, Vector &maxs );	// 0x23bcd0 (guess)
	bool GetAttachmentFromBones( int number, const matrix3x4_t *pBoneToWorld, matrix3x4_t &matrix );	// 0x23c520 (guess)
	void DrawSprite( const color32 &color, float flSize, const char *pMaterialName, const Vector &vecOrigin );	// 0x23d170 (guess)
	void DrawBoneAxes();						// 0x23d020 (guess)
	void DrawPortalGunSprites();				// 0x2400c0 (guess)
	void Unk_242430();							// 0x242430: frees +0xcc, clears +0xd0
	void Unk_23f740( const matrix3x4_t *pBoneToWorld );	// 0x23f740 (2010 B, called at the end of SetupWeights)
	int Unk_23cce0( const char *pFlexControllerName );	// 0x23cce0 (OnNewModel: "eyes_updown" -> +0xc0, "eyes_rightleft" -> +0xc4)
	// DECOMP: endsoft

	// +0x08
	CBaseHandle m_RefEHandle;
	int m_iMostRecentModelBoneCounter;	// +0x0c (-1)
	int m_unk10;					// +0x10
	int m_unk14;					// +0x14
	SoftPuppetBoneAccessor *m_pBoneAccessor;	// +0x18 (malloc 0x10)
	float *m_pFlexDelayedWeights;	// +0x1c (malloc'd numflexdesc floats; the dtor frees it; SetupWeights decays into it)
	unsigned short m_unk20;			// +0x20 (0xffff)
	unsigned short m_pad22;
	int m_unk24;					// +0x24
	CDmeHandle< CDmeCamera > m_hCamera;	// +0x28
	CDmeHandle< CDmeDag > m_hDag;	// +0x2c
	const char *m_pModelName;		// +0x30
	const model_t *m_pModel;		// +0x34
	Vector m_vecOrigin;				// +0x38
	QAngle m_angRender;				// +0x44
	Vector m_vecOrigin2;			// +0x50
	QAngle m_angRender2;			// +0x5c
	ModelInstanceHandle_t m_hModelInstance;	// +0x68
	ClientRenderHandle_t m_hRenderHandle;	// +0x6a (guess: the RenderHandle() slot returns a member ref)
	int m_nSequence;				// +0x6c (-1; CDmeGameModel sequence)
	CStudioHdr *m_pStudioHdr;		// +0x70
	CDmePuppetCollide *m_pCollide;	// +0x74 (new'd by the ctor)
	int m_nSkin;					// +0x78
	int m_nBody;					// +0x7c
	bool m_bShadowDirty : 1;		// +0x80 bit 0
	bool m_bFlag1 : 1;
	bool m_bFlag2 : 1;
	bool m_bIsViewModel : 1;		// bit 3 ('isViewModel')
	bool m_bFlag4 : 1;
	bool m_bFlag5 : 1;
	unsigned char m_pad81;
	ClientShadowHandle_t m_hShadow;	// +0x82
	CUtlVector< matrix3x4a_t, CUtlMemoryAligned< matrix3x4a_t, 16 > > m_BoneToWorld;	// +0x84 (puppet_vectors.cpp InsertMultipleBefore 0x23de50; the dtor frees it aligned)
	// +0x98 / +0xac: two more CUtlVectors (element types unknown; the ctor zero-fills them)
	CUtlVector< DmElementHandle_t > m_CachedMaterials;	// +0x98 (shallow copies of the game model's "materials", SetupCachedMateralState 0x240950)
	CUtlVector< float > m_FlexWeights;	// +0xac (game model flex controller weights, copied by SetupWeights)
	int m_unkc0;					// +0xc0 (-1)
	int m_unkc4;					// +0xc4 (-1)
	CMaterialReference m_DebugWireframe;	// +0xc8 ("debug/debugwireframe", "editor")
	SoftPuppetList_t *m_pList;		// +0xcc
	CUtlVector< SoftPuppetCachedTransform_t > m_CachedTransforms;	// +0xd0
};

#endif // SFM_ANIMATION_LOGIC_DMEPUPPET_H
