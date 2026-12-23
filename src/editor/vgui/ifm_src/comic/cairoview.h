//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef CAIROVIEW_H
#define CAIROVIEW_H

#ifdef _WIN32
#pragma once
#endif

#include "mousedragoperation.h"
#include "vgui/IScheme.h"

class CCairoContext;

// SFM: donor CCairoView is RTTI CComicDrawingContextView in stock (vftable 0xa8ca74 stored by dtor 0x22b00)
class CComicDrawingContextView : public CMouseDraggablePanel
{
	DECLARE_CLASS_SIMPLE( CComicDrawingContextView, CMouseDraggablePanel );

public:

	CComicDrawingContextView( vgui::Panel *parent, const char *panelName );
	CComicDrawingContextView( vgui::Panel *parent, const char *panelName, int backendTextureWidth, int backendTextureHeight ); 
	CComicDrawingContextView( vgui::Panel *parent, const char *panelName, bool useScreenSizedTextureBackend );
	~CComicDrawingContextView();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	// SETTER/GETTER
	virtual void SetNeedsRedraw( bool needsRedraw );
	virtual bool GetNeedsRedraw();

	// CALLBACKS 
	virtual void OnSizeChanged( int newWidth, int newHeight );

	// DRAWING
	virtual void Repaint();
	virtual void PaintBackground();
	virtual void Paint();

	// SFM: GetTextureID precedes the context accessors (stock slots 236 0x22560, 237 0x22540, 238 0x22550)
	virtual int GetTextureID();
	virtual void SetCairoContext( CCairoContext *newContext );
	virtual CCairoContext *GetCairoContext();


	// DRAG & DROP
	virtual void SetDragOperationsEnabled( bool state );
	virtual bool IsBeingDragged();
	virtual void OnMouseDragFinished();
	virtual void OnStartDragging();
	virtual void OnCreateDragData( KeyValues *msg );
	virtual void OnDragFailed( CUtlVector< KeyValues * >& msglist );
	virtual void OnPanelDropped( CUtlVector< KeyValues * >& msglist );
	virtual bool IsDroppable( CUtlVector< KeyValues * >& msglist );

protected:
	virtual void PaintToCairoContext( CCairoContext *context, float scaleFactor = 1.0, bool drawToScreen = true );
	virtual bool IsPaintToTextureNecessary( int currentWidth, int currentHeight );
	virtual void PaintToTexture(int drawWidth, int drawHeight);	// SFM: virtual in stock (slots 242-244)
	virtual void AdjustTextureIfNecessary(int drawWidth, int drawHeight);	// SFM: virtual in stock (slots 242-244)
	virtual void PaintFromTexture(int drawX, int drawY, int drawWidth, int drawHeight);	// SFM: virtual in stock (slots 242-244)

	bool m_bNeedsRedraw;
	int m_nTextureID;
	int m_nTextureWidth;
	int m_nTextureHeight;
	bool m_bTextureIsCreatedWithScreenSize;
	int m_nLastDrawnWidth;
	int m_nLastDrawnHeight;

	CCairoContext *m_CairoContext;
	int m_nContextWidth;
	int m_nContextHeight;

private:
	void Init(int textureWidth, int textureHeight);



};

#endif // CAIROVIEW_H
