// Local soft view for CDmePuppet::DrawModel (stock 0x2436b0). Read-only use of the animation_logic lane's
// dmepuppet.h; the helper classes below repeat the soft views of dmepuppet_eyeballs.cpp / dmepuppet_matvars.cpp.
#ifndef BIGFN_2436B0_DRAWMODEL_SOFT_H
#define BIGFN_2436B0_DRAWMODEL_SOFT_H
#pragma once

#include "tier1/utlvector.h"
#include "animation_logic/dmepuppet.h"
#include "tier1/utlmap.h"

class IMaterial;
struct DrawModelInfo_t;
typedef CUtlMap< IMaterial *, float > PuppetEyeballMap_t;

// DECOMP: soft
class CDmePuppet_Eyeballs : public CDmePuppet
{
public:
	void Unk_2434f0( float flScale, PuppetEyeballMap_t &eyeballRadii );	// 0x2434f0
};
class CDmePuppet_MatVars : public CDmePuppet
{
public:
	void Unk_23e3e0( const CUtlVector< DmElementHandle_t > &materials, const CUtlVector< DmElementHandle_t > *pOverrides );	// 0x23e3e0
};
class CDmePuppet_Draw : public CDmePuppet
{
public:
	int DrawWireFrame( DrawModelInfo_t &info, matrix3x4_t *pBoneToWorld, const Vector &modelOrigin, const Vector &color );	// 0x23d280
};
class CDmeGameSprite;
// stock 0xf0750: CDmeGameSprite render mode getter (mov eax,[ecx+0xb0]); the fact table's
// ?GetRenderMode@CDmeGameSprite@@QBEHXZ (0x1dee00, source-2007 layout) is a different copy
class CDmeGameSprite_Soft
{
public:
	int GetRenderMode_f0750() const;	// 0xf0750
};
float Unk_23eee0( CDmeDag *pDag );									// 0x23eee0 (dag transform "scale")
void ScaleMatrixRotation_7fd50( matrix3x4_t *pMatrix, float flScale );	// 0x7fd50
// DECOMP: endsoft

class ConVar;
extern ConVar sfm_drawpuppetbbox;			// stock 0x10f31860
extern ConVar sfm_drawpuppetwireframe;		// stock 0x10f318b8
extern ConVar sfm_drawpuppetbones;			// stock 0x10f31910
extern ConVar sfm_drawpuppetmodels;			// stock 0x10f31968

#endif
