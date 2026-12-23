//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//
#include "cbase.h"
#include "materialsystem/imaterialproxy.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/imaterial.h"
#include "portalrenderable_flatbasic.h"
#include "portalrender.h"
#include <keyvalues.h>

#include "imaterialproxydict.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CPortalStaticProxy : public IMaterialProxy
{
protected:
	IMaterialVar *m_StaticOutput;
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues );
	virtual void OnBind( void *pBind );
	virtual void Release( void ) { delete this; }

	virtual IMaterial *	GetMaterial() { return ( m_StaticOutput ) ? m_StaticOutput->GetOwningMaterial() : NULL; }
};

bool CPortalStaticProxy::Init( IMaterial *pMaterial, KeyValues *pKeyValues )
{
	char const* pszResultVar = pKeyValues->GetString( "resultVar" );
	if( !pszResultVar )
		return false;

	bool foundVar;
	m_StaticOutput = pMaterial->FindVar( pszResultVar, &foundVar, false );
	if( !foundVar )
		return false;

	if ( !Q_stricmp( pszResultVar, "$alpha" ) )
	{
		pMaterial->SetMaterialVarFlag( MATERIAL_VAR_ALPHA_MODIFIED_BY_PROXY, true );
	}

	return true;
}

void CPortalStaticProxy::OnBind( void *pBind )
{
	if ( pBind == NULL )
		return;
	
	float flStaticAmount;
	IClientRenderable *pRenderable = (IClientRenderable*)pBind;
	CPortalRenderable *pRecordedPortal = g_pPortalRender->FindRecordedPortal( pRenderable );

	// SFM: any flat portal (Portal 2's live prop_portal or a recorded portal in any game)
	if ( pRecordedPortal )
	{
		CPortalRenderable_FlatBasic *pRecordedFlatBasic = dynamic_cast<CPortalRenderable_FlatBasic *>(pRecordedPortal);
		if ( !pRecordedFlatBasic )
			return;

		flStaticAmount = pRecordedFlatBasic->ComputeStaticAmountForRendering();
	}
	else
	{
		CPortalRenderable_FlatBasic *pFlatBasic = dynamic_cast<CPortalRenderable_FlatBasic*>( pRenderable );
		if ( !pFlatBasic )
			return;

		flStaticAmount = pFlatBasic->ComputeStaticAmountForRendering();
	}

	m_StaticOutput->SetFloatValue( flStaticAmount );
}

EXPOSE_MATERIAL_PROXY( CPortalStaticProxy, PortalStaticModel );


class CPortalStaticPortalProxy : public CPortalStaticProxy
{
public:
	virtual void OnBind( void *pBind );
};

void CPortalStaticPortalProxy::OnBind( void *pBind )
{
	if ( pBind == NULL )
		return;

	// SFM: was a C-style cast to C_Prop_Portal; a material using this proxy bound with any other
	// renderable read garbage. Only flat portals carry a static amount.
	IClientRenderable *pRenderable = (IClientRenderable*)( pBind );
	CPortalRenderable_FlatBasic *pPortal = dynamic_cast< CPortalRenderable_FlatBasic * >( pRenderable );
	if ( !pPortal )
		return;

	float flStaticAmount = pPortal->ComputeStaticAmountForRendering();
	m_StaticOutput->SetFloatValue( flStaticAmount );
}

EXPOSE_MATERIAL_PROXY( CPortalStaticPortalProxy, PortalStatic );


class CPortalOpenAmountProxy : public CPortalStaticProxy
{
public:
	virtual void OnBind( void *pBind );
};

void CPortalOpenAmountProxy::OnBind( void *pBind )
{
	if ( pBind == NULL )
		return;

	IClientRenderable *pRenderable = (IClientRenderable*)( pBind );
	CPortalRenderable_FlatBasic *pPortal = dynamic_cast< CPortalRenderable_FlatBasic * >( pRenderable );
	if ( !pPortal )
		return;

	m_StaticOutput->SetFloatValue( pPortal->m_fOpenAmount );
}

EXPOSE_MATERIAL_PROXY( CPortalOpenAmountProxy, PortalOpenAmount );


