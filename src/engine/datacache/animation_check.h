// The decoders follow the offsets inside an animation unchecked. An animation that leaves its data, either the .mdl or
// a block of the .ani file, is switched off when that data is loaded. The bones then keep their default pose.
namespace AnimationCheck
{
class CData
{
public:
	CData( const void *data, int64 size ) : m_Base( (const byte *)data ), m_Size( size ) {}

	int64 Pos( const void *p ) const { return (const byte *)p - m_Base; }
	bool Fits( int64 pos, int64 size ) const { return pos >= 0 && size >= 0 && pos <= m_Size && size <= m_Size - pos; }
	template< class T > T Get( int64 pos ) const { T value; memcpy( &value, m_Base + pos, sizeof( value ) ); return value; }

private:
	const byte *m_Base;
	int64 m_Size;
};

// The values of one axis: lists of 'valid' values that last for 'total' frames, see ExtractAnimValue
static bool Values( const CData &data, int64 pos, int first, int last )
{
	if ( first < 0 && !data.Fits( pos + 2 * ( int64( first ) + 1 ), 2 ) )
		return false;
	for ( int left = MAX( last, 0 );; )
	{
		if ( !data.Fits( pos, sizeof( mstudioanimvalue_t ) ) )
			return false;
		const int valid = data.Get<byte>( pos ), total = data.Get<byte>( pos + 1 );
		const int64 next = pos + ( valid + 1 ) * sizeof( mstudioanimvalue_t );
		if ( total > left )
			return data.Fits( pos, next - pos );
		left -= total;
		pos = next;
		if ( data.Fits( pos, sizeof( mstudioanimvalue_t ) ) && !data.Get<byte>( pos + 1 ) )
			return true;
	}
}

static bool Axes( const CData &data, int64 owner, int64 offsets, int axes, int first, int last )
{
	if ( !data.Fits( offsets, axes * sizeof( short ) ) )
		return false;
	for ( int i = 0; i < axes; ++i )
	{
		const short offset = data.Get<short>( offsets + i * sizeof( short ) );
		if ( offset > 0 && !Values( data, owner + offset, first, last ) )
			return false;
	}
	return true;
}

static bool Compressed( const CData &data, int64 pos, int first, int last )
{
	return data.Fits( pos, sizeof( mstudiocompressedikerror_t ) ) &&
		Axes( data, pos, pos + offsetof( mstudiocompressedikerror_t, offset ), 6, first, last );
}

// The bones of one section as mstudio_rle_anim_t
static bool Bones( const CData &data, int64 pos, int last )
{
	for ( int seen = 0;; ++seen )	// at most one entry for each bone
	{
		if ( seen > 255 || !data.Fits( pos, sizeof( mstudio_rle_anim_t ) ) )
			return false;
		const mstudio_rle_anim_t bone = data.Get<mstudio_rle_anim_t>( pos );
		if ( bone.bone == 255 )
			return true;

		const int64 values = pos + sizeof( bone );
		const int rotation = ( bone.flags & STUDIO_ANIM_RAWROT ? sizeof( Quaternion48 ) : 0 ) + ( bone.flags & STUDIO_ANIM_RAWROT2 ? sizeof( Quaternion64 ) : 0 );
		if ( !data.Fits( values, rotation ) )
			return false;
		if ( !rotation && ( bone.flags & STUDIO_ANIM_ANIMROT ) && !Axes( data, values, values, 3, 0, last ) )
			return false;
		if ( bone.flags & STUDIO_ANIM_RAWPOS )
		{
			if ( !data.Fits( values + rotation, sizeof( Vector48 ) ) )
				return false;
		}
		else if ( bone.flags & STUDIO_ANIM_ANIMPOS )
		{
			const int64 position = values + ( bone.flags & STUDIO_ANIM_ANIMROT ? sizeof( mstudioanim_valueptr_t ) : 0 );
			if ( !Axes( data, position, position, 3, 0, last ) )
				return false;
		}

		if ( bone.nextoffset <= 0 )
			return !bone.nextoffset;
		pos += bone.nextoffset;
	}
}

// The same as mstudio_frame_anim_t
static bool Frames( const CData &data, int64 pos, int bones, int last )
{
	if ( !data.Fits( pos, int64( sizeof( mstudio_frame_anim_t ) ) + bones ) )
		return false;
	const mstudio_frame_anim_t anim = data.Get<mstudio_frame_anim_t>( pos );
	int64 constants = 0, frame = 0;
	for ( int i = 0; i < bones; ++i )
	{
		const byte flags = data.Get<byte>( pos + sizeof( anim ) + i );
		if ( flags & STUDIO_FRAME_ANIM_ROT )		frame += sizeof( Quaternion48 );
		else if ( flags & STUDIO_FRAME_ANIM_ROT2 )	frame += sizeof( Quaternion48S );
		else if ( flags & STUDIO_FRAME_CONST_ROT )	constants += sizeof( Quaternion48 );
		else if ( flags & STUDIO_FRAME_CONST_ROT2 )	constants += sizeof( Quaternion48S );
		if ( flags & STUDIO_FRAME_ANIM_POS )		frame += sizeof( Vector48 );
		else if ( flags & STUDIO_FRAME_CONST_POS )	constants += sizeof( Vector48 );
		else if ( flags & STUDIO_FRAME_ANIM_POS2 )	frame += sizeof( Vector );
		else if ( flags & STUDIO_FRAME_CONST_POS2 )	constants += sizeof( Vector );
	}
	return ( !constants || data.Fits( pos + anim.constantsoffset, constants ) ) &&
		( !frame || ( data.Fits( pos + anim.frameoffset, frame ) && data.Fits( pos + anim.frameoffset + int64( last ) * anim.framelength, frame ) ) );
}

static bool Text( const CData &data, int64 pos )
{
	for ( ; data.Fits( pos, 1 ); ++pos )
		if ( !data.Get<char>( pos ) )
			return true;
	return false;
}

// Compares the bits, because /fp:fast ignores NaN
static bool IsBelow( float value, float limit )
{
	return ( FloatBits( value ) & 0x7fffffff ) < FloatBits( limit );
}

static bool IKRule( const CData &data, int64 pos, int frames )
{
	if ( !data.Fits( pos, sizeof( mstudioikrule_t ) ) )
		return false;
	const int type = data.Get<int>( pos + offsetof( mstudioikrule_t, type ) );
	if ( type != IK_SELF && type != IK_WORLD && type != IK_GROUND && type != IK_ATTACHMENT )
		return true;	// has no positions
	if ( type == IK_ATTACHMENT && !Text( data, pos + data.Get<int>( pos + offsetof( mstudioikrule_t, szattachmentindex ) ) ) )
		return false;

	// The same calculation as in Studio_IKRuleWeight, the rule also applies up to a peak or tail behind its end
	const int from = data.Get<int>( pos + offsetof( mstudioikrule_t, iStart ) );
	const float start = data.Get<float>( pos + offsetof( mstudioikrule_t, start ) ), end = data.Get<float>( pos + offsetof( mstudioikrule_t, end ) );
	const float peak = data.Get<float>( pos + offsetof( mstudioikrule_t, peak ) ), tail = data.Get<float>( pos + offsetof( mstudioikrule_t, tail ) );
	const float latest = MAX( MAX( peak, tail ), end );
	const float ends = ( frames - 1 ) * ( end - start ), most = ( frames - 1 ) * ( latest - start );
	if ( from < -1000000 || from > 1000000 || !IsFinite( peak ) || !IsFinite( tail ) || !IsBelow( ends, 1e6f ) || !IsBelow( most, 1e6f ) )
		return false;
	const int first = MIN( int( ends + from ) - from, 0 ), last = MAX( int( most + from ) - from, 0 );
	if ( const int errors = data.Get<int>( pos + offsetof( mstudioikrule_t, ikerrorindex ) ) )
	{
		return data.Fits( pos + errors + first * int64( sizeof( mstudioikerror_t ) ), ( int64( last ) - first + 2 ) * sizeof( mstudioikerror_t ) );	// one more to blend with
	}
	return Compressed( data, pos + data.Get<int>( pos + offsetof( mstudioikrule_t, compressedikerrorindex ) ), first, last );
}

static bool Hierarchy( const CData &data, int64 pos, int frames )
{
	if ( !data.Fits( pos, sizeof( mstudiolocalhierarchy_t ) ) )
		return false;
	const mstudiolocalhierarchy_t local = data.Get<mstudiolocalhierarchy_t>( pos );
	if ( local.iStart < -1000000 || local.iStart > 1000000 )
		return false;
	// Outside of its range it isn't used
	const float start = clamp( local.start, 0.0f, 1.0f ), end = clamp( local.end, 0.0f, 1.0f );
	const bool always = !IsFinite( local.start ) || !IsFinite( local.end ) || !IsFinite( local.tail - local.peak ) ||
		local.tail - local.peak >= 1.0f || local.end > 1.0f || start > end;
	const int first = always ? 0 : int( start * ( frames - 1 ) ), last = always ? frames - 1 : int( end * ( frames - 1 ) );
	return Compressed( data, pos + local.localanimindex, first - local.iStart, last - local.iStart );
}

static bool ZeroFrames( const CData &data, int64 pos, const studiohdr_t *hdr, const mstudioanimdesc_t *anim )
{
	int64 size = 0;
	for ( int i = 0; i < hdr->numbones; ++i )
	{
		const int flags = hdr->pBone( i )->flags;
		size += ( flags & BONE_HAS_SAVEFRAME_POS ? sizeof( Vector48 ) : 0 ) +
			( flags & BONE_HAS_SAVEFRAME_ROT64 ? sizeof( Quaternion64 ) : flags & BONE_HAS_SAVEFRAME_ROT32 ? sizeof( Quaternion32 ) : 0 );
	}
	return !size || ( ( anim->zeroframecount == 1 || ( anim->zeroframecount > 1 && anim->zeroframespan > 0 ) ) && data.Fits( pos, size * anim->zeroframecount ) );
}

// Everything of one animation that is in one block. Block 0 is the .mdl itself, there the offsets start at the animation.
static bool AnimationFits( const studiohdr_t *hdr, const mstudioanimdesc_t *anim, int block, const CData &data )
{
	const int64 start = block ? 0 : data.Pos( anim );
	const int sections = anim->sectionframes ? anim->numframes / anim->sectionframes + 2 : 1;
	for ( int i = 0; i < sections; ++i )
	{
		if ( ( anim->sectionframes ? anim->pSection( i )->animblock : anim->animblock ) != block )
			continue;
		int frames = anim->numframes;
		if ( anim->sectionframes )	// the one before the last can be empty, but pAnim() falls back to it
			frames = i == sections - 1 ? 1 : clamp( anim->numframes - i * anim->sectionframes, 1, anim->sectionframes );
		// The last frame of a section is blended with the first one of the next section, which is stored behind it too
		const bool blend = anim->sectionframes && ( i + 1 ) * int64( anim->sectionframes ) < anim->numframes;
		const int64 pos = start + ( anim->sectionframes ? anim->pSection( i )->animindex : anim->animindex );
		if ( !( anim->flags & STUDIO_FRAMEANIM ? Frames( data, pos, hdr->numbones, frames - 1 + blend ) : Bones( data, pos, frames - 1 ) ) )
			return false;
	}

	if ( anim->ikruleindex ? !block : anim->animblock == block )
		for ( int i = 0; i < anim->numikrules; ++i )
			if ( !IKRule( data, start + ( anim->ikruleindex ? anim->ikruleindex : anim->animblockikruleindex ) + i * int64( sizeof( mstudioikrule_t ) ), anim->numframes ) )
				return false;
	if ( anim->localhierarchyindex && anim->animblock == block )
		for ( int i = 0; i < anim->numlocalhierarchy; ++i )
			if ( !Hierarchy( data, start + anim->localhierarchyindex + i * int64( sizeof( mstudiolocalhierarchy_t ) ), anim->numframes ) )
				return false;
	return true;
}

// The places in the .ani file that the header names
static bool PlacesFit( const studiohdr_t *hdr, const mstudioanimdesc_t *anim )
{
	const int sections = anim->sectionframes ? anim->numframes / anim->sectionframes + 2 : 1;
	for ( int i = 0; i <= sections; ++i )
	{
		const int block = i < sections && anim->sectionframes ? anim->pSection( i )->animblock : anim->animblock;
		if ( block <= 0 || block >= hdr->numanimblocks )
			continue;	// there is no such block, so it is never read
		const CData data( NULL, int64( hdr->pAnimBlock( block )->dataend ) - hdr->pAnimBlock( block )->datastart );
		if ( i == sections )
		{
			if ( ( !anim->ikruleindex && !data.Fits( anim->animblockikruleindex, anim->numikrules * int64( sizeof( mstudioikrule_t ) ) ) ) ||
				 ( anim->localhierarchyindex && !data.Fits( anim->localhierarchyindex, anim->numlocalhierarchy * int64( sizeof( mstudiolocalhierarchy_t ) ) ) ) )
				return false;
		}
		else if ( !data.Fits( anim->sectionframes ? anim->pSection( i )->animindex : anim->animindex,
			anim->flags & STUDIO_FRAMEANIM ? int64( sizeof( mstudio_frame_anim_t ) ) + hdr->numbones : sizeof( mstudio_rle_anim_t ) ) )
			return false;
	}
	return true;
}

// For a .mdl whose tables fit, after its conversion to the current version. Returns the number of animations that were switched off.
static int CheckHeader( studiohdr_t *hdr )
{
	const CData data( hdr, hdr->length );
	int damaged = 0;
	for ( int i = 0; i < hdr->numlocalanim; ++i )
	{
		mstudioanimdesc_t *anim = hdr->pLocalAnimdesc( i );
		// These two are only used while a block isn't there. Before version 47 there was something else in their place.
		if ( anim->zeroframeindex && !ZeroFrames( data, data.Pos( anim ) + anim->zeroframeindex, hdr, anim ) )
			anim->zeroframeindex = 0;
		if ( anim->ikrulezeroframeindex && !data.Fits( data.Pos( anim ) + anim->ikrulezeroframeindex, anim->numikrules * int64( sizeof( mstudioikrulezeroframe_t ) ) ) )
			anim->ikrulezeroframeindex = 0;

		if ( !( anim->fps >= 0 && anim->fps <= 10000 ) )
			anim->fps = 30;		// a frame number has to fit an int
		if ( anim->numframes <= 1000000 && AnimationFits( hdr, anim, 0, data ) && PlacesFit( hdr, anim ) )
			continue;
		++damaged;
		anim->numframes = MIN( anim->numframes, 1000000 );
		anim->animblock = -1;
		anim->sectionframes = anim->numikrules = anim->numlocalhierarchy = 0;
	}
	return damaged;
}

// For a block of the .ani file, after CheckHeader. All of it is cleared when an animation in it is damaged: every
// place that the header names is inside, and zeros are a valid animation, IK rule and hierarchy there.
static bool CheckBlock( const studiohdr_t *hdr, int block, void *block_data, int size )
{
	const CData data( block_data, size );
	for ( int i = 0; i < hdr->numlocalanim; ++i )
	{
		if ( !AnimationFits( hdr, hdr->pLocalAnimdesc( i ), block, data ) )
		{
			memset( block_data, 0, size );
			return false;
		}
	}
	return true;
}
}
