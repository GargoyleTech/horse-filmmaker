// retry/c0 round 3 (view2, undo-handle signatures): view of ifm_sfm/comic/dmecomicpath.h (same include guard) with the SFM member type of m_UndoComicPoints.
//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef DMECOMICPATH_H
#define DMECOMICPATH_H

#ifdef _WIN32
#pragma once
#endif

#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"

#include "dmecomicpoint.h"
#include "datamodel/dmehandle.h"

class CDmeComicBoundingBox;
class CDmeComicMetaObject;

class CDmeComicPath: public CDmElement
{
	DEFINE_ELEMENT( CDmeComicPath, CDmElement );

public:
	// virtual void OnAttributeChanged( CDmAttribute *pAttribute );
	// virtual void OnAttributeArrayElementAdded( CDmAttribute *pAttribute, int nFirstElem, int nLastElem );
	// virtual void OnAttributeArrayElementRemoved( CDmAttribute *pAttribute, int nFirstElem, int nLastElem );
	virtual void OnElementUnserialized();

	virtual CDmeComicMetaObject *GetParentObject();

	virtual CDmaElementArray< CDmeComicPoint > &GetPoints();
	virtual int GetPointsCount();
	virtual CDmeComicPoint *GetFirstPoint();
	virtual CDmeComicPoint *GetLastPoint();
	virtual CDmeComicPoint *GetNthPoint( int n );


	virtual void SetSelectedPoint( CDmeComicPoint *newValue, ComicCurvePointType_t newCurvePointType = CurvePoint_Normal);
	virtual CDmeComicPoint *GetSelectedPoint( );
	void CDmeComicPath::SetSelectedPointCurveType( ComicCurvePointType_t newCurvePointType );
	virtual ComicCurvePointType_t GetSelectedCurvePointType( );

	virtual void ResetPath( );
	
	virtual CDmeComicPoint *MoveTo( float x, float y );
	virtual CDmeComicPoint *LineTo( float x, float y );
	virtual CDmeComicPoint *CurveTo( float x1, float y1, float x2, float y2, float x3, float y3 );

	virtual void SetClosePath(bool newValue );
	virtual bool GetClosePath();

	virtual void CreateRectangle( float x1, float y1, float x2, float y2, bool forceUpdate );
	virtual void SetRectangle( float x1, float y1, float x2, float y2, bool forceUpdate );
	virtual bool IsRectangle();

	virtual bool CanRemovePoint( CDmeComicPoint *point );
	virtual void RemovePoint( CDmeComicPoint *point, ComicCurvePointType_t pointType );

	CDmeComicPoint *CDmeComicPath::FindNearestPoint( CDmeComicPoint *point );
	CDmeComicPoint *CDmeComicPath::FindNearestPoint( float x, float y);

	CDmeComicPoint *CDmeComicPath::GetPointBeforePoint( CDmeComicPoint *aPoint );
	CDmeComicPoint *CDmeComicPath::GetPointAfterPoint( CDmeComicPoint *aPoint );

	virtual void InsertPointAt( CDmeComicPoint *newPoint, float x, float y, CDmeComicPoint *selectedPoint = NULL, bool shouldInsertBetweenNearest = true );
	virtual void InsertLineToAt( float x, float y, CDmeComicPoint *selectedPoint = NULL, bool shouldInsertBetweenNearest = true );
	virtual void InsertCurveToAt( float x, float y , CDmeComicPoint *selectedPoint = NULL, bool shouldInsertBetweenNearest = true );

	virtual void ChangePointToType( CDmeComicPoint *aPoint, ComicPointType_t newPointType );
	// SFM: no longer virtual (stock slot 38 0x1af10 takes 16 bytes = MovePathBy; slot 37 ChangePointToType)
	void ChangePointToTailPoint( CDmeComicPoint *aPoint, bool isTailPoint );

	// BOUNDING BOX
	CDmeComicBoundingBox *GetBoundingBox();
	void CollectPointsIntoVector( CUtlVector< CDmeComicPoint *> &vector, bool onlyTailPoints = false );

	CDmeComicPoint *GetUpperLeftPoint();
	CDmeComicPoint *GetLowerRightPoint();
	float GetWidth();
	float GetHeight();
	CDmeComicPoint *GetOriginPoint();

	CDmeComicPoint *GetCenterPoint();	// SFM: GetPointWithTag( CenterPoint ) (stock 0x19f80)
	CDmeComicPoint *GetTailPoint();		// SFM: tag 2, else tag 202 (stock 0x19f90)
	// SFM: points are found by tag (stock 0x19f30 loops GetPointsCount/GetNthPoint and compares point slot 18 GetTag)
	// DECOMP: soft
	CDmeComicPoint *GetPointWithTag( int nTag );
	// DECOMP: endsoft

	virtual void MovePathBy( float moveX, float moveY, bool isTailFixed, bool forceUpdate );
	virtual void MovePointBy( CDmeComicPoint *aPoint, ComicCurvePointType_t aPointType, float deltaX, float deltaY, bool controlIsDown );

	virtual void ResizePathByDeltaPercentageXYOnOrigin( float deltaX, float deltaY, float originX, float originY, bool forceUpdate );
	
	virtual void StoreUndoValues();
	virtual void CopyPointsIntoVector( CUtlVector< CDmeHandle< CDmeComicPoint, HT_UNDO > > &vector );
	virtual void CopyUndoPointsIntoVector( CUtlVector< CDmeHandle< CDmeComicPoint, HT_UNDO > > &vector );
	virtual void ReplacePathWithPointsFromVector( CUtlVector< CDmeHandle< CDmeComicPoint, HT_UNDO > > &vector );
	// SFM: stock slot 45 (0x1b800, no args) is new
	virtual void Slot45_1b800();
	
protected:

private:
	CDmaElementArray< CDmeComicPoint > m_ComicPoints;
	CDmaVar < bool > m_bClosePath;
	CDmaVar < bool > m_bIsRectangle;
	CDmaElement <CDmeComicBoundingBox > m_BoundingBox;

	// transient
	CDmeComicPoint *m_SelectedComicPoint;
	ComicCurvePointType_t m_SelectedComicCurvePointType;

	CUtlVector< CDmeHandle< CDmeComicPoint, HT_UNDO > > m_UndoComicPoints;	// retry/c0: +0x9c HT_UNDO point handles
};


#endif // DMECOMICPATH_H