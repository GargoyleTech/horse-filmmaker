//======= Copyright (c) 1996-2009, Valve Corporation, All rights reserved. ======
//
//===============================================================================

#include "cbase.h"
#include "MovieDoc.h"
#include "KeyValues.h"
#include "vgui_controls/Panel.h"
#include "toolviewportpage.h"
#include "ViewPortArea.h"
#include "FileSystem.h"
#include "tier0/icommandline.h"
#include "toolutils/enginetools_int.h"
#include "const.h"
#include "engine/ivmodelinfo.h"
#include "engine/ienginetrace.h"
#include "engine/ivdebugoverlay.h"
#include "iclientrenderable.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/itexture.h"
#include "materialsystem/icolorcorrection.h"
#include "engine/ivmodelinfo.h"
#include "engine/iclientleafsystem.h"
#include "studio.h"
#include "moviemaker.h"
#include "DmePuppet.h"
#include "tools/bonelist.h"
#include "vgui/ivgui.h"
#include "vgui/IInput.h"
#include "vgui_controls/menu.h"
#include "vgui_controls/messagebox.h"
#include "vgui/ISurface.h"
#include "toolframework/ienginetool.h"
#include "datamodel/idatamodel.h"
#include "toolutils/attributeelementchoicelist.h"
#include "datamodel/dmelement.h"
#include "ienginevgui.h"
#include "moviemaker.h"
#include "cdll_int.h"
#include "vgui/isurface.h"
#include "movieobjects/dmebookmark.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "movieobjects/dmetimeframe.h"
#include "movieobjects/dmecamera.h"
#include "movieobjects/dmetransform.h"
#include "movieobjects/dmegamemodel.h"
#include "movieobjects/dmesound.h"
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmematerialoverlayfxclip.h"
#include "movieobjects/dmeexpressionoperator.h"
#include "movieobjects/dmematerial.h"
#include "movieobjects/dmeanimationset.h"
#include "sfmobjects/dmeprojectedlight.h"
#include "dmeparticlesystem.h"
#include "dmegametempent.h"
#include "dmegamecommand.h"
#include "dmegameparticlesystem.h"
#include "bitmap/TGALoader.h"
#include "bitmap/TGAWriter.h"
#include "ifm_dragdrop.h"
#include "vstdlib/random.h"
#include "icliententity.h"
#include "iserverentity.h"
#include "toolframework/itoolframework.h"
#include "clipeditorstoryboardpage.h"
#include "clipeditortimelinepage.h"
#include "dmetransformpath.h"
#include "tier1/strtools.h"
#include "tier2/tier2.h"
#include "materialsystem/imaterialvar.h"
#include "dme_controls/dmecontrols.h"
#include "movieobjects/dmetimeselection.h"
#include "movieobjects/dmerig.h" // SFM: CollectRigsOnAnimationSet (PrepareMocap 0x297370 +0x146)
#include "dmepuppet.h" // SFM: lane copy (3-arg ctor), must come before any donor include of it
#include "dmepuppetcollide.h"
#include "AnimationSetEditor.h"
#include "sfm_utils.h"
#include "midiutils.h"
#include "soundemittersystem/isoundemittersystembase.h"
#include "movielayoff.h"
#include "sfm_poisson.h"
#include "createsfmanimation.h"
#include "ipreviewchangedlistener.h"
#include "renderparm.h"
#include "bitmap/floatbitmap.h"
#include "mathlib/halton.h"
#include "engine/SndInfo.h"
#include "shaderapi/ishaderapi.h"
#include "comiccreator/comicbookcontroller.h"
#include "soundchars.h"
#include "SetProgressiveRefinementDialog.h"
#include "sfmobjects/sfmanimationsetutils.h"
#include "tier2/fileutils.h"
#include "movieobjects/dmeusersettings.h"
#include "qtremotematerial.h"
#include "videocachectrl.h"
#include "tier0/stacktools.h"

// memdbgon must be the last include file in a .cpp file!!!

#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "materialsystem/IMaterialProxy.h"
#include "materialsystem/imesh.h"
#include "CompositingMaterialProxies.h"
#include "materialsystem/imaterialvar.h"
#include "tier0/memdbgon.h"
#define DEFAULT_LAYOFF_WIDTH 1280
#define DEFAULT_LAYOFF_HEIGHT 720
#define DEFAULT_GUARDBAND_HEIGHT 36
#include "render_proxies.inl"
void CIFMTool::InitSceneImageProcessing()
{
	m_nLayoffHeight = CommandLine()->ParmValue( "-sfm_resolution", DEFAULT_LAYOFF_HEIGHT );
	m_nLayoffWidth  =
		m_nLayoffHeight >= 1556 ? 2048 :
		m_nLayoffHeight >= 1080 ? 1920 : DEFAULT_LAYOFF_WIDTH;

	float flAspect = ( (float) m_nLayoffWidth ) / ( (float) m_nLayoffHeight );

	m_nGuardBandHeight = CommandLine()->ParmValue( "-sfm_guardband", DEFAULT_GUARDBAND_HEIGHT );
	m_nGuardBandWidth = (int) ( 0.5f + ( ( (float) m_nGuardBandHeight ) * flAspect ) );

	m_nHalfGuardBandWidth = m_nGuardBandWidth / 2;
	m_nHalfGuardBandHeight = m_nGuardBandHeight / 2;

	int nRenderWidth  = m_nLayoffWidth  + 2 * m_nGuardBandWidth;
	int nRenderHeight = m_nLayoffHeight + 2 * m_nGuardBandHeight;

    g_pMaterialSystem->BeginRenderTargetAllocation();								// Begin allocating RTs which IFM can scribble into

	// Offscreen surface for rendering individual samples
	ImageFormat AccumSampleFormat = (m_HDRMode == HDR_TYPE_FLOAT) ? IMAGE_FORMAT_RGBA32323232F : g_pMaterialSystem->GetBackBufferFormat();
	m_AccumBuffSample.Init( g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_IFM_Accum_Sample", nRenderWidth, nRenderHeight, RT_SIZE_OFFSCREEN,
		AccumSampleFormat, MATERIAL_RT_DEPTH_SHARED, TEXTUREFLAGS_POINTSAMPLE | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT ) );

	// If the main window size is too small, the preview size may actually be different:
	m_nRenderWidth = m_AccumBuffSample->GetActualWidth();
	m_nRenderHeight = m_AccumBuffSample->GetActualHeight();

	m_nHalfRenderWidth = m_nRenderWidth / 2;
	m_nHalfRenderHeight = ( int )( m_nHalfRenderWidth / flAspect + 0.5f );

	// Offscreen surface for rendering back-facing ND image (only in float HDR mode)
	if ( m_HDRMode == HDR_TYPE_FLOAT )
	{
		m_FrontNDBuffer.Init(g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
			"_rt_IFM_Front_ND_Buffer", m_nRenderWidth, m_nRenderHeight, RT_SIZE_OFFSCREEN,
			IMAGE_FORMAT_RGBA32323232F, MATERIAL_RT_DEPTH_SHARED, TEXTUREFLAGS_POINTSAMPLE | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT ));
	}

	// Ping-Pong textures for accumulating result prior to final tone map
	ImageFormat PingPongFormat = (m_HDRMode == HDR_TYPE_FLOAT) ? IMAGE_FORMAT_RGBA32323232F : IMAGE_FORMAT_RGBA16161616F;
	m_AccumBuffPingPong[0].Init(g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_IFM_Ping", m_nRenderWidth, m_nRenderHeight, RT_SIZE_OFFSCREEN,
		PingPongFormat, MATERIAL_RT_DEPTH_NONE,TEXTUREFLAGS_POINTSAMPLE | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT ));
	m_AccumBuffPingPong[1].Init(g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_IFM_Pong", m_nRenderWidth, m_nRenderHeight, RT_SIZE_OFFSCREEN,
		PingPongFormat, MATERIAL_RT_DEPTH_NONE, TEXTUREFLAGS_POINTSAMPLE | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT ));

	m_AccumBuffHalfSize0.Init(g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_IFM_Accum_HalfSize0", m_nHalfRenderWidth, m_nHalfRenderHeight, RT_SIZE_OFFSCREEN,
		(m_HDRMode == HDR_TYPE_FLOAT) ? IMAGE_FORMAT_RGBA32323232F : IMAGE_FORMAT_RGBA16161616F, MATERIAL_RT_DEPTH_NONE ));

	m_AccumBuffHalfSize1.Init(g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_IFM_Accum_HalfSize1", m_nHalfRenderWidth, m_nHalfRenderHeight, RT_SIZE_OFFSCREEN,
		(m_HDRMode == HDR_TYPE_FLOAT) ? IMAGE_FORMAT_RGBA32323232F : IMAGE_FORMAT_RGBA16161616F, MATERIAL_RT_DEPTH_NONE ));

	// LDR temp needed for screen space ambient occlusion
	m_PaddedTempTexture.Init( g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_SFMGuardbandTemp", m_nRenderWidth, m_nRenderHeight, RT_SIZE_OFFSCREEN,
		g_pMaterialSystem->GetBackBufferFormat(), MATERIAL_RT_DEPTH_NONE, TEXTUREFLAGS_POINTSAMPLE | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT ) );

	// High precision, tone-mapped final result
	m_LayoffResult.Init(g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_LayoffResult", m_nLayoffWidth, m_nLayoffHeight, RT_SIZE_OFFSCREEN,
		PingPongFormat, MATERIAL_RT_DEPTH_SHARED, TEXTUREFLAGS_BORDER ));

	// Temp needed for special effects such as screen space ambient occlusion and post FX like HSL film grain
	m_TempTexture.Init(g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_SFMTemp", m_nLayoffWidth, m_nLayoffHeight, RT_SIZE_OFFSCREEN,
		IMAGE_FORMAT_RGBA16161616F, MATERIAL_RT_DEPTH_NONE, TEXTUREFLAGS_POINTSAMPLE | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT ));

	// Temp needed for bloom in L4D engine post
	m_BlurTexture.Init(g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_SFMBlurTemp", m_nLayoffWidth, m_nLayoffHeight, RT_SIZE_OFFSCREEN,
		IMAGE_FORMAT_RGBA16161616F, MATERIAL_RT_DEPTH_NONE, TEXTUREFLAGS_POINTSAMPLE | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT ));

	// 8888 buffer needed for eventually writing files to disk
	m_LDRResult.Init(g_pMaterialSystem->CreateNamedRenderTargetTextureEx2(
		"_rt_SFM8888Result", m_nLayoffWidth, m_nLayoffHeight, RT_SIZE_OFFSCREEN,
		g_pMaterialSystem->GetBackBufferFormat(), MATERIAL_RT_DEPTH_NONE, TEXTUREFLAGS_POINTSAMPLE | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT ));

	m_nCurrentPingPong = 0;															// Current ping-pong buffer

    g_pMaterialSystem->EndRenderTargetAllocation();									// End allocating RTs which IFM can scribble into

	// Linear to Gamma Blt, using the hardware sRGB write (i.e. won't work into a floating point surface)
	KeyValues *pVMTKeyValues = NULL;
	pVMTKeyValues= new KeyValues( "UnlitGeneric" );
	pVMTKeyValues->SetString( "$basetexture", m_LayoffResult->GetName() );
	pVMTKeyValues->SetInt( "$nofog", 1 );
	pVMTKeyValues->SetInt( "$nocull", 1 );
	pVMTKeyValues->SetInt( "$ignorez", 1 );
	pVMTKeyValues->SetInt( "$gammacolorread", 1 );	// no sRGB read
	pVMTKeyValues->SetInt( "$linearwrite", 0 );		// enable sRGB write
	m_LinearToGammaBltMatRef.Init( "SFM_LinearToGammaBlt", pVMTKeyValues );
	m_LinearToGammaBltMatRef->Refresh();

	// Linear to Gamma Blt, using the hardware sRGB write (i.e. won't work into a floating point surface)
	pVMTKeyValues = NULL;
	pVMTKeyValues= new KeyValues( "UnlitGeneric" );
	pVMTKeyValues->SetString( "$basetexture", m_AccumBuffPingPong[0]->GetName() );
	pVMTKeyValues->SetInt( "$nofog", 1 );
	pVMTKeyValues->SetInt( "$nocull", 1 );
	pVMTKeyValues->SetInt( "$ignorez", 1 );
	pVMTKeyValues->SetInt( "$gammacolorread", 1 );	// no sRGB read
	pVMTKeyValues->SetInt( "$linearwrite", 0 );		// enable sRGB write
	m_LinearToGammaPPMatRef[0].Init( "SFM_LinearToGammaBltPP0", pVMTKeyValues );
	m_LinearToGammaPPMatRef[0]->Refresh();

	// Linear to Gamma Blt, using the hardware sRGB write (i.e. won't work into a floating point surface)
	pVMTKeyValues = NULL;
	pVMTKeyValues= new KeyValues( "UnlitGeneric" );
	pVMTKeyValues->SetString( "$basetexture", m_AccumBuffPingPong[1]->GetName() );
	pVMTKeyValues->SetInt( "$nofog", 1 );
	pVMTKeyValues->SetInt( "$nocull", 1 );
	pVMTKeyValues->SetInt( "$ignorez", 1 );
	pVMTKeyValues->SetInt( "$gammacolorread", 1 );	// no sRGB read
	pVMTKeyValues->SetInt( "$linearwrite", 0 );		// enable sRGB write
	m_LinearToGammaPPMatRef[1].Init( "SFM_LinearToGammaBltPP1", pVMTKeyValues );
	m_LinearToGammaPPMatRef[1]->Refresh();

	// No color space modification
	pVMTKeyValues = NULL;
	pVMTKeyValues= new KeyValues( "UnlitGeneric" );
	pVMTKeyValues->SetString( "$basetexture", m_LDRResult->GetName() );
	pVMTKeyValues->SetInt( "$nofog", 1 );
	pVMTKeyValues->SetInt( "$nocull", 1 );
	pVMTKeyValues->SetInt( "$ignorez", 1 );
	pVMTKeyValues->SetInt( "$gammacolorread", 1 );	// no sRGB read
	pVMTKeyValues->SetInt( "$linearwrite", 1 );		// no sRGB write
	m_BltMatRef.Init( "SFM_Blt", pVMTKeyValues );
	m_BltMatRef->Refresh();

	pVMTKeyValues = new KeyValues( "UnlitGeneric" );
	pVMTKeyValues->SetString( "$basetexture", m_AccumBuffSample->GetName() );
	pVMTKeyValues->SetInt( "$nofog", 1 );
	pVMTKeyValues->SetInt( "$nocull", 1 );
	m_ThumbnailMatRef.Init( "PosterSceneMaterial", pVMTKeyValues );
	m_ThumbnailMatRef->Refresh();

	pVMTKeyValues = new KeyValues( "accumbuff4sample" );
	pVMTKeyValues->SetString( "$TEXTURE0", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetString( "$TEXTURE1", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetString( "$TEXTURE2", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetString( "$TEXTURE3", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetString( "$WEIGHTS", "[0.25 0.75 0.0 0.0]" );
	pVMTKeyValues->SetInt( "$nocull", 1 );
	KeyValues *pProxiesKV = pVMTKeyValues->FindKey( "proxies", true );	// create a subkey
	pProxiesKV->FindKey( "accumbuff4sample", true ); // create
	m_FourSampleResolveMatRef.Init( "accumbuff4sample", pVMTKeyValues );
	m_FourSampleResolveMatRef->Refresh();

	pVMTKeyValues = new KeyValues( "sfm_blurfilterx_shader" );
	pVMTKeyValues->SetString( "$BASETEXTURE", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetInt( "$nocull", 1 );
	pProxiesKV = pVMTKeyValues->FindKey( "proxies", true );	// create a subkey
	pProxiesKV->FindKey( "sfm_blurfilterx_proxy", true ); // create
	m_BlurXMatRef.Init( "sfm_blurfilterx_material", pVMTKeyValues );
	m_BlurXMatRef->Refresh();

	pVMTKeyValues = new KeyValues( "sfm_shape_shader" );
	pVMTKeyValues->SetString( "$BASETEXTURE", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetInt( "$nocull", 1 );
	pProxiesKV = pVMTKeyValues->FindKey( "proxies", true );	// create a subkey
	pProxiesKV->FindKey( "sfm_shape_proxy", true ); // create
	m_DownsampleMatRef.Init( "sfm_shape_material", pVMTKeyValues );
	m_DownsampleMatRef->Refresh();

	pVMTKeyValues = new KeyValues( "sfm_blurfiltery_shader" );
	pVMTKeyValues->SetString( "$BASETEXTURE", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetInt( "$nocull", 1 );
	pProxiesKV = pVMTKeyValues->FindKey( "proxies", true );	// create a subkey
	pProxiesKV->FindKey( "sfm_blurfiltery_proxy", true ); // create
	m_BlurYMatRef.Init( "sfm_blurfiltery_material", pVMTKeyValues );
	m_BlurYMatRef->Refresh();

	pVMTKeyValues = new KeyValues( "sfm_integercombine_shader" );
	pVMTKeyValues->SetString( "$ORIGINALTEXTURE", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetString( "$BLURREDTEXTURE", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetString( "$BLOOMAMOUNT", "[0.35 0.75 0.0 0.0]" );
	pVMTKeyValues->SetString( "$ISFLOAT", m_HDRMode == HDR_TYPE_FLOAT ? "1" : "0" );
	pVMTKeyValues->SetInt( "$nocull", 1 );
	pProxiesKV = pVMTKeyValues->FindKey( "proxies", true );	// create a subkey
	pProxiesKV->FindKey( "sfm_integercombine_proxy", true ); // create
	m_CombineIntegerMatRef.Init( "sfm_integercombine_material", pVMTKeyValues );
	m_CombineIntegerMatRef->Refresh();

	pVMTKeyValues = new KeyValues( "sfm_integercombine_shader" );
	pVMTKeyValues->SetString( "$ORIGINALTEXTURE", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetString( "$BLURREDTEXTURE", m_AccumBuffSample->GetName() ); // Dummy
	pVMTKeyValues->SetString( "$BLOOMAMOUNT", "[0.35 0.75 0.0 0.0]" );
	pVMTKeyValues->SetString( "$ISFLOAT", "0" );								// LINEAR - this is how this matref differs from m_CombineIntegerMatRef
	pVMTKeyValues->SetInt( "$nocull", 1 );
	pProxiesKV = pVMTKeyValues->FindKey( "proxies", true );	// create a subkey
	pProxiesKV->FindKey( "sfm_integercombine_proxy", true ); // create
	m_CombineLinearFloatMatRef.Init( "sfm_integercombine_material", pVMTKeyValues );
	m_CombineLinearFloatMatRef->Refresh();

	if ( m_HDRMode == HDR_TYPE_FLOAT )
	{
		pVMTKeyValues = new KeyValues( "sfm_ambientocclusion_shader" );
		pVMTKeyValues->SetString( "$FRONTNDTEXTURE", m_FrontNDBuffer->GetName() );
		pVMTKeyValues->SetInt( "$nocull", 1 );
		pProxiesKV = pVMTKeyValues->FindKey( "proxies", true );	// create a subkey
		pProxiesKV->FindKey( "sfm_ambientocclusion_proxy", true ); // create
		m_AmbientOcclusionMatRef.Init( "sfm_ambientocclusion_material", pVMTKeyValues );
		m_AmbientOcclusionMatRef->Refresh();

/*
		pVMTKeyValues = new KeyValues( "sfm_ao_blur_shader" );
		pVMTKeyValues->SetString( "$FRONTNDTEXTURE", m_FrontNDBuffer->GetName() );
		pVMTKeyValues->SetString( "$AOTEXTURE", m_TempTexture->GetName() ); ////
		pVMTKeyValues->SetInt( "$nocull", 1 );
		pProxiesKV = pVMTKeyValues->FindKey( "proxies", true );	// create a subkey
		pProxiesKV->FindKey( "sfm_ao_blur_proxy", true ); // create
		m_AOBlurMatRef.Init( "sfm_ao_blur_material", pVMTKeyValues );
		m_AOBlurMatRef->Refresh();
*/
	}
}

void CIFMTool::ShutdownSceneImageProcessing()
{
	// Shutdown all of the render targets
	m_AccumBuffSample.Shutdown( true );
	m_AccumBuffPingPong[0].Shutdown( true );
	m_AccumBuffPingPong[1].Shutdown( true );
	m_AccumBuffHalfSize0.Shutdown( true );
	m_AccumBuffHalfSize1.Shutdown( true );
	m_LayoffResult.Shutdown( true );
	m_LDRResult.Shutdown( true );
	m_TempTexture.Shutdown( true );
	m_BlurTexture.Shutdown( true );
	m_PaddedTempTexture.Shutdown( true );
	m_FrontNDBuffer.Shutdown( true );

	// Shutdown the material references
	m_FourSampleResolveMatRef.Shutdown();
	m_BltMatRef.Shutdown();
	m_LinearToGammaBltMatRef.Shutdown();
	m_LinearToGammaPPMatRef[0].Shutdown();
	m_LinearToGammaPPMatRef[1].Shutdown();
	m_ThumbnailMatRef.Shutdown();
	m_DownsampleMatRef.Shutdown();
	m_BlurXMatRef.Shutdown();
	m_BlurYMatRef.Shutdown();
	m_CombineIntegerMatRef.Shutdown();
	m_CombineLinearFloatMatRef.Shutdown();
	m_AmbientOcclusionMatRef.Shutdown();
//	m_AOBlurMatRef.Shutdown();

}


//-----------------------------------------------------------------------------
// Set up editor types
//-----------------------------------------------------------------------------
void CIFMTool::SetCachedWorldToScreenMatrix( const VMatrix& worldToScreen )
{
	m_CachedWorldToScreenMatrix = worldToScreen;
}

const VMatrix& CIFMTool::GetCachedWorldToScreenMatrix() const
{
	return m_CachedWorldToScreenMatrix;
}

bool CMovieDoc::IsRenderingPoster() const
{
	return m_bIsRenderingPoster;
}
void CIFMTool::BeginRenderingSample( int nSample )
{
	BeginRenderingSample( nSample, 0, 0, -1, -1, 1.0f ); // Specify full viewport if none provided
}


//------------------------------------------------------------------------------------
// Clears the layoff result to black (useful for layoff which wants some black frames)
//------------------------------------------------------------------------------------
void CIFMTool::ClearToBlack()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );

	// Bind the resolving material
	AccumParams_t accParms = { m_AccumBuffSample, m_AccumBuffSample, 0.0f, true }; // true to clear
	pRenderContext->Bind( m_FourSampleResolveMatRef, &accParms );

	// Render black quad to the layoff result
	pRenderContext->PushRenderTargetAndViewport( m_LayoffResult, 0, 0, m_nLayoffWidth, m_nLayoffHeight );
	DrawResolvingQuad( m_nLayoffWidth, m_nLayoffHeight );
	pRenderContext->PopRenderTargetAndViewport();

	// Render black quad to the temp texture
	pRenderContext->PushRenderTargetAndViewport( m_TempTexture, 0, 0, m_nLayoffWidth, m_nLayoffHeight );
	DrawResolvingQuad( m_nLayoffWidth, m_nLayoffHeight );
	pRenderContext->PopRenderTargetAndViewport();

	// Render black quad to the blur texture
	pRenderContext->PushRenderTargetAndViewport( m_BlurTexture, 0, 0, m_nLayoffWidth, m_nLayoffHeight );
	DrawResolvingQuad( m_nLayoffWidth, m_nLayoffHeight );
	pRenderContext->PopRenderTargetAndViewport();

	// Render black quad to the LDR result texture
	pRenderContext->PushRenderTargetAndViewport( m_LDRResult, 0, 0, m_nLayoffWidth, m_nLayoffHeight );
	DrawResolvingQuad( m_nLayoffWidth, m_nLayoffHeight );
	pRenderContext->PopRenderTargetAndViewport();
}

//------------------------------------------------------------------------------------
// Copy from high precision intermediate surface to LDR surface
//------------------------------------------------------------------------------------
void CIFMTool::CopyFinalResultToLDRResult()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->Bind( m_LinearToGammaBltMatRef  );

	// Copy to LDR texture since someone wants to read the 8888 bits
	pRenderContext->PushRenderTargetAndViewport( m_LDRResult, 0, 0, m_nLayoffWidth, m_nLayoffHeight );
	DrawResolvingQuad( m_nLayoffWidth, m_nLayoffHeight );
	pRenderContext->PopRenderTargetAndViewport();
}

//------------------------------------------------------------------------------------
// Copy from high precision padded intermediate surface to padded temp texture
//------------------------------------------------------------------------------------
void CIFMTool::CopyFeatheredPosterResultToPaddedTemp()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->Bind( m_LinearToGammaPPMatRef[m_nCurrentPingPong]  );

	// Copy to 8888 Padded temp texture since someone wants to read the bits
	pRenderContext->PushRenderTargetAndViewport( m_PaddedTempTexture, 0, 0, m_nRenderWidth, m_nRenderHeight );
	DrawResolvingQuad( m_nRenderWidth, m_nRenderHeight );
	pRenderContext->PopRenderTargetAndViewport();
}

ConVar mat_force_tonemap_scale( "mat_force_tonemap_scale", "0.0", FCVAR_CHEAT );

//-----------------------------------------------------------------------------
// Called when we begin rendering
//-----------------------------------------------------------------------------
void CIFMTool::BeginRenderingSample( int nSample, int x, int y, int nWidth, int nHeight, float fTonemapScale, RenderTargetType_t rtType /* = SFM_RTT_DEFAULT */ )
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );

	switch ( rtType )
	{
		default:
		case SFM_RTT_DEFAULT:
			if ( nSample == 0 )				// Always start on ping-pong buffer zero
			{
				m_nCurrentPingPong = 0;
			}

			mat_force_tonemap_scale.SetValue( fTonemapScale );

			pRenderContext->PushRenderTargetAndViewport( m_AccumBuffSample, x, y, nWidth, nHeight );
			break;
		case SFM_RTT_FRONT_ND_IMAGE:
			pRenderContext->PushRenderTargetAndViewport( m_FrontNDBuffer, x, y, nWidth, nHeight );
			break;
	}
}


void CIFMTool::ComputeAmbientOcclusion( int x, int y, int nWidth, int nHeight, float fNoiseOffset, CViewSetup view, float flBias, float flStrength, float flRadius, bool bShowAmbientOcclusion, int nAOMode )
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );

	Vector4D vEyePosZnear( view.origin.x, view.origin.y, view.origin.z, view.zNear );

	VMatrix matViewProj;
	enginetools->GetWorldToScreenMatrixForView( view, &matViewProj );

	Vector vForward, vRight, vUp;
	AngleVectors( view.angles, &vForward, &vRight, &vUp );
	vForward.NormalizeInPlace();
	Vector4D vForwardOverFar;
	vForwardOverFar.x = vForward.x / view.zFar;
	vForwardOverFar.y = vForward.y / view.zFar;
	vForwardOverFar.z = vForward.z / view.zFar;
	vForwardOverFar.w = 1.0f;
	
	// Bind the ambient occlusion material
	AmbientOcclusionParams_t aoParams = { m_FrontNDBuffer, fNoiseOffset, vEyePosZnear, vForwardOverFar, view.zFar, flBias, flStrength, flRadius, matViewProj, nAOMode - 1 };
	pRenderContext->Bind( m_AmbientOcclusionMatRef, &aoParams );

	// Render resolving quad to LDR temporary buffer
	pRenderContext->PushRenderTargetAndViewport( bShowAmbientOcclusion ? m_AccumBuffSample : m_PaddedTempTexture, x, y, nWidth, nHeight );
	DrawResolvingQuad( nWidth, nHeight, view );
	pRenderContext->PopRenderTargetAndViewport();

/*
	Hook this up if we want some smart blurring after a given AO rendering

	// Bind the ambient occlusion blur material
	AOBlurParams_t aoBlurParams = { m_FrontNDBuffer, m_PaddedTempTexture, fNoiseOffset + 0.27f }; // Offset noise from above
	pRenderContext->Bind( m_AOBlurMatRef, &aoBlurParams );

	// Render resolving quad to accumulation buffer result image
	pRenderContext->PushRenderTargetAndViewport( m_AccumBuffSample, x, y, nWidth, nHeight );
	DrawResolvingQuad( nWidth, nHeight );
	pRenderContext->PopRenderTargetAndViewport();
*/

}

void CIFMTool::ResolveSamples( int nSample, DmeTime_t frametime, int x, int y, int nWidth, int nHeight, bool bShowUser, bool bComposeFloatFrame, bool bFeather, float flBloomScale, float flBloomWidth )
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );

	// Bind the resolving material
	AccumParams_t accParms = { m_AccumBuffSample, m_AccumBuffPingPong[(m_nCurrentPingPong+1)%2], 1.0f / (float) (nSample + 1.0f), false };
	pRenderContext->Bind( m_FourSampleResolveMatRef, &accParms );

	// Render resolving quad to current ping-pong buffer
	pRenderContext->PushRenderTargetAndViewport( m_AccumBuffPingPong[m_nCurrentPingPong], x, y, nWidth, nHeight );
	DrawResolvingQuad( nWidth, nHeight );
	pRenderContext->PopRenderTargetAndViewport();

	// If we want to show accumulated result to user...
	if ( bShowUser )
	{
		if ( !m_pDoc->IsRenderingPoster() )
		{
			// Downsample the HDR image into m_AccumBuffHalfSize0
			DownsampleParams_t downsampleParms = { m_AccumBuffPingPong[m_nCurrentPingPong] };							// Current resolved image
			pRenderContext->Bind( m_DownsampleMatRef, &downsampleParms );
			pRenderContext->PushRenderTargetAndViewport( m_AccumBuffHalfSize0, x, y, m_nHalfRenderWidth, m_nHalfRenderHeight );
			DrawResolvingQuad( m_nRenderWidth, m_nRenderHeight );
			pRenderContext->PopRenderTargetAndViewport();

			// Blur in X direction, into m_AccumBuffHalfSize1
			GaussParams_t blurXParms = { m_AccumBuffHalfSize0, flBloomWidth / 2.0f };		// halve the bloom width
			pRenderContext->Bind( m_BlurXMatRef, &blurXParms );
			pRenderContext->PushRenderTargetAndViewport( m_AccumBuffHalfSize1, x, y, m_nHalfRenderWidth, m_nHalfRenderHeight );
			DrawResolvingQuad( m_nHalfRenderWidth, m_nHalfRenderHeight );
			pRenderContext->PopRenderTargetAndViewport();

			// Blur in Y direction, back into m_AccumBuffHalfSize0
			GaussParams_t blurYParms = { m_AccumBuffHalfSize1, flBloomWidth / 2.0f };		// halve the bloom width
			pRenderContext->Bind( m_BlurYMatRef, &blurYParms );
			pRenderContext->PushRenderTargetAndViewport( m_AccumBuffHalfSize0, x, y, m_nHalfRenderWidth, m_nHalfRenderHeight );
			DrawResolvingQuad( m_nHalfRenderWidth, m_nHalfRenderHeight );
			pRenderContext->PopRenderTargetAndViewport();

			// From here down, we're rendering into non-guardband images

			// Combine original accumulated result with blurred image
			CombineParams_t combineParms = { m_AccumBuffPingPong[m_nCurrentPingPong], m_AccumBuffHalfSize0, flBloomScale, false };
			pRenderContext->Bind( m_CombineIntegerMatRef, &combineParms );
			pRenderContext->PushRenderTargetAndViewport( m_LayoffResult, x, y, m_nLayoffWidth, m_nLayoffHeight );
			DrawResolvingQuadInset( m_nRenderWidth, m_nRenderHeight, m_nHalfRenderWidth, m_nHalfRenderHeight, m_nGuardBandWidth, m_nGuardBandHeight, m_nHalfGuardBandWidth, m_nHalfGuardBandHeight );
			pRenderContext->PopRenderTargetAndViewport();

			//
			// TODO: get center of layoff blurred layoff buffer into blur texture
			//
		}
		else // Poster path
		{
			if ( bFeather )
			{
				// Just a blit, using the gamma curve in this material (going from float linear to LDR gamma buffer)
				CombineParams_t combineParms = { m_AccumBuffPingPong[m_nCurrentPingPong], m_AccumBuffPingPong[m_nCurrentPingPong], 0 };
				pRenderContext->Bind( m_CombineIntegerMatRef, &combineParms );

				// Blt over to other ping-pong buffer
				pRenderContext->PushRenderTargetAndViewport( m_AccumBuffPingPong[(m_nCurrentPingPong+1)%2], 0, 0, m_nRenderWidth, m_nRenderHeight );
				DrawResolvingQuad( m_nRenderWidth, m_nRenderHeight );
				pRenderContext->PopRenderTargetAndViewport();
			}
			else // traditional, non-feathering path
			{

				// Just a blit, using the gamma curve in this material (going from float linear to LDR gamma buffer)
				CombineParams_t combineParms = { m_AccumBuffPingPong[m_nCurrentPingPong], m_AccumBuffPingPong[(m_nCurrentPingPong+1)%2], 0 };
				pRenderContext->Bind( m_CombineIntegerMatRef, &combineParms );

				// Composite central subrect, of m_nRenderWidth x m_nRenderHeight image into m_nLayoffWidth x m_nLayoffHeight buffer
				pRenderContext->PushRenderTargetAndViewport( m_LayoffResult, x, y, m_nLayoffWidth, m_nLayoffHeight );
				DrawResolvingQuadInset( m_nRenderWidth, m_nRenderHeight, m_nGuardBandWidth, m_nGuardBandHeight );
				pRenderContext->PopRenderTargetAndViewport();
			}
		}
	}

	m_nCurrentPingPong = (m_nCurrentPingPong + 1) % 2;		// Flip the ping-pong buffers
}


//-----------------------------------------------------------------------------
// Called when we end rendering
//-----------------------------------------------------------------------------
void CIFMTool::EndRendering()
{
	mat_force_tonemap_scale.SetValue( 0.0f );
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->PopRenderTargetAndViewport();
}

void CIFMTool::PushFinalResult()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->PushRenderTargetAndViewport( m_LayoffResult );
}

void CIFMTool::PopFinalResult()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->PopRenderTargetAndViewport();
}

void CIFMTool::PushLDRResult()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->PushRenderTargetAndViewport( m_LDRResult );
}

void CIFMTool::PopLDRResult()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->PopRenderTargetAndViewport();
}

void CIFMTool::PushPaddedTempTexture()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->PushRenderTargetAndViewport( m_PaddedTempTexture );
}

void CIFMTool::PopPaddedTempTexture()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->PopRenderTargetAndViewport();
}

void CIFMTool::PushHDRResult()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->PushRenderTargetAndViewport( m_AccumBuffSample );
}

void CIFMTool::PopHDRResult()
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	pRenderContext->PopRenderTargetAndViewport();
}


//-----------------------------------------------------------------------------
// Composites subrect from cached low resolution glow buffer over top of
// image in m_LayoffResult.  This is called at the end of each poster tile
// rendering to add in the appropriate glow (scaled by flBloomScale)
//-----------------------------------------------------------------------------
void CIFMTool::CompositeGlowSubrect( Rect_t effectRect, Rect_t totalRect, float flBloomScale, float flBloomWidth )
{
	float flPosterAspect = ( (float) totalRect.width ) / ( (float) totalRect.height );
	float flTileAspect   = ( (float) m_nLayoffWidth ) / ( (float) m_nLayoffHeight );
	float flPosterMinX = 0.0f, flPosterMinY = 0.0f;
	float flGlowCoordX, flGlowCoordY, flGlowWidth, flGlowHeight;

	// Compute 0..1 origin for inset into glow buffer (since it's always the render size and shape)
	if ( flPosterAspect <= flTileAspect ) // Tall poster
	{
		flPosterMinX = MAX( 0, ((m_nLayoffWidth - (m_nLayoffHeight * flPosterAspect)) / 2.0f) / m_nLayoffWidth );
	}
	else // Wide poster
	{
		flPosterMinY = MAX( 0, ((m_nLayoffHeight - (m_nLayoffWidth / flPosterAspect)) / 2.0f) / m_nLayoffHeight );
	}

	float flPosterWidth  = 1.0f - ( 2.0f * flPosterMinX );
	float flPosterHeight = 1.0f - ( 2.0f * flPosterMinY );

	// 0..1 x offset of subrect into poster rect
	flGlowCoordX = flPosterWidth * ( ( (float) effectRect.x     ) / ( (float) totalRect.width ) ) + flPosterMinX;
	flGlowWidth  = flPosterWidth * ( ( (float) m_nLayoffWidth ) / ( (float) totalRect.width ) );

	// 0..1 y offset of subrect into poster rect
	flGlowCoordY = flPosterHeight * ( ( (float) effectRect.y      ) / ( (float) totalRect.height ) ) + flPosterMinY;
	flGlowHeight = flPosterHeight * ( ( (float) m_nLayoffHeight ) / ( (float) totalRect.height ) );
/*
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );

	// Combine original accumulated result with blurred image back into m_AccumBuffSample
	CombineParams_t combineParms = { m_LayoffResult, m_PosterBloomCache, flBloomScale };
	pRenderContext->Bind( m_CombineIntegerMatRef, &combineParms );
	pRenderContext->PushRenderTargetAndViewport( m_AccumBuffSample, 0, 0, m_nLayoffWidth, m_nLayoffHeight );
	DrawResolvingQuad( m_nLayoffWidth, m_nLayoffHeight, flGlowCoordX, flGlowCoordY, flGlowWidth, flGlowHeight );
	pRenderContext->PopRenderTargetAndViewport();

	// Copy combined image to final layoff surface
	pRenderContext->Bind( m_ThumbnailMatRef );
	pRenderContext->PushRenderTargetAndViewport( m_LayoffResult, 0, 0, m_nLayoffWidth, m_nLayoffHeight );
	DrawResolvingQuad( m_nLayoffWidth, m_nLayoffHeight );
	pRenderContext->PopRenderTargetAndViewport();
*/
}


//-----------------------------------------------------------------------------
// Draws a quad to resolve accumulation buffer samples as needed
//-----------------------------------------------------------------------------
void CIFMTool::DrawResolvingQuad( int nWidth, int nHeight )
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	IMesh *pMesh = pRenderContext->GetDynamicMesh();
	CMeshBuilder meshBuilder;

	// Epsilons for 1:1 texel to pixel mapping
	float fWidthEpsilon = 0.5f / ((float) nWidth);
	float fHeightEpsilon = 0.5f / ((float) nHeight);

	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

	meshBuilder.Position3f( -1.0f, 1.0f, 0.5f );	// Upper left
	meshBuilder.TexCoord2f( 0, 0.0f + fWidthEpsilon, 0.0f + fHeightEpsilon );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.Position3f( -1.0f,  -1.0f, 0.5f );	// Lower left
	meshBuilder.TexCoord2f( 0, 0.0f + fWidthEpsilon, 1.0f + fHeightEpsilon );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.Position3f( 1.0f, -1.0f, 0.5f );	// Lower right
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon, 1.0f + fHeightEpsilon );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.Position3f( 1.0f, 1.0f, 0.5f );		// Upper right
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon, 0.0f + fHeightEpsilon );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.End();
	pMesh->Draw();
}


//------------------------------------------------------------------------------------------------
// Draws a quad to resolve accumulation buffer samples as needed, including inset
//------------------------------------------------------------------------------------------------
void CIFMTool::DrawResolvingQuadInset( int nWidth, int nHeight, int nInsetW, int nInsetH )
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	IMesh *pMesh = pRenderContext->GetDynamicMesh();
	CMeshBuilder meshBuilder;

	// Epsilons for 1:1 texel to pixel mapping
	float fWidthEpsilon  = 0.5f / ((float) nWidth );
	float fHeightEpsilon = 0.5f / ((float) nHeight);
	float fWidthInset  = ((float) nInsetW) / ((float) nWidth );
	float fHeightInset = ((float) nInsetH) / ((float) nHeight);

	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

	meshBuilder.Position3f( -1.0f, 1.0f, 0.5f );	// Upper left
	meshBuilder.TexCoord2f( 0, 0.0f + fWidthEpsilon + fWidthInset, 0.0f + fHeightEpsilon + fHeightInset );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.Position3f( -1.0f,  -1.0f, 0.5f );	// Lower left
	meshBuilder.TexCoord2f( 0, 0.0f + fWidthEpsilon + fWidthInset, 1.0f + fHeightEpsilon - fHeightInset );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.Position3f( 1.0f, -1.0f, 0.5f );	// Lower right
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon - fWidthInset, 1.0f + fHeightEpsilon - fHeightInset );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.Position3f( 1.0f, 1.0f, 0.5f );		// Upper right
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon - fWidthInset, 0.0f + fHeightEpsilon + fHeightInset );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.End();
	pMesh->Draw();
}



//------------------------------------------------------------------------------------------------
// Draws a quad with two sets of texture coordinates
// accumulation buffer samples as needed, including inset
//
//------------------------------------------------------------------------------------------------
void CIFMTool::DrawResolvingQuadInset( int nWidth0, int nHeight0, int nWidth1, int nHeight1, int nInsetW0, int nInsetH0, int nInsetW1, int nInsetH1 )
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	IMesh *pMesh = pRenderContext->GetDynamicMesh();
	CMeshBuilder meshBuilder;

	// Epsilons for 1:1 texel to pixel mapping
	float fWidthEpsilon0  = 0.5f / ( (float) nWidth0  );
	float fHeightEpsilon0 = 0.5f / ( (float) nHeight0 );
	float fWidthEpsilon1  = 0.5f / ( (float) nWidth1  );
	float fHeightEpsilon1 = 0.5f / ( (float) nHeight1 );

	float fWidthInset0  = ( (float) nInsetW0 ) / ((float) nWidth0  );
	float fHeightInset0 = ( (float) nInsetH0 ) / ((float) nHeight0 );
	float fWidthInset1  = ( (float) nInsetW1 ) / ((float) nWidth1  );
	float fHeightInset1 = ( (float) nInsetH1 ) / ((float) nHeight1 );


	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

	meshBuilder.Position3f( -1.0f, 1.0f, 0.5f );	// Upper left
	meshBuilder.TexCoord2f( 0, 0.0f + fWidthEpsilon0 + fWidthInset0, 0.0f + fHeightEpsilon0 + fHeightInset0 );
	meshBuilder.TexCoord2f( 1, 0.0f + fWidthEpsilon1 + fWidthInset1, 0.0f + fHeightEpsilon1 + fHeightInset1 );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.Position3f( -1.0f,  -1.0f, 0.5f );	// Lower left
	meshBuilder.TexCoord2f( 0, 0.0f + fWidthEpsilon0 + fWidthInset0, 1.0f + fHeightEpsilon0 - fHeightInset0 );
	meshBuilder.TexCoord2f( 1, 0.0f + fWidthEpsilon1 + fWidthInset1, 1.0f + fHeightEpsilon1 - fHeightInset1 );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.Position3f( 1.0f, -1.0f, 0.5f );	// Lower right
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon0 - fWidthInset0, 1.0f + fHeightEpsilon0 - fHeightInset0 );
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon1 - fWidthInset1, 1.0f + fHeightEpsilon1 - fHeightInset1 );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.Position3f( 1.0f, 1.0f, 0.5f );		// Upper right
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon0 - fWidthInset0, 0.0f + fHeightEpsilon0 + fHeightInset0 );
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon1 - fWidthInset1, 0.0f + fHeightEpsilon1 + fHeightInset1 );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 1>();

	meshBuilder.End();
	pMesh->Draw();
}


//------------------------------------------------------------------------------------------------
// Draws a quad with two sets of texture coordinates:
//  tex coord 0 spans the texture of nWidth0 x nHeight0 with 1:1 texel to pixel mapping
//  tex coord 1 is already in 0..1 range and specifies subrect completely (origin and dimensions)
//------------------------------------------------------------------------------------------------
void CIFMTool::DrawResolvingQuad( int nWidth0, int nHeight0, float fX1, float fY1, float fWidth1, float fHeight1 )
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	IMesh *pMesh = pRenderContext->GetDynamicMesh();
	CMeshBuilder meshBuilder;

	// Epsilons for 1:1 texel to pixel mapping
	float fWidthEpsilon0  = 0.5f / ((float) nWidth0 );
	float fHeightEpsilon0 = 0.5f / ((float) nHeight0);

	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

	meshBuilder.Position3f( -1.0f, 1.0f, 0.5f );	// Upper left
	meshBuilder.TexCoord2f( 0, 0.0f + fWidthEpsilon0, 0.0f + fHeightEpsilon0 );
	meshBuilder.TexCoord2f( 1, fX1, fY1 );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 2>();

	meshBuilder.Position3f( -1.0f,  -1.0f, 0.5f );	// Lower left
	meshBuilder.TexCoord2f( 0, 0.0f + fWidthEpsilon0, 1.0f + fHeightEpsilon0 );
	meshBuilder.TexCoord2f( 1, fX1, fY1 + fHeight1);
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 2>();

	meshBuilder.Position3f( 1.0f, -1.0f, 0.5f );	// Lower right
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon0, 1.0f + fHeightEpsilon0 );
	meshBuilder.TexCoord2f( 1, fX1 + fWidth1, fY1 + fHeight1 );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 2>();

	meshBuilder.Position3f( 1.0f, 1.0f, 0.5f );		// Upper right
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon0, 0.0f + fHeightEpsilon0 );
	meshBuilder.TexCoord2f( 1, fX1 + fWidth1, fY1 );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 2>();

	meshBuilder.End();
	pMesh->Draw();
}


//-----------------------------------------------------------------------------
// Draws a quad to resolve kick off ambient occlusion processing
//-----------------------------------------------------------------------------
void CIFMTool::DrawResolvingQuad( int nWidth, int nHeight, CViewSetup view )
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	IMesh *pMesh = pRenderContext->GetDynamicMesh();
	CMeshBuilder meshBuilder;

	// Epsilons for 1:1 texel to pixel mapping
	float fWidthEpsilon  = 0.5f / ((float) nWidth);
	float fHeightEpsilon = 0.5f / ((float) nHeight);

	float flFovX = view.fov;
	float flFovY = CalcFovY( flFovX, view.m_flAspectRatio );

	// Far plane quad
	Vector vForward, vRight, vUp;
	AngleVectors( view.angles, &vForward, &vRight, &vUp );
	vForward *= view.zFar;
	vRight *= view.zFar * tan( DEG2RAD( 0.5f * flFovX ) );
	vUp *= view.zFar * tan( DEG2RAD( 0.5f * flFovY ) );
	Vector vFarUpperLeft  = vForward + vUp - vRight;
	Vector vFarLowerLeft  = vForward - vUp - vRight;
	Vector vFarUpperRight = vForward + vUp + vRight;
	Vector vFarLowerRight = vForward - vUp + vRight;

	Vector vSubrectFarUpperLeft  = vFarUpperLeft;
	Vector vSubrectFarLowerLeft  = vFarLowerLeft;
	Vector vSubrectFarUpperRight = vFarUpperRight;
	Vector vSubrectFarLowerRight = vFarLowerRight;

	// Handle off-center subrect projections, as in poster rendering
	// This is just a pair of trilerps on the far plane in order to pull in the far
	// corners of the frustum according to the subrect specified by the offcenter projection
	if ( view.m_bOffCenter )
	{
		// Pull vectors in from the left/right according to subrect
		vSubrectFarUpperLeft  = vFarUpperLeft * ( 1.0f - view.m_flOffCenterLeft ) + vFarUpperRight * view.m_flOffCenterLeft;
		vSubrectFarUpperRight = vFarUpperLeft * ( 1.0f - view.m_flOffCenterRight ) + vFarUpperRight * view.m_flOffCenterRight;
		vSubrectFarLowerLeft  = vFarLowerLeft * ( 1.0f - view.m_flOffCenterLeft ) + vFarLowerRight * view.m_flOffCenterLeft;
		vSubrectFarLowerRight = vFarLowerLeft * ( 1.0f - view.m_flOffCenterRight ) + vFarLowerRight * view.m_flOffCenterRight;

		// Pull vectors in from the top/bottom according to subrect
		Vector vTempSubrectFarUpperLeft = vSubrectFarUpperLeft;
		vSubrectFarUpperLeft  = vSubrectFarUpperLeft * view.m_flOffCenterTop + vSubrectFarLowerLeft * ( 1.0f - view.m_flOffCenterTop );
		Vector vTempSubrectFarUpperRight = vSubrectFarUpperRight;
		vSubrectFarUpperRight = vSubrectFarUpperRight * view.m_flOffCenterTop + vSubrectFarLowerRight * ( 1.0f - view.m_flOffCenterTop );

		vSubrectFarLowerLeft  = vSubrectFarLowerLeft  * ( 1.0f - view.m_flOffCenterBottom ) + vTempSubrectFarUpperLeft  * view.m_flOffCenterBottom;
		vSubrectFarLowerRight = vSubrectFarLowerRight * ( 1.0f - view.m_flOffCenterBottom ) + vTempSubrectFarUpperRight * view.m_flOffCenterBottom;
	}						  

	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

	meshBuilder.Position3f( -1.0f, 1.0f, 0.5f );	// Upper left
	meshBuilder.TexCoord2f( 0, 0.0f + fWidthEpsilon, 0.0f + fHeightEpsilon );
	meshBuilder.TexCoord3fv( 1, vSubrectFarUpperLeft.Base() );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 2>();

	meshBuilder.Position3f( -1.0f,  -1.0f, 0.5f );	// Lower left
	meshBuilder.TexCoord2f( 0, 0.0f + fWidthEpsilon, 1.0f + fHeightEpsilon );
	meshBuilder.TexCoord3fv( 1, vSubrectFarLowerLeft.Base() );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 2>();

	meshBuilder.Position3f( 1.0f, -1.0f, 0.5f );	// Lower right
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon, 1.0f + fHeightEpsilon );
	meshBuilder.TexCoord3fv( 1, vSubrectFarLowerRight.Base() );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 2>();

	meshBuilder.Position3f( 1.0f, 1.0f, 0.5f );		// Upper right
	meshBuilder.TexCoord2f( 0, 1.0f + fWidthEpsilon, 0.0f + fHeightEpsilon );
	meshBuilder.TexCoord3fv( 1, vSubrectFarUpperRight.Base() );
	meshBuilder.AdvanceVertexF<VTX_HAVEPOS, 2>();

	meshBuilder.End();
	pMesh->Draw();
}



//-----------------------------------------------------------------------------
// Material used to preview the engine
//-----------------------------------------------------------------------------
IMaterial *CIFMTool::GetPreviewMaterial()
{
	return m_BltMatRef;
}

IMaterial *CIFMTool::GetThumbnailMaterial()
{
	return m_ThumbnailMatRef;
}

ITexture *CIFMTool::GetTempTexture()
{
	return m_TempTexture;
}

ITexture *CIFMTool::GetBlurTexture()
{
	return m_BlurTexture;
}

ITexture *CIFMTool::GetPaddedTempTexture()
{
	return m_PaddedTempTexture;
}

ITexture *CIFMTool::GetLDRResultTexture()
{
	return m_LayoffResult;
}

ITexture *CIFMTool::GetAccumSampleTexture()
{
	return m_AccumBuffSample;
}

void CIFMTool::GetPreviewSize( int *w, int *h )	const
{
	*w = m_nRenderWidth;
	*h = m_nRenderHeight;
}

void CIFMTool::GetLayoffSize( int *w, int *h )	const
{
	*w = m_nLayoffWidth;
	*h = m_nLayoffHeight;
}

void CIFMTool::GetGuardbandSize( int *w, int *h )	const
{
	*w = m_nGuardBandWidth;
	*h = m_nGuardBandHeight;
}

bool CIFMTool::IsEngineWindowVisible()
{
	return IsVisible();
}

HDRType_t CIFMTool::GetHDRMode()
{
	return m_HDRMode;
}


//-----------------------------------------------------------------------------
// Returns the root tool panel
//-----------------------------------------------------------------------------
