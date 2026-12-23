//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef IFM_EDGETHUMB_H
#define IFM_EDGETHUMB_H
#ifdef _WIN32
#pragma once
#endif

#include "MouseDragOperation.h"
#include "MovieDoc.h"
#include "templates/softdmehandle_r6.h"

// SFM: stock calls the CDmeClip handle Set at 0x166480 (a local COMDAT copy; 0x2515b0 +0x1a, 0x2517d0 +0x109),
// accepted as SoftDmeHandle_r6<CDmeClip>::Set (templates lane). This wrapper adds the CDmeHandle ctor/conversion.
// DECOMP: soft
class AnimsetEdgeClipHandle_Soft : public SoftDmeHandle_r6< CDmeClip >
{
public:
	explicit AnimsetEdgeClipHandle_Soft( CDmElement *pObject ) { Set( pObject ); }
	AnimsetEdgeClipHandle_Soft &operator=( CDmElement *pObject ) { Set( pObject ); return *this; }
	operator CDmeClip*() { return static_cast< CDmeClip* >( g_pDataModel->GetElement( m_handle ) ); }
};
// DECOMP: endsoft

class IUpdateClip;
class CEdgeOperation;
class CClipEditorTimelinePage;
class CDmeFilmClip;
class CDmeClip;

namespace vgui
{
	class Panel;
}

class CBaseEdgeThumb : public CMouseDraggablePanel
{
	DECLARE_CLASS_SIMPLE( CBaseEdgeThumb, CMouseDraggablePanel );

public:
	CBaseEdgeThumb( vgui::Panel *parent, CClipEditorTimelinePage *page, IUpdateClip *update, const char *name, CDmeTrackGroup *pTrackGroup );

	virtual void			SetClip( CDmeClip *clip );
	CDmeClip				*GetClip( void );

	static void					DrawSequenceThumb( int xpos, int ypos, int w, int h, bool leftSide, int cornerTextureId[4], const Color& fillColor, bool drawTicks );

protected:
	CClipEditorTimelinePage		*m_pPage;
	IUpdateClip					*m_pUpdate;

	CPanelAnimationVarAliasType( int, m_nBgTextureId1, "Texture1", "vgui/hud/800corner1", "textureid" );
	CPanelAnimationVarAliasType( int, m_nBgTextureId2, "Texture2", "vgui/hud/800corner2", "textureid" );
	CPanelAnimationVarAliasType( int, m_nBgTextureId3, "Texture3", "vgui/hud/800corner3", "textureid" );
	CPanelAnimationVarAliasType( int, m_nBgTextureId4, "Texture4", "vgui/hud/800corner4", "textureid" );

private:
	virtual void	OnMouseDragStarted();
	virtual void	OnMouseDragFinished();
	virtual void	OnMouseDragContinued();

	virtual void	OnMousePressed( vgui::MouseCode code );

	AnimsetEdgeClipHandle_Soft m_hClip;	// SFM: see AnimsetEdgeClipHandle_Soft (0x166480)
	CDmeHandle< CDmeFilmClip > m_hFilmClip;
	CDmeHandle< CDmeTrackGroup > m_hTrackGroup;
};

class CInThumb : public CBaseEdgeThumb
{
	DECLARE_CLASS_SIMPLE( CInThumb, CBaseEdgeThumb );

public:
	CInThumb( vgui::Panel *parent, CClipEditorTimelinePage *page, IUpdateClip *update, const char *name, CDmeTrackGroup *pTrackGroup );
	~CInThumb();

	virtual void SetClip( CDmeClip *clip );

private:

	CEdgeOperation	*m_pInDrag_Roll;
	CEdgeOperation	*m_pInDrag_Stick;
	CEdgeOperation	*m_pInDrag_Scale;
	CEdgeOperation  *m_pInDrag_CreateGap;
};

class CSequenceInThumb : public CInThumb
{
	DECLARE_CLASS_SIMPLE( CSequenceInThumb, CInThumb );

public:
	CSequenceInThumb( vgui::Panel *parent, CClipEditorTimelinePage *page, IUpdateClip *update, const char *name, CDmeTrackGroup *pTrackGroup, DmeClipType_t bgColorType );

private:
	virtual void PaintBackground();
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	DmeClipType_t	m_bgType;
};

class COutThumb : public CBaseEdgeThumb
{
	DECLARE_CLASS_SIMPLE( COutThumb, CBaseEdgeThumb );

public:
	COutThumb( vgui::Panel *parent, CClipEditorTimelinePage *page, IUpdateClip *update, const char *name, CDmeTrackGroup *pTrackGroup );
	~COutThumb();

	virtual void SetClip( CDmeClip *clip );

private:

	CEdgeOperation	*m_pOutDrag_Roll;
	CEdgeOperation	*m_pOutDrag_Stick;
	CEdgeOperation	*m_pOutDrag_Scale;
	CEdgeOperation  *m_pOutDrag_CreateGap;
};

class CSequenceOutThumb : public COutThumb
{
	DECLARE_CLASS_SIMPLE( CSequenceOutThumb, COutThumb );

public:
	CSequenceOutThumb( vgui::Panel *parent, CClipEditorTimelinePage *page, IUpdateClip *update, const char *name, CDmeTrackGroup *pTrackGroup, DmeClipType_t bgColorType );

private:
	virtual void PaintBackground();
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	DmeClipType_t	m_bgType;
};

#endif // IFM_EDGETHUMB_H
