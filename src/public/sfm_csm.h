#pragma once
#include "renderparm.h"
#include "tier1/convar.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/itexture.h"
#include "mathlib/vmatrix.h"

// Use the queued rendering parameters so view boundaries and draws stay in
// order on the render thread without changing the material interface ABI.
inline void SfmBindCsm( IMatRenderContext *ctx, ITexture **depth, const VMatrix *matrices,
                        const Vector &direction, const Vector &color, float debug = 0 )
{
    for ( int i = 0; i < 3; ++i )
    {
        ctx->SetTextureRenderingParameter( TEXTURE_RENDERPARM_CSM_FIRST + i, depth[i] );
        for ( int col = 0; col < 4; ++col )
            ctx->SetVectorRenderingParameter( VECTOR_RENDERPARM_CSM_FIRST + i * 4 + col,
                Vector( matrices[i][0][col], matrices[i][1][col], matrices[i][2][col] ) );
    }
    ctx->SetVectorRenderingParameter( VECTOR_RENDERPARM_CSM_SUN, color );
    ctx->SetVectorRenderingParameter( VECTOR_RENDERPARM_CSM_DIRECTION, direction );
    ctx->SetVectorRenderingParameter( VECTOR_RENDERPARM_CSM_SETTINGS,
        Vector( 1.f / depth[0]->GetActualWidth(), 0.00015f, debug ) );
    ConVarRef data( "sfm_csm_map_data", true );
    ctx->SetIntRenderingParameter( INT_RENDERPARM_CSM_ENABLED, data.IsValid() ? data.GetInt() : 0 );
}

inline void SfmUnbindCsm( IMatRenderContext *ctx )
{
    ctx->SetIntRenderingParameter( INT_RENDERPARM_CSM_ENABLED, 0 );
    for ( int i = 0; i < 3; ++i )
        ctx->SetTextureRenderingParameter( TEXTURE_RENDERPARM_CSM_FIRST + i, NULL );
}
