//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef COMICTEXTBOX_H
#define COMICTEXTBOX_H

#ifdef _WIN32
#pragma once
#endif

#include "dmecomicmetaobject.h"
#include "vgui/mousecode.h"

class CDmeComicTextChar;
class CCairoPangoLayout;
class CDmeComicTextStyle;

#define NoSelectionIndex -1

class CDmeComicTextBox : public CDmeComicMetaObject 
{
	DEFINE_ELEMENT( CDmeComicTextBox, CDmeComicMetaObject );

public:
	virtual void OnAttributeChanged( CDmAttribute *pAttribute );
	virtual void OnElementUnserialized();
	virtual void Resolve();	// SFM: slot 3 override 0x1cd20 (refresh the layout when dirty)

	virtual CDmeComicMetaObject *GetParentObject();
	virtual bool HasParentObject();

	virtual void SetSelectedPath( CDmeComicPath *newValue );
	virtual CDmeComicPath *GetSelectedPath();

	// SFM: new-virtual order rebuilt from the stock vftable 0xa8c55c (147 slots; base CDmeComicMetaObject ends at 80).
	// Former virtuals that are not in the stock table are kept non-virtual so the donor code still compiles.
	// slot 81 0x1cd60: calls slot 87 (UpdateMarkupTextOfPangoLayout) then clears the byte at +0x124
	virtual void Slot81_1cd60();
	virtual void SetVerticalAlignment( int verticalAlignment );		// 82 0x1e0e0
	virtual int GetVerticalAlignment();								// 83 (+0xdc getter)
	virtual void SetHorizontalAlignment( int horizontalAlignment );	// 84 0x1e130
	virtual int GetHorizontalAlignment();							// 85 (+0xe4 getter)
	virtual int GetTextLength();									// 86 (+0x110 = textCharArray count; balloon IsEmpty 0xcf30 +0x1c)
	virtual void UpdateMarkupTextOfPangoLayout();					// 87 0x1fcd0
	virtual void PaintPangoTextSelection( CCairoContext *context );	// 88 0x200c0
	virtual void InsertUnicodeString( wchar_t *pUnicodeString );	// 89 0x1e480 "Insert Unicode String"
	virtual void InsertWCHARInTextFromTyping( wchar_t unichar );	// 90 0x1e5c0 "Type character" (ProcessKeyTyped 0x1dd10 +0x3a)

	CCairoPangoLayout *GetCairoPangoLayout();
	void ResetText( );
	void MarkupStringWithStyle( CUtlString& string, CDmeComicTextStyle *style, CUtlString& markupString );

	CCairoContext *EnsureCairoPangoLayout( CCairoContext *context );
	void PaintPangoLayoutToCairoContext( CCairoContext *context , 
		float scaleFactor, 
		bool drawToScreen ,
		bool isDragging,
		bool drawSelected);
	void PaintBoundingBoxToCairoContext( CCairoContext *context , float scaleFactor, bool drawToScreen, Color *color );

	virtual void PaintToCairoContext( CCairoContext *context , float scaleFactor, bool drawToScreen, bool isDragging );
	virtual void PaintSingleEditSelectionToCairoContext( CCairoContext *context , float scaleFactor, bool drawToScreen, bool isDragging );
	virtual void PaintSelectionToCairoContext( CCairoContext *context , float scaleFactor, bool drawToScreen, bool isDragging );

	// SFM: no cursor field (AllocatedSize 0x130 ends with selStart +0x128 / selEnd +0x12c); GUESS: cursor = selection end
	void SetTextCursorIndex( int newIndex );
	int GetTextCursorIndex( );

	virtual bool ProcessKeyCodeTyped( vgui::KeyCode code );
	virtual bool ProcessKeyTyped( wchar_t unichar );
	virtual bool ProcessMousePressed( vgui::MouseCode code, float scaledX, float scaledY, bool isShiftDown );
	virtual bool ProcessMouseDoublePressed( vgui::MouseCode code, float scaledX, float scaledY, bool isShiftDown );
	virtual bool ProcessMouseTriplePressed( vgui::MouseCode code, float scaledX, float scaledY, bool isShiftDown );

	virtual int GetPangoIndexForTextIndex( int textIndex );			// 91 0x1e950
	virtual int GetTextIndexForPangoIndex( int pangoIndex );		// 92 0x1e9f0
	virtual int GetLineForTextIndex( int textIndex );				// 93 0x1ce20
	virtual int GetTextIndexForLineRelativeToTextIndex( int textIndex, bool isAbove );	// 94 0x1ce60
	virtual int GetTotalLineCount();								// 95 0x1cf40
	virtual void GetTextIndicesOfLine( int line, int *textStart, int *textEnd );	// 96 0x1cec0

	// slot 97 0x1fbc0: text char before the cursor / selection (or a default from 0x210d0); real name unknown
	virtual CDmeComicTextChar *Slot97_1fbc0();
	virtual void SetCurrentTextStyleAccordingToTextCursorIndex();	// 98 0x1dea0 (calls slot 97)
	virtual int GetIndexForPosition( float scaledX, float scaledY );	// 99 0x1dd60
	virtual void SetTextSelectionIndexes( int selectionStartIndex, int selectionEndIndex );	// 100 0x1df10 (ret 8)
	virtual int GetTextSelectionStartIndex();						// 101 (+0x128)
	virtual int GetTextSelectionEndIndex();							// 102 (+0x12c)
	virtual int GetTextSelectionLength();							// 103 0x1df90
	virtual bool HasSelection() const;								// 104 0x1dfd0 (hard name)
	bool HasTextSelection() { return HasSelection(); }
	void SetTextSelectionIndexes( int selectionStartIndex, int selectionEndIndex, bool ensureTextCursorAtBeginOrEnd );
	void DeleteTextSelection();

	virtual void OnMoveCharacterLeft();		// 105
	virtual void OnMoveCharacterRight();
	virtual void OnMoveLineUp();
	virtual void OnMoveLineDown();
	virtual void OnMoveLineBeginningUp();	// 109 0x1d4e0
	virtual void OnMoveLineBeginningDown();
	virtual void OnSelectLineBeginningUp();
	virtual void OnSelectLineBeginningDown();

	virtual void OnBackspace();				// 113 0x1e180
	virtual void OnDelete();				// 114 0x1e290 (OnCut 0x1dcf0 +0xf)
	virtual void OnMoveToBegin();
	virtual void OnMoveToEnd();
	
	virtual void OnSelectCharacterLeft();
	virtual void OnSelectCharacterRight();	// 118

	virtual void FindWordBoundaryBackwardFromIndex( int index, int *wordIndex, bool *isAtStart);	// 119
	virtual void FindWordBoundaryForwardFromIndex( int index, int *wordIndex, bool *isAtEnd );	// 120

	virtual void OnMoveWordLeft();			// 121
	virtual void OnMoveWordRight();
	virtual void OnSelectWordLeft();
	virtual void OnSelectWordRight();
	virtual void OnSelectAllWordsBefore();
	virtual void OnSelectAllWordsAfter();
	virtual void OnSelectLineUp();
	virtual void OnSelectLineDown();		// 128

	virtual void OnSelectAll();				// 129 0x1dc30
	virtual void OnToggleSelectedTextBold();
	virtual void OnToggleSelectedTextItalic();
	virtual void OnShiftEnter();			// 132 0x1e3a0 "Shift Enter"

	void SetFontDeltaFromStartToEnd( float delta, int startIndex, int endIndex );
	virtual void OnSetFontFaceName( const char *name );	// 133 0x1f390
	virtual const char *GetFontFaceName();
	virtual void OnSetFontSize( float size );			// 134 0x1f4e0
	virtual void OnSetFontDelta( float delta );			// 135 0x1f6c0
	virtual float GetFontSize();
	virtual void OnSetForegroundColor( Color color );	// 136 0x1fa40 (balloon SetForegroundColor 0xcf60 +0x2d)

	virtual void OnCut();					// 137 0x1dcf0
	virtual void OnCopy();					// 138 0x207c0
	virtual void OnPaste();					// 139 0x202a0

	virtual void OnSetHorizontalAlignment( int alignment );	// 140
	virtual void OnSetVerticalAlignment( int alignment );	// 141

	virtual bool IsCursorAtBegin();			// 142
	virtual bool IsCursorAtEnd();
	virtual bool IsCursorInFirstLine();
	virtual bool IsCursorInLastLine();		// 145

	// slot 146 0x1dc70: allocates a 0x20-byte undo element from (this, selStart, selEnd); Insert* call it first
	virtual void Slot146_1dc70();

	void RemoveTextCharFromUndo( CDmeComicTextChar *pTextChar );
	void InsertTextCharFromRedo( CDmeComicTextChar *pTextChar, int nInsertionIndex );
	void FixPointsFromUndoPathHack();

private:
	void UpdatePangoLayoutWithCurrentStyle();

	CDmaVar < int > m_VerticalAlignment;		// +0xdc
	CDmaVar < int > m_HorizontalAlignment;		// +0xe4
	CDmaVar < int > m_WrapMode;
	CDmaVar < float > m_Indent;
	CDmaVar < float > m_Spacing;

	CDmaElementArray< CDmeComicTextChar > m_TextCharArray;	// +0x104

	// transient
	CCairoPangoLayout *m_CairoPangoLayout;		// +0x120

	// SFM: m_nTextCursorIndex is gone; the byte at +0x124 (set 1 in OnConstruction, cleared by slot 81) follows the
	// layout pointer. Kept the donor name (GUESS).
	bool m_bIsDuringUndo;						// +0x124
	int m_nSelectionStartIndex;					// +0x128
	int m_nSelectionEndIndex;					// +0x12c
};


#endif // COMICTEXTBOX_H