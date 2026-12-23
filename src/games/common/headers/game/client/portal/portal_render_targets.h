//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Portal mod render targets are specified by and accessable through this singleton
//
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//=============================================================================//
#ifndef PORTALRENDERTARGETS_H_
#define PORTALRENDERTARGETS_H_
#ifdef _WIN32
#pragma once
#endif

#include "baseclientrendertargets.h" // CClientRenderTargetsExtension

class IMaterialSystem;
class IMaterialSystemHardwareConfig;

// SFM: render targets for portal views. Every client DLL renders Portal 2 portals (recorded or live),
// so these are created in every game as an extension of the one IClientRenderTargets.
// _rt_Portal1/_rt_Portal2 back the texture (non-stencil) portal path; _rt_DepthDoubler is copied
// from the back buffer only while a portal with a depth-doubler configuration is visible.
class CPortalRenderTargets : public CClientRenderTargetsExtension
{
public:
	virtual void InitClientRenderTargets( IMaterialSystem* pMaterialSystem, IMaterialSystemHardwareConfig* pHardwareConfig );
	virtual void ShutdownClientRenderTargets();

	ITexture* GetPortal1Texture( void );
	ITexture* GetPortal2Texture( void );
	ITexture* GetDepthDoublerTexture( void );

private:
	CTextureReference m_Portal1Texture;
	CTextureReference m_Portal2Texture;
	CTextureReference m_DepthDoublerTexture;

	ITexture* InitPortal1Texture ( IMaterialSystem* pMaterialSystem );
	ITexture* InitPortal2Texture ( IMaterialSystem* pMaterialSystem );
	ITexture* InitDepthDoublerTexture ( IMaterialSystem* pMaterialSystem );
};

extern CPortalRenderTargets* portalrendertargets;

#endif //PORTALRENDERTARGETS_H_
