#pragma once

#include <stdint.h>

namespace SfmTf
{
    struct WeaponPaint
    {
        int kit = -1;
        int item = 0;
        float wear = 0;
        uint64_t seed = 0;
    };

    // EconWear_ToIntCategory uses inclusive upper bounds.
    inline int wearCategory(float wear)
    {
        return wear <= 0.2f ? 1 : wear <= 0.4f ? 2 : wear <= 0.6f ? 3 : wear <= 0.8f ? 4 : 5;
    }
}
