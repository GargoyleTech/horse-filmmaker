//======= Copyright (c) 1996-2009, Valve Corporation, All rights reserved. ======
//
//===============================================================================

#include "cbase.h"
#include "MovieDoc.h"
#include "KeyValues.h"
#include "vgui_controls/Panel.h"
#include "toolviewportpage.h"
#include "ViewPortArea.h"
#include "FileSystem.h"
#include "tier0/icommandline.h"
#include "toolutils/enginetools_int.h"
#include "const.h"
#include "engine/ivmodelinfo.h"
#include "engine/ienginetrace.h"
#include "engine/ivdebugoverlay.h"
#include "iclientrenderable.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/itexture.h"
#include "materialsystem/icolorcorrection.h"
#include "engine/ivmodelinfo.h"
#include "engine/iclientleafsystem.h"
#include "studio.h"
#include "moviemaker.h"
#include "DmePuppet.h"
#include "tools/bonelist.h"
#include "vgui/ivgui.h"
#include "vgui/IInput.h"
#include "vgui_controls/menu.h"
#include "vgui_controls/messagebox.h"
#include "vgui/ISurface.h"
#include "toolframework/ienginetool.h"
#include "datamodel/idatamodel.h"
#include "toolutils/attributeelementchoicelist.h"
#include "datamodel/dmelement.h"
#include "ienginevgui.h"
#include "moviemaker.h"
#include "cdll_int.h"
#include "vgui/isurface.h"
#include "movieobjects/dmebookmark.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "movieobjects/dmetimeframe.h"
#include "movieobjects/dmecamera.h"
#include "movieobjects/dmetransform.h"
#include "movieobjects/dmegamemodel.h"
#include "movieobjects/dmesound.h"
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmematerialoverlayfxclip.h"
#include "movieobjects/dmeexpressionoperator.h"
#include "movieobjects/dmematerial.h"
#include "movieobjects/dmeanimationset.h"
#include "sfmobjects/dmeprojectedlight.h"
#include "dmeparticlesystem.h"
#include "dmegametempent.h"
#include "dmegamecommand.h"
#include "dmegameparticlesystem.h"
#include "bitmap/TGALoader.h"
#include "bitmap/TGAWriter.h"
#include "ifm_dragdrop.h"
#include "vstdlib/random.h"
#include "icliententity.h"
#include "iserverentity.h"
#include "toolframework/itoolframework.h"
#include "clipeditorstoryboardpage.h"
#include "clipeditortimelinepage.h"
#include "dmetransformpath.h"
#include "tier1/strtools.h"
#include "tier2/tier2.h"
#include "materialsystem/imaterialvar.h"
#include "dme_controls/dmecontrols.h"
#include "movieobjects/dmetimeselection.h"
#include "movieobjects/dmerig.h" // SFM: CollectRigsOnAnimationSet (PrepareMocap 0x297370 +0x146)
#include "dmepuppet.h" // SFM: lane copy (3-arg ctor), must come before any donor include of it
#include "dmepuppetcollide.h"
#include "AnimationSetEditor.h"
#include "sfm_utils.h"
#include "midiutils.h"
#include "soundemittersystem/isoundemittersystembase.h"
#include "movielayoff.h"
#include "sfm_poisson.h"
#include "createsfmanimation.h"
#include "ipreviewchangedlistener.h"
#include "renderparm.h"
#include "bitmap/floatbitmap.h"
#include "mathlib/halton.h"
#include "engine/SndInfo.h"
#include "shaderapi/ishaderapi.h"
#include "comiccreator/comicbookcontroller.h"
#include "soundchars.h"
#include "SetProgressiveRefinementDialog.h"
#include "sfmobjects/sfmanimationsetutils.h"
#include "tier2/fileutils.h"
#include "movieobjects/dmeusersettings.h"
#include "qtremotematerial.h"
#include "videocachectrl.h"
#include "tier0/stacktools.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// DECOMP: soft
// SFM: CDmeFilmClip::GetScene() lost the bCreateIfNull argument; the no-arg version is the folded 0x4bc1f0
// (soft name shared with animation_logic/animsetutils4.cpp).
class SoftRigHandleOwner : public CDmeFilmClip
{
public:
	CDmeDag *Unk_4bc1f0() const;
};
// DECOMP: endsoft
// DECOMP: soft
// SFM: stock 0x8bac0, MatrixInvert variant for scaled matrices (callers 0x29ccb0+0x2fa, 0x29d0c0, 0x299040)
void MatrixInvertWithScale( const matrix3x4_t &in, matrix3x4_t &out );
// SFM: stock 0x1a0680, VectorITransform variant for scaled matrices (RecordBaseFlex 0x290040 +0xb2; name from controller_qt)
void VectorInverseTransformWithScale( const Vector &point, const matrix3x4_t &matrix, Vector &out );
// DECOMP: endsoft
#include "ifmtool_vslots_soft.h"	// SFM: CIFMTool vftable differs from the donor
#define SFM_GetScene( pClip ) ( ( ( SoftRigHandleOwner * )( CDmeFilmClip * )( pClip ) )->Unk_4bc1f0() )

#define IFM_SNAP_SOUND "tools/ifm/ifm_snap.wav"

using namespace vgui;

// DECOMP: soft
CDmeChannel *CreateRecordingChannel_27f630( const char *pName, CDmeChannelsClip *pChannelsClip, CDmElement *pElement, const char *pAttrName, ChannelMode_t mode );
// DECOMP: endsoft
template < class T >
CDmeChannel *CreateRecordingChannel( const char *pName, CDmeChannelsClip *pChannelsClip, CDmElement *pElement, const char *pAttrName, const T &value )
{
	pElement->SetValue( pAttrName, value ); // must do this first, in case it needs to create the attribute, which must exist before trying to get the log

	return CreateRecordingChannel_27f630( pName, pChannelsClip, pElement, pAttrName, CM_RECORD ); // SFM: see above
}

// The client game DLLs fill the full public PortalRecordingState_t (toolframework/itoolframework.h:
// halfWidth, halfHeight, portalType; isPortal2 at +0x28 on x64), CPortalRenderable_FlatBasic::
// GetToolRecordingState in src/games/common. The stock SFM layout (isPortal2 at +0x14) read the
// low byte of halfWidth as isPortal2 and picked the wrong portal render target.
// halfWidth/halfHeight/portalType are dynamic DmeGamePortal attributes (CDmeGamePortal has no
// CDmaVar for them); UpdateGamePortalState and the Qt host send them back to the client.
void CMovieDoc::RecordPortal( DmeEntityLog_t *log, PortalRecordingState_t *pPortal, bool bCreateChannels )
{
	VPROF_BUDGET( "CMovieDoc::RecordPortal", VPROF_BUDGETGROUP_TOOLS );

	CDmeGamePortal *pGamePortal = CastElement< CDmeGamePortal >( log->hPortal );
	if ( !pPortal || !pGamePortal )
		return;

	const char *pPortalType = ( pPortal->m_portalType && *pPortal->m_portalType ) ? pPortal->m_portalType : "Prop_Portal";
	if ( bCreateChannels )
	{
		CreateRecordingChannel( "staticAmount",				log->hChannelsClip, log->hPortal, "staticAmount",	pPortal->m_fStaticAmount );
		CreateRecordingChannel( "secondaryStaticAmount",	log->hChannelsClip, log->hPortal, "secondaryStaticAmount",	pPortal->m_fSecondaryStaticAmount );
		CreateRecordingChannel( "openAmount",				log->hChannelsClip, log->hPortal, "openAmount",		pPortal->m_fOpenAmount );
		CreateRecordingChannel( "halfWidth",				log->hChannelsClip, log->hPortal, "halfWidth",		pPortal->m_fHalfWidth );
		CreateRecordingChannel( "halfHeight",				log->hChannelsClip, log->hPortal, "halfHeight",		pPortal->m_fHalfHeight );
		CreateRecordingChannel( "portalId",					log->hChannelsClip, log->hPortal, "portalId",		pPortal->m_nPortalId );
		CreateRecordingChannel( "linkedPortalId",			log->hChannelsClip, log->hPortal, "linkedPortalId",	pPortal->m_nLinkedPortalId );
		CreateRecordingChannel( "isPortal2",				log->hChannelsClip, log->hPortal, "isPortal2",		pPortal->m_bIsPortal2 );
		// The type never changes during a take: a plain attribute, not a string log.
		pGamePortal->SetValue( "portalType", pPortalType );
	}
	else
	{
		// set portal state
		pGamePortal->m_flStaticAmount = pPortal->m_fStaticAmount;
		pGamePortal->m_flSecondaryStaticAmount = pPortal->m_fSecondaryStaticAmount;
		pGamePortal->m_flOpenAmount = pPortal->m_fOpenAmount;
		pGamePortal->SetValue( "halfWidth", pPortal->m_fHalfWidth );
		pGamePortal->SetValue( "halfHeight", pPortal->m_fHalfHeight );
		pGamePortal->m_nPortalId = pPortal->m_nPortalId;
		pGamePortal->m_nLinkedPortalId = pPortal->m_nLinkedPortalId;
		pGamePortal->m_bIsPortal2 = pPortal->m_bIsPortal2;
		pGamePortal->SetValue( "portalType", pPortalType );
	}
}

void CMovieDoc::PasteSamplesFromKeyValues( /* SFM: no CDmeTimeSelection *ts (0x2aca10 +0x77; 0x2a0bc0) */ TimeSelection_t *pBaseTimes, DmeTime_t rebaseTime, CUtlVector< KeyValues * >& list, bool blendFalloff, bool bReverse, bool bReveal, float intensity, bool updatePreview /*= true */ )
{
	if ( !UseQtPortOrVGui_2baf60() )
		return;

	CAnimationSetControl *pController = g_pMovieMaker->GetAnimationSetController();
	if ( !pController )
		return;

	CDmeFilmClip *shot = pController->GetAnimationSetClip();
	if ( !shot )
		return;

	CUtlLinkedList< LogPreview_t* > &selectedControls = pController->GetSelectedControlList();
	if ( selectedControls.Count() <= 0 )
		return;

	// Now paste in the new samples and resample time as needed
	if ( list.Count() == 0 )
		return;

	DmeTime_t curtime;
	{
		DmeTime_t t = GetTime();
		curtime = t;
	}
	CUtlVector< DmElementHandle_t > dummy;
	SetClipRenderTime( GetCurrentMovie(), curtime, curtime, dummy, false );

	CAppUndoScopeGuard *pGuard = NULL;
	if ( updatePreview )
	{
		pGuard = new CAppUndoScopeGuard( NOTIFY_SETDIRTYFLAG, "Paste Samples" );
	}

	DmeLog_TimeSelection_t	params;
	g_pMovieMaker->GetActiveTimeSelectionParams( params );
	if ( intensity != -1.0f )
	{
		params.m_flIntensity = intensity;
	}

	for ( int i = selectedControls.Head(); i != selectedControls.InvalidIndex(); i = selectedControls.Next( i ) )
	{
		LogPreview_t *plp = selectedControls[ i ];

		CDmeChannelsClip *channelsClip = plp->m_hOwner;
		if ( !channelsClip )
			continue;

		DmeClipStack_t clipStack;
		channelsClip->BuildClipStack( &clipStack, GetCurrentMovie(), shot );

		DmeLog_TimeSelection_t logSpaceParams = params;
		clipStack.ToChildMediaTime( logSpaceParams.m_nTimes, true );

		TimeSelection_t logSpaceBaseTimes = logSpaceParams.m_nTimes;
		if ( pBaseTimes )
		{
			logSpaceBaseTimes = *pBaseTimes;
			clipStack.ToChildMediaTime( logSpaceBaseTimes, true );
		}

		if ( rebaseTime != DMETIME_INVALID )
		{
			DmeTime_t logBaseOffset = clipStack.ToChildMediaTime( rebaseTime, false );
			for ( int i = 0; i < TS_TIME_COUNT; ++i )
			{
				logSpaceBaseTimes[ i ] -= logBaseOffset;
			}
		}
			

		DmeTime_t cutTimes[ TS_TIME_COUNT ];

		for ( int tsType = 0; tsType < TS_TIME_COUNT; ++tsType )
		{
			cutTimes[ tsType ] = clipStack.ToChildMediaTime( params.m_nTimes[ tsType ], false );
		}

		for ( int channel = 0; channel < LOG_PREVIEW_MAX_CHANNEL_COUNT; ++channel )
		{
			CDmeChannel *ch = plp->GetSelectedChannel( channel );
			if ( !ch )
				continue;

			CDmeLog *log = ch->GetLog();
			if ( !log )
				continue;

			CDisableUndoScopeGuard noundo;

			KeyValues *kv = FindLayerInPasteData( list, log, ch );
			if ( !kv )
				continue;

			if ( Q_stricmp( kv->GetName(), "ControlLayers" ) )
				continue;
			LayerSelectionData_t *data = reinterpret_cast< LayerSelectionData_t * >( kv->GetPtr( "LayerData" ) );
			if ( !data )
				continue;

			CDmeLogLayer *sourceLayer = data->m_vecData[ 0 ].m_hData.Get();
			if ( !sourceLayer || sourceLayer->GetKeyCount() <= 0 )
				continue;

			CDmeLogLayer *destLayer = NULL;

			if ( g_pChannelRecordingMgr->IsRecordingLayerActive() )
			{
				// Add the channel to the recording layer if it is not already assigned to it. It will
				// already be assigned if the modification layer is re-applying the recording layer.
				if ( ch->GetRecordLayerIndex() < 0 )
				{
					g_pChannelRecordingMgr->AddChannelToRecordingLayer( ch, LOG_COMPONENTS_ALL, NULL, NULL );
				}
				destLayer = log->GetLayer( log->GetTopmostLayer() );
			}
			else
			{
				// This operation is undoable
				CEnableUndoScopeGuard sg;
				destLayer = log->AddNewLayer( true );
			}

			if ( !destLayer )
			{
				Assert( 0 );
				continue;
			}

			DmeLog_TimeSelection_t clipBoardParams;
			clipBoardParams.m_nTimes[ TS_LEFT_FALLOFF ]  = data->m_nTimes[ TS_LEFT_FALLOFF ]; 
			clipBoardParams.m_nTimes[ TS_LEFT_HOLD ]	 = data->m_nTimes[ TS_LEFT_HOLD ];	  
			clipBoardParams.m_nTimes[ TS_RIGHT_HOLD ]	 = data->m_nTimes[ TS_RIGHT_HOLD ];	  
			clipBoardParams.m_nTimes[ TS_RIGHT_FALLOFF ] = data->m_nTimes[ TS_RIGHT_FALLOFF ];

			// Restrict components
			logSpaceParams.m_nComponentFlags = plp->GetLogComponentFlagsForChannel( channel );
			if ( logSpaceParams.m_nComponentFlags != LOG_COMPONENTS_ALL )
			{
				logSpaceParams.m_flThreshold = 0.0f;
			}

			if ( bReveal )
			{	
				if ( logSpaceBaseTimes == logSpaceParams.m_nTimes && !bReverse )
				{
					log->RevealUsingTimeSelection( logSpaceParams, sourceLayer );
				}
				else
				{
					log->RescaleAndRevealUsingTimeSelection( logSpaceParams, logSpaceBaseTimes, sourceLayer, bReverse );
				}
			}
			else
			{
				log->PasteAndRescaleSamples( sourceLayer, clipBoardParams, logSpaceParams, blendFalloff, bReverse );

				if ( intensity != -1.0f )
				{
					log->BlendLayersUsingTimeSelection( logSpaceParams );
				}
			}

			if ( g_pChannelRecordingMgr->IsRecordingLayerActive() == false )
			{
				// This operation is undoable
				CEnableUndoScopeGuard sg;
				log->FlattenLayers( logSpaceParams.m_flThreshold, 0 );
			}
		}
	}

	if ( updatePreview )
	{
		g_pMovieMaker->FirePreviewChangedListeners( PCL_RESAMPLE_LOGS, "PreviewUpdate:  Paste Samples\n" );
	}

	if ( pGuard )
	{
		delete pGuard;
	}
}
