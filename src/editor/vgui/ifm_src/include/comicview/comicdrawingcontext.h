// CComicDrawingContext (vftable 0xa8c914, 49 slots; abstract): the comic drawing interface; CQtDrawingContext
// (Qt toolkit, not this lane) implements the pure slots. Slots 6/12/24/25/29/31/33/44 are base helpers built on
// the pure primitives (stock 0x21360..0x21c20). Whole class soft; slot names are guesses.
#ifndef COMICVIEW_COMICDRAWINGCONTEXT_H
#define COMICVIEW_COMICDRAWINGCONTEXT_H

#include "Color.h"
#include "vgui/ISurface.h"

class CDmeComicPath;

// DECOMP: soft
class CComicDrawingContext
{
public:
	virtual void Slot0_Pure() = 0;	// slot 0
	virtual void Slot1_Pure() = 0;	// slot 1
	virtual void SetAntialias( int nMode );	// slot 2 (DrawBackground passes 1, CComicPageView slot 303 passes 2)
	virtual void Slot3_Pure() = 0;	// slot 3
	virtual void Slot4_Pure() = 0;	// slot 4
	virtual void SetColorRGBA( int r, int g, int b, int a ) = 0;	// slot 5
	virtual void SetColor( Color c );	// slot 6
	virtual void SetLineWidth( float flWidth ) = 0;	// slot 7
	virtual void SetFont( int hFont, int a2, int a3 ) = 0;	// slot 8
	virtual void SetFontSize( float flSize ) = 0;	// slot 9
	virtual void Slot10_Pure() = 0;	// slot 10
	virtual void Slot11_Pure() = 0;	// slot 11
	virtual void DrawBackground( float x, float y, float w, float h );	// slot 12
	virtual void Slot13_Pure() = 0;	// slot 13
	virtual void Slot14_Pure() = 0;	// slot 14
	virtual void SetScale( float sx, float sy ) = 0;	// slot 15 (CComicPageView slot 301)
	virtual void Slot16_Pure() = 0;	// slot 16
	virtual void BeginPath() = 0;	// slot 17
	virtual void ClosePath() = 0;	// slot 18
	virtual void MoveTo( float x, float y ) = 0;	// slot 19
	virtual void LineTo( float x, float y ) = 0;	// slot 20
	virtual void CurveTo( float cx1, float cy1, float cx2, float cy2, float x, float y ) = 0;	// slot 21
	virtual void AddRect( float x, float y, float w, float h ) = 0;	// slot 22
	virtual void ArcTo( float cx, float cy, float flRadius, float flStart, float flEnd ) = 0;	// slot 23
	virtual void AddInsetRect( float x, float y, float w, float h, float flInset );	// slot 24
	virtual void AddCenteredSquare( float x, float y, float flSize );	// slot 25
	virtual void AddRoundedRect( float x, float y, float w, float h, float flRadius );	// slot 26
	virtual void AddRoundedEndsRect( float x, float y, float w, float h, float flInset );	// slot 27
	virtual void DrawCircle( float x, float y, float flRadius, float flLineWidth, const Color *pFill, const Color *pStroke );	// slot 28
	virtual void DrawCenteredSquare( float x, float y, float flSize, float flLineWidth, const Color *pFill, const Color *pStroke );	// slot 29
	virtual void AddCross( float x, float y, float flSize );	// slot 30
	virtual void DrawLine( float x1, float y1, float x2, float y2, float flWidth, const Color *pColor );	// slot 31
	virtual void DrawPath( CDmeComicPath *pPath );	// slot 32
	virtual void DrawText( int a1, float x, float y, int hFont, float flSize, int a6, int a7 );	// slot 33
	virtual void Slot34( int a1, float x, float y ) = 0;	// slot 34
	virtual void Slot35_Pure() = 0;	// slot 35
	virtual void Slot36_Pure() = 0;	// slot 36
	virtual void StrokePath() = 0;	// slot 37
	virtual void Slot38_Pure() = 0;	// slot 38
	virtual void Slot39_Pure() = 0;	// slot 39
	virtual void FillPath() = 0;	// slot 40
	virtual void Slot41_Pure() = 0;	// slot 41
	virtual void Slot42_Pure() = 0;	// slot 42
	virtual void GetTextSize( const char *pText, float *pWide, float *pTall ) = 0;	// slot 43 (stock 0x35e40)
	virtual void DrawStroked( CDmeComicPath *pPath, float flWidth, const Color *pColor );	// slot 44
	virtual void DrawPathHandles( CDmeComicPath *pPath, float flLineWidth, float flSize, const Color *pStroke, const Color *pSelected, const Color *pMarker );	// slot 45
	virtual void Slot46_Pure() = 0;	// slot 46
	virtual void Slot47_Pure() = 0;	// slot 47
	virtual void Slot48_Pure() = 0;	// slot 48

	~CComicDrawingContext();	// stock 0x21350 (non-virtual, out of line: only restores the vftable)
	void Unk_21d30( vgui::ISurface *pSurface, void *pTarget, int x, int y, int w, int h );	// stock 0x21d30: blit to the surface
};
CComicDrawingContext *Soft_CreateDrawingContext_21cb0( int w, int h );	// stock 0x21cb0: new CQtDrawingContext( 2, w, h ) (0x38 bytes)
// DECOMP: endsoft

#endif // COMICVIEW_COMICDRAWINGCONTEXT_H
