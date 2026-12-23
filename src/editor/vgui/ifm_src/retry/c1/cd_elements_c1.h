// retry/c0 copy of ifm_sfm/comic/comic_cd_elements.h (same guard) with extra CDComicBody getters.
// SFM: the SFM-only "CDComic*" document elements (Qt comic editor data). Field layout copied from the
// generated sfm_editor/include/comic/comic_elements.h (stock RTTI / OnConstruction offsets). Only the
// non-virtual undo setters are added here; their names are taken from the undo strings (GUESSES -> soft).
#ifndef C1_CD_ELEMENTS_H
#define C1_CD_ELEMENTS_H
#pragma once

#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"

class CDComicBody;
class CDComicPage;
class CDComicPageLayer;
class CDComicPoint;
class CDComicShape;
class CDComicTail;

class CDComicPoint : public CDmElement
{
	DEFINE_ELEMENT( CDComicPoint, CDmElement );
public:
	// DECOMP: soft
	void SetX( float x );	// 0x4d480 "Set X"
	void SetY( float y );	// 0x4d500 "Set Y"
	// DECOMP: endsoft
	void Unk_4d770( class QPointF &vMin, class QPointF &vMax );	// grows a bounding box by this point
	void Unk_4d6c0( const class QPointF &s, const class QPointF &o, const class QPointF &b );
	float GetX();	// 0x4ecb0 fld [ecx+0x64] (ICF-folded with other float getters)
	float GetY();	// 0x4d6b0 fld [ecx+0x6c] (ICF-folded)

	CDmaVar< int > m_type;	// +0x5c
	CDmaVar< float > m_x;	// +0x64 (attr +0x68 used by "Set X" 0x4d480)
	CDmaVar< float > m_y;	// +0x6c (attr +0x70 used by "Set Y" 0x4d500)
	CDmaVar< float > m_x2;	// +0x74
	CDmaVar< float > m_y2;	// +0x7c
	CDmaVar< float > m_x3;	// +0x84
	CDmaVar< float > m_y3;	// +0x8c
	char m_pad94[ 0x9c - 0x94 ];
};

class CDComicBody : public CDmElement
{
	DEFINE_ELEMENT( CDComicBody, CDmElement );
public:
	// DECOMP: soft
	void SetPoint1( CDComicPoint *pPoint );	// 0x48f30
	void SetPoint2( CDComicPoint *pPoint );	// 0x48fc0
	void SetRoundness( float f );	// 0x49fa0
	void SetUsingOutline( bool b );	// 0x4a030
	void SetOutlineWidth( float f );	// 0x4a0b0
	void SetTopMargin( float f );	// 0x4a130
	int FindTail( CDComicTail *pTail );	// 0x48f00
	bool GetUsingOutline();	// 0x494c0
	CDComicShape *GetShape();	// 0x49e40 FindReferringElement( "bodys" )
	CDComicTail *GetTail( int i );	// 0x49560
	class QPointF GetCenterPosition_49050();	// 0x49050
	// DECOMP: endsoft
	void Unk_49ef0();	// Qt; notifies the owning CDComicShape's listener

	CDmaElementArray< CDComicTail > m_tails;	// +0x5c
	CDmaElement< CDComicPoint > m_bodyPoint1;	// +0x78
	CDmaElement< CDComicPoint > m_bodyPoint2;	// +0x84
	CDmaVar< float > m_roundness;	// +0x90
	CDmaVar< bool > m_isUsingOutline;	// +0x98
	CDmaVar< float > m_outlineWidth;	// +0xa0
	CDmaVar< float > m_topMargin;	// +0xa8
};

class CDComicBook;
class CDComicBook : public CDmElement
{
	DEFINE_ELEMENT( CDComicBook, CDmElement );
public:
	// DECOMP: soft
	void SetTitle( const char *pTitle );	// 0x4ab40
	void SetDescription( const char *pDesc );	// 0x4abd0
	void SetAssetBase( const char *pBase );	// 0x4ac80
	void SetPageWidth( float f );	// 0x4ad10
	void SetPageHeight( float f );	// 0x4ad90
	// DECOMP: endsoft

	CDmaVar< int > m_version;	// +0x5c
	CDmaElementArray< CDComicPage > m_pages;	// +0x64
	CDmaString m_title;	// +0x80
	CDmaString m_description;	// +0x88
	CDmaVar< float > m_pageWidthInPoints;	// +0x90
	CDmaVar< float > m_pageHeightInPoints;	// +0x98
	CDmaString m_assetBase;	// +0xa0
	int m_unka8;	// +0xa8
};

class CDComicPageLayer : public CDmElement
{
	DEFINE_ELEMENT( CDComicPageLayer, CDmElement );
public:
	// DECOMP: soft
	CDComicShape *GetInvisibleShape( int i );	// 0x4d040
	int FindInvisibleShape( CDComicShape *pShape );	// 0x4cd30
	// DECOMP: endsoft
	CDmaString m_comment;	// +0x5c
	CDmaString m_exportName;	// +0x64
	CDmaElementArray< CDComicShape > m_invisibleShapes;	// +0x6c
};

class CDComicPage : public CDmElement
{
	DEFINE_ELEMENT( CDComicPage, CDmElement );
public:
	virtual void OnAttributeChanged( CDmAttribute * );

	// DECOMP: soft
	void SetPageWidth( float f );	// 0x4b680
	void SetPageHeight( float f );	// 0x4b700
	void SetBackgroundColor( Color c );	// 0x4b780
	void MoveLayer( int a, int b );	// 0x4b830
	void SetComment( const char *pComment );	// 0x4b960
	void SelectLayer( CDComicPageLayer *pLayer );	// 0x4c980
	void MoveShapeInHierarchy( int a, int b );	// 0x4ca30
	CDComicBook *GetBook();	// 0x4c0e0
	CDComicPageLayer *GetLayer( int i );	// 0x4bed0
	CDComicShape *GetShape( int i );	// 0x4bf20
	// DECOMP: endsoft
	void Unk_4c5c0( CDComicPageLayer *pLayer );
	void Unk_4c770();

	CDmaElementArray< CDComicShape > m_shapes;	// +0x5c
	CDmaElementArray< CDComicPageLayer > m_layers;	// +0x78
	CDmaElement< CDComicPageLayer > m_activeLayer;	// +0x94
	CDmaString m_comment;	// +0xa0
	CDmaVar< float > m_pageWidthInPoints;	// +0xa8
	CDmaVar< float > m_pageHeightInPoints;	// +0xb0
	CDmaColor m_backgroundColor;	// +0xb8
	int m_unkc0;	// +0xc0
};

// DECOMP: soft
// Object at CDComicShape +0x13c: slot 14 is told when the body list changes (0x4dae0 / 0x4db80).
class ISoftComicShapeOwner
{
public:
	virtual void Slot0() = 0; virtual void Slot1() = 0; virtual void Slot2() = 0;
	virtual ~ISoftComicShapeOwner() {}	// slot 3: deleted by CDComicShape::OnDestruction (0x4fd00, call [+0xc] with 1)
	virtual void Slot4() = 0; virtual void Slot5() = 0; virtual void Slot6() = 0; virtual void Slot7() = 0;
	virtual void Slot8() = 0; virtual void Slot9() = 0; virtual void Slot10() = 0; virtual void Slot11() = 0;
	virtual void Slot12() = 0; virtual void Slot13() = 0;
	virtual void ShapeBodiesChanged( CDComicShape *pShape ) = 0;	// slot 14 (+0x38)
};
// DECOMP: endsoft

class CDComicShape : public CDmElement
{
	DEFINE_ELEMENT( CDComicShape, CDmElement );
public:
	// DECOMP: soft
	void AddBody( CDComicBody *pBody );	// 0x4dae0
	void RemoveBody( CDComicBody *pBody );	// 0x4db80
	int FindBody( CDComicBody *pBody );	// 0x4dc30
	CDComicPage *GetPage();	// 0x4f8d0
	CDComicBody *GetBody( int i );	// 0x4ef80
	void SetRotation( float f );	// 0x4dc70
	void SetStrokeUsed( bool b );	// 0x4dcf0
	void SetStrokeColor( const Color &c );	// 0x4dd70
	void SetStrokeWidth( float f );	// 0x4ddf0
	void SetJoinStyle( int n );	// 0x4de70
	void SetMiterLimit( float f );	// 0x4def0
	void SetPenStyle( int n );	// 0x4df70
	void SetCapStyle( int n );	// 0x4dff0
	void SetFillUsed( bool b );	// 0x4e070
	void SetFillColor( const Color &c );	// 0x4e0f0
	void SetOutlineColor( const Color &c );	// 0x4e170
	void SetImageUsed( bool b );	// 0x4e1f0
	void SetImagePath( const char *p );	// 0x4e290
	void SetOffsetX( float f );	// 0x4e320
	void SetOffsetY( float f );	// 0x4e3a0
	void SetImageZoomUsed( bool b );	// 0x4e420
	void SetImageZoom( float f );	// 0x4e4a0
	void SetTextartString( const char *p );	// 0x4e540
	void SetForwardLayout( bool b );	// 0x4e5d0
	void SetHTMLString( const char *p );	// 0x4e650
	CDmaColor GetFillColor();	// 0x4daa0
	CDmaColor GetOutlineColor();	// 0x4dac0
	const char *GetTextartString();	// 0x4e520
	const char *GetHTMLString();	// 0x4e6e0
	class CQComicShapeItem *GetShapeItem();	// 0x4da70 (scene item)
	float GetImageOffsetX();	// 0x4ef50
	float GetImageOffsetY();	// 0x4ef60
	// DECOMP: endsoft

	CDmaVar< int > m_shapeType;	// +0x5c
	CDmaVar< float > m_positionX;	// +0x64
	CDmaVar< float > m_positionY;	// +0x6c
	CDmaVar< float > m_rotation;	// +0x74
	CDmaVar< bool > m_strokeUsed;	// +0x7c
	CDmaColor m_strokeColor;	// +0x84
	CDmaVar< float > m_strokeWidth;	// +0x8c
	CDmaVar< int > m_joinStyle;	// +0x94
	CDmaVar< float > m_miterLimit;	// +0x9c
	CDmaVar< int > m_penStyle;	// +0xa4
	CDmaVar< int > m_capStyle;	// +0xac
	CDmaVar< bool > m_fillUsed;	// +0xb4
	CDmaColor m_fillColor;	// +0xbc
	CDmaColor m_outlineColor;	// +0xc4
	CDmaVar< bool > m_imageUsed;	// +0xcc
	CDmaString m_imagePath;	// +0xd4
	CDmaVar< float > m_imageOffsetX;	// +0xdc
	CDmaVar< float > m_imageOffsetY;	// +0xe4
	CDmaVar< bool > m_imageZoomUsed;	// +0xec
	CDmaVar< float > m_imageZoom;	// +0xf4
	CDmaString m_textartString;	// +0xfc
	CDmaVar< bool > m_forwardLayout;	// +0x104
	CDmaString m_HTMLString;	// +0x10c
	CDmaElementArray< CDComicBody > m_bodys;	// +0x114
	int m_unk130;	// +0x130
	int m_unk134;	// +0x134
	int m_unk138;	// +0x138
	ISoftComicShapeOwner *m_pOwner13c;	// +0x13c
	short m_unk140;	// +0x140
	char m_pad142[ 0x144 - 0x142 ];
};

class CDComicTail : public CDmElement
{
	DEFINE_ELEMENT( CDComicTail, CDmElement );
public:
	// DECOMP: soft
	void SetCenterPoint( CDComicPoint *pPoint );	// 0x4ff70
	void SetTipDegreeAngle( float f );	// 0x50000
	void SetTipLength( float f );	// 0x50080
	void SetBendDegreeAngle( float f );	// 0x50100
	void SetBendLength( float f );	// 0x50180
	CDComicBody *GetBody();	// 0x50930
	class QPointF GetCenterPosition();	// 0x50480
	class QPointF GetTipPosition();	// 0x504f0
	class QPointF GetBendPosition();	// 0x506a0
	void GetBounds( class QPointF &vMin, class QPointF &vMax );	// 0x508d0
	void Unk_50570( const class QPointF &vTip );	// sets the tip from a position
	void Unk_50730( const class QPointF &vBend );	// sets the bend from a position
	void Unk_50840( const class QPointF &s, const class QPointF &o, const class QPointF &b );	// 0x50840 transform
	float GetCenterWidth();	// 0x504e0
	float GetTipDegreeAngle();	// 0x50670
	float GetTipLength();	// 0x50680
	float GetBendDegreeAngle();	// 0x50830
	// DECOMP: endsoft

	CDmaElement< CDComicPoint > m_centerPoint;	// +0x5c
	CDmaVar< float > m_centerWidth;	// +0x68
	CDmaVar< float > m_tailDegreeAngle;	// +0x70
	CDmaVar< float > m_tailLengthFromCenter;	// +0x78
	CDmaVar< float > m_tipWidth;	// +0x80
	CDmaVar< float > m_bendDegreeAngle;	// +0x88
	CDmaVar< float > m_bendLengthFromCenter;	// +0x90
	CDmaVar< float > m_bendWidth;	// +0x98
	CDmaElement< CDComicBody > m_destinationBody;	// +0xa0
};

#endif
