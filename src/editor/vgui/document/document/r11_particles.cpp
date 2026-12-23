// SFM: round 11, the recursive "particleFiles" loader called by CMovieDoc::ReloadFromDatabase (0x2b0680 +0x1bb)
#include "cbase.h"
#include "datamodel/dmattributevar.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmeanimationset.h"
#include "particles/particles.h"

// DECOMP: soft
void Unk_28bd80( CDmeFilmClip *pClip );
// DECOMP: endsoft

// SFM: 0x28bd80, the clip's particle files, then those of its animation sets, then every clip of its film track
void Unk_28bd80( CDmeFilmClip *pClip )
{
	if ( !pClip )
		return;

	CDmrStringArray particleFiles( pClip, "particleFiles" );
	int nCount = particleFiles.IsValid() ? particleFiles.Count() : 0;
	for ( int i = 0; i < nCount; ++i )
	{
		g_pParticleSystemMgr->ReadParticleConfigFile( particleFiles[ i ], true, true );
	}

	CAnimSetGroupAnimSetTraversal traversal( CastElement< CDmeFilmClip >( pClip ) );
	while ( CDmeAnimationSet *pAnimSet = traversal.Next() )
	{
		CDmrStringArray animSetParticleFiles( pAnimSet, "particleFiles" );
		int nAnimSetCount = animSetParticleFiles.IsValid() ? animSetParticleFiles.Count() : 0;
		for ( int i = 0; i < nAnimSetCount; ++i )
		{
			g_pParticleSystemMgr->ReadParticleConfigFile( animSetParticleFiles[ i ], true, true );
		}
	}

	CDmeTrack *pFilmTrack = pClip->GetFilmTrack();
	int nClips = pFilmTrack ? pFilmTrack->GetClipCount() : 0;
	for ( int i = 0; i < nClips; ++i )
	{
		Unk_28bd80( static_cast< CDmeFilmClip * >( pFilmTrack->GetClip( i ) ) );
	}
}
