//========= Checks the solids of a .phy file or a map before vphysics sees them =========//

#ifndef VCOLLIDE_CHECK_H
#define VCOLLIDE_CHECK_H
#ifdef _WIN32
#pragma once
#endif

#include <string.h>
#include "tier0/platform.h"
#include "tier1/utlvector.h"

// Below 1e7 (meters). Compares the bits, because /fp:fast ignores NaN.
inline bool VCollideFloatIsValid( const char *pFloat )
{
	unsigned int nBits;
	memcpy( &nBits, pFloat, sizeof( nBits ) );
	return ( nBits & 0x7fffffff ) < 0x4b189680;
}

// 1e-12 to 1e12, the games have 2e-6 to 3e7: it grows with the square of the size, and vphysics divides by it.
// No axis of a real body has more than the other two together (0.5 of the sum).
inline bool VCollideInertiaIsValid( const char *pInertia )
{
	int bits[3];
	float inertia[3];
	memcpy( bits, pInertia, sizeof( bits ) );
	memcpy( inertia, pInertia, sizeof( inertia ) );
	const float flMost = 0.6f * ( inertia[0] + inertia[1] + inertia[2] );
	for ( int i = 0; i < 3; i++ )
	{
		if ( bits[i] < 0x2b8cbccc || bits[i] > 0x5368d4a5 || inertia[i] > flMost )
			return false;
	}
	return true;
}

// A solid is an IVP_Compact_Surface: a header of 48 bytes, the convex pieces with their triangles, their points, and a tree
// of 28-byte nodes at the end. The surface is only aligned to 4 bytes here. vphysics follows all the offsets in it unchecked.
inline bool VCollideTreeFits( const char *pSurface, int nSize )
{
	// Center of mass, inertia and radius
	if ( !VCollideFloatIsValid( pSurface ) || !VCollideFloatIsValid( pSurface + 4 ) || !VCollideFloatIsValid( pSurface + 8 ) ||
		 !VCollideInertiaIsValid( pSurface + 12 ) || !VCollideFloatIsValid( pSurface + 24 ) )
		return false;

	int nRoot;
	memcpy( &nRoot, pSurface + 32, sizeof( nRoot ) );
	if ( nRoot < 48 || nRoot > nSize - 28 || nRoot % 16 || ( nSize - nRoot ) % 28 )
		return false;

	const int nNodes = ( nSize - nRoot ) / 28;
	int64 nLeft = nRoot - 48;		// bytes of the pieces, none of them is used twice
	CUtlVector< int > todo, depth;	// vphysics walks the tree recursively. The deepest one of the games has 21 levels
	todo.AddToTail( nRoot );
	depth.AddToTail( 1 );
	for ( int nSeen = 0; todo.Count() > 0; nSeen++ )
	{
		const int nNode = todo.Tail();
		const int nDepth = depth.Tail();
		todo.RemoveMultipleFromTail( 1 );
		depth.RemoveMultipleFromTail( 1 );
		if ( nSeen >= nNodes || nDepth > 256 || nNode < nRoot || nNode > nSize - 28 || ( nNode - nRoot ) % 28 )
			return false;

		int node[2];		// offsets of the right child (the left one follows this node) and of the convex piece
		memcpy( node, pSurface + nNode, sizeof( node ) );
		if ( node[0] )
		{
			todo.AddToTail( nNode + 28 );
			todo.AddToTail( (int)( (unsigned int)nNode + (unsigned int)node[0] ) );
			depth.AddToTail( nDepth + 1 );
			depth.AddToTail( nDepth + 1 );
			if ( !node[1] )
				continue;
		}

		const int64 nLedge = (int64)nNode + node[1];
		if ( nLedge < 48 || nLedge > nRoot - 16 || nLedge % 16 )
			return false;

		int piece[3];		// offsets of the points and of the node, flags (4: compact, 1: the node has children) and size
		short nTriangles;
		memcpy( piece, pSurface + nLedge, sizeof( piece ) );
		memcpy( &nTriangles, pSurface + nLedge + 12, sizeof( nTriangles ) );
		const int nPoints = piece[0];
		const int64 nFirstPoint = nLedge + nPoints, nSizeOfPiece = 16 * (int64)( (unsigned int)piece[2] >> 8 );
		nLeft -= 16 + 16 * (int64)nTriangles;
		if ( nTriangles <= 0 || nLedge + 16 + 16 * (int64)nTriangles > nRoot || nPoints % 16 || nFirstPoint < 48 || nLeft < 0 ||
			 ( piece[2] & 15 ) != ( node[0] ? 5 : 4 ) || ( node[0] && nLedge + piece[1] != nNode ) || nLedge + nSizeOfPiece > nRoot )
			return false;

		// A triangle is a header and three edges, 4 bytes each
		for ( int i = 0; i < 4 * nTriangles; i++ )
		{
			unsigned int nEdge, nOther;		// point: 16 bits, signed distance to the opposite edge: 15 bits, virtual: 1 bit
			memcpy( &nEdge, pSurface + nLedge + 16 + 4 * i, sizeof( nEdge ) );
			if ( !node[0] && nEdge >> 31 )	// only pieces around other pieces have virtual triangles and edges
				return false;
			if ( i % 4 == 0 )		// the header has its own number and the one of the triangle behind it, the lower 12 bits of each
			{
				if ( (int)( nEdge & 0xfff ) != ( i / 4 & 0xfff ) || (int)( nEdge >> 12 & 0xfff ) >= nTriangles )
					return false;
				continue;
			}
			const int nOpposite = i + ( (int)( nEdge << 1 ) >> 17 );
			if ( nFirstPoint + 16 * (int64)( ( nEdge & 0xffff ) + 1 ) > nRoot || nOpposite < 0 || nOpposite >= 4 * nTriangles || nOpposite % 4 == 0 )
				return false;

			// The opposite edge has to lead back to this one, else vphysics walks around a point forever
			memcpy( &nOther, pSurface + nLedge + 16 + 4 * nOpposite, sizeof( nOther ) );
			const char *pPoint = pSurface + nFirstPoint + 16 * (int64)( nEdge & 0xffff );
			if ( nOpposite + ( (int)( nOther << 1 ) >> 17 ) != i ||
				 !VCollideFloatIsValid( pPoint ) || !VCollideFloatIsValid( pPoint + 4 ) || !VCollideFloatIsValid( pPoint + 8 ) )
				return false;
		}
	}
	return true;
}

// vphysics ends the program when the sizes in a solid don't agree, and returns no solid for a kind it doesn't know.
inline bool VCollideSolidIsValid( const char *pSolid, int nSize )
{
	int header[7];		// mark, version and kind, surface size, ...
	int surface[12];	// byte size in the upper 24 bits of [7], root of the tree in [8], mark in [11] (0 in the oldest files)
	if ( nSize < (int)sizeof( surface ) )
		return false;

	memcpy( header, pSolid, sizeof( header ) );
	const bool bHasHeader = header[0] == ( 'V' | 'P' << 8 | 'H' << 16 | 'Y' << 24 );
	if ( bHasHeader )
	{
		const int nKind = header[1] >> 16;
		if ( nKind == 1 )
			return true;	// MOPP, only in a few maps: loads as no solid
		pSolid += sizeof( header );
		nSize -= sizeof( header );
		if ( nKind != 0 || header[2] != nSize || nSize < (int)sizeof( surface ) )
			return false;
	}

	memcpy( surface, pSolid, sizeof( surface ) );
	return ( (unsigned int)surface[7] >> 8 ) == (unsigned int)nSize &&
		   ( bHasHeader || surface[11] == 0 || surface[11] == ( 'I' | 'V' << 8 | 'P' << 16 | 'S' << 24 ) ) &&
		   VCollideTreeFits( pSolid, nSize );
}

// VCollideLoad takes the size in front of each solid as it is stored in the file.
inline bool VCollideSolidsFit( const char *pBuffer, int nBufferSize, int nSolidCount )
{
	for ( int i = 0; i < nSolidCount; i++ )
	{
		int nSize;
		if ( nBufferSize < (int)sizeof( nSize ) )
			return false;
		memcpy( &nSize, pBuffer, sizeof( nSize ) );
		nBufferSize -= sizeof( nSize );
		if ( nSize < 0 || nSize > nBufferSize || !VCollideSolidIsValid( pBuffer + sizeof( nSize ), nSize ) )
			return false;
		pBuffer += sizeof( nSize ) + nSize;
		nBufferSize -= nSize;
	}
	return nSolidCount >= 0;
}

#endif // VCOLLIDE_CHECK_H
