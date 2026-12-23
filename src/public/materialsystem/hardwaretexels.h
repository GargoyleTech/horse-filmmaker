#ifndef HARDWARETEXELS_H
#define HARDWARETEXELS_H

#include "tier0/basetypes.h"
#include "tier1/strtools.h"

// Little-endian texelslighting_<static prop index>.ppl in the map pak.
// Texels for each strip group are stored largest mip first.
namespace HardwareTexels
{
	enum { VERSION = 0 };
	inline void FileName( char *pName, int nSize, int nPropIndex )
	{
		V_snprintf( pName, nSize, "texelslighting_%d.ppl", nPropIndex );
	}

	struct FileHeader_t
	{
		uint32 m_nVersion;
		uint32 m_nChecksum;
		uint32 m_nTexelFormat;
		uint32 m_nMeshes;
		uint32 m_nReserved[4];
	};

	struct MeshHeader_t
	{
		uint32 m_nLod;
		uint32 m_nOffset;
		uint32 m_nBytes;
		uint32 m_nWidth;
		uint32 m_nHeight;
		uint32 m_nReserved[3];
	};

	COMPILE_TIME_ASSERT( sizeof( FileHeader_t ) == 32 );
	COMPILE_TIME_ASSERT( sizeof( MeshHeader_t ) == 32 );
}

#endif
