// portrep/msgmap_initvar copy of src/ifm_sfm/comic/comic_pageview_stock.h (same include guard, so it stands in
// for the comic lane header) with one addition: the SFM_PANEL_MESSAGE_FUNC_DECL of stock 0x10029050, the
// "ShowComicSettingsInMovieMaker" registration through the vcall thunk for slot 330 (+0x528). Keep the rest
// in step with the comic lane header.
// Comic lane round 6: stock-layout redeclaration of CComicPageView for the selection / geometry slots.
// SFM: stock CComicPageView (vftable 0xa8ecc4, sizeof 0x4c0) derives from CMouseDraggablePanel directly and its
// own virtuals are reordered against the donor (slot map from include/comicview/comicpageview.h, comicview
// lane). Include INSTEAD of comicpageview.h (sets its guard). Unknown slots keep placeholder (soft) names.
#ifndef COMIC_PAGEVIEW_STOCK_H
#define COMIC_PAGEVIEW_STOCK_H
#define COMICPAGEVIEW_H	// block the donor-order declaration
#include "mousedragoperation.h"
#include "sfmbase/sfm_messagemap.h"
#include "dmecomicpoint.h"
#include "comicmodes.h"
#include "comicbookdefines.h"

class CDmeComicPage;
class CDmeComicMetaObject;
class CComicViewPortArea;
class CComicDrawingContext;
class CDmeFilmClip;
class CDmeComicBalloon;
class CDmeComicPanel;

class CComicPageView : public CMouseDraggablePanel
{
	DECLARE_CLASS_SIMPLE( CComicPageView, CMouseDraggablePanel );
public:
	virtual bool IsDroppable( CUtlVector< KeyValues * >& msglist );	// Panel slot 171
protected:
	virtual void OnDelete();	// Panel slot 107 (0x30640)
public:

	// SFM: slots 234-239 (stock 0x26b00 0x26b10 0x26b20 0x1e33f0 0x9fa9f0 0x1f3e50)
	virtual void SetNeedsRedraw( bool needsRedraw );	// 234 (0x26b00)
	virtual bool GetNeedsRedraw();	// 235 (0x26b10)
	virtual void Slot236_26b20( CComicDrawingContext *pContext );
	virtual int Slot237_1e33f0();
	virtual int Slot238_9fa9f0();
	virtual void Slot239_1f3e50( int a1 );
	virtual CDmeComicPage *GetPage();	// 240 (0x26b30)
	virtual void SetViewPortArea( CComicViewPortArea *pViewPortArea );	// 241
	virtual void HandleMousePressed( vgui::MouseCode code, bool mousePressedInView, int cursorX, int cursorY );	// 242
	virtual void OnOpenContextMenu();	// 243 (0x38290)
	virtual void Slot244_38300();
	virtual bool Slot245_26cc0();
	virtual void Slot246_35e30();
	virtual void CanSelectPanelsAndBalloons( bool *canSelectPanels, bool *canSelectBalloons );	// 247
	virtual void UpdateSelectionAccordingToLayoutModes();	// 248
	virtual void HandleSelectionOfObject( CDmeComicMetaObject *anObject, bool respectModifiers, bool isRightMouseClick = false );	// 249
	virtual void DeselectAllSelectedObjects( bool withRedraw = false, bool messageSelectionHasChanged = true );	// 250
	virtual void Slot251_3c200( int a1, int a2, int a3 );	// SFM: new
	virtual void SetSelectedObject( CDmeComicMetaObject *object );	// 252
	virtual void SetSelectedObjects( CUtlVector< CDmeComicMetaObject *> &listOfObjects );	// 253
	virtual void OrderObjectsBasedOnLayer( CUtlVector< CDmeComicMetaObject * >& selectedObjects, CUtlVector< CDmeComicMetaObject * >& orderedList );	// 254
	virtual CUtlVector< CDmeComicMetaObject *> *GetSelectedObjects();	// 255
	virtual bool HasSelectedObjects();	// 256
	virtual bool IsEmptySelection();	// 257
	virtual bool IsSingleSelection();	// 258
	virtual bool IsMultipleSelection();	// 259
	virtual void SelectionHasChanged( bool needsRedraw = false );	// 260
	virtual void RemoveObjectsWithoutLayerFromSelection();	// 261
	virtual bool IsInSingleEditSelectionMode();	// 262
	virtual void ResetSingleEditSelection();	// 263
	virtual void SetSingleEditSelectedObject( CDmeComicMetaObject* newValue );	// 264
	virtual CDmeComicMetaObject *GetSingleEditSelectedObject();	// 265
	virtual bool HasSelectedPoint();	// 266
	virtual CDmeComicPoint *GetSelectedPoint();	// 267
	virtual ComicCurvePointType_t GetSelectedPointCurveType();	// 268
	virtual bool Slot269_26c40();
	virtual float Slot270_2c2b0();
	virtual float Slot271_2c2c0();
	virtual float Slot272_2c2c0();
	virtual float Slot273_2c2d0();
	virtual float Slot274_2c2e0();
	virtual float Slot275_2c2f0();
	virtual bool Slot276_27730();
	virtual float Slot277_2c300();
	virtual bool Slot278_5c8c90();
	virtual float GetScaleFactor();	// 279
	virtual float GetScaledKnobWidth();	// 280
	virtual void ViewToPageXY( int x, int y, float *pageX, float *pageY );	// 281

protected:
	// SFM: stock slots 282-423 (comicview lane map); unknown ones are placeholders with no parameters.
	virtual void Slot282_26980();
	virtual void Slot283_38210();
	virtual void ResetContextMenu();	// 284 (0x38250)
	virtual void UpdateContextMenuWithMode( ComicEditorMode_t currentMode );	// 285 (0x39190)
	virtual void UpdateSingleEditContextMenuWithMode( ComicEditorMode_t currentMode );	// 286 (0x37e40)
	virtual void Slot287_37d60();
	virtual void Slot288_38940();
	virtual void BeginDragging( int x, int y );	// 289 (0x39f40)
	virtual void Slot290_3a3f0();
	virtual void Slot291_3a820();
	virtual void Slot292_3a930();
	virtual void Slot293_39db0();
	virtual void Slot294_3a1f0();
	virtual void Slot295_39e40();
	virtual void HandleDropColorOnPageView( Color droppedColor, CDmeComicMetaObject *hitObject );	// 296 (0x34f20)
	virtual void HandleDropFilmClipOnPageView( CDmeFilmClip *droppedFilmClip, CDmeComicMetaObject *hitObject, float x, float y );	// 297 (0x35160)
	virtual void HandleDropComicBalloonOnPageView( CDmeComicBalloon *droppedObject, CDmeComicMetaObject *hitObject, float x, float y );	// 298 (0x34fe0)
	virtual void HandleDropComicPanelOnPageView( CDmeComicPanel *droppedObject, CDmeComicMetaObject *hitObject, float x, float y );	// 299 (0x35250)
	virtual void HandleDropKeyValuesListOnPageView( CUtlVector< KeyValues * >& keyValuesList, CDmeComicMetaObject *hitObject, float scaledX = UNKNOWN_COORDINATE, float scaledY = UNKNOWN_COORDINATE, bool needsToCopyBeforePasting = true );	// 300 (0x35890)
	virtual void Slot301_36220();
	virtual void Slot302_35f70();
	virtual void Slot303_36140();
	virtual void Slot304_35c70();
	virtual void Slot305_35dc0();
	virtual void Slot306_2eaa0();
	virtual void Slot307_34d70();
	virtual void OnEnter();	// 308 (0x30340)
	virtual void OnSelectAll();	// 309 (0x34600)
	virtual void Slot310_2eae0();
	virtual void Slot311_34e40();
	virtual void Slot312_34380();
	virtual void Slot313_343f0();
	virtual void Slot314_30a10();
	virtual void Slot315_30b20();
	virtual void Slot316_30c30();
	virtual void Slot317_30d80();
	virtual void Slot318_30ed0();
	virtual void Slot319_31020();
	virtual void Slot320_31170();
	virtual void Slot321_312c0();
	virtual void Slot322_31410();
	virtual void Slot323_31580();
	virtual void Slot324_31860();
	virtual void Slot325_318e0();
	virtual void Slot326_31960();
	virtual void Slot327_2ed50();
	virtual void Slot328_2efb0();
	virtual void Slot329_319e0();
	virtual void Slot330_40a40();
	virtual void Slot331_2ec40();
	virtual void Slot332_2ec50();
	virtual void Slot333_33b50();
	virtual void Slot334_30220();
	virtual void Slot335_30220();
	virtual void Slot336_30280();
	virtual void Slot337_31a10();
	virtual void Slot338_31b10();
	virtual void OnSingleEditRemovePoint();	// 339 (0x2f200)
	virtual void Slot340_2f2e0();
	virtual void Slot341_2f3c0();
	virtual void Slot342_2f4a0();
	virtual void Slot343_2f560();
	virtual void Slot344_2eb10();
	virtual void Slot345_2f620();
	virtual void Slot346_2f700();
	virtual void Slot347_31b50();
	virtual void Slot348_31d50();
	virtual void Slot349_31e60();
	virtual void Slot350_31f30();
	virtual void OnAddNewElement();	// 351 (0x2eb70)
	virtual void Slot352_33bd0();
	virtual void Slot353_6d6c60();
	virtual void Slot354_30050();
	virtual void Slot355_300d0();
	virtual void Slot356_30140();
	virtual void Slot357_301a0();
	virtual void Slot358_32070();
	virtual void Slot359_320e0();
	virtual void Slot360_32150();
	virtual void Slot361_408b0();
	virtual void Slot362_2ebe0();
	virtual void Slot363_2ec00();
	virtual void Slot364_2ec20();
	virtual void Slot365_2faa0();
	virtual void Slot366_2f7e0();
	virtual void Slot367_2f890();
	virtual void Slot368_2f940();
	virtual void OnNudgeDown();	// 369 (0x2f9f0)
	virtual void Slot370_32270();
	virtual void Slot371_32360();
	virtual void Slot372_32450();
	virtual void Slot373_32560();
	virtual void Slot374_32970();
	virtual void Slot375_329d0();
	virtual void Slot376_32a30();
	virtual void Slot377_32a90();
	virtual void Slot378_32af0();
	virtual void Slot379_32b50();
	virtual void Slot380_32d50();
	virtual void Slot381_32c80();
	virtual void Slot382_32bb0();
	virtual void Slot383_32670();
	virtual void Slot384_326d0();
	virtual void Slot385_32730();
	virtual void Slot386_32790();
	virtual void Slot387_327f0();
	virtual void Slot388_32850();
	virtual void Slot389_328b0();
	virtual void Slot390_32910();
	virtual void Slot391_30950();
	virtual void Slot392_34100();
	virtual void Slot393_34270();
	virtual void Slot394_33f20();
	virtual void Slot395_34010();
	virtual void Slot396_30590();
	virtual void Slot397_2eac0();
	virtual void Slot398_32e70();
	virtual void Slot399_32f20();
	virtual void Slot400_33900();
	virtual void Slot401_33850();
	virtual void Slot402_337a0();
	virtual void Slot403_32fd0();
	virtual void Slot404_33090();
	virtual void Slot405_33230();
	virtual void Slot406_332f0();
	virtual void Slot407_333b0();
	virtual void Slot408_33460();
	virtual void Slot409_33600();
	virtual void Slot410_33a80();
	virtual void Slot411_339b0();
	virtual void Slot412_2fb30();
	virtual void Slot413_2fba0();
	virtual void Slot414_2fc80();
	virtual void Slot415_2fda0();
	virtual void Slot416_2fe00();
	virtual void Slot417_2ff00();
	virtual void Slot418_39af0();
	virtual void Slot419_39d80();
	virtual void HandleMousePressedWithNormalSelection( vgui::MouseCode code, bool mousePressedInView, int cursorX, int cursorY, float scaledX, float scaledY );	// 420 (0x3afc0)
	virtual void HandleMousePressedInSingleEditSelectionMode( vgui::MouseCode code, bool mousePressedInView, int cursorX, int cursorY, float scaledX, float scaledY );	// 421 (0x39b40)
	virtual void Slot422_2ec60();
	virtual void Slot423_2ec90();
public:
	CDmeComicPoint *GetPointForScaledXY( float scaledX, float scaledY, float knobWidth,
		bool searchPanelLayer, bool searchBalloonLayer, bool onlyTailPoints );

	// SFM: fields at stock offsets (0x3bc00: +0x254, 0x3c3a0: +0x240)
	char m_padBase[ 0x240 - 0x1cf ];	// DECLARE_CLASS_SIMPLE leaves 3 bytes after the 0x1cc base (comicview lane)
	CUtlVector< CDmeComicMetaObject *> m_SelectedObjects;	// +0x240
	CDmeComicMetaObject *m_SingleEditSelectedObject;	// +0x254
	char m_pad258[ 0x2e0 - 0x258 ];
	DragMode_t m_DragMode;	// +0x2e0 (0x39b40 +0x165)
	char m_pad2e4[ 0x2fc - 0x2e4 ];
	vgui::DHANDLE< vgui::Menu > m_hContextMenu;	// +0x2fc (0x37e40)
	char m_padTail[ 0x4c0 - 0x300 ];

	// portrep: MESSAGE_FUNC( OnShowComicSettingsInMovieMaker, "ShowComicSettingsInMovieMaker" ) of the donor
	// comicpageview.h; in the stock slot order that virtual is Slot330_40a40 (ICF-folded with
	// CComicPageTransportPage's handler at 0x10040a40).
	SFM_PANEL_MESSAGE_FUNC_DECL( Slot330_40a40 );
};

#endif
