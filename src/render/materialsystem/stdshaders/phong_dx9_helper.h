//========= Copyright (c) 1996-2008, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef PHONG_DX9_HELPER_H
#define PHONG_DX9_HELPER_H

#include <string.h>

#include "vertexlitgeneric_dx9_helper.h"
#include "shaderlib/commandbuilder.h"

//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class CBaseVSShader;
class IMaterialVar;
class IShaderDynamicAPI;
class IShaderShadow;

//-----------------------------------------------------------------------------
// A material can switch between the vertex lit and the phong path from one draw
// to the next (its $phong var changed), so both paths share one context
//-----------------------------------------------------------------------------
class CVertexLitGeneric_DX9_Context : public CBasePerMaterialContextData
{
public:
	CVertexLitGeneric_DX9_Context() : m_hEnvmap( (ShaderAPITextureHandle_t)-1 ) {}

	CCommandBufferBuilder< CFixedCommandStorageBuffer< 800 > > m_SemiStaticCmdsOut;

	// The envmap that the phong path recorded, -1 if it did not record yet
	ShaderAPITextureHandle_t m_hEnvmap;
};

void InitParamsPhong_DX9( CBaseVSShader *pShader, IMaterialVar** params, const char *pMaterialName, VertexLitGeneric_DX9_Vars_t &info );
void InitPhong_DX9( CBaseVSShader *pShader, IMaterialVar** params, VertexLitGeneric_DX9_Vars_t &info );
void DrawPhong_DX9( CBaseVSShader *pShader, IMaterialVar** params, IShaderDynamicAPI *pShaderAPI, IShaderShadow* pShaderShadow,
				  VertexLitGeneric_DX9_Vars_t &info, VertexCompressionType_t vertexCompression, CBasePerMaterialContextData **pContextDataPtr );

inline void ClampDetailBlendModeAndWarn( int &nDetailBlendMode, int nMin, int nMax )
{
	if ( nDetailBlendMode < nMin || nDetailBlendMode > nMax )
	{
		Warning( "========================================================================\n" );
		Warning( "========================================================================\n" );
		Warning( "========================================================================\n" );
		Warning( "Material uses an out of range $detailblendmode of %d. Should be in [%d,%d].\nGive a programmer a repro case, or look at your modified vmt files\n", nDetailBlendMode, nMin, nMax );
		Warning( "========================================================================\n" );
		Warning( "========================================================================\n" );
		Warning( "========================================================================\n" );
		nDetailBlendMode = 0;
	}
}

#endif // PHONG_DX9_HELPER_H
