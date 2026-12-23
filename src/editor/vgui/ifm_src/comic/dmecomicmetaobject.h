//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef DMECOMICMETAOBJECT_H
#define DMECOMICMETAOBJECT_H

#ifdef _WIN32
#pragma once
#endif

#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"

#include "dmecomicpoint.h"
#include "comicbooklogging.h"

#include "vgui/KeyCode.h"
#include "vgui/MouseCode.h" // SFM: base ProcessMouse*Pressed (slots 64-66)

class CDmeComicPage;
class CDmeComicLayer;
class CCairoContext;
class CDmeComicPath;
class CDmeComicTextBox;
class CDmeComicTail;
class CDmeComicBoundingBox;

class CDmeComicMetaObject : public CDmElement
{
	DEFINE_ELEMENT( CDmeComicMetaObject, CDmElement );

public:
	virtual	void OnAttributeChanged( CDmAttribute *pAttribute );
	virtual void UseOnAttributeChangedNotification( bool newValue, bool notifyOnTrue = false );
	
	// transient
	virtual bool GetIsSelected();
	virtual void SetIsSelected( bool newValue );
	virtual bool GetIsInSingleEditMode();
	virtual void SetIsInSingleEditMode( bool newValue );
	virtual void SetSelectedPath( CDmeComicPath *newValue );
	virtual CDmeComicPath *GetSelectedPath();

	virtual CDmeComicPage *GetPage();
	virtual CDmeComicLayer *GetLayer();

	virtual CDmeComicPath* GetPath();
	// virtual void SetPath( CDmeComicPath *newValue );
	virtual CDmeComicPoint *GetPointUnderXYInPath( CDmeComicPath *path, float scaledX, float scaledY, float scaleFactor, ComicCurvePointType_t *selectedCurvePoint);
	virtual CDmeComicPoint *GetPointUnderXY( float scaledX, float scaledY, float scaleFactor, ComicCurvePointType_t *selectedCurvePoint, CDmeComicPath **selectedPath );

	virtual CDmaColor GetBackgroundColor();
	virtual void SetBackgroundColor( Color newValue );
	virtual bool GetUseBackground();
	virtual void SetUseBackground( bool newValue );
	virtual CDmaColor GetForegroundColor();
	virtual void SetForegroundColor( Color newValue );
	virtual CDmaColor GetFrameColor();
	virtual void SetFrameColor( Color newValue );
	virtual float GetFrameWidth();
	virtual void SetFrameWidth( float newValue );
	virtual bool GetUseFrame();
	virtual void SetUseFrame( bool newValue );
		
	virtual void SetFontFaceName( const char *name );
	virtual const char *GetFontFaceName();
	virtual void SetFontSize( float fontSize );
	virtual void SetFontDelta( float fontDelta );
	virtual float GetFontSize( );

	virtual void CollectPointsIntoVector( CUtlVector< CDmeComicPoint *> &vector, bool onlyTailPoints = false );

	virtual void SetShouldUpdateForBoundingBox( bool shouldUpdate, bool forceUpdate = false );
	virtual void BoundingBoxHasChanged( CDmeComicBoundingBox *changedBoundingBox );
	virtual void UpdateBoundingBoxFromChildren();
	virtual CDmeComicBoundingBox *GetBoundingBox();

	virtual CDmeComicTextBox *GetTextBox();
	// SFM: SetTextSelectionIndexes is no longer a base virtual (stock slot 49 is GetTailArray, 0x22b000; SetIsSelected 0x10270 calls GetTextBox()->slot 100)
	
	virtual CDmaElementArray< CDmeComicTail > *GetTailArray();

	virtual void MoveBoundingBoxTo( float moveX, float moveY , bool isTailFixed = false );
	virtual void MoveBoundingBoxBy( float moveX, float moveY , bool isTailFixed = false, bool forceUpdate = true );
	virtual void MoveSelectedPointBy( float moveX, float moveY, bool isControlDown = false, bool shouldStoreUndo = false );

	virtual void ResizeTextBoxByDeltaPercentageOnCenter( float delta, bool forceUpdate  );
	virtual void ResizeBoundingBoxByDeltaPercentageOnCenter( float delta );
	virtual void ResizeBoundingBoxByDeltaPercentageXYOnOrigin( float deltaX, float deltaY, float originX, float originY,
		bool isShiftDown = false, bool isControlDown = false, bool isAltDown = false,bool forceUpdate = true  );
	virtual void BoundingBoxWasResized( float deltaX1, float deltaY1, float deltaX2, float deltaY2,  bool isShiftDown, bool isControlDown, bool isAltDown );
	
	virtual void PaintToCairoContext( CCairoContext *context, float scaleFactor = 1.0, bool drawToScreen = true, bool isDragging = false );
	virtual void PaintSelectionToCairoContext( CCairoContext *context, float scaleFactor, bool drawToScreen = true, bool isDragging = false );
	virtual void PaintSingleEditSelectionToCairoContext( CCairoContext *context, float scaleFactor = 1.0, bool drawToScreen = true, bool isDragging = false );

	virtual bool ProcessKeyCodeTyped( vgui::KeyCode code );
	virtual bool ProcessKeyTyped( wchar_t unichar );
	virtual bool ProcessMouseWheeled( int delta, bool isInSingleEditMode );
	virtual bool ProcessMouseMoved( float moveX, float moveY, bool isModifierDown );
	// SFM: stock slots 64-66 (all 0x104a0, ret 16, return false) are new: the mouse-pressed handlers moved into
	// the base (CDmeComicTextBox slots 64-66 = 0x1ddd0/0x1de10/0x1de90; balloon 0xd660 calls textbox slot 64 at +0x100)
	virtual bool ProcessMousePressed( vgui::MouseCode code, float scaledX, float scaledY, bool isShiftDown );
	virtual bool ProcessMouseDoublePressed( vgui::MouseCode code, float scaledX, float scaledY, bool isShiftDown );
	virtual bool ProcessMouseTriplePressed( vgui::MouseCode code, float scaledX, float scaledY, bool isShiftDown );

	void SetTemplateBaseID( const char *pID );
	const char *GetTemplateBaseID( );

	virtual void StoreUndoValues();

	virtual bool HasParentObject();
	virtual CDmeComicMetaObject *GetParentObject();
	// SFM: stock slots 70-80 are new (vftable 0xa8b214); names from the bulk header where known
	virtual CDmaElementArray< CDmeComicMetaObject > &Slot70_4cc520();	// SFM: returns the connected objects (layer RemoveObject 0xfe80 iterates it)
	virtual void Slot71_104b0( CDmeComicMetaObject *a1 );	// SFM: pointer arg (0xfe80, 0x6ac0)
	virtual void Slot72_104d0( CDmeComicMetaObject *a1 );	// SFM: pointer arg (0xfe80, 0x6ac0)
	virtual CDmeComicMetaObject *GetReferringConnection();
	virtual int Slot74_104f0();
	virtual void Slot75_12110( CUtlVector< CDmeComicMetaObject * > &objects, bool bFromRoot );	// SFM: 0x12110 collects connected objects (balloon paint 0xe5f0 passes a local vector, true)
	virtual CDmeComicPoint *Slot76_10960();	// SFM: 0x10960 returns m_ConnectionPoint (+0x68); template controller 0x61b0 calls ->SetXY
	virtual int Slot77_10520( int a1 );
	virtual void AddConnectedObject( CDmeComicMetaObject *pObject );
	virtual bool Slot79_111e0( int a1 );
	virtual void Slot80_11c80();

protected:

	CDmaElement< CDmeComicPath > m_Path;
	CDmaElement< CDmeComicPoint > m_ConnectionPoint;	// SFM: +0x68 "connectionPoint" (OnConstruction attribute table)
	
	CDmaColor m_BackgroundColor;
	CDmaVar < bool > m_UseBackground;
	CDmaColor m_ForegroundColor;
	CDmaColor m_FrameColor;
	CDmaVar < float > m_FrameWidth;
	CDmaVar < bool > m_UseFrame;
	CDmaString m_TemplateBaseID;
	CDmaElement< CDmeComicBoundingBox > m_BoundingBox;
	CDmaElementArray< CDmeComicMetaObject > m_ConnectedObjects;	// SFM: +0xb8 "connectedObjects"

	// transient
	bool m_bOnAttributeChanged;
	bool m_bIsSelected;
	bool m_bIsInSingleEditMode;
	CDmeComicPath *m_SelectedPath;

	
private:

};


#endif // DMECOMICMETAOBJECT_H