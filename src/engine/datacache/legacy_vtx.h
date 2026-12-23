// Source SDK 2013 and SFM both use VTX version 7. The former omits the
// two topology fields on every group and strip, even on some v49 MDLs.
// Use the table boundaries written by StudioMDL, not the model version.
namespace LegacyVtx
{
using namespace OptimizedModel;
enum { GroupBytes = 25, StripBytes = 27 };
static_assert( offsetof( StripGroupHeader_t, numTopologyIndices ) == GroupBytes, "VTX group layout" );
static_assert( offsetof( StripHeader_t, numTopologyIndices ) == StripBytes, "VTX strip layout" );

static bool Fits( int bytes, int base, int offset, int count, int stride )
{
	return offset >= 0 && offset <= bytes - base && count >= 0 && count <= ( bytes - base - offset ) / stride;
}

// Keep the original payload and append full-width headers. All offsets
// are signed and relative to the enclosing record. LoadModel consumes
// this scratch copy synchronously and owns its own hardware data.
static bool Prepare( FileHeader_t *&file, int bytes, CUtlVector<byte> &scratch )
{
	byte *src = (byte *)file;
	if ( !Fits( bytes, 0, file->bodyPartOffset, file->numBodyParts, sizeof( BodyPartHeader_t ) ) )
		return false;
	CUtlVector<int> meshes;
	int first = -1, groups = 0, budget = bytes;
	for ( int b = 0; b < file->numBodyParts; ++b )
	{
		BodyPartHeader_t *body = file->pBodyPart( b );
		if ( !Fits( bytes, int( (byte *)body - src ), body->modelOffset, body->numModels, sizeof( ModelHeader_t ) ) )
			return false;
		for ( int m = 0; m < body->numModels; ++m )
		{
			ModelHeader_t *model = body->pModel( m );
			if ( --budget < 0 || !Fits( bytes, int( (byte *)model - src ), model->lodOffset, model->numLODs, sizeof( ModelLODHeader_t ) ) )
				return false;
			for ( int l = 0; l < model->numLODs; ++l )
			{
				ModelLODHeader_t *lod = model->pLOD( l );
				if ( --budget < 0 || !Fits( bytes, int( (byte *)lod - src ), lod->meshOffset, lod->numMeshes, sizeof( MeshHeader_t ) ) )
					return false;
				for ( int i = 0; i < lod->numMeshes; ++i )
				{
					MeshHeader_t *mesh = lod->pMesh( i );
					int pos = int( (byte *)mesh - src );
					if ( --budget < 0 || !Fits( bytes, pos, mesh->stripGroupHeaderOffset, mesh->numStripGroups, GroupBytes ) )
						return false;
					if ( !mesh->numStripGroups )
						continue;
					if ( first < 0 )
						first = pos + mesh->stripGroupHeaderOffset;
					if ( mesh->numStripGroups > ( bytes - first ) / GroupBytes - groups )
						return false;
					groups += mesh->numStripGroups;
					meshes.AddToTail( pos );
				}
			}
		}
	}
	if ( !groups )
		return true;
	const int firstStrip = first + groups * GroupBytes;
	StripGroupHeader_t head = {};
	memcpy( &head, src + first, GroupBytes );
	if ( head.stripOffset != groups * GroupBytes )
		return true; // Native VTX, including sub-d topology.

	int strips = 0;
	for ( int i = 0; i < groups; ++i )
	{
		int pos = first + i * GroupBytes;
		StripGroupHeader_t g = {};
		memcpy( &g, src + pos, GroupBytes );
		if ( !Fits( bytes, pos, g.vertOffset, g.numVerts, sizeof( Vertex_t ) ) ||
			 !Fits( bytes, pos, g.indexOffset, g.numIndices, sizeof( unsigned short ) ) ||
			 !Fits( bytes, pos, g.stripOffset, g.numStrips, StripBytes ) ||
			 pos + g.stripOffset != firstStrip + strips * StripBytes )
			return false;
		strips += g.numStrips;
	}
	if ( firstStrip + strips * StripBytes != first + MIN( head.vertOffset, head.indexOffset ) )
		return false;
	const int64 size = int64( bytes ) + int64( groups ) * sizeof( StripGroupHeader_t ) + int64( strips ) * sizeof( StripHeader_t );
	if ( size > INT_MAX )
		return false;
	scratch.SetCount( int( size ) );
	byte *dst = scratch.Base();
	memcpy( dst, src, bytes );
	int nextGroup = bytes, nextStrip = bytes + groups * sizeof( StripGroupHeader_t );
	int oldGroup = first, oldStrip = firstStrip;
	for ( int i = 0; i < meshes.Count(); ++i )
	{
		MeshHeader_t *mesh = (MeshHeader_t *)( dst + meshes[i] );
		if ( meshes[i] + mesh->stripGroupHeaderOffset != oldGroup )
			return false;
		mesh->stripGroupHeaderOffset = nextGroup - meshes[i];
		for ( int j = 0; j < mesh->numStripGroups; ++j )
		{
			StripGroupHeader_t g = {};
			memcpy( &g, src + oldGroup, GroupBytes );
			g.vertOffset += oldGroup - nextGroup;
			g.indexOffset += oldGroup - nextGroup;
			g.stripOffset = nextStrip - nextGroup;
			memcpy( dst + nextGroup, &g, sizeof( g ) );
			for ( int k = 0; k < g.numStrips; ++k )
			{
				StripHeader_t s = {};
				memcpy( &s, src + oldStrip, StripBytes );
				if ( !Fits( bytes, oldStrip, s.boneStateChangeOffset, s.numBoneStateChanges, sizeof( BoneStateChangeHeader_t ) ) ||
					 !Fits( g.numIndices, 0, s.indexOffset, s.numIndices, 1 ) ||
					 !Fits( g.numVerts, 0, s.vertOffset, s.numVerts, 1 ) ||
					 s.numIndices % 3 || ( s.flags && s.flags != STRIP_IS_TRILIST ) )
					return false;
				s.flags = STRIP_IS_TRILIST;
				s.boneStateChangeOffset += oldStrip - nextStrip;
				memcpy( dst + nextStrip, &s, sizeof( s ) );
				oldStrip += StripBytes;
				nextStrip += sizeof( s );
			}
			oldGroup += GroupBytes;
			nextGroup += sizeof( g );
		}
	}
	file = (FileHeader_t *)dst;
	return true;
}
}
