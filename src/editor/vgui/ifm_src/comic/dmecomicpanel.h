//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef DMECOMICPANEL_H
#define DMECOMICPANEL_H

#ifdef _WIN32
#pragma once
#endif

#include "dmecomicmetaobject.h"
#include "movieobjects/dmeclip.h"

#define LIBCAIRO_EXPORTS
#include <cairo.h>
#include <cairo-win32.h>

class CCairoContext;
class CDmeFilmClip;
class CDmeComicLayer;
class CDmeComicPage;

class CDmeComicPanel : public CDmeComicMetaObject
{
	DEFINE_ELEMENT( CDmeComicPanel, CDmeComicMetaObject );

public:
	virtual void OnElementUnserialized();
	virtual void Resolve();
	virtual void OnAttributeChanged( CDmAttribute *pAttribute );
	
	// SFM: new virtuals rebuilt from stock vftable 0xa8bdbc (112 slots, 81-111 new).
	virtual void ShotHasChanged();		// SFM: slot 81 0x16400
	virtual void PathHasChanged();		// SFM: slot 82 0x163d0
	virtual void RenderingHasChanged();	// SFM: slot 83 0x16410

	// virtual CDmeComicLayer *GetLayer();
	virtual CDmeComicPage *GetPage();

	virtual CDmeFilmClip *GetShot();					// SFM: slot 84
	virtual void SetShot( CDmeFilmClip *newValue );		// SFM: slot 85 0x190b0
	
	// SFM: Get/SetLocalShotTime, IsPanelAtGlobalShotTime, SetGlobalShotTime are gone from the vftable
	DmeTime_t GetLocalShotTime();
	void SetLocalShotTime( DmeTime_t newValue );
	bool IsPanelAtGlobalShotTime( DmeTime_t aGlobalTime );
	virtual DmeTime_t GetGlobalShotTime();				// SFM: slot 86 0x168d0
	void SetGlobalShotTime( DmeTime_t newValue );
	virtual void AssignCopyOfShot( CDmeFilmClip *aShot, DmeTime_t globalTimeInShot, bool shouldRender = true, bool jumpAndSelectToNewShot = true );	// SFM: slot 87 0x16460
	virtual void RemoveShotFromPanel( );				// SFM: slot 88 0x164d0

	// SFM: center/zoom attributes are gone (normalizedLayoff* replace them); no longer virtual
	void SetCenterXY( float newX, float newY );
	void SetZoomFactor( float newFactor );
	float GetZoomFactor();
	float GetFieldOfViewFactor();

	virtual void SetFieldOfViewOfShot( float newValue, bool shouldRender = true );	// SFM: slot 89 0x16510
	virtual float GetFieldOfViewOfShot();				// SFM: slot 90 0x16550

	virtual void GetPanelCutout( float *x1, float *y1, float *x2, float *y2 );	// SFM: slot 91 0x16ff0, pixel layoff bounds
  
	void PaintUnknownBorder( CCairoContext *context , float scaleFactor, float frameInset, bool shotIsMissing );	// SFM: not virtual

	virtual void PaintToCairoContext( CCairoContext *context, float scaleFactor = 1.0, bool drawToScreen = true, bool isDragging = false );
	virtual void PaintSelectionToCairoContext (CCairoContext *context , float scaleFactor, bool drawToScreen, bool isDragging = false );
	virtual void PaintSingleEditSelectionToCairoContext( CCairoContext *context , float scaleFactor, bool drawToScreen, bool isDragging = false );

	void ExportLowResPNG( const char *filename );	// SFM: not virtual

	void UpdateParametersForCropping( float deltaX1, float deltaY1, float deltaX2, float deltaY2 );	// SFM: not virtual
	void UpdateParametersForResizing( float deltaX1, float deltaY1, float deltaX2, float deltaY2 );	// SFM: not virtual
	virtual void BoundingBoxWasResized( float deltaX1, float deltaY1, float deltaX2, float deltaY2, bool isShiftDown, bool isControlDown, bool isAltDown );

	virtual void ResetFOVValue();						// SFM: slot 92 0x16650

	virtual void SplitPanelMByN( int columns, int rows );	// SFM: slot 93 0x179d0 (GUESS)
	virtual void Slot94_17e80( int a1, int a2 );			// SFM: slot 94 (unknown)
	virtual void SplitPanel( float x, float y, bool isVertical );	// SFM: slot 95 0x18c70 (GUESS)
	virtual float GetAspectRatio();						// SFM: slot 96 0x166a0 (bbox W / H)
	virtual void GetNormalizedLayoffBounds( float &x1, float &y1, float &x2, float &y2 );	// SFM: slot 97
	virtual void SetNormalizedLayoffBounds( float x1, float y1, float x2, float y2 );		// SFM: slot 98
	virtual void SetDefaultBounds();					// SFM: slot 99 0x16990
	virtual void Slot100_16b70( float x1, float y1, float x2, float y2 );	// SFM: slot 100 (sets layoff bounds, 0x16b70)
	virtual void Slot101_17830( float flScaleX, float flScaleY );		// SFM: slot 101 0x17830
	virtual void Slot102_17900( float u1, float v1, float u2, float v2 );	// SFM: slot 102 0x17900
	virtual float ScaleFieldOfView( float scale, float fov );		// SFM: slot 103
	virtual float ScaleForFieldOfView( float scale, float fromFov, float toFov );	// SFM: slot 104
	virtual float PixelToNormalizedX( float x );		// SFM: slot 105
	virtual float PixelToNormalizedY( float y );		// SFM: slot 106
	virtual float NormalizedToPixelX( float x );		// SFM: slot 107
	virtual float NormalizedToPixelY( float y );		// SFM: slot 108
	virtual float HalfExtentAtDistance( float distance, float fov );	// SFM: slot 109
	virtual float DistanceForHalfExtent( float extent, float fov );	// SFM: slot 110
	virtual void GetUndoLayoffBounds( float *x1, float *y1, float *x2, float *y2 );	// SFM: slot 111 0x16850

	virtual bool ProcessMouseWheeled( int delta, bool isInSingleEditMode );
	virtual bool ProcessMouseMoved( float moveX, float moveY, bool isModifierDown );

	virtual void StoreUndoValues();
	void GetDataForUndoResizeBoundingBox( float *oldFieldOfView, float *newFieldOfView,	// SFM: not virtual
		float *oldZoomFactor, float *newZoomFactor,
		float *oldCenterX, float *newCenterX,
		float *oldCenterY, float *newCenterY);

protected:
	static CCairoContext *GetUnknownRenderBorderCairoContext();
	static CCairoContext *GetUnknownShotBorderCairoContext();

private:
	CDmaElement< CDmeFilmClip > m_Shot;			// +0xdc
	// SFM: shotTime/fieldOfView/zoomFactor/centerX/centerY replaced by normalizedLayoff* (OnConstruction 0x16e60)
	CDmaVar < float > m_flNormalizedLayoffX1;	// SFM: +0xe8
	CDmaVar < float > m_flNormalizedLayoffY1;	// SFM: +0xf0
	CDmaVar < float > m_flNormalizedLayoffX2;	// SFM: +0xf8
	CDmaVar < float > m_flNormalizedLayoffY2;	// SFM: +0x100

	// transient
	bool m_bShotHasChanged;		// SFM: +0x108
	bool m_bPathHasChanged;		// SFM: +0x109 (0x163d0)

	// SFM: undo copies of the layoff bounds, +0x10c..+0x118 (StoreUndoValues 0x17990)
	float m_flUndoLayoffX1;
	float m_flUndoLayoffY1;
	float m_flUndoLayoffX2;
	float m_flUndoLayoffY2;
};


#endif // DMECOMICPANEL_H