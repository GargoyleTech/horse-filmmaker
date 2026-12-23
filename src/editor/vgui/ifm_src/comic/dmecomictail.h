//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef DMECOMICTAIL_H
#define DMECOMICTAIL_H

#ifdef _WIN32
#pragma once
#endif

#include "dmecomicmetaobject.h"


class CDmeComicTail : public CDmeComicMetaObject
{
	DEFINE_ELEMENT( CDmeComicTail, CDmeComicMetaObject );

public:
	virtual CDmeComicMetaObject *GetParentObject();
	virtual bool HasParentObject();

	virtual CDmeComicPath* GetPath();
	virtual void ConstructPath( float centerX, float centerY, float tailX, float tailY );
	virtual void SetShouldConstructPath( bool newValue );

	virtual void AddDeltaToCenterLeftDistance( float delta );
	virtual void AddDeltaToCenterRightDistance( float delta );

	void PaintFrameToCairoContext( CCairoContext *context , 
		float frameWidth,
		Color frameColor,
		bool drawToScreen, 
		bool isDragging );
	void PaintBackgroundToCairoContext( CCairoContext *context,
		Color backgroundColor,
		bool drawToScreen, 
		bool isDragging );



	virtual void PaintSelectionToCairoContext( CCairoContext *context , float scaleFactor, bool drawToScreen, bool isDragging );
	virtual void PaintSingleEditSelectionToCairoContext( CCairoContext *context, float scaleFactor = 1.0, bool drawToScreen = true, bool isDragging = false );

	virtual void CollectPointsIntoVector( CUtlVector< CDmeComicPoint *> &vector, bool onlyTailPoints = false );

	virtual CDmeComicPoint *GetCenterPoint();
	virtual CDmeComicPoint *GetTailPoint();
	virtual CDmeComicPoint *GetTailCenterControlLeftPoint();
	virtual CDmeComicPoint *GetTailCenterControlRightPoint();
	// SFM: new slot 89 (stock 0x22cc40, a folded field getter); probably the connectedObject accessor
	virtual CDmeComicMetaObject *Slot89_22cc40();
	// SFM: non-virtual connectedObject setter; balloon 0xe2e0/0xe3b0 call it directly at 0x190b0 (identical code folded
	// with CDmeComicPanel::SetShot). Name invented.
	void Unk_SetConnectedObject_190b0( CDmeComicMetaObject *pObject );


protected:
	
private:
	CDmaElement< CDmeComicMetaObject > m_ConnectedObject;	// SFM: +0xdc "connectedObject" (bulk header comic_elements.h)
	CDmaVar < float > m_flCenterLeftDistance;
	CDmaVar < float > m_flCenterRightDistance;

	float m_flLastCenterX;
	float m_flLastCenterY;
	float m_flLastTailX;
	float m_flLastTailY;
	bool m_bShouldConstructPath;
};


#endif // DMECOMICTAIL_H