//========= Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Portal mod render targets are specified by and accessable through this singleton
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "portal_render_targets.h"
#include "materialsystem/imaterialsystem.h"
#include "rendertexture.h"

//-----------------------------------------------------------------------------
// Purpose: Called in CClientRenderTargets::InitClientRenderTargets, used to set
//			the CTextureReference member
// Input  : pMaterialSystem - material system passed in from the engine
// Output : ITexture* - the created texture
//-----------------------------------------------------------------------------
ITexture* CPortalRenderTargets::InitPortal1Texture( IMaterialSystem* pMaterialSystem )
{
	if ( IsGameConsole() )
	{
		// shouldn't be using
		Assert( 0 );
		return NULL;
	}

	return pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_Portal1",
		1, 1, RT_SIZE_FULL_FRAME_BUFFER,
		pMaterialSystem->GetBackBufferFormat(),
		MATERIAL_RT_DEPTH_SHARED, 
		0,
		CREATERENDERTARGETFLAGS_HDR );
}

ITexture* CPortalRenderTargets::GetPortal1Texture()
{
	return m_Portal1Texture;
}


//-----------------------------------------------------------------------------
// Purpose: Called in CClientRenderTargets::InitClientRenderTargets, used to set
//			the CTextureReference member
// Input  : pMaterialSystem - material system passed in from the engine
// Output : ITexture* - the created texture
//-----------------------------------------------------------------------------
ITexture* CPortalRenderTargets::InitPortal2Texture( IMaterialSystem* pMaterialSystem )
{
	if ( IsGameConsole() )
	{
		// shouldn't be using
		Assert( 0 );
		return NULL;
	}

	return pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_Portal2",
		1, 1, RT_SIZE_FULL_FRAME_BUFFER,
		pMaterialSystem->GetBackBufferFormat(),
		MATERIAL_RT_DEPTH_SHARED, 
		0,
		CREATERENDERTARGETFLAGS_HDR );
}

ITexture* CPortalRenderTargets::GetPortal2Texture()
{
	return m_Portal2Texture;
} 



//-----------------------------------------------------------------------------
// Purpose: Called in CClientRenderTargets::InitClientRenderTargets, used to set
//			the CTextureReference member
// Input  : pMaterialSystem - material system passed in from the engine
// Output : ITexture* - the created texture
//-----------------------------------------------------------------------------
ITexture* CPortalRenderTargets::InitDepthDoublerTexture( IMaterialSystem* pMaterialSystem )
{
	return pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_DepthDoubler",
		1, 1, RT_SIZE_FULL_FRAME_BUFFER,
		pMaterialSystem->GetBackBufferFormat(),
		MATERIAL_RT_DEPTH_SHARED, 
		0,
		CREATERENDERTARGETFLAGS_HDR | (IsX360() ? CREATERENDERTARGETFLAGS_NOEDRAM : 0) );
}

ITexture* CPortalRenderTargets::GetDepthDoublerTexture()
{
	return m_DepthDoublerTexture;
}


//-----------------------------------------------------------------------------
// Purpose: called by CBaseClientRenderTargets after the standard targets (water, camera)
//-----------------------------------------------------------------------------
void CPortalRenderTargets::InitClientRenderTargets( IMaterialSystem* pMaterialSystem, IMaterialSystemHardwareConfig* pHardwareConfig )
{
	if ( IsPC() || !IsGameConsole() )
	{
		m_Portal1Texture.Init( InitPortal1Texture( pMaterialSystem ) );
		m_Portal2Texture.Init( InitPortal2Texture( pMaterialSystem ) );
	}

	m_DepthDoublerTexture.Init( InitDepthDoublerTexture( pMaterialSystem ) );
}

//-----------------------------------------------------------------------------
// Purpose: called by CBaseClientRenderTargets before the standard targets shut down
//-----------------------------------------------------------------------------
void CPortalRenderTargets::ShutdownClientRenderTargets()
{
	m_Portal1Texture.Shutdown();
	m_Portal2Texture.Shutdown();
	m_DepthDoublerTexture.Shutdown();
}

static CPortalRenderTargets g_PortalRenderTargets;
CPortalRenderTargets* portalrendertargets = &g_PortalRenderTargets;
