#pragma once

#include "mathlib/vector.h"

struct SfmCsmSun
{
	Vector direction; // Unit direction in which the sunlight travels.
	Vector color;     // Linear RGB including CS:GO's 3x lightmap alpha decode.
	float distance;   // Last cascade distance in Source units.
};

// Returns false unless the loaded BSP contains CS:GO sunlight and a usable sun.
bool SfmGetCsmSun( SfmCsmSun &sun );
