#pragma once

#include "mathlib/vmatrix.h"
#include "view_shared.h"

struct SfmCsmCascade
{
	CViewSetup view;
	VMatrix worldToTexture; // Per-texture UV and depth, all in [0,1], before receiver bias.
};

// Direction points along the sun's rays. The caller supplies three depth targets
// of the same square resolution and uses UV bounds to select the finest cascade.
bool SfmFitCsm( const CViewSetup &view, const Vector &direction, float distance,
                int resolution, SfmCsmCascade *cascades );
