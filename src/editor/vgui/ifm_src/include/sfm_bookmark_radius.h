#pragma once
#include "tier0/icommandline.h"

// Zero preserves each editor's historical hit box.
inline int SfmBookmarkRadius()
{
    static const int radius = CommandLine()->ParmValue( "-sfm_bookmark_radius", 0 );
    return radius < 1 ? 0 : radius > 24 ? 24 : radius;
}
