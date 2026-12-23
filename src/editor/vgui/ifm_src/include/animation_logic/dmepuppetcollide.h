//====== SFM CDmePuppetCollide (reconstructed) ======
//
// The ICollideable of a CDmePuppet (RTTI vftable ??_7CDmePuppetCollide@@6B@ 0xadbd74, 18 slots).
// Size 0x24, malloc'd by the CDmePuppet ctor (+0x74). ctor 0x2444c0, dtor 0x244500 (non-virtual).
//==============================================================================
#ifndef SFM_ANIMATION_LOGIC_DMEPUPPETCOLLIDE_H
#define SFM_ANIMATION_LOGIC_DMEPUPPETCOLLIDE_H
#pragma once

#include "animation_logic/icollideable_sfm.h"
#include "engine/ienginetrace.h"
#include "ispatialpartition.h"

class CDmePuppet;
class CStudioHdr;
class IPhysicsSurfaceProps;
struct model_t;

class CDmePuppetCollide : public ICollideable
{
public:
	CDmePuppetCollide( CDmePuppet *pPuppet );		// 0x2444c0
	~CDmePuppetCollide();							// 0x244500

	// ICollideable
	virtual IHandleEntity *GetEntityHandle();								// slot 0 (returns m_pPuppet)
	virtual const Vector &OBBMins() const;									// 0x2441f0
	virtual const Vector &OBBMaxs() const;									// 0x244230
	virtual void WorldSpaceTriggerBounds( Vector *pVecWorldMins, Vector *pVecWorldMaxs ) const;	// 0x244450
	virtual bool TestCollision( const Ray_t &ray, unsigned int fContentsMask, trace_t &tr );	// 0x244270
	virtual bool TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t &tr );	// 0x2442b0
	virtual int GetCollisionModelIndex();									// (returns m_nModelIndex)
	virtual const model_t *GetCollisionModel();								// 0x2443e0
	virtual const Vector &GetCollisionOrigin() const;						// 0x2443f0
	virtual const QAngle &GetCollisionAngles() const;						// (vec3_angle)
	virtual const matrix3x4_t &CollisionToWorldTransform() const;			// 0x244400
	virtual SolidType_t GetSolid() const;									// (m_nSolidType)
	virtual int GetSolidFlags() const;										// (m_nSolidFlags)
	virtual IClientUnknown *GetIClientUnknown();							// (m_pPuppet)
	virtual int GetCollisionGroup() const;									// (0)
	virtual void WorldSpaceSurroundingBounds( Vector *pVecMins, Vector *pVecMaxs );	// (ICF with WorldSpaceTriggerBounds)
	virtual bool ShouldTouchTrigger( int triggerSolidFlags ) const;			// (false)
	virtual const matrix3x4_t *GetRootParentToWorldTransform() const;		// (NULL)

	// DECOMP: soft
	void Unk_244540( bool bAttach );	// 0x244540: create / destroy the spatial partition handle (CDmePuppet::AttachToEngine)
	void Unk_2445e0( const char *pModelName, const model_t *pModel, CStudioHdr *pStudioHdr );	// 0x2445e0: new model (CDmePuppet::OnNewModel)
	// DECOMP: endsoft

	CDmePuppet *m_pPuppet;					// +0x04
	SpatialPartitionHandle_t m_hPartition;	// +0x08 (PARTITION_INVALID_HANDLE)
	int m_nModelIndex;						// +0x0c (-1)
	int m_bHasHitboxes;						// +0x10 (0/1; guess)
	int m_nSolidFlags;						// +0x14
	int m_nSolidType;						// +0x18 (SolidType_t)
	int m_nHitboxSet;						// +0x1c (TestHitboxes)
	bool m_bAttached;						// +0x20
};

// DECOMP: soft
extern bool g_bSoftPuppetPartitionDirty;	// stock 0x10e8e65c: set when a partition handle is created
extern IPhysicsSurfaceProps *g_pSoftPuppetPhysProps;	// stock 0x10f32560 (TraceToStudio)
// DECOMP: endsoft

#endif // SFM_ANIMATION_LOGIC_DMEPUPPETCOLLIDE_H
