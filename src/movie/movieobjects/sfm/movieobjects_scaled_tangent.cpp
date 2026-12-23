#include "mathlib/vector.h"

// Name describes observed use by the Vector and QAngle smooth-delete paths.
Vector ComputeScaledTangent(Vector base, Vector start, Vector end,
                            int t0, int t1, int t2, int t3)
{
    return base + ((end - start) * (1.0f / ((t2 - t1) * 0.0001f))) * ((t3 - t0) * 0.0001f);
}
