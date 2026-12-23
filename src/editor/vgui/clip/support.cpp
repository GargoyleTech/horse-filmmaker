#include "midiutils.h"
MidiTimeCode_t ParseTimeCode( byte *msg, int msglen )
{
	if ( msglen != 4 && msglen != 5 )
		return MidiTimeCode_t(); // invalid message length

	bool bExpanded = msglen == 5;

	byte framerate = bExpanded ? msg[ 4 ] : ( msg[ 0 ] >> 5 ) & 0x3;
	byte hour   = bExpanded ? msg[ 0 ] : msg[ 0 ] & 0x1f;
	byte minute = msg[ 1 ];
	byte second = msg[ 2 ];
	byte frame  = msg[ 3 ];

	return MidiTimeCode_t( framerate, hour, minute, second, frame );
}

MidiTimeCode_t MidiQuarterFrameParser::ParseMessage( byte msg )
{
	byte index = ( msg >> 4 ) & 0x7;
	byte data = msg & 0xf;

	MidiTimeCode_t timecode;

	if ( !m_bIncomplete )
	{
		bool bForwards1Frame = ( m_lastIndex + 1 ) % 8 == index;
		bool bBackwards1Frame = ( index + 1 ) % 8 == m_lastIndex;
		if ( ( m_bForward && !bForwards1Frame ) || ( !m_bForward && !bBackwards1Frame ) )
		{
			m_bIncomplete = true; // start over
#ifdef _DEBUG
			char msg[ 256 ];
			V_snprintf( msg, sizeof( msg ), "(dropped quarter frame timecode message: %s %d -> %d)\n", m_bForward ? "forwards" : "backwards", m_lastIndex, index );
			::OutputDebugString( msg );
#endif
		}
	}

	if ( m_bIncomplete )
	{
		if ( index == 0 )
		{
			m_bForward = true;
			m_bIncomplete = false;
		}
		else if ( index == 7 )
		{
			m_bForward = false;
			m_bIncomplete = false;
		}
		else
			return timecode; // invalid timecode
	}
	else
	{
		if ( m_bForward && index == 0 )
		{
			timecode = MidiTimeCode_t( m_framerate, m_data[ 3 ], m_data[ 2 ], m_data[ 1 ], m_data[ 0 ] );

			// we're actually now two frames past when we started receiving this timecode message
			timecode.nFrames += 2;

			// ripple the potential carry
			byte fps = timecode.nFrameRate == MFR_24 ? 24 : timecode.nFrameRate == MFR_25 ? 25 : 30;
			if ( timecode.nFrames >= fps )
			{
				timecode.nFrames -= fps;
				if ( ++timecode.nSeconds >= 60 )
				{
					timecode.nSeconds -= 60;
					if ( ++timecode.nMinutes >= 60 )
					{
						timecode.nMinutes -= 60;
						++timecode.nHours;
					}
				}

				if ( timecode.nFrameRate == MFR_30_DROPFRAME )
				{
					// Yes, this is really how 29.97 (30 dropframe) works
					// drop the 1st 2 frames at the start of every minute except minutes 0,10,20,30,40,50
					if ( ( timecode.nFrames == 0 || timecode.nFrames == 1 ) && timecode.nSeconds == 0 && timecode.nMinutes % 10 != 0 )
					{
						timecode.nFrames = 2;
					}
				}
			}
		}
	}

	m_lastIndex = index;

	byte nByteIndex = index >> 1;
	if ( index & 0x1 ) // high nibble
	{
		byte lobits = m_data[ nByteIndex ] & 0xf;
		byte hibits = ( data & s_datamask[ nByteIndex ] ) << 4;
		m_data[ nByteIndex ] = hibits | lobits;
		if ( index == 7 )
		{
			m_framerate = ( data >> 1 ) & 0x3;
		}
	}
	else // low nibble
	{
		byte lobits = data & 0xf;
		byte hibits = m_data[ nByteIndex ] & 0xf0;
		m_data[ nByteIndex ] = hibits | lobits;
	}

	if ( !m_bForward && index == 0 )
	{
		timecode = MidiTimeCode_t( m_framerate, m_data[ 3 ], m_data[ 2 ], m_data[ 1 ], m_data[ 0 ] );
	}

	return timecode;
}

const byte MidiQuarterFrameParser::s_datamask[ 4 ] = { 0x1f, 0x3f, 0x3f, 0x1f };

#include "movieobjects/dmechannel.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmelog.h"
CDmeChannel *CreateRecordingChannel_27f630( const char *pName, CDmeChannelsClip *pChannelsClip, CDmElement *pElement, const char *pAttrName, ChannelMode_t mode );
CDmeChannel *CreateVisibilityChannel_28d860( const char *pName, CDmeChannelsClip *pChannelsClip, CDmElement *pElement, const char *pAttrName, ChannelMode_t mode, DmeTime_t tStart, DmeTime_t tEnd );
// DECOMP: endsoft

CDmeChannel *CreateVisibilityChannel_28d860( const char *pName, CDmeChannelsClip *pChannelsClip, CDmElement *pElement, const char *pAttrName, ChannelMode_t mode, DmeTime_t tStart, DmeTime_t tEnd )
{
	CDmeChannel *pChannel = CreateRecordingChannel_27f630( pName, pChannelsClip, pElement, pAttrName, mode );
	if ( pChannel )
	{
		CDmeTypedLog< bool > *pLog = CastElement< CDmeTypedLog< bool > >( pChannel->CreateLog( AT_BOOL ) );
		if ( pLog )
		{
			pLog->InsertKey( tStart - DmeTime_t::MinTimeDelta(), false );
			pLog->InsertKey( tStart, true );
			pLog->InsertKey( tEnd, true );
			pLog->InsertKey( tEnd + DmeTime_t::MinTimeDelta(), false );
		}
	}
	return pChannel;
}
// Matching decompilation (rebuild/sfm_ifm/decomp): SFM sfmanimationsetutils.cpp, stock 0x725200. Adds a copied
// animation set (its dag under a new parent dag named after the set, its channels clips and its rigs) to a shot.
// Callers: 0x72d420 (paste animation sets) and CMovieDoc 0x297370. Soft name (Unk_725200, as in bigfn/0x72d420).
#include "sfmobjects/sfmanimationsetutils.h"
#include "movieobjects/dmeanimationset.h"
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmedag.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "movieobjects/dmerig.h"
#include "datamodel/idatamodel.h"
#include "tier1/fmtstr.h"

#define STANDARD_CHANNEL_TRACK_GROUP	"channelTrackGroup"
#define STANDARD_ANIMATIONSET_CHANNELS_TRACK	"animSetEditorChannels"
#define CLIP_PREROLL_TIME DmeTime_t( 5.0f )

void EnsureClipExtendsThroughoutParent( CDmeClip *pClip, CDmeClip *pParent, DmeTime_t handle );

// DECOMP: soft
void AddAnimationSetCopyToClip_725200( CDmeFilmClip *pShot, CDmeDag *pScene, CDmeAnimationSet *pAnimSet, CDmeDag *pDag, CDmeChannelsClip *pChannelsClip, CDmeChannelsClip *pTimeChannelsClip, CUtlVector< CDmeRig * > *pRigs );
// DECOMP: endsoft

void AddAnimationSetCopyToClip_725200( CDmeFilmClip *pShot, CDmeDag *pScene, CDmeAnimationSet *pAnimSet, CDmeDag *pDag, CDmeChannelsClip *pChannelsClip, CDmeChannelsClip *pTimeChannelsClip, CUtlVector< CDmeRig * > *pRigs )
{
	CDmaElementArray< CDmeAnimationSet > &animationSets = pShot->GetAnimationSets();
	MakeElementNameUnique( pAnimSet, animationSets.Get() );
	animationSets.AddToTail( pAnimSet );

	CDmeDag *pParent = CreateElement< CDmeDag >( pAnimSet->GetName(), pScene->GetFileId() );
	pScene->AddChild( pParent );
	pParent->AddChild( pDag );
	pDag->SetName( pAnimSet->GetName() );

	CDmeTrackGroup *pTrackGroup = pShot->FindOrAddTrackGroup( STANDARD_CHANNEL_TRACK_GROUP );
	CDmeTrack *pTrack = !pTrackGroup ? NULL : pTrackGroup->FindOrAddTrack( STANDARD_ANIMATIONSET_CHANNELS_TRACK, DMECLIP_CHANNEL );

	pChannelsClip->SetName( pAnimSet->GetName() );
	EnsureClipExtendsThroughoutParent( pChannelsClip, pShot, CLIP_PREROLL_TIME );
	pTrack->AddClip( pChannelsClip );

	if ( pTimeChannelsClip && pTimeChannelsClip != pChannelsClip )
	{
		pTimeChannelsClip->SetName( CFmtStr( "%s (time)", pAnimSet->GetName() ) );
		EnsureClipExtendsThroughoutParent( pTimeChannelsClip, pShot, CLIP_PREROLL_TIME );
		pTrack->AddClip( pTimeChannelsClip );
	}

	int nRigs = pRigs->Count();
	for ( int i = 0; i < nRigs; ++i )
	{
		CDmeRig *pRig = pRigs->Element( i );
		if ( pRig )
		{
			const CUtlVector< DmElementHandle_t > &children = pScene->GetChildren();
			MakeElementNameUnique( pRig, children );
			pScene->AddChild( pRig );
		}
	}
	return;
}

void EnsureClipExtendsThroughoutParent( CDmeClip *pChildClip, CDmeClip *pParentClip, DmeTime_t extends )
{
	DmeTime_t tChildStart = pParentClip->FromChildMediaTime( pChildClip->GetStartTime(), false );
	DmeTime_t tParentStart = pParentClip->GetStartTime() - extends;
	if ( tParentStart < tChildStart )
	{
		DmeTime_t tStart = pParentClip->ToChildMediaTime( tParentStart, false );
		DmeTime_t tOffset = pChildClip->ToChildMediaTime( tStart, false ) - pChildClip->GetStartInChildMediaTime();
		pChildClip->SetStartTime( tStart );
		pChildClip->SetTimeOffset( pChildClip->GetTimeOffset() + tOffset );
	}

	DmeTime_t tChildEnd = pParentClip->FromChildMediaTime( pChildClip->GetEndTime(), false );
	DmeTime_t tParentEnd = pParentClip->GetEndTime() + extends;
	DmeTime_t tEnd = MAX( tChildEnd, tParentEnd );
	tEnd = pParentClip->ToChildMediaTime( tEnd, false );
	pChildClip->SetDuration( tEnd - pChildClip->GetStartTime() );
}
