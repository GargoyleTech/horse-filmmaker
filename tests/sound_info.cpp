// SoundInfo_t wire layouts (src/public/soundinfo.h), run by tests/test_sound_info.py.
//
// The current layout sends nFlags before nSoundNum and a soundentry (SND_IS_SCRIPTHANDLE) as its
// 32-bit name hash. Demos recorded before DEMO_PROTOCOL_SOUND_SCRIPTHANDLES carry the stock SFM
// layout (SoundInfo_t::WriteDelta 0x1130a0): a 13-bit nSoundNum first, then nFlags, a soundentry
// being a sound emitter index. LegacyWriteDelta below writes that layout bit for bit; the checks
// decode it with ReadDelta( ..., true ) as CClientState::ProcessSounds does for such a demo, the
// delta chain running over the values on the wire.
#include "tier1/utlvector.h"	// SpatializationInfo_t
#include "soundinfo.h"
#include "demofile/demoformat.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{
int g_nFailures;

void Check( bool bOk, const char *pszWhat, int nSound = -1 )
{
	if ( !bOk )
	{
		++g_nFailures;
		std::printf( "FAIL %s (sound %d)\n", pszWhat, nSound );
	}
}

// The stock layout: SoundInfo_t::WriteDelta before the script-handle change, unchanged otherwise.
void LegacyWriteDelta( const SoundInfo_t &s, const SoundInfo_t *delta, bf_write &buffer )
{
	if ( s.nEntityIndex == delta->nEntityIndex )
	{
		buffer.WriteOneBit( 0 );
	}
	else
	{
		buffer.WriteOneBit( 1 );
		if ( s.nEntityIndex <= 31 )
		{
			buffer.WriteOneBit( 1 );
			buffer.WriteUBitLong( s.nEntityIndex, 5 );
		}
		else
		{
			buffer.WriteOneBit( 0 );
			buffer.WriteUBitLong( s.nEntityIndex, MAX_EDICT_BITS );
		}
	}
#define LEGACY_DELTA_UINT( name, length ) \
	if ( s.name == delta->name ) buffer.WriteOneBit( 0 ); \
	else { buffer.WriteOneBit( 1 ); buffer.WriteUBitLong( s.name, length ); }
#define LEGACY_DELTA_SINT( name, scale, length ) \
	if ( s.name == delta->name ) buffer.WriteOneBit( 0 ); \
	else { buffer.WriteOneBit( 1 ); buffer.WriteSBitLong( (int)( s.name / scale ), length ); }

	LEGACY_DELTA_UINT( nSoundNum, MAX_SOUND_INDEX_BITS );
	LEGACY_DELTA_UINT( nFlags, SND_FLAG_BITS_ENCODE );
	LEGACY_DELTA_UINT( nChannel, 3 );
	buffer.WriteOneBit( s.bIsAmbient ? 1 : 0 );
	buffer.WriteOneBit( s.bIsSentence ? 1 : 0 );
	if ( s.nFlags != SND_STOP )
	{
		if ( s.nSequenceNumber == delta->nSequenceNumber )
		{
			buffer.WriteOneBit( 1 );
		}
		else if ( s.nSequenceNumber == delta->nSequenceNumber + 1 )
		{
			buffer.WriteOneBit( 0 );
			buffer.WriteOneBit( 1 );
		}
		else
		{
			buffer.WriteUBitLong( 0, 2 );
			buffer.WriteUBitLong( s.nSequenceNumber, SOUND_SEQNUMBER_BITS );
		}
		if ( s.fVolume == delta->fVolume )
		{
			buffer.WriteOneBit( 0 );
		}
		else
		{
			buffer.WriteOneBit( 1 );
			buffer.WriteUBitLong( (unsigned int)( s.fVolume * 127.0f ), 7 );
		}
		LEGACY_DELTA_UINT( Soundlevel, MAX_SNDLVL_BITS );
		LEGACY_DELTA_UINT( nPitch, 8 );
		LEGACY_DELTA_UINT( nRandomSeed, MAX_SOUND_SEED_BITS );
		if ( s.fDelay == delta->fDelay )
		{
			buffer.WriteOneBit( 0 );
		}
		else
		{
			buffer.WriteOneBit( 1 );
			buffer.WriteFloat( s.fDelay );
		}
		LEGACY_DELTA_SINT( vOrigin.x, 8.0f, COORD_INTEGER_BITS - 2 );
		LEGACY_DELTA_SINT( vOrigin.y, 8.0f, COORD_INTEGER_BITS - 2 );
		LEGACY_DELTA_SINT( vOrigin.z, 8.0f, COORD_INTEGER_BITS - 2 );
		LEGACY_DELTA_SINT( nSpeakerEntity, 1, MAX_EDICT_BITS + 1 );
	}
#undef LEGACY_DELTA_UINT
#undef LEGACY_DELTA_SINT
}

SoundInfo_t Sound( int nEntity, int nFlags, int nSoundNum, int nChannel, int nSequence, float flVolume,
	soundlevel_t level, int nPitch, int nSeed, float flDelay, const Vector &vOrigin )
{
	SoundInfo_t s;
	s.SetDefault();
	s.nEntityIndex = nEntity;
	s.nFlags = nFlags;
	s.nSoundNum = nSoundNum;
	s.nChannel = nChannel;
	s.nSequenceNumber = nSequence;
	s.fVolume = flVolume;
	s.Soundlevel = level;
	s.nPitch = nPitch;
	s.nRandomSeed = nSeed;
	s.fDelay = flDelay;
	s.vOrigin = vOrigin;
	s.nSpeakerEntity = -1;
	return s;
}

bool Same( const SoundInfo_t &a, const SoundInfo_t &b )
{
	if ( a.nEntityIndex != b.nEntityIndex || a.nFlags != b.nFlags || a.nSoundNum != b.nSoundNum ||
		a.nChannel != b.nChannel || a.bIsAmbient != b.bIsAmbient || a.bIsSentence != b.bIsSentence )
		return false;
	if ( a.nFlags == SND_STOP )
		return true;
	return a.nSequenceNumber == b.nSequenceNumber && fabsf( a.fVolume - b.fVolume ) <= 1.0f / 127.0f && a.Soundlevel == b.Soundlevel &&
		a.nPitch == b.nPitch && a.nRandomSeed == b.nRandomSeed && a.fDelay == b.fDelay &&
		a.vOrigin == b.vOrigin && a.nSpeakerEntity == b.nSpeakerEntity;
}

// One message's sounds, delta-encoded from the default sound as SVC_Sounds sends them.
const int kSounds = 5;
SoundInfo_t Messages( int i, bool bHash )
{
	// A soundentry past the old 13-bit limit only exists as a hash; in a legacy stream it is an index.
	const int nEntry = bHash ? (int)0xC0FFEE42u : 8191;
	const Vector vA( 128, -64, 32 ), vB( -2048, 512, 8 );
	switch ( i )
	{
	case 0: return Sound( 1, SND_IS_SCRIPTHANDLE, nEntry, CHAN_WEAPON, 0, 1.0f, SNDLVL_85dB, 100, 7, 0.0f, vA );
	case 1: return Sound( 1, SND_IS_SCRIPTHANDLE, nEntry, CHAN_WEAPON, 1, 1.0f, SNDLVL_85dB, 100, 9, 0.0f, vA );  // same handle: no nSoundNum bits
	case 2: return Sound( 40, SND_NOFLAGS, 4095, CHAN_BODY, 2, 0.5f, SNDLVL_70dB, 95, 9, 0.25f, vB );			// plain wave
	case 3: return Sound( 40, SND_IS_SCRIPTHANDLE | SND_CHANGE_VOL, bHash ? 0x1234 : 1234, CHAN_BODY, 2, 0.25f, SNDLVL_70dB, 95, 3, 0.25f, vB );
	default: return Sound( 40, SND_STOP, 4095, CHAN_BODY, 0, 0.0f, SNDLVL_NONE, 0, 3, 0.0f, vB );
	}
}

void CheckLegacy()
{
	unsigned char data[ 512 ];
	bf_write writer( "legacy", data, sizeof( data ) );
	SoundInfo_t defaultSound;
	defaultSound.SetDefault();
	SoundInfo_t sounds[ kSounds ];
	int ends[ kSounds ];
	const SoundInfo_t *pDelta = &defaultSound;
	for ( int i = 0; i < kSounds; ++i )
	{
		sounds[ i ] = Messages( i, false );
		LegacyWriteDelta( sounds[ i ], pDelta, writer );
		ends[ i ] = writer.GetNumBitsWritten();
		pDelta = &sounds[ i ];
	}
	Check( !writer.IsOverflowed(), "legacy stream overflowed" );

	bf_read reader( "legacy", data, sizeof( data ) );
	SoundInfo_t sound;
	pDelta = &defaultSound;
	for ( int i = 0; i < kSounds; ++i )
	{
		sound.ReadDelta( const_cast< SoundInfo_t * >( pDelta ), reader, true );
		pDelta = &sound;
		Check( Same( sound, sounds[ i ] ), "legacy layout: decoded sound differs", i );
		Check( reader.GetNumBitsRead() == ends[ i ], "legacy layout: decoder consumed a different bit count", i );
	}

	// The new layout misreads the legacy stream: demos before DEMO_PROTOCOL_SOUND_SCRIPTHANDLES
	// need the legacy decoder.
	bf_read wrong( "legacy", data, sizeof( data ) );
	SoundInfo_t misread;
	misread.ReadDelta( &defaultSound, wrong, false );
	Check( !Same( misread, sounds[ 0 ] ) || wrong.GetNumBitsRead() != ends[ 0 ], "the new layout decoded a legacy sound" );
}

void CheckCurrent()
{
	unsigned char data[ 512 ];
	bf_write writer( "current", data, sizeof( data ) );
	SoundInfo_t defaultSound;
	defaultSound.SetDefault();
	SoundInfo_t sounds[ kSounds ];
	SoundInfo_t *pDelta = &defaultSound;
	for ( int i = 0; i < kSounds; ++i )
	{
		sounds[ i ] = Messages( i, true );
		SoundInfo_t copy = sounds[ i ];
		copy.WriteDelta( pDelta, writer, 0.0f );
		pDelta = &sounds[ i ];
	}
	Check( !writer.IsOverflowed(), "current stream overflowed" );

	bf_read reader( "current", data, sizeof( data ) );
	SoundInfo_t sound;
	pDelta = &defaultSound;
	for ( int i = 0; i < kSounds; ++i )
	{
		sound.ReadDelta( pDelta, reader );
		pDelta = &sound;
		Check( Same( sound, sounds[ i ] ), "current layout: decoded sound differs", i );
	}
	Check( reader.GetNumBitsRead() == writer.GetNumBitsWritten(), "current layout: bit count differs" );
}
}

int main()
{
	Check( DEMO_PROTOCOL >= DEMO_PROTOCOL_SOUND_SCRIPTHANDLES, "DEMO_PROTOCOL predates script-handle hashes" );
	CheckLegacy();
	CheckCurrent();
	if ( g_nFailures )
		return 1;
	std::printf( "sound_info: legacy and current SoundInfo_t layouts OK\n" );
	return 0;
}
