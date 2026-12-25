#pragma once

// CS:GO's LUMP_MAP_FLAGS controls both the luxel format and the stride
// between successive light styles. Keep this outside the shared brush ABI.
struct CsmLightmapLayout
{
	enum { ALPHA = 0x04, ALPHA_3 = 0x10, STYLE_PLANES = 0x40 };
	unsigned flags;
	int lumpBytes;

	bool HasSun() const { return (flags & ALPHA) != 0; }
	bool HasBasis() const { return (flags & ALPHA_3) != 0; }
	bool Interleaved() const { return HasSun() && (flags & STYLE_PLANES) != 0; }
};

extern CsmLightmapLayout g_CsmLightmaps;
