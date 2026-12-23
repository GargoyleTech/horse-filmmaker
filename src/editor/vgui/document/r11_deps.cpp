#include "movieobjects/dmeparticlesystemdefinition.h"
// SFM: round 11, session dependency gathering (sounds / materials / files of clips, track groups and film clips).
// New SFM code (no donor source); callers outside the lane: 0x1b8610, 0x1c1700.
#include "cbase.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "tier1/utlsymbol.h"
#include "movieobjects/dmematerialoverlayfxclip.h"
#include "movieobjects/dmegamemodel.h"
#include "movieobjects/dmesound.h"
#include "movieobjects/dmeclip.h"
#include "tier1/fmtstr.h"
#include "timeline/timeline_elements.h"
#include "dmegameparticlesystem.h"
#include "sfmobjects/dmeprojectedlight.h"

// DECOMP: soft
void GatherClipDependencies_282840( CDmeClip *pClip, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, CUtlSymbolTable *pSounds, CUtlSymbolTable *pFiles );
void GatherTrackGroupDependencies_282ab0( CDmeTrackGroup *pTrackGroup, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, CUtlSymbolTable *pSounds, CUtlSymbolTable *pFiles );
void GatherDagDependencies_2825d0( CDmeDag *pDag, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, CUtlSymbolTable *pParticles );
void GatherShotDependencies_28b720( CDmeFilmClip *pClip, CUtlSymbolTable *pMaps, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, CUtlSymbolTable *pParticles, CUtlSymbolTable *pSounds, CUtlSymbolTable *pFiles );
void GatherMovieDependencies_28b7f0( CDmeFilmClip *pMovie, CUtlSymbolTable *pMaps, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, CUtlSymbolTable *pParticles, CUtlSymbolTable *pSounds, CUtlSymbolTable *pFiles );
// resource dependency helpers outside the lane (0x1f0020..0x1f1080)
bool GetMapDependencies_1f1080( const char *pMapName, CUtlSymbolTable *pMaps, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool GetMaterialDependencies_1f0020( const char *pMaterialName, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool GetModelDependencies_1f0680( const char *pModelName, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool GetParticleDefinitionDependencies_1f0200( CDmElement *pDefinition, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool FindPCFForParticleSystem_1f0990( const char *pParticleSystemName, char *pPCFFile, int nMaxLen );
bool GetPCFDependencies_1f07d0( const char *pPCFFile, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, bool bRecurse, bool bUnk );
bool CleanupFilename_1ee3d0( char *pOut, const char *pFileName, const char *pDir, const char *pExt, int nMaxLen );
class SoftFilmClip_4bc1f0 : public CDmeFilmClip
{
public:
	CDmeDag *Unk_4bc1f0() const;	// 0x4bc1f0 (CDmeFilmClip::GetScene with no arguments)
};
// DECOMP: endsoft

// SFM: 0x282ab0
void GatherTrackGroupDependencies_282ab0( CDmeTrackGroup *pTrackGroup, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, CUtlSymbolTable *pSounds, CUtlSymbolTable *pFiles )
{
	if ( !pMaterials && !pTextures && !pSounds && !pFiles )
		return;
	if ( !pTrackGroup )
		return;

	int nTracks = pTrackGroup->GetTrackCount();
	for ( int i = 0; i < nTracks; ++i )
	{
		CDmeTrack *pTrack = pTrackGroup->GetTrack( i );
		if ( !pTrack )
			continue;
		int nClips = pTrack->GetClipCount();
		for ( int j = 0; j < nClips; ++j )
		{
			GatherClipDependencies_282840( pTrack->GetClip( j ), pMaterials, pTextures, pSounds, pFiles );
		}
	}
}

// SFM: 0x28b720, one shot: its map, its material overlay, its track groups and its scene
void GatherShotDependencies_28b720( CDmeFilmClip *pClip, CUtlSymbolTable *pMaps, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, CUtlSymbolTable *pParticles, CUtlSymbolTable *pSounds, CUtlSymbolTable *pFiles )
{
	if ( !pClip )
		return;

	const char *pMapName = pClip->GetMapName();
	if ( pMapName && *pMapName )
	{
		GetMapDependencies_1f1080( pMapName, pMaps, pModels, pMaterials, pTextures, true, false );
	}

	CDmeMaterialOverlayFXClip *pOverlay = pClip->GetValueElement< CDmeMaterialOverlayFXClip >( "materialOverlay" );
	if ( pOverlay )
	{
		const char *pMaterial = pOverlay->GetValueString( "material" );	// SFM: read before the other arguments (0x28b720 +0x4e)
		GetMaterialDependencies_1f0020( pMaterial, pMaterials, pTextures, true, false );
	}

	int nTrackGroups = pClip->GetTrackGroupCount();
	for ( int i = 0; i < nTrackGroups; ++i )
	{
		GatherTrackGroupDependencies_282ab0( pClip->GetTrackGroup( i ), pMaterials, pTextures, pSounds, pFiles );
	}

	GatherDagDependencies_2825d0( pClip->GetScene(), pModels, pMaterials, pTextures, pParticles );
}

// SFM: 0x28b7f0, a movie: its map, its track groups, then every shot of the film track
void GatherMovieDependencies_28b7f0( CDmeFilmClip *pMovie, CUtlSymbolTable *pMaps, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, CUtlSymbolTable *pParticles, CUtlSymbolTable *pSounds, CUtlSymbolTable *pFiles )
{
	if ( !pMovie )
		return;

	const char *pMapName = pMovie->GetMapName();
	if ( pMapName && *pMapName )
	{
		GetMapDependencies_1f1080( pMapName, pMaps, pModels, pMaterials, pTextures, true, false );
	}

	int nTrackGroups = pMovie->GetTrackGroupCount();
	for ( int i = 0; i < nTrackGroups; ++i )
	{
		GatherTrackGroupDependencies_282ab0( pMovie->GetTrackGroup( i ), pMaterials, pTextures, pSounds, pFiles );
	}

	CDmeTrack *pFilmTrack = pMovie->GetFilmTrack();
	if ( !pFilmTrack )
		return;

	int nClips = pFilmTrack->GetClipCount();
	for ( int i = 0; i < nClips; ++i )
	{
		CDmeFilmClip *pShot = CastElement< CDmeFilmClip >( pFilmTrack->GetClip( i ) );
		GatherShotDependencies_28b720( pShot, pMaps, pModels, pMaterials, pTextures, pParticles, pSounds, pFiles );
	}
}

// SFM: 0x2825d0, a dag and its children: game model files, particle system definitions / pcf files, projected light textures
void GatherDagDependencies_2825d0( CDmeDag *pDag, CUtlSymbolTable *pModels, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, CUtlSymbolTable *pParticles )
{
	if ( !pModels && !pMaterials && !pTextures )
		return;
	if ( !pDag )
		return;

	char pPath[ MAX_PATH ];
	if ( pDag->IsA( CDmeGameModel::GetStaticTypeSymbol() ) )
	{
		const char *pModelName = static_cast< CDmeGameModel * >( pDag )->GetModelName();
		if ( pModelName && *pModelName && *pModelName != '*' )
		{
			GetModelDependencies_1f0680( pModelName, pModels, pMaterials, pTextures, true, false );
		}
	}
	else if ( pDag->IsA( CDmeGameParticleSystem::GetStaticTypeSymbol() ) )
	{
		if ( pMaterials || pTextures || pParticles )
		{
			CDmeGameParticleSystem *pSystem = static_cast< CDmeGameParticleSystem * >( pDag );
			if ( CDmElement *pDefinition = pSystem->SoftGetDefinition_22cc40() )
			{
				GetParticleDefinitionDependencies_1f0200( pDefinition, pMaterials, pTextures, true, false );
			}
			else
			{
				const char *pName = pSystem->SoftGetParticleSystemType_22cf70();
				if ( FindPCFForParticleSystem_1f0990( pName, pPath, sizeof( pPath ) ) )
				{
					if ( !pParticles || !pParticles->Find( pPath ).IsValid() )
					{
						if ( pParticles )
						{
							pParticles->AddString( pPath );
						}
						GetPCFDependencies_1f07d0( pPath, pMaterials, pTextures, true, false );
					}
				}
				else
				{
					Warning( "Unable to find PCF file for particle definition \"%s\"!\n", pName );
				}
			}
		}
	}
	else if ( pDag->IsA( CDmeProjectedLight::GetStaticTypeSymbol() ) )
	{
		if ( pTextures )
		{
			if ( CleanupFilename_1ee3d0( pPath, pDag->GetValueString( "texture" ), "materials", "vtf", MAX_PATH ) )
			{
				pTextures->AddString( pPath );
			}
			else
			{
				Warning( "Unable to clean up filename: '%s'\n", pDag->GetValueString( "texture" ) );
			}
		}
	}

	int nChildren = pDag->GetChildCount();
	for ( int i = 0; i < nChildren; ++i )
	{
		GatherDagDependencies_2825d0( pDag->GetChild( i ), pModels, pMaterials, pTextures, pParticles );
	}
}

// SFM: 0x282840, one clip: the game sound of a sound clip, the color correction file / post fx materials of an fx clip
void GatherClipDependencies_282840( CDmeClip *pClip, CUtlSymbolTable *pMaterials, CUtlSymbolTable *pTextures, CUtlSymbolTable *pSounds, CUtlSymbolTable *pFiles )
{
	if ( !pMaterials && !pTextures && !pSounds && !pFiles )
		return;
	if ( !pClip )
		return;

	if ( pClip->IsA( CDmeSoundClip::GetStaticTypeSymbol() ) )
	{
		if ( !pSounds )
			return;
		CDmeSound *pSound = static_cast< CDmeSoundClip * >( pClip )->m_Sound;
		if ( !pSound )
			return;
		const char *pSoundName = pSound->m_SoundName;
		if ( !pSoundName || !*pSoundName )
			return;
		pSounds->AddString( CFmtStr( "sound\\%s", pSoundName ) );
		return;
	}

	if ( !pClip->IsA( CDmeFXClip::GetStaticTypeSymbol() ) )
		return;

	if ( pClip->IsA( CDmeColorCorrectionFXClip::GetStaticTypeSymbol() ) )
	{
		if ( !pFiles )
			return;
		const char *pFileName = pClip->GetValue< CUtlSymbolLarge >( "filename" ).String();
		if ( !pFileName || !*pFileName )
			return;
		pFiles->AddString( pFileName );
		return;
	}

	if ( CDmeEnginePostFXClip *pPostFX = CastElement< CDmeEnginePostFXClip >( pClip ) )
	{
		// SFM: the materials are added even when only pFiles is wanted (0x282840 +0x185)
		if ( !pMaterials && !pTextures && !pFiles )
			return;
		GetMaterialDependencies_1f0020( "dev/noise_post", pMaterials, pTextures, true, false );
		GetMaterialDependencies_1f0020( "Effects/FilmScan256", pMaterials, pTextures, true, false );
		if ( !pFiles )
			return;
		const char *pFileName = pPostFX->GetValue< CUtlSymbolLarge >( "colorCorrectionTexture" ).String();
		if ( !pFileName || !*pFileName )
			return;
		pFiles->AddString( pFileName );
		return;
	}

	if ( CastElement< CDmeHSLGrainFXClip >( pClip ) )
	{
		GetMaterialDependencies_1f0020( "Effects/FilmScan256", pMaterials, pTextures, true, false );
		return;
	}

	if ( CDmeMaterialOverlayFXClip *pOverlay = CastElement< CDmeMaterialOverlayFXClip >( pClip ) )
	{
		const char *pMaterial = pOverlay->GetValueString( "material" );
		if ( pMaterial && *pMaterial )
		{
			GetMaterialDependencies_1f0020( pMaterial, pMaterials, pTextures, true, false );
		}
	}
}
