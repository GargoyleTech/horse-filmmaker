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

static bool Holds( int bytes, int64 start, int count, int stride )
{
	return !count || ( count > 0 && start >= 0 && start <= bytes && count <= ( bytes - start ) / stride );
}

// Verify MDL/VTX/VVD counts agree (checksums alone don't guarantee this).
// Runs after Prepare(), whose group offsets may be negative.
static bool Matches( const FileHeader_t *file, int bytes, const studiohdr_t *hdr, int vertexes )
{
	const byte *src = (const byte *)file;
	if ( file->numLODs < 1 || file->numLODs > MAX_NUM_LODS || file->numBodyParts < hdr->numbodyparts )
		return false;
	// Each loaded LOD looks up its material names in its own replacement list
	for ( int l = MIN( hdr->rootLOD, file->numLODs - 1 ); l < file->numLODs; ++l )
	{
		const int64 listPos = file->materialReplacementListOffset + int64( l ) * (int)sizeof( MaterialReplacementListHeader_t );
		if ( !Holds( bytes, listPos, 1, sizeof( MaterialReplacementListHeader_t ) ) )
			return false;
		MaterialReplacementListHeader_t *list = file->pMaterialReplacementList( l );
		int64 pos = listPos + list->replacementOffset;
		if ( !Holds( bytes, pos, list->numReplacements, sizeof( MaterialReplacementHeader_t ) ) )
			return false;
		for ( int i = 0; i < list->numReplacements; ++i, pos += sizeof( MaterialReplacementHeader_t ) )
		{
			const int64 name = pos + list->pMaterialReplacement( i )->replacementMaterialNameOffset;
			if ( name < 0 || name >= bytes || !memchr( src + name, 0, size_t( bytes - name ) ) )
				return false;
		}
	}
	for ( int b = 0; b < hdr->numbodyparts; ++b )
	{
		mstudiobodyparts_t *body = hdr->pBodypart( b );
		BodyPartHeader_t *vtxBody = file->pBodyPart( b );
		if ( vtxBody->numModels < body->nummodels )
			return false;
		for ( int m = 0; m < body->nummodels; ++m )
		{
			mstudiomodel_t *model = body->pModel( m );
			ModelHeader_t *vtxModel = vtxBody->pModel( m );
			// The tangents are a second array of the same length with its own start
			const int modelStart = MAX( model->vertexindex / (int)sizeof( mstudiovertex_t ), model->tangentsindex / (int)sizeof( Vector4D ) );
			if ( model->numvertices && ( model->vertexindex < 0 || model->tangentsindex < 0 || !Holds( vertexes, modelStart, model->numvertices, 1 ) ) )
				return false;
			if ( model->nummeshes <= 0 )
				continue;
			if ( vtxModel->numLODs < file->numLODs )
				return false;
			for ( int i = 0; i < model->nummeshes; ++i )
			{
				mstudiomesh_t *mesh = model->pMesh( i );
				if ( !Holds( model->numvertices, mesh->vertexoffset, mesh->numvertices, 1 ) )
					return false;
				// Only the flexes use these counts. The empty meshes of a model that
				// StudioMDL has split up keep the counts of another mesh.
				for ( int l = MIN( hdr->rootLOD, file->numLODs - 1 ); mesh->numflexes && l < file->numLODs; ++l )
					if ( mesh->vertexdata.numLODVertexes[l] > mesh->numvertices )
						return false;
			}
			// Vertices of the LODs above the root were not loaded
			for ( int l = MIN( hdr->rootLOD, file->numLODs - 1 ); l < file->numLODs; ++l )
			{
				ModelLODHeader_t *lod = vtxModel->pLOD( l );
				if ( lod->numMeshes < model->nummeshes )
					return false;
				for ( int i = 0; i < model->nummeshes; ++i )
				{
					mstudiomesh_t *mesh = model->pMesh( i );
					MeshHeader_t *vtxMesh = lod->pMesh( i );
					int64 pos = ( (const byte *)vtxMesh - src ) + int64( vtxMesh->stripGroupHeaderOffset );
					if ( !Holds( bytes, pos, vtxMesh->numStripGroups, sizeof( StripGroupHeader_t ) ) )
						return false;
					for ( int g = 0; g < vtxMesh->numStripGroups; ++g, pos += sizeof( StripGroupHeader_t ) )
					{
						StripGroupHeader_t *group = vtxMesh->pStripGroup( g );
						if ( !Holds( bytes, pos + group->vertOffset, group->numVerts, sizeof( Vertex_t ) ) ||
							 !Holds( bytes, pos + group->indexOffset, group->numIndices, sizeof( unsigned short ) ) ||
							 !Holds( bytes, pos + group->topologyOffset, group->numTopologyIndices, sizeof( unsigned short ) ) ||
							 !Holds( bytes, pos + group->stripOffset, group->numStrips, sizeof( StripHeader_t ) ) )
							return false;
						for ( int v = 0; v < group->numVerts; ++v )
							if ( group->pVertex( v )->origMeshVertID >= mesh->numvertices )
								return false;
						int64 stripPos = pos + group->stripOffset;
						for ( int s = 0; s < group->numStrips; ++s, stripPos += sizeof( StripHeader_t ) )
						{
							StripHeader_t *strip = group->pStrip( s );
							if ( !Holds( group->numIndices, strip->indexOffset, strip->numIndices, 1 ) ||
								 !Holds( bytes, stripPos + strip->boneStateChangeOffset, strip->numBoneStateChanges, sizeof( BoneStateChangeHeader_t ) ) )
								return false;
							// Sub-d patches are drawn with ordinal indices
							if ( strip->flags & ( STRIP_IS_QUADLIST_REG | STRIP_IS_QUADLIST_EXTRA ) )
								continue;
							for ( int v = 0; v < strip->numIndices; ++v )
								if ( *group->pIndex( strip->indexOffset + v ) >= group->numVerts )
									return false;
						}
					}
				}
			}
		}
	}
	return true;
}
}
