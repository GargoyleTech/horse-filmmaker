//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef DMECOMICBALLON_H
#define DMECOMICBALLON_H

#ifdef _WIN32
#pragma once
#endif

#include "dmecomicmetaobject.h"
#include "dmecomictextbox.h"
#include "dmecomictail.h"

class CCairoContext;

class CDmeComicBalloon : public CDmeComicMetaObject
{
	DEFINE_ELEMENT( CDmeComicBalloon, CDmeComicMetaObject );

public:
	// SFM: new-virtual order rebuilt from stock vftable 0xa8b35c (93 slots; 81-92 new):
	// 81 Slot81_0ce30, 82 IsEmpty, 83 Slot83_0dbb0, 84 GetIndexForPosition, 85-88 alignment, 89 Cycle,
	// 90 AddComicTail (0xcd10, called via +0x168 in 0x61b0), 91 RemoveComicTail, 92 RemoveAllComicTails.
	// Text cursor / selection / style forwarders are no longer balloon virtuals.
	virtual CDmeComicTextBox *GetTextBox();

	virtual void SetForegroundColor( Color newValue );
	
	virtual CDmeComicPoint *GetPointUnderXY( float scaledX, float scaledY, float scaleFactor, ComicCurvePointType_t *selectedCurvePoint, CDmeComicPath **selectedPath );
	virtual void MoveSelectedPointBy( float moveX, float moveY, bool isControlDown, bool shouldStoreUndo = false );

	virtual void PaintToCairoContext( CCairoContext *context, float scaleFactor = 1.0, bool drawToScreen = true, bool isDragging = false );
	virtual void PaintSelectionToCairoContext( CCairoContext *context , float scaleFactor, bool drawToScreen, bool isDragging = false );
	virtual void PaintSingleEditSelectionToCairoContext( CCairoContext *context , float scaleFactor, bool drawToScreen, bool isDragging = false );

	virtual bool ProcessKeyCodeTyped( vgui::KeyCode code );
	virtual bool ProcessKeyTyped( wchar_t unichar );
	virtual bool ProcessMouseWheeled( int delta, bool isInSingleEditMode );

	virtual bool ProcessMousePressed( vgui::MouseCode code, float scaledX, float scaledY, bool isShiftDown );
	virtual bool ProcessMouseDoublePressed( vgui::MouseCode code,float scaledX, float scaledY, bool isShiftDown );
	virtual bool ProcessMouseTriplePressed( vgui::MouseCode code, float scaledX, float scaledY, bool isShiftDown );

	virtual void SetFontFaceName( const char *name );
	virtual const char *GetFontFaceName();
	virtual void SetFontSize( float fontSize );
	virtual void SetFontDelta( float fontDelta );
	virtual float GetFontSize( );

	virtual CDmaElementArray< CDmeComicTail> *GetTailArray();

	virtual void Slot71_104b0( CDmeComicMetaObject *pObject );	// SFM: slot 71 override 0xe2e0
	virtual void Slot72_104d0( CDmeComicMetaObject *pObject );	// SFM: slot 72 override 0xe3b0

	// new virtuals (slot 81..)
	virtual void Slot81_0ce30( CDmeComicMetaObject *a1 );
	virtual bool IsEmpty();
	// SFM: slot 83 (0xdbb0) strokes the frames of a list of balloons, then their tails; does not use this. Name invented.
	virtual void Slot83_0dbb0( CCairoContext *context, float scaleFactor, bool drawToScreen, bool isDragging, CUtlVector< CDmeComicMetaObject * > *balloons );
	virtual int GetIndexForPosition( float scaledX, float scaledY );
	virtual void SetVerticalAlignment( int alignment );
	virtual int GetVerticalAlignment( );
	virtual void SetHorizontalAlignment( int alignment );
	virtual int GetHorizontalAlignment( );
	virtual void CycleThroughBalloonTemplates();
	virtual void AddComicTail( CDmeComicTail *aTail );
	virtual bool RemoveComicTail( CDmeComicTail *aTail );
	virtual void RemoveAllComicTails();

	// SFM: non-virtual paint helpers called from PaintToCairoContext 0xe5f0 (names invented; neither uses this)
	void Unk_PaintBackgrounds_0dd90( CCairoContext *context, float scaleFactor, bool drawToScreen, bool isDragging, CUtlVector< CDmeComicMetaObject * > *balloons );
	void Unk_PaintTextBoxes_0d160( CCairoContext *context, float scaleFactor, bool drawToScreen, bool isDragging, CUtlVector< CDmeComicMetaObject * > *balloons );

	// SFM: formerly virtual (not in stock vftable)
	int GetTextCursorIndex( );
	void SetCurrentTextStyleAccordingToTextCursorIndex();
	void SetTextSelectionIndexes( int selectionStartIndex, int selectionEndIndex, bool ensureTextCursorAtBeginOrEnd = true );
	int GetStartSelectionIndex();
	int GetEndSelectionIndex();

	void ReplacePointsOfBodyPathWithPath( CDmeComicPath *path );

protected:
	CDmaElement< CDmeComicTextBox > m_TextBox;
	CDmaElementArray< CDmeComicTail > m_TailArray;

private:



};


#endif // DMECOMICBALLON_H