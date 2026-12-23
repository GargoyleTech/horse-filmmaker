#include "cbase.h"
#include "MovieDoc.h"
#include "moviemaker.h"
#include "animationseteditor.h"
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmetimeselection.h"

void CMovieDoc::MakeRoomForSamples( CDmeTimeSelection *oldts, CDmeTimeSelection *newts )
{
	CAnimationSetControl *pController = g_pMovieMaker->GetAnimationSetController();
	if ( !pController )
		return;

	CDmeFilmClip *shot = pController->GetAnimationSetClip();
	if ( !shot )
		return;

	DmeTime_t curtime = GetTime();

	DmeTime_t oldTimes[ TS_TIME_COUNT ];
	DmeTime_t newTimes[ TS_TIME_COUNT ];
	GetBoundedTimeSelectionTimes( curtime, oldts, oldTimes );
	GetBoundedTimeSelectionTimes( curtime, newts, newTimes );

	DmeTime_t cmt = ToCurrentMediaTime( curtime, false );
	DmeTime_t channelscliptime = shot->ToChildMediaTime( cmt, false );

	DmeTime_t leftShift = newTimes[ TS_LEFT_FALLOFF ] - oldTimes[ TS_LEFT_FALLOFF ];
	DmeTime_t rightShift = newTimes[ TS_RIGHT_FALLOFF ] - oldTimes[ TS_RIGHT_FALLOFF ];

	// If both fully infinite, then nothing to do here
	if ( leftShift == DMETIME_ZERO && rightShift == DMETIME_ZERO )
		return;

	CUtlLinkedList< LogPreview_t* > &selectedControls = pController->GetSelectedControlList();
	if ( selectedControls.Count() <= 0 )
		return;

	CAppUndoScopeGuard guard( NOTIFY_SETDIRTYFLAG, "Make Room For Samples" );

	for ( int i = selectedControls.Head(); i != selectedControls.InvalidIndex(); i = selectedControls.Next( i ) )
	{
		LogPreview_t *plp = selectedControls[ i ];

		CDmeChannelsClip *channelsClip = plp->m_hOwner;
		if ( !channelsClip )
			continue;

		DmeClipStack_t clipStack;
		channelsClip->BuildClipStack( &clipStack, GetCurrentMovie(), shot );

		DmeTime_t oldStartTime = clipStack.ToChildMediaTime( oldTimes[ TS_LEFT_FALLOFF ], false );
		DmeTime_t oldEndTime = clipStack.ToChildMediaTime( oldTimes[ TS_RIGHT_FALLOFF ], false );

		DmeTime_t newStartTime = clipStack.ToChildMediaTime( newTimes[ TS_LEFT_FALLOFF ], false );
		DmeTime_t newEndTime = clipStack.ToChildMediaTime( newTimes[ TS_RIGHT_FALLOFF ], false );

		DmeTime_t logLeftShift = clipStack.ToChildMediaDuration( leftShift );
		DmeTime_t logRightShift = clipStack.ToChildMediaDuration( rightShift );

		for ( int channel = 0; channel < LOG_PREVIEW_MAX_CHANNEL_COUNT; ++channel )
		{
			CDmeChannel *ch = plp->GetSelectedChannel( channel );
			if ( !ch )
				continue;

			CDmeLog *log = ch->GetLog();
			if ( !log || log->IsEmpty() )
				continue;

			CDmeLogLayer *pBaseLayer = log->GetLayer( 0 );
			if ( !pBaseLayer )
				continue;

			pBaseLayer->InsertKeyFromLayer( oldStartTime, pBaseLayer, oldStartTime );
			pBaseLayer->InsertKeyFromLayer( oldEndTime, pBaseLayer, oldEndTime );

			LogComponents_t nLogComponentFlags = plp->GetLogComponentFlagsForChannel( channel );
			bool bPreservePartialComponents = ( nLogComponentFlags != LOG_COMPONENTS_ALL );

			// If we are doing a partial component operation, mask out the values from the other components since we won't be removing them below
			if ( bPreservePartialComponents )
			{
				// We need to build a new layer which contains all of the samples at the old times for the masked off components and all of the samples time shifted for the new components, yeah!
				CDmeLogLayer *pNewBaseLayer = log->AddNewLayer();
				pNewBaseLayer->MakeRoomForSamplesMaskedSubcomponents( pBaseLayer, oldStartTime, oldEndTime, logLeftShift, logRightShift, nLogComponentFlags );
				// Remove the original base layer and destroy it
				CDmrElementArray< CDmeLogLayer > layers( log, "layers" ); layers.Remove( 0 );
				g_pDataModel->DestroyElement( pBaseLayer->GetHandle() );
			}
			else
			{

				int keyCount = pBaseLayer->GetKeyCount();
				for ( int key = 0; key < keyCount; ++key )
				{
					DmeTime_t keyTime = pBaseLayer->GetKeyTime( key );
					DmeTime_t newKeyTime = keyTime;

					if ( keyTime <= oldStartTime )
					{
						newKeyTime += logLeftShift;
					}
					else if ( keyTime >= oldEndTime )
					{
						newKeyTime += logRightShift;
					}
					else
					{
						pBaseLayer->RemoveKey( key );
						--key; --keyCount;
						continue;
					}

					if ( newKeyTime != keyTime )
					{
						pBaseLayer->SetKeyTime( key, newKeyTime );
					}
				}
			}
		}
	}
}
