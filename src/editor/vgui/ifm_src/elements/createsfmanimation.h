//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//===========================================================================//

#ifndef CREATESFMANIMATION_H
#define CREATESFMANIMATION_H

#ifdef _WIN32
#pragma once
#endif


//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class CDmeFilmClip;
class CDmeAnimationSet;
class CDmeGameModel;
class CDmeCamera;
class CDmeProjectedLight;


CDmeAnimationSet *CreateAnimationSet( CDmeFilmClip *pClip, const char *pSetName, CDmeGameParticleSystem *pParticleSystem );
CDmeAnimationSet *CreateModelAnimationSet( CDmeFilmClip *pClip, const char *pSetName, const char *pModelName, CDmeGameModel *pGameModel, bool bAttachToGameRecording, bool bCreateAtCamera );
CDmeAnimationSet *CreateAndNameAnimationSet( CDmeFilmClip *pClip, CDmeDag *pTarget );


// Remove all control groups and rebuild them from the defaults
void RebuildControlGroupsForAnimationSet( CDmeAnimationSet* pAnimationSet );

// Used when a model changes and needs animation sets reattached to it
void ReattachAnimationSetToGameModel( CDmeAnimationSet* pAnimationSet, CDmeFilmClip *pClip );

// SFM: stock 0x2260c0 takes a 5th argument, the CUtlBuffer log of 0x226810 (+0x144); the type is a guess
// DECOMP: soft
class CUtlBuffer;
void ReattachJointControls( CDmeAnimationSet *pAnimationSet, CDmeGameModel *pGameModel, CDmeFilmClip *pShot, CDmeChannelsClip *pChannelsClip, CUtlBuffer *pLog );
// DECOMP: endsoft
void AddBoneFromStudioHdr( CDmeAnimationSet *pAnimationSet, CDmeGameModel *pGameModel, CDmeFilmClip *pShot, CDmeChannelsClip *pChannelsClip, int bi, const char *basename );
void CreateChannelsAndControlsForBone( CDmeAnimationSet *pAnimationSet, CDmeGameModel *pGameModel, CDmeFilmClip *pShot, CDmeChannelsClip *pChannelsClip, int bi );

void BakeProceduralBones( CDmeAnimationSet *pAnimationSet, CDmeGameModel *pGameModel );
void EnableProceduralBones( CDmeAnimationSet *pAnimationSet, CDmeGameModel *pGameModel );

#endif // CREATESFMANIMATION_H
