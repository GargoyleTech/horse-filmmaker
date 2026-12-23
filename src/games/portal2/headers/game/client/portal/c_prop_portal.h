//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef C_PROP_PORTAL_H
#define C_PROP_PORTAL_H

#ifdef _WIN32
#pragma once
#endif

#include "c_portal_base2d.h"
#include "portal_shareddefs.h"

struct dlight_t;
class C_DynamicLight;

// PropPortalRenderingMaterials_t and the Portal 2 portal look (static overlay, opening warp, ring,
// depth doubler) live in the common render core (portalrenderable_flatbasic.h), so recorded portals
// render the same in every game. C_Prop_Portal keeps the gameplay: placement, fizzles, particles,
// co-op colours, ghost outlines, prediction.

class C_Prop_Portal : public C_Portal_Base2D
{
public:
	DECLARE_CLASS( C_Prop_Portal, C_Portal_Base2D );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

							C_Prop_Portal( void );
	virtual					~C_Prop_Portal( void );

	virtual void			Spawn( void );
	virtual void			Activate( void );
	virtual void			ClientThink( void );
	virtual void			UpdateOnRemove( void );
	virtual void			OnRestore( void );

	virtual void			OnNewParticleEffect( const char *pszParticleName, CNewParticleEffect *pNewParticleEffect );
	virtual void			OnPortalMoved( void );
	virtual void			OnActiveStateChanged( void );
	virtual void			OnLinkageChanged( C_Portal_Base2D *pOldLinkage );
	// Game Mode parts of the look (the render core asks through CPortalRenderable_FlatBasic)
	virtual Color			GetPortalColor() const;
	virtual bool			GetPortalTintColor( Vector &vColorOut );
	virtual IMaterial *		GetGhostLocationMaterial();
	virtual void			DrawGhostLocation( IMatRenderContext *pRenderContext );

	void					CreateAttachedParticles( Color *pColors = NULL );
	void					DestroyAttachedParticles( void );
	void					UpdateTransformedLighting( void );

	void					DoFizzleEffect( int iEffect, bool bDelayedPos = true ); //display cool visual effect
	void					Fizzle( void );
	void					PlacePortal( const Vector &vOrigin, const QAngle &qAngles, PortalPlacementResult_t eResult, bool bDelay = false );
	void					DelayedPlacementThink( void );
	void					SetFiredByPlayer( CBasePlayer *pPlayer );
	inline CBasePlayer		*GetFiredByPlayer( void ) const { return (CBasePlayer *)m_hFiredByPlayer.Get(); }

	void					CreateFizzleEffect( C_BaseEntity *pOwner, int iEffect, Vector vecOrigin, QAngle qAngles, int nTeam, int nPortalNum );

	struct TransformedLightingData_t
	{
		ClientShadowHandle_t	m_LightShadowHandle;
		dlight_t				*m_pEntityLight;
	} TransformedLighting;

	// m_fStaticAmount, m_fSecondaryStaticAmount, m_fOpenAmount: CPortalRenderable_FlatBasic

	EHANDLE								m_hFiredByPlayer; //needed for multiplayer portal coloration
	CUtlReference<CNewParticleEffect>	m_hEffect;	// the particles effect that attaches to an active portal
	
	Vector					m_vDelayedPosition;
	QAngle					m_qDelayedAngles;
	int						m_iDelayedFailure;

	static bool				ms_DefaultPortalSizeInitialized; // for CEG protection
	static float			ms_DefaultPortalHalfWidth;
	static float			ms_DefaultPortalHalfHeight;

	//NULL portal will return default width/height
	static void				GetPortalSize( float &fHalfWidth, float &fHalfHeight, C_Prop_Portal *pPortal = NULL );


	static PropPortalRenderingMaterials_t& m_Materials; // == CPortalRenderable_FlatBasic::ms_Materials

	virtual bool ShouldPredict( void );
	virtual C_BasePlayer *GetPredictionOwner( void );

	virtual void GetToolRecordingState( KeyValues *msg );

	virtual float GetMinimumExitSpeed( bool bPlayer, bool bEntranceOnFloor, bool bExitOnFloor, const Vector &vEntityCenterAtExit, CBaseEntity *pEntity ); //return -FLT_MAX for no minimum
	virtual float GetMaximumExitSpeed( bool bPlayer, bool bEntranceOnFloor, bool bExitOnFloor, const Vector &vEntityCenterAtExit, CBaseEntity *pEntity ); //return FLT_MAX for no maximum

	// IsPortalOpening, ComputeStaticAmountForRendering: CPortalRenderable_FlatBasic

	virtual void HandlePredictionError( bool bErrorInThisEntity );

	bool ShouldDrawGhostLocation();

public:
	int m_nPlacementAttemptParity;
};

typedef C_Prop_Portal CProp_Portal;

#endif //#ifndef C_PROP_PORTAL_H
