#include "cbase.h"
#include <float.h>
#include "ivrenderview.h"
#include "sfm_csm_fit.h"
#include "tier0/memdbgon.h"

namespace
{
// CS:GO's CCSMParallelSplit default is 94% logarithmic and 6% linear.
float SplitDistance( int split, float nearPlane, float farPlane, bool ortho )
{
	if ( split == 3 )
		return farPlane;
	const float t = split / 3.0f;
	const float linear = nearPlane + ( farPlane - nearPlane ) * t;
	if ( ortho )
		return linear;
	const float logarithmic = nearPlane * powf( farPlane / nearPlane, t );
	return MIN( farPlane, logarithmic * 0.94f + linear * 0.06f + 0.1f );
}

struct CascadeFit
{
	float x, y, halfSize;
};

// Snap *absolute* light-space coordinates, so panning the shot only moves
// the shadow grid by whole pairs of texels, even on the negative axes.
float SnapCenter( float center, float texel )
{
	const float step = 2.0f * texel;
	return floorf( center / step + 0.5f ) * step;
}
}

bool SfmFitCsm( const CViewSetup &view, const Vector &direction, float distance,
                int resolution, SfmCsmCascade *cascades )
{
	if ( !render || !cascades || resolution < 16 || !direction.IsValid() ||
	     direction.LengthSqr() < 1e-8f || view.width <= 0 || view.height <= 0 )
		return false;

	const float nearPlane = view.m_bOrtho ? view.zNear : MAX( view.zNear, 0.125f );
	const float farPlane = MIN( view.zFar, distance );
	const float aspect = view.m_flAspectRatio > 0 ? view.m_flAspectRatio : float( view.width ) / view.height;
	if ( !( farPlane > nearPlane ) || ( !view.m_bOrtho && !( view.fov > 0 && view.fov < 180 ) ) )
		return false;

	// Fit the full film gate. SFM's off-center projection describes a tile or
	// an individual jitter sample, so including it would move the shadow grid.
	const float slope = view.m_bOrtho ? 0.0f : tanf( DEG2RAD( view.fov * 0.5f ) );
	matrix3x4_t cameraToWorld;
	if ( view.m_bCustomViewMatrix )
		MatrixInvert( view.m_matCustomViewMatrix, cameraToWorld );
	else
		AngleMatrix( view.angles, view.origin, cameraToWorld );

	QAngle angles;
	VectorAngles( direction, angles );
	Vector forward, right, up;
	AngleVectors( angles, &forward, &right, &up );

	CascadeFit fit[3];
	float minDepth = FLT_MAX, maxDepth = -FLT_MAX;
	float start = nearPlane;
	for ( int i = 0; i < 3; ++i )
	{
		const float end = SplitDistance( i + 1, nearPlane, farPlane, view.m_bOrtho );
		Vector corners[8];
		float longestSqr = 0;
		float minX = FLT_MAX, minY = FLT_MAX, maxX = -FLT_MAX, maxY = -FLT_MAX;
		for ( int j = 0; j < 8; ++j )
		{
			const float z = ( j & 4 ) ? end : start;
			const float x = view.m_bOrtho ? ( ( j & 1 ) ? view.m_OrthoRight : view.m_OrthoLeft )
			                              : ( ( j & 1 ) ? z : -z ) * slope;
			const float y = view.m_bOrtho ? ( ( j & 2 ) ? view.m_OrthoBottom : view.m_OrthoTop )
			                              : ( ( j & 2 ) ? z : -z ) * slope / aspect;
			// Game coordinates are forward, left, up. Measure diagonals in
			// camera space to keep the footprint independent of camera rotation.
			corners[j].Init( z, -x, y );
			for ( int k = 0; k < j; ++k )
			{
				const float d = ( corners[j] - corners[k] ).LengthSqr();
				longestSqr = MAX( longestSqr, d );
			}

			Vector point;
			VectorTransform( corners[j], cameraToWorld, point );
			const float sx = DotProduct( point, right );
			const float sy = DotProduct( point, up );
			const float depth = DotProduct( point, forward );
			minX = MIN( minX, sx );
			maxX = MAX( maxX, sx );
			minY = MIN( minY, sy );
			maxY = MAX( maxY, sy );
			minDepth = MIN( minDepth, depth );
			maxDepth = MAX( maxDepth, depth );
		}

		// Reserve four texels on each edge for rounding and filtered lookups.
		const float diagonal = ceilf( sqrtf( longestSqr ) * 100.0f ) * 0.01f;
		if ( !( diagonal > 0 ) )
			return false;
		const float texel = diagonal / ( resolution - 8 );
		fit[i].halfSize = 0.5f * resolution * texel;
		fit[i].x = SnapCenter( 0.5f * ( minX + maxX ), texel );
		fit[i].y = SnapCenter( 0.5f * ( minY + maxY ), texel );
		start = end;
	}

	// A common Z range allows the same depth comparison across a transition.
	// Extrude toward the sun to include blockers outside the camera frustum.
	const float casterReach = MAX( 2000.0f, farPlane );
	const float eyeDepth = floorf( minDepth - casterReach ) - 1.0f;
	const float depthRange = ceilf( maxDepth ) + 1.0f - eyeDepth;
	const float offset = 0.5f + 0.5f / resolution;
	const VMatrix clipToTexture( 0.5f, 0, 0, offset,
	                             0, -0.5f, 0, offset,
	                             0, 0, 1, 0,
	                             0, 0, 0, 1 );
	for ( int i = 0; i < 3; ++i )
	{
		CViewSetup &shadow = cascades[i].view;
		shadow = CViewSetup();
		shadow.x = shadow.y = 0;
		shadow.width = shadow.height = resolution;
		shadow.m_flAspectRatio = 1.0f;
		shadow.m_bOrtho = true;
		shadow.m_OrthoLeft = shadow.m_OrthoTop = -fit[i].halfSize;
		shadow.m_OrthoRight = shadow.m_OrthoBottom = fit[i].halfSize;
		shadow.fov = shadow.fovViewmodel = 90.0f;
		shadow.angles = angles;
		shadow.origin = right * fit[i].x + up * fit[i].y + forward * eyeDepth;
		shadow.zNear = shadow.zNearViewmodel = 1.0f;
		shadow.zFar = shadow.zFarViewmodel = depthRange;
		shadow.m_bDoBloomAndToneMapping = false;
		shadow.m_nMotionBlurMode = MOTION_BLUR_DISABLE;

		// Use the exact projection that Push3DView will render, including the
		// engine's ortho top/bottom convention, then apply D3D9 texel centers.
		VMatrix worldToView, projection, worldToClip, worldToPixels;
		render->GetMatricesForView( shadow, &worldToView, &projection, &worldToClip, &worldToPixels );
		MatrixMultiply( clipToTexture, worldToClip, cascades[i].worldToTexture );
	}
	return true;
}
