//===== Copyright © 1996-2006, Valve Corporation, All rights reserved. ======//
//
// Purpose: particle system definitions
//
//===========================================================================//

#include "cbase.h"
#include "particles/particles.h"
#include "toolutils/enginetools_int.h"
#include "toolframework/ienginetool.h"
#include "datacache/imdlcache.h"
#include "tier3/tier3.h"
#include "engine/ienginetrace.h"
#include "engine/ivmodelinfo.h"
#include "movieobjects/dmegamemodel.h"
#include "cmodel.h"
#include "studio.h"
#include "sfm_utils.h"
#include "raytrace.h"
#include "tier3/mdlutils.h"	// SFM: lane copy (CMDL without m_Padding)
#include "istudiorender.h"
#include "materialsystem/imaterialsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"



extern IVModelInfoClient *modelinfoclient;



//-----------------------------------------------------------------------------
// Interface to allow the particle system to call back into the game code
//-----------------------------------------------------------------------------
class CDmeParticleSystemQuery : public CBaseAppSystem< IParticleSystemQuery >
{
public:
    bool GetRandomPointsOnControllingObjectHitBoxSurface(CParticleCollection *particles, int cp, int count,
            float scale, Vector *out, Vector *normals, Vector *relative, int *indices, const char *set) override {
        Vector origin = particles->ControlPoint(cp).m_Position;
        bool valid = GetRandomPointsOnControllingObjectHitBoxSurface(particles,cp,count,scale,out,relative,indices,origin.z,set);
        if (normals) for (int i=0;i<count;++i) {
            normals[i]=out[i]-origin;
            if (!VectorNormalize(normals[i])) normals[i].Init(0,0,1);
        }
        return valid;
    }
    void DrawModel(void *model, const matrix3x4_t &world, CParticleCollection *particles, int n, int body, int sub,
            int skin, int sequence, float rate, float r, float g, float b, float a) override {
        const float age=particles->m_flCurTime - *particles->GetFloatAttributePtr(PARTICLE_ATTRIBUTE_CREATION_TIME,n);
        DrawModel(model,world,particles,n,body,sub,skin,sequence,rate,age,r,g,b,a);
    }

	// Inherited from IParticleSystemQuery
	// SFM (VT8_sdk): no LevelShutdown; the SFM IParticleSystemQuery has none, and the stock vftable 0x10aebb8c ends
	// after slot 49 (UnknownQuery49), so the override would have been a new 51st slot.

	virtual bool IsEditor( ) { return false; }

	virtual void GetLightingAtPoint( const Vector& vecOrigin, Color &cTint );
	virtual void TraceLine( const Vector& vecAbsStart,
							const Vector& vecAbsEnd, unsigned int mask, 
							const IHandleEntity *ignore,
							int collisionGroup, CBaseTrace *ptr, bool bUnknownTraceFlag );	// SFM: 7th argument (sfm_headers IParticleSystemQuery)

	// SFM: no IsPointInSolid

	virtual bool MovePointInsideControllingObject( CParticleCollection *pParticles,
												   void *pObject,
												   Vector *pPnt );
	virtual void GetRandomPointsOnControllingObjectHitBox( CParticleCollection *pParticles,
															int nControlPointNumber, 
															int nNumPtsOut,
															float flBBoxScale,
															int nNumTrysToGetAPointInsideTheModel,
															Vector *pPntsOut,
															Vector vecDirectionalBias,
															Vector *pHitBoxRelativeCoordOut,
															int *pHitBoxIndexOut,
															int nDesiredHitbox, 
															const char *pszHitboxSetName );

	virtual void GetClosestControllingObjectHitBox( CParticleCollection *pParticles,
													int nControlPointNumber, 
													int nNumPtsIn,
													float flBBoxScale,
													Vector *pPntsIn,
													Vector *pHitBoxRelativeCoordOut,
													int *pHitBoxIndexOut,
													int nDesiredHitbox, 
													const char *pszHitboxSetName );

	// SFM: new interface slot (stock vftable 0x10aebb8c slot 17, 0x2d3fc0, ret 0x24). Parameter types follow the
	// stock body (lane copy particles/particles.h).
	virtual bool GetRandomPointsOnControllingObjectHitBoxSurface( CParticleCollection *pParticles,
															int nControlPointNumber, 
															int nNumPtsOut,
															float flBBoxScale,
															Vector *pPntsOut,
															Vector *pHitBoxRelativeCoordOut,
															int *pHitBoxIndexOut,
															float flZ,
															const char *pszHitboxSetName );

	virtual int GetRayTraceEnvironmentFromName( const char *pszRtEnvName );

	virtual int GetCollisionGroupFromName( const char *pszCollisionGroupName );

	virtual int GetControllingObjectHitBoxInfo( CParticleCollection *pParticles,
												int nControlPointNumber,
												int nBufSize, // # of output slots available
												ModelHitBoxInfo_t *pHitBoxOutputBuffer, 
												const char *pszHitboxSetName );

	virtual	void GetControllingObjectOBBox( CParticleCollection *pParticles,
												int nControlPointNumber, Vector &vecMin, 
												Vector &vecMax );	// SFM: by reference

	virtual void TraceAgainstRayTraceEnv( int envnumber, const FourRays &rays, fltx4 TMin, fltx4 TMax,
										  RayTracingResult *rslt_out, int32 skip_id ) const;

	virtual Vector GetLocalPlayerPos();
	virtual Vector GetCurrentViewOrigin();

	virtual int GetActivityCount();
	virtual const char *GetActivityNameFromIndex( int nActivityIndex );
	virtual int GetActivityNumber( void *pModel, const char *m_pszActivityName );

	virtual float GetPixelVisibility( int *pQueryHandle, const Vector &vecOrigin, float flScale );
	void SetBaseParticleSystemQuery( IParticleSystemQuery *pQuery )
	{
		m_pBaseQuery = pQuery;
	}

	virtual void PreSimulate( ) { }

	virtual void PostSimulate( ) { }

	virtual void DebugDrawLine(const Vector& origin, const Vector& dest, int r, int g, int b,bool noDepthTest, float duration);

	virtual void *GetModel( char const *pMdlName );	// SFM: stock vftable 0x10aebb8c slot 36 is 0x2d38d0

	// SFM: implemented (stock vftable 0x10aebb8c slot 39 is 0x2d48d0), with an extra flTime argument (particles.h)
	virtual void DrawModel( void *pModel, const matrix3x4_t &DrawMatrix, CParticleCollection *pParticles, int nParticleNumber, int nBodyPart, int nSubModel, 
							int nSkin, int nAnimationSequence, float flAnimationRate, float flTime, float r, float g, float b, float a);

	virtual void UpdateProjectedTexture( const int nParticleID, IMaterial *pMaterial, Vector &vOrigin, float flRadius, float flRotation, float r, float g, float b, float a, void *&pUserVar ) { }
	IParticleSystemQuery *m_pBaseQuery;
};


static CDmeParticleSystemQuery s_DmeParticleSystemQuery;
IParticleSystemQuery *g_pDmeParticleSystemQuery = &s_DmeParticleSystemQuery;

void SetDmeBaseParticleSystemQuery( IParticleSystemQuery *pBaseQuery )
{
	s_DmeParticleSystemQuery.SetBaseParticleSystemQuery( pBaseQuery );
}


//-----------------------------------------------------------------------------
// Inherited from IParticleSystemQuery
//-----------------------------------------------------------------------------
void CDmeParticleSystemQuery::GetLightingAtPoint( const Vector& vecOrigin, Color &cTint )
{
	Assert( m_pBaseQuery );
	if ( !m_pBaseQuery )
		return;
	m_pBaseQuery->GetLightingAtPoint( vecOrigin, cTint );
}

// FIXME: Remove when we merge from staging
bool g_bRaycastingParticles = false;
void CDmeParticleSystemQuery::TraceLine( const Vector& vecAbsStart,
									  const Vector& vecAbsEnd, unsigned int mask, 
									  const IHandleEntity *ignore,
									  int collisionGroup, CBaseTrace *ptr, bool bUnknownTraceFlag )
{
	Assert( m_pBaseQuery );
	if ( !m_pBaseQuery || !g_bRaycastingParticles )
	{
		ptr->startpos = vecAbsStart;
		ptr->endpos = vecAbsEnd;
		ptr->fraction = 1.0f;
		ptr->allsolid = ptr->startsolid = false;
		return;
	}

	Assert( ignore == NULL );
	m_pBaseQuery->TraceLine( vecAbsStart, vecAbsEnd, mask, NULL, collisionGroup, ptr, bUnknownTraceFlag );	// SFM: forwards the 7th argument (0x2d3490 +0x1b)
}


#if 0	// SFM: IsPointInSolid is not in the stock IParticleSystemQuery
bool CDmeParticleSystemQuery::IsPointInSolid( const Vector& vecPos, const int nContentsMask )
{
	Assert( m_pBaseQuery );
	if ( !m_pBaseQuery || !g_bRaycastingParticles )
	{
		return false;
	}

	return m_pBaseQuery->IsPointInSolid( vecPos, nContentsMask );
}
#endif


mstudiohitboxset_t *GetHitboxSet( CDmeGameModel *pGameModel )
{
	const model_t *model = modelinfoclient->FindOrLoadModel( pGameModel->GetModelName() );
	if ( !model )
		return NULL;

	studiohdr_t *pStudioHdr = modelinfoclient->GetStudiomodel( model );
	if ( !pStudioHdr )
		return NULL;

	CStudioHdr hdr( pStudioHdr, g_pMDLCache );

	if ( hdr.numhitboxsets() < 1 )
		return NULL;

	// TODO - use actual hitbox!
	mstudiohitboxset_t *set = hdr.pHitboxSet( 0 ); // pGameModel->GetHitboxSet() );

	// The callers have MAXSTUDIOBONES bone matrices
	for ( int i = 0; i < set->numhitboxes; ++i )
	{
		int nBone = set->pHitbox( i )->bone;
		if ( nBone < 0 || nBone >= MAXSTUDIOBONES )
			return NULL;
	}
	return set;
}





bool CacheBoneToWorldMatrices( CDmeGameModel *pGameModel, matrix3x4_t boneToWorldMatrices[MAXSTUDIOBONES] )
{
	matrix3x4_t modelToWorld;
	pGameModel->GetLocalMatrix( modelToWorld ); // this fails to take into account grouping dag nodes about the pGameModel

	int nBones = MIN( (int)pGameModel->NumBones(), MAXSTUDIOBONES );
	int i = 0;
	for ( ; i < nBones; ++i )
	{
		CDmeTransform *pBone = pGameModel->GetBone( i );
		if ( !pBone )
			break;

		matrix3x4_t boneMatrix;
		pBone->GetTransform( boneMatrix );

		CDmeDag *dag = pBone->GetDag();
        CDmeDag *parentDag = dag ? dag->GetParent() : nullptr;
        CDmeTransform *pParent = parentDag ? parentDag->GetTransform() : nullptr;
		int iParent = 0;
		if ( pParent )
		{
			for ( ; iParent < i; ++iParent )
			{
				if ( pParent == pGameModel->GetBone( iParent ) )
					break;
			}
		}
		bool bFound = iParent < i;
		matrix3x4_t &parentMatrix = bFound ? boneToWorldMatrices[ iParent ] : modelToWorld;
		ConcatTransforms( parentMatrix, boneMatrix, boneToWorldMatrices[ i ] );
	}

	// Hitboxes can be on bones that the game model doesn't have, those get the transform of the model
	bool bAllBones = ( i == nBones );
	for ( ; i < MAXSTUDIOBONES; ++i )
	{
		MatrixCopy( modelToWorld, boneToWorldMatrices[ i ] );
	}
	return bAllBones;
}

bool CDmeParticleSystemQuery::MovePointInsideControllingObject( CParticleCollection *pParticles,
																void *pObject, Vector *pPnt )
{
	if ( !pObject )
		return true; // accept the input point unmodified

	CDmeGameModel *pGameModel = reinterpret_cast< CDmeGameModel* > ( pObject );
	if ( !pGameModel )
		return true;

	Warning( "CDmeParticleSystemQuery::MovePointInsideControllingObject: only moving point into hitbox set\n" );

	mstudiohitboxset_t *set = GetHitboxSet( pGameModel );
	if ( !set )
		return true;

	if ( set->numhitboxes == 0 )
		return true;

	matrix3x4_t boneToWorldMatrices[ MAXSTUDIOBONES ];
	CacheBoneToWorldMatrices( pGameModel, boneToWorldMatrices );

	float flMinDistSqr = FLT_MAX;
	Vector vecBestPnt( vec3_origin );

	for ( int i=0 ; i < set->numhitboxes; i++ )
	{
		mstudiobbox_t *pBox = set->pHitbox( i );

		matrix3x4_t invhitboxmatrix;
		MatrixInvert( boneToWorldMatrices[ pBox->bone ], invhitboxmatrix );

		Vector localPnt;
		VectorTransform( *pPnt, invhitboxmatrix, localPnt );

		float flDistSqr;
		Vector clampedPnt;
		CalcSqrDistAndClosestPointOnAABB( pBox->bbmin, pBox->bbmax, localPnt, clampedPnt, flDistSqr );
		if ( flDistSqr < flMinDistSqr )
		{
			flMinDistSqr = flDistSqr;
			VectorTransform( clampedPnt, boneToWorldMatrices[ pBox->bone ], vecBestPnt );
		}
	}

	*pPnt = vecBestPnt;
	return flMinDistSqr <= 0.0f;
}

void CDmeParticleSystemQuery::GetRandomPointsOnControllingObjectHitBox( CParticleCollection *pParticles,
																	int nControlPointNumber, 
																	int nNumPtsOut,
																	float flBBoxScale,
																	int nNumTrysToGetAPointInsideTheModel,
																	Vector *pPntsOut,
																	Vector vecDirectionalBias,
																	Vector *pHitBoxRelativeCoordOut,
																	int *pHitBoxIndexOut,
																	int nDesiredHitbox, 
																	const char *pszHitboxSetName )
{
	AssertOnce( nNumTrysToGetAPointInsideTheModel == 0 ); // not implemented
	if ( nNumTrysToGetAPointInsideTheModel )
	{
		static bool s_bOnce = true;
		if ( s_bOnce )
		{
			s_bOnce = false;
			Warning( "particles trying to trace onto surface of model in sfm, which isn't implemented. (tracing onto hitboxes is, though)\n" );
		}
	}

	CDmeGameModel *pGameModel = reinterpret_cast< CDmeGameModel* >( pParticles->ControlPoint( nControlPointNumber ).m_pObject );
	if ( pGameModel )
	{
		float flRandMax = flBBoxScale;
		float flRandMin = 1.0 - flBBoxScale;
		Vector vecBasePos;
		pParticles->GetControlPointAtTime( nControlPointNumber, pParticles->m_flCurTime, &vecBasePos );

		mstudiohitboxset_t *set = GetHitboxSet( pGameModel );
		if ( set && set->numhitboxes > 0 )
		{
			matrix3x4_t boneToWorldMatrices[ MAXSTUDIOBONES ];
			CacheBoneToWorldMatrices( pGameModel, boneToWorldMatrices );

			int nHitboxMin = 0;
			int nHitboxMax = set->numhitboxes - 1;
			if ( nDesiredHitbox >= 0 )
			{
				nHitboxMin = MIN( set->numhitboxes - 1, nDesiredHitbox );
				nHitboxMax = MIN( set->numhitboxes - 1, nDesiredHitbox );
			}

			for ( int i = 0 ; i < nNumPtsOut; i++)
			{
				int nHitbox = pParticles->RandomInt( nHitboxMin, nHitboxMax );
				mstudiobbox_t *pBox = set->pHitbox( nHitbox );

				float u = pParticles->RandomFloat( flRandMin, flRandMax );
				float v = pParticles->RandomFloat( flRandMin, flRandMax );
				float w = pParticles->RandomFloat( flRandMin, flRandMax );

				Vector vecLocalPosition;
				vecLocalPosition.x = Lerp( u, pBox->bbmin.x, pBox->bbmax.x );
				vecLocalPosition.y = Lerp( v, pBox->bbmin.y, pBox->bbmax.y );
				vecLocalPosition.z = Lerp( w, pBox->bbmin.z, pBox->bbmax.z );

				Vector vecWorldPosition;
				VectorTransform( vecLocalPosition, boneToWorldMatrices[ pBox->bone ], vecWorldPosition );

				*( pPntsOut++ ) = vecWorldPosition;
				if ( pHitBoxRelativeCoordOut )
					( pHitBoxRelativeCoordOut++ )->Init( u, v, w );
				if ( pHitBoxIndexOut )
					*( pHitBoxIndexOut++ ) = nHitbox;
			}
			return;
		}
	}

	// don't have a model or am in editor or something - fill return with control point
	for ( int i=0; i < nNumPtsOut; i++ )
	{
		pPntsOut[i] = pParticles->ControlPoint( nControlPointNumber ).m_Position; // fallback if anything goes wrong

		if ( pHitBoxIndexOut )
			pHitBoxIndexOut[i] = 0;
		
		if ( pHitBoxRelativeCoordOut )
			pHitBoxRelativeCoordOut[i].Init();
	}
}



// SFM: stock 0x2d3fc0 (slot 17; see the declaration). Same setup as GetRandomPointsOnControllingObjectHitBox, but only
// hitboxes that straddle flZ are candidates, and the index written out is the index into that candidate list.
bool CDmeParticleSystemQuery::GetRandomPointsOnControllingObjectHitBoxSurface( CParticleCollection *pParticles,
																	int nControlPointNumber, 
																	int nNumPtsOut,
																	float flBBoxScale,
																	Vector *pPntsOut,
																	Vector *pHitBoxRelativeCoordOut,
																	int *pHitBoxIndexOut,
																	float flZ,
																	const char *pszHitboxSetName )
{
	CDmeGameModel *pGameModel = reinterpret_cast< CDmeGameModel* >( pParticles->ControlPoint( nControlPointNumber ).m_pObject );
	if ( pGameModel )
	{
		float flRandMin = 1.0f - flBBoxScale;
		float flRandMax = flBBoxScale;
		Vector vecBasePos;
		pParticles->GetControlPointAtTime( nControlPointNumber, pParticles->m_flCurTime, &vecBasePos );

		mstudiohitboxset_t *set = GetHitboxSet( pGameModel );
		if ( set && set->numhitboxes > 0 )
		{
			matrix3x4_t boneToWorldMatrices[ MAXSTUDIOBONES ];
			CacheBoneToWorldMatrices( pGameModel, boneToWorldMatrices );

			CUtlVector< int > hitboxes;
			for ( int i = 0; i < set->numhitboxes; ++i )
			{
				mstudiobbox_t *pBox = set->pHitbox( i );
				Vector vecMin, vecMax;
				VectorTransform( pBox->bbmin, boneToWorldMatrices[ pBox->bone ], vecMin );
				VectorTransform( pBox->bbmax, boneToWorldMatrices[ pBox->bone ], vecMax );
				if ( ( vecMin.z <= flZ && flZ <= vecMax.z ) || ( vecMax.z <= flZ && flZ <= vecMin.z ) )
				{
					hitboxes.AddToTail( i );
				}
			}

			if ( hitboxes.Count() > 0 )
			{
				for ( int i = 0 ; i < nNumPtsOut; i++)
				{
					int nIndex = pParticles->RandomInt( 0, hitboxes.Count() - 1 );
					mstudiobbox_t *pBox = set->pHitbox( hitboxes[ nIndex ] );

					float u = pParticles->RandomFloat( flRandMin, flRandMax );
					float v = pParticles->RandomFloat( flRandMin, flRandMax );
					float w = pParticles->RandomFloat( flRandMin, flRandMax );

					Vector vecLocalPosition;
					vecLocalPosition.x = Lerp( u, pBox->bbmin.x, pBox->bbmax.x );
					vecLocalPosition.y = Lerp( v, pBox->bbmin.y, pBox->bbmax.y );
					vecLocalPosition.z = Lerp( w, pBox->bbmin.z, pBox->bbmax.z );

					Vector vecWorldPosition;
					VectorTransform( vecLocalPosition, boneToWorldMatrices[ pBox->bone ], vecWorldPosition );

					*( pPntsOut++ ) = vecWorldPosition;
					if ( pHitBoxRelativeCoordOut )
						( pHitBoxRelativeCoordOut++ )->Init( u, v, w );
					if ( pHitBoxIndexOut )
						*( pHitBoxIndexOut++ ) = nIndex;
				}
				return true;
			}
		}
	}

	// don't have a model or am in editor or something - fill return with control point
	for ( int i=0; i < nNumPtsOut; i++ )
	{
		pPntsOut[i] = pParticles->ControlPoint( nControlPointNumber ).m_Position; // fallback if anything goes wrong

		if ( pHitBoxIndexOut )
			pHitBoxIndexOut[i] = 0;
		
		if ( pHitBoxRelativeCoordOut )
			pHitBoxRelativeCoordOut[i].Init();
	}
	return false;
}


void CDmeParticleSystemQuery::GetClosestControllingObjectHitBox( CParticleCollection *pParticles,
																			   int nControlPointNumber, 
																			   int nNumPtsIn,
																			   float flBBoxScale,
																			   Vector *pPntsIn,
																			   Vector *pHitBoxRelativeCoordOut,
																			   int *pHitBoxIndexOut,
																			   int nDesiredHitbox, 
																			   const char *pszHitboxSetName )
{
	for ( int i=0; i < nNumPtsIn; i++ )
	{
		if ( pHitBoxIndexOut )
			pHitBoxIndexOut[i] = 0;

		if ( pHitBoxRelativeCoordOut )
			pHitBoxRelativeCoordOut[i].Init();
	}
}

int CDmeParticleSystemQuery::GetControllingObjectHitBoxInfo( CParticleCollection *pParticles,
															int nControlPointNumber,
															int nBufSize, // # of output slots available
															ModelHitBoxInfo_t *pHitBoxOutputBuffer, 
															const char *pszHitboxSetName )
{
	CDmeGameModel *pGameModel = reinterpret_cast< CDmeGameModel* > ( pParticles->ControlPoint( nControlPointNumber ).m_pObject );
	if ( !pGameModel )
		return 0;

	mstudiohitboxset_t *set = GetHitboxSet( pGameModel );
	if ( !set )
		return 0;

	matrix3x4_t boneToWorldMatrices[ MAXSTUDIOBONES ];
	CacheBoneToWorldMatrices( pGameModel, boneToWorldMatrices );

	int nHitboxes = MIN( nBufSize, set->numhitboxes );
	for ( int i=0 ; i < nHitboxes; i++ )
	{
		mstudiobbox_t *pBox = set->pHitbox( i );
		pHitBoxOutputBuffer[i].m_vecBoxMins.x = pBox->bbmin.x;
		pHitBoxOutputBuffer[i].m_vecBoxMins.y = pBox->bbmin.y;
		pHitBoxOutputBuffer[i].m_vecBoxMins.z = pBox->bbmin.z;

		pHitBoxOutputBuffer[i].m_vecBoxMaxes.x = pBox->bbmax.x;
		pHitBoxOutputBuffer[i].m_vecBoxMaxes.y = pBox->bbmax.y;
		pHitBoxOutputBuffer[i].m_vecBoxMaxes.z = pBox->bbmax.z;

		pHitBoxOutputBuffer[ i ].m_Transform = boneToWorldMatrices[ pBox->bone ];
	}
	return nHitboxes;
}


void CDmeParticleSystemQuery::GetControllingObjectOBBox( 
	CParticleCollection *pParticles,
	int nControlPointNumber, Vector &vecMin, Vector &vecMax )	// SFM: by reference
{
	vecMin = vecMax = vec3_origin;

	CDmeGameModel *pGameModel = reinterpret_cast< CDmeGameModel* >( pParticles->ControlPoint( nControlPointNumber ).m_pObject );
	if ( pGameModel )
		pGameModel->GetBoundingBox( vecMin, vecMax );
}

void CDmeParticleSystemQuery::TraceAgainstRayTraceEnv( int envnumber, const FourRays &rays, fltx4 TMin, fltx4 TMax,
									 RayTracingResult *rslt_out, int32 skip_id ) const
{
	Assert( m_pBaseQuery );
	if ( !m_pBaseQuery )
	{
		rslt_out->HitDistance = Four_Ones;
		rslt_out->surface_normal.DuplicateVector( vec3_origin );
		return;
	}

	m_pBaseQuery->TraceAgainstRayTraceEnv( envnumber, rays, TMin, TMax, rslt_out, skip_id );
}

int CDmeParticleSystemQuery::GetRayTraceEnvironmentFromName( const char *pszRtEnvName )
{
	Assert( m_pBaseQuery );
	if ( !m_pBaseQuery )
		return 0; // COLLISION_GROUP_NONE
	return m_pBaseQuery->GetRayTraceEnvironmentFromName( pszRtEnvName );
}

int CDmeParticleSystemQuery::GetCollisionGroupFromName( const char *pszCollisionGroupName )
{
	Assert( m_pBaseQuery );
	if ( !m_pBaseQuery )
		return 0; // COLLISION_GROUP_NONE
	return m_pBaseQuery->GetCollisionGroupFromName( pszCollisionGroupName );
}

Vector CDmeParticleSystemQuery::GetLocalPlayerPos()
{
	Assert( m_pBaseQuery );
	if ( !m_pBaseQuery )
		return vec3_origin;
	return m_pBaseQuery->GetLocalPlayerPos();
}

Vector CDmeParticleSystemQuery::GetCurrentViewOrigin()
{
	Assert( m_pBaseQuery );
	if ( !m_pBaseQuery )
		return vec3_origin;
	return m_pBaseQuery->GetCurrentViewOrigin();
}

float CDmeParticleSystemQuery::GetPixelVisibility( int *pQueryHandle, const Vector &vecOrigin, float flScale )
{
	Assert( m_pBaseQuery );
	if ( !m_pBaseQuery )
		return 0.0f;
	return m_pBaseQuery->GetPixelVisibility( pQueryHandle, vecOrigin, flScale );
}

void CDmeParticleSystemQuery::DebugDrawLine( const Vector &origin, const Vector &target, int r, int g, int b, bool noDepthTest, float duration )
{
	Assert( m_pBaseQuery );
	if ( !m_pBaseQuery )
		return;
	m_pBaseQuery->DebugDrawLine( origin, target, r, g, b, noDepthTest, duration );
}


// SFM: stock 0x2d38d0 (slot 36): looks up "models/" + name in the MDL cache and returns the handle
void *CDmeParticleSystemQuery::GetModel( char const *pMdlName )
{
	CUtlString modelName( "models/" );
	modelName += pMdlName;
	MDLHandle_t hMDL = g_pMDLCache->FindMDL( modelName );
	return (void*)(intp)hMDL;
}

int CDmeParticleSystemQuery::GetActivityCount()
{
	//Not Yet Implemented
	return 0;
}
const char* CDmeParticleSystemQuery::GetActivityNameFromIndex( int nActivityIndex )
{
	//Not Yet Implemented
	return 0;
}


int CDmeParticleSystemQuery::GetActivityNumber( void *pModel, const char *m_pszActivityName )
{
/*	MDLHandle_t hMdl = static_cast<MDLHandle_t>(reinterpret_cast<uintp>(pModel));

	CStudioHdr *pStudioHdr = new CStudioHdr( g_pMDLCache->GetStudioHdr( hMdl ), g_pMDLCache );
	if ( pStudioHdr->IsValid() )
	{
		int nActivityNum = LookupActivity( pStudioHdr, m_pszActivityName );
		int nAnimationNum = SelectWeightedSequence( pStudioHdr, nActivityNum );
		return nAnimationNum;
	}*/
	return -1;
}


//-----------------------------------------------------------------------------
// SFM: draws a particle model (stock 0x2d48d0). Same shape as CPetParticleSystemQuery::DrawModel, without
// SetFlashlightMode; it calls g_pStudioRender slot 0x9c first, takes m_flTime from the new argument and draws
// wireframe when sfm_draw_particle_models_wireframe (stock ConVar 0x10f32a40) is set.
//-----------------------------------------------------------------------------
static ConVar sfm_draw_particle_models_wireframe( "sfm_draw_particle_models_wireframe", "0", 0, "draw particle models in the sfm as wireframe" );

static void SetBodygroup( studiohdr_t *pstudiohdr, int &body, int iGroup, int iValue )
{
	if ( !pstudiohdr )
		return;

	if ( iGroup < 0 || iGroup >= pstudiohdr->numbodyparts )
		return;

	mstudiobodyparts_t *pbodypart = pstudiohdr->pBodypart( iGroup );

	if ( iValue >= pbodypart->nummodels )
		return;

	// An empty body part leaves a base of 0 in all the parts after it
	if ( pbodypart->base <= 0 || pbodypart->nummodels <= 0 )
		return;

	int iCurrent = ( body / pbodypart->base ) % pbodypart->nummodels;

	body = ( body - ( iCurrent * pbodypart->base ) + ( iValue * pbodypart->base ) );
}

void CDmeParticleSystemQuery::DrawModel( void *pModel, const matrix3x4_t &DrawMatrix, CParticleCollection *pParticles, int nParticleNumber, int nBodyPart, int nSubModel, 
										 int nSkin, int nAnimationSequence, float flAnimationRate, float flTime, float r, float g, float b, float a )
{
	MDLHandle_t hMdl = static_cast<MDLHandle_t>(reinterpret_cast<uintp>(pModel));
	CMDL myModel;
	myModel.SetMDL( hMdl );
	CMatRenderContextPtr pRenderContext( materials );
	CStudioHdr studioHdr( g_pMDLCache->GetStudioHdr( hMdl ), g_pMDLCache );

	CMatRenderData< matrix3x4_t > rdBoneToWorld( pRenderContext, studioHdr.numbones() );

	myModel.m_Color = Color( FastFToC( r ), FastFToC( g ), FastFToC( b ), FastFToC( a ) );

	SetBodygroup( myModel.GetStudioHdr(), myModel.m_nBody, nBodyPart, nSubModel );
	
	myModel.m_nSkin = nSkin;
	myModel.m_nSequence = nAnimationSequence;
	myModel.m_flPlaybackRate = flAnimationRate;
	myModel.m_flTime = flTime;

	g_pStudioRender->ClearAllShadows();
 	myModel.SetUpBones( DrawMatrix, studioHdr.numbones(), rdBoneToWorld.Base() );
	myModel.Draw( DrawMatrix, rdBoneToWorld.Base(), sfm_draw_particle_models_wireframe.GetBool() ? STUDIORENDER_DRAW_WIREFRAME : 0 );
}
