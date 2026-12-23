//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef PROPERTIESCONTAINER_H
#define PROPERTIESCONTAINER_H
#ifdef _WIN32
#pragma once
#endif

#include "toolutils/basepropertiescontainer.h"
#include "datamodel/dmehandle.h"
#include "movieobjects/idmeusersettingschangedlistener.h"

class CDmeLog;
class CDmeGameModel;
class CDmeAnimationSet;
class CDmeControlGroup;
class CDmeParticleSystemDefinition;

namespace vgui
{
	class Menu;
	class Panel;
};

class CPropertiesContainer : public CElementPropertiesTreeInternal, public IDmeUserSettingsChangedListener
{
	DECLARE_CLASS_SIMPLE( CPropertiesContainer, CElementPropertiesTreeInternal);

public:
	CPropertiesContainer( vgui::Panel *parent, const char *pName );

	virtual void GenerateContextMenu( int itemIndex, int x, int y );
	void SetDmeElement( CDmElement *pElement );
	void SetupWidgetInfo( AttributeWidgetInfo_t *pInfo, CDmElement *obj, CDmAttribute *pAttribute, int nArrayIndex );

	KEYBINDING_FUNC( OnGroup, KEY_G, 0, OnKeyGroup, "#elementpropertiestree_ongroup_help", 0 );
	KEYBINDING_FUNC( OnToggleVisibility, KEY_V, 0, OnKeyToggleVisibility, "#elementpropertiestree_ontogglevisibility_help", 0 );

	KEYBINDING_FUNC( OnAddItem, KEY_A, 0, OnKeyAddItem, "#elementpropertiestree_onadditem_help", 0 );

	MESSAGE_FUNC( OnRemoveOrphanedChannelsClips, "RemoveOrphanedChannelsClips" );
	MESSAGE_FUNC( OnAdoptOrphanedSceneElements, "AdoptOrphanedSceneElements" );
	MESSAGE_FUNC( OnRemoveRedundantKeysInLogs, "RemoveRedundantKeysInLogs" );
	MESSAGE_FUNC( OnRemoveConstantValuedChannels, "RemoveConstantValuedChannels" );
	MESSAGE_FUNC( OnShowChannelGraph, "ShowChannelGraph" );
	MESSAGE_FUNC( OnShowLogFilterDialog, "ShowLogFilterDialog" );
	MESSAGE_FUNC( OnCompressLogs, "OnCompressLogs" );
	MESSAGE_FUNC( OnDecompressLogs, "OnDecompressLogs" );
	MESSAGE_FUNC( OnToggleLayerCompression, "OnToggleLayerCompression" );
	MESSAGE_FUNC( OnShowLogGenerationDialog, "ShowLogGenerationDialog" );
	void OnFilterLog( KeyValues *pParams ); // SFM: message removed (its name string is not in stock ifm.dll; 36 message InitVars in stock ctor 0x2d94e0)
	void OnCancelFilter(); // SFM: message removed (its name string is not in stock ifm.dll; 36 message InitVars in stock ctor 0x2d94e0)
	void OnGenerateLog( KeyValues *pParams ); // SFM: message removed (its name string is not in stock ifm.dll; 36 message InitVars in stock ctor 0x2d94e0)
	void OnCancelLogGeneration(); // SFM: message removed (its name string is not in stock ifm.dll; 36 message InitVars in stock ctor 0x2d94e0)
	MESSAGE_FUNC( OnShowTrimHandlesDialog, "TrimHandles" );
	MESSAGE_FUNC_PARAMS( OnInputCompleted, "InputCompleted", pParams );

	void OnShowAddAttributeToAnimationSetDialog( int hElement ); // SFM: message removed (its name string is not in stock ifm.dll; 36 message InitVars in stock ctor 0x2d94e0)

	MESSAGE_FUNC_PARAMS( OnOpenContextMenu, "OpenContextMenu", params );

	void OnFaceModel(); // SFM: message removed (its name string is not in stock ifm.dll; 36 message InitVars in stock ctor 0x2d94e0)
	void OnTeleportModel(); // SFM: message removed (its name string is not in stock ifm.dll; 36 message InitVars in stock ctor 0x2d94e0)
	MESSAGE_FUNC( OnAddIllumPositionDag, "OnAddIllumPositionDag" );
	MESSAGE_FUNC( OnAddFireWeaponEffects, "OnAddFireWeaponEffects" );
	MESSAGE_FUNC_INT( OnAddLRFireWeaponEffects, "OnAddLRFireWeaponEffects", left );
	virtual void OnFileSelected( KeyValues *params ); // overriding CElementPropertiesTreeInternal::MESSAGE_FUNC_PARAMS( OnFileSelected )
	MESSAGE_FUNC( OnMoveCurrentCameraHere, "OnMoveCurrentCameraHere" );
	MESSAGE_FUNC( OnBakeStaticTransforms, "BakeStaticTransforms" );
	void OnAddTransformControlToAnimationSetDialog( int hElement ); // SFM: message removed (its name string is not in stock ifm.dll; 36 message InitVars in stock ctor 0x2d94e0)
	MESSAGE_FUNC_INT( OnCreateAnimationSet, "CreateAnimationSet", hElement );

	MESSAGE_FUNC( OnDumpLog, "OnDumpLog" );
	MESSAGE_FUNC( OnCreateParticleSystemInstance, "CreateParticleSystemInstance" );
	MESSAGE_FUNC( OnResetPhonemeMappings, "ResetPhonemeMappings" );
	MESSAGE_FUNC( OnImportHL2PhonemePresets, "ImportHL2PhonemePresets" );

	MESSAGE_FUNC( OnToggleShowMemoryUsage, "OnToggleShowMemoryUsage" );
	MESSAGE_FUNC( OnToggleShowUniqueID, "OnToggleShowUniqueID" );
	
	MESSAGE_FUNC_PARAMS( OnUserSettingsChanged, "OnUserSettingsChanged", message );

	// SFM: three Qt-shell messages follow OnUserSettingsChanged (stock ctor 0x2d94e0 +0x244..+0x24e; InitVars 0x2d8f30/0x2d8fc0/0x2d9060
	// register "ExportSelectedElementsThroughQt", "ImportElementThroughQt" (params), "MakeRootInElementViewerQt"; vftable slots 328-330).
	// Method names are not in the binary.
// DECOMP: soft
	MESSAGE_FUNC( Slot328_2d7d90, "ExportSelectedElementsThroughQt" );
	MESSAGE_FUNC_PARAMS( Slot329_2d4c60, "ImportElementThroughQt", pParams );
	MESSAGE_FUNC( Slot330_2d4d00, "MakeRootInElementViewerQt" );
// DECOMP: endsoft

private:
	CDmeEditorAttributeInfo *CPropertiesContainer::GetDefaultEditorAttributeInfo( CDmAttribute *pAttribute );

	void GetSelectionElements( CUtlVector< CDmElement * > &list );

	void FilterLog( CDmeLog *pLog, float flSamplesPerSecond, int nSampleRadius );

	void PopulateMenuWithAnimationSets( vgui::Menu *pMenu, CDmeFilmClip *pFilmClip, const char *pMsgName, bool bAddItemForCreateNew );
	CAppUndoScopeGuard *FindOrAddAnimationSetFromParams( int hElement, CDmeAnimationSet *&pAnimSet, CDmeFilmClip *&pFilmClip, CDmeChannelsClip *&pChannelsClip, CDmeControlGroup *&pSelectionGroup );

	void ExportParticleSystemDefinitions( const char *pFullPath );
	void CollectParticleSystemDefinitions( CDmElement *pElement, CDmrElementArray< CDmeParticleSystemDefinition > &collection );

	MESSAGE_FUNC( OnShowRoot, "OnShowRoot" );
	MESSAGE_FUNC( OnShowUserSettings, "OnShowUserSettings" );
	MESSAGE_FUNC( OnToggleLines, "OnToggleLines" );
	MESSAGE_FUNC( OnToggleDrawAlternateRowColors, "OnToggleDrawAlternateRowColors" );
	MESSAGE_FUNC( OnFontSizeBigger, "OnFontSizeBigger" );
	MESSAGE_FUNC( OnFontSizeSmaller, "OnFontSizeSmaller" );
	MESSAGE_FUNC( OnToggleHideSubColumn, "OnToggleHideSubColumn" );

	// SFM: (was m_SFMUnknown388[4]) the 4 extra bytes are the three Qt-shell message register bytes declared above (+pad); 0x3b4 m_hContextParentElement
	DmElementHandle_t m_hContextParentElement;
	DmElementHandle_t m_hContextSelectedElement;
	CUtlString		  m_sContextAttributeName;

	vgui::DHANDLE< vgui::Menu >	m_hRootContextMenu;
	// SFM: the filter/generation dialog handles are gone (stock ctor 0x2d94e0 +0x281..+0x288 only sets m_hRootContextMenu +0x3cc);
	// kept as undefined statics so the donor bodies that still name them compile
	static vgui::DHANDLE< vgui::Frame > m_hShowLogFilterDialog;
	static vgui::DHANDLE< vgui::Frame > m_hLogGenerationDialog;

	void RefreshDrawingGridFromUserSettings();
	void RefreshDrawingAlternateRowColorsFromUserSettings();
	void RefreshHideTypeSubColumnFromUserSettings();
	void RefreshFontSizeFromUserSettings();
	void RefreshShowMemoryUsageFromUserSettings();
	void RefreshShowUniqueIDFromUserSettings();

};

#endif // PROPERTIESCONTAINER_H
