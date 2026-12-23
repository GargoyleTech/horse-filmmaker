//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef ANIMATIONSETEDITORCONTROLLER_H
#define ANIMATIONSETEDITORCONTROLLER_H
#ifdef _WIN32
#pragma once
#endif

#include "dme_controls/BaseAnimationSetEditorController.h"
#include "sfmobjects/sfmanimationsetutils.h"
#include "ipreviewchangedlistener.h"


struct LogPreview_t;
struct MDLSquenceLayer_t;

enum ChangeFlag_t
{
	CHANGE_FLAG_SET,
	CHANGE_FLAG_CLEAR,
	CHANGE_FLAG_TOGGLE,
};


class CAnimationSetEditor;
class CAnimationSetControl : public CBaseAnimationSetControl
{
public:
	CAnimationSetControl();

	virtual void ChangeAnimationSetClip( CDmeFilmClip *pFilmClip );
	virtual void OnControlsAddedOrRemoved();
	virtual void OnSliderRangeRemapped();

	bool AreMultipleTransformsSelected();
	void GetSelectedDagNodes( CUtlVector< CDmeDag* > &dagList );

	void GetSelectedControlGroups( CUtlVector< CDmeControlGroup * > &groupList ) const;
	// SFM: second argument (ret 8 at 0x1e2490/0x1e25f0): replaces the single selected group when exactly one is selected
	bool ChangeSelectedControlGroupsVisible( ChangeFlag_t changeType, CDmeControlGroup *pSFMGroup = NULL );
	bool ChangeSelectedControlGroupsSelectable( ChangeFlag_t changeType, CDmeControlGroup *pSFMGroup = NULL );

	CUtlLinkedList< LogPreview_t* >& GetSelectedControlList();
	CUtlVector< LogPreview_t* >& GetFullControlList();

	// Selects an animation to import
	void SelectImportAnimation( CDmeAnimationList *pAnimationList, bool bVisibleOnly, CDmeAnimationSet *pAnimSet, const char *pFileName = NULL );

	// Imports a specific channels clip into the animation set
	void ImportAnimations( CDmeChannelsClip *pChannelsClip, bool bVisibleOnly, CDmeAnimationSet *pAnimSet, const char *pFilename = NULL );
	void ShowImportAnimationConfirmationDialog( CDmeChannelsClip *pChannelsClip, bool bVisibleOnly, CDmeAnimationSet *pAnimSet, const char *pFilename = NULL );

	void OnExportAnimation_FileSelected( KeyValues *kv );
	void OnImportAnimation_FileSelected( KeyValues *kv );

	void ExportAnimation( const char *pFileName, const char *pAnimName, const CUtlVector< CDmeChannel* > &channels, CDmeGameModel *pGameModel );

	void GetSelectedAnimationSets( CUtlVector< CDmeAnimationSet* > &animationSetList ) const;
	void GetAnimationSetScriptList( CUtlVector< CUtlString > &scriptList );
	void GetDagScriptList( CUtlVector< CUtlString > &scritpList );

	virtual RecordingState_t GetRecordingState() const;
	RecordingState_t GetPreviousRecordingState() const;
	void SetRecordingState( RecordingState_t state, bool updateSettings );

	void OnLoadRigScript_FileSelected( KeyValues *kv );
	// SFM: both RunScript overloads take a third bool (ret 0xc at 0x1e1f70 / 0x1e2730); the buffer version only
	// shows the "Errors running script" message box when it is set (0x1e1f70 +0x168 cmp [ebp+0x10]).
	bool RunScript( const char *pchFileName, CDmeAnimationSet *pAnimSet, bool bShowErrors );
	bool RunScript( const CUtlBuffer &scriptBuffer, CDmeAnimationSet *pAnimSet, bool bShowErrors );
	void SetOverrideParentOnDag( CDmeDag *pTargetDag, CDmeDag *pParentDag, bool bPosition, bool bRotation );
	void ToggleOverrideParentOnDag( CDmeDag *pTargetDag, bool bPosition, bool bRotation );
	void AttachSelectedTransformsToTarget( const CDmeDag *pTargetDag, const Vector& offset, bool bMaintainOffset );
	void MoveSelectedTransformsToTarget( CDmeDag *pTargetDag );
	void RemoveConstraintsFromSelectedDags();
	void BakeConstraintsOnSelectedDags();
	void ResetTransformPivot( bool bViewCenter );

	DmeTime_t GetHeadTimeInShotTime() const;


	void ImportSequence( CUtlVector< KeyValues * > &importData, DmeTime_t &importDuration, const char *pSequenceName, const CUtlVector< float > *pPoseParameters = NULL, const CUtlVector< MDLSquenceLayer_t > *pLayers = NULL, bool bRootMotion = true );

	// moved from CAnimSetAttributeSliderPanel
	void PerformRecomputePreview();

	virtual void ProceduralPreset_UpdateCrossfade( AttributeDict_t *values, int nPresetType );

	// from CViewPortArea:
	LogPreview_t			*GetPrimaryTransformContext();
	CDmeTransformControl	*GetMostRecentlySelectedTransformControl();
	// SFM: the world space pivot moved from CViewPortArea into the controller (m_vWorldPivot +0xbc). Bodies are the
	// donor CViewPortArea ones; names from the donor (same declarations as the tools3d lane), soft.
	// DECOMP: soft
	void SetPivotPointWorldSpace( const Vector &vecPivot );		// 0x1e0e00
	void UpdateControlPivot();									// 0x1e04e0
	void ResetControlPivot();									// 0x1e0e30
	void UpdateWorldSpacePivotFromControl();					// 0x1e0560
	void UpdateSelectionFromQt_1df990( CUtlVector< struct SoftQtControlRec_1df990 * > *pControls );	// 0x1df990
	// SFM: CBaseAnimationSetControl helper at 0x3a3280 (dme_controls; false when the set's target dag is hidden)
	bool IsAnimSetRendered_3a3280( CDmeAnimationSet *pAnimSet );	// 0x3a3280
	// DECOMP: endsoft

	// from C3DMoveTransformTool:
	void		UpdateTransforms( bool bForceAll, bool bInitialAndCurrent );
	void		SelectTransform( LogPreview_t *pTransform, ESelectionMode selectMode );

	void	ComputeContextsAncestorBeingManipulated();
	bool	AreAnyControlsForOperatorsSelected( const CUtlVector< CDmeOperator * > &operatorList ) const;

	// SFM: overrides of SFM-virtual CBaseAnimationSetControl methods (stock ??_7CAnimationSetControl@@6B@ 0xacfe5c
	// slots +0x14/+0x18/+0x1c/+0x20/+0x28 = 0x1ded20/0x1ded40/0x1defb0/0x1defd0/0x1dfbc0, ctor 0x1e0d90)
	virtual void SetWorkCameraParent( CDmeDag *pWorkCameraParent );
	virtual CDmeDag *GetWorkCameraParent();
	virtual void UpdatePreviewSliderValues();
	virtual void UpdatePreviewSliderTimes();
protected:
	virtual CUtlSymbolLarge GetElementNameSymbol( const CDmElement *pElement );

protected:

	virtual void GetAnimatedPresetTimeParameters( DmeTime_t &tHead, DmeTime_t &tStart, DmeTime_t &tEnd );

	virtual void FireControlSelectionChangedListeners();
	virtual void FireRebuildControlHierarchyListeners();

	virtual SelectionInfo_t *FindSelectionInfoForControl( const CDmElement *pControl );

	void GetControlsForAnimSet( CDmeAnimationSet *pAnimSet, CUtlVector< LogPreview_t* > &list, bool bTransformOnly );

	int BuildVisibleChannelList( CUtlVector< CDmeChannel* > &channels, CDmeAnimationSet *pAnimSet );
	int BuildFullChannelList   ( CUtlVector< CDmeChannel* > &channels, CDmeAnimationSet *pAnimSet );
	
	void GetSelectedControlGroups_R( CDmeControlGroup *pControlGroup, CUtlVector< CDmeControlGroup * > &groupList ) const;

	RecordingState_t					m_RecordingState;
	RecordingState_t					m_PreviousRecordingState;
	bool								m_bRequestedRebuildHierarchy;

	CUtlVector< LogPreview_t* >			m_FullControlList;
	// SFM: new Vector at +0xbc, copied from vec3_origin in the ctor (0x1e0d90 +0x45)
	Vector								m_vWorldPivot;	// SFM: CViewPortArea's pivot (0x1e04e0 +0x52)

	// from CViewPortArea:
	bool	AreAnyAncestorsInList( CUtlLinkedList< LogPreview_t* >& fullList, int checkIndex ) const;
};

#endif // ANIMATIONSETEDITORCONTROLLER_H
