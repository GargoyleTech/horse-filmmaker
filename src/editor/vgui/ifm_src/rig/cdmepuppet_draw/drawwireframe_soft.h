// Local soft view for CDmePuppet::DrawWireFrame (stock 0x23d280). Read-only use of animation_logic/dmepuppet.h
// and of the 0x2436b0 lane's soft view (which declares CDmePuppet_Draw::DrawWireFrame).
#ifndef BIGFN_23D280_DRAWWIREFRAME_SOFT_H
#define BIGFN_23D280_DRAWWIREFRAME_SOFT_H
#pragma once

#include "tier1/utlvector.h"
#include "../cdmepuppet/drawmodel_soft.h"
#include "istudiorender.h"

// DECOMP: soft
// stock 0x10f2e740 ?s_Triangles@CDmePuppet@@1UGetTriangles_Output_t@@A (protected static, not in dmepuppet.h)
extern GetTriangles_Output_t g_PuppetTriangles_f2e740;
// DECOMP: endsoft

#endif
