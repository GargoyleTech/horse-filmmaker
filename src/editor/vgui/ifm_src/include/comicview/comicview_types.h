// Shared soft types of the comicview lane (CComicPageView / CComicViewPortArea / CQComic* view code).
// Everything here is a reconstruction guess; names are soft.
#ifndef COMICVIEW_TYPES_H
#define COMICVIEW_TYPES_H

#include "tier1/utlvector.h"
#include "tier1/utlsymbollarge.h"
#include "tier1/utlstring.h"
#include "vgui/VGUI.h"
#include "vgui_controls/Panel.h"
#include "comicview/comicview_vpad.h"
#include "datamodel/dmattributevar.h"

class CDmeComicMetaObject;
class CDmeComicPage;
class CDmeComicBook;
class CDmeComicBalloon;
class CDmeComicPanel;
class CSoftComicObject;

// DECOMP: soft
// The comic-maker document singleton (0x9c bytes, ctor 0x1340, global at 0xf296ec).
class CSoftComicManager
{
public:
	CDmeComicPage *Unk_2a90();	// stock 0x2a90: activeComicBook -> selectedPage
	void Unk_1e40( bool a, bool b );	// stock 0x1e40: "Create New Comic"
	int Unk_12c400();	// stock 0x12c400: returns +0x24 (the mode)
	bool Unk_1070();	// stock 0x1070
	void Unk_2220();	// stock 0x2220: toggles CCEditor\Editor\showHUD
	bool Unk_1090();	// stock 0x1090
	void Unk_10b0( int nMode );	// stock 0x10b0: sets the mode
	void Unk_1620( CDmeComicMetaObject *pObject, bool b );	// stock 0x1620
	void Unk_2130();	// stock 0x2130
	CDmeComicBalloon *Unk_1960( CDmeComicPage *pPage, float x, float y );	// stock 0x1960: adds a balloon
	CSoftComicObject *Unk_17f0( CDmeComicPage *pPage, float x, float y, void *pShot, int nTms, void *pCamera, int nUnk, bool bEnsureNoOverlapping );	// stock 0x17f0: adds a panel
	void Unk_21a0();	// stock 0x21a0
	void Unk_1600();	// stock 0x1600 ("GoSelectedPage")
	void Unk_2270( bool b );	// stock 0x2270 (previous page)
	void Unk_2310( bool b );	// stock 0x2310 (next page)
	void Unk_1f70( int a, int b, int c );	// stock 0x1f70 (adds a page)
	void Unk_1c20( CDmeComicPage *pPage );	// stock 0x1c20 (deletes a page)
	CDmeComicBook *Unk_2a70();	// stock 0x2a70: active comic book
	struct CSoftComicPageSettings *Unk_2ac0();
	void Unk_1760( CDmeComicPage *pPage );	// stock 0x1760 (select page)	// stock 0x2ac0: comic settings
	void Unk_1080( bool b );	// stock 0x1080: +0x28
	void Unk_10a0( bool b );	// stock 0x10a0: +0x29
	void Unk_2bf0();	// stock 0x2bf0 (cancel comic export)
	vgui::Panel *Unk_3690();	// stock 0x3690: the comic action target panel (page menu)
	DmFileId_t Unk_2b10();	// stock 0x2b10: file id for new objects (slot 298)
};

CSoftComicManager *Soft_GetComicManager();
bool Soft_IsShiftDown();	// stock 0x489f0
bool Soft_IsCtrlDown();	// stock 0x489c0
bool Soft_IsAltDown();	// stock 0x48a20
bool Soft_Unk_48ad0();	// stock 0x48ad0 (g_pVGuiInput key test)	// stock 0x13f0 (only under -sfmcomicmaker)
int Soft_GetComicMode();	// stock 0x14a0 (the manager's +0x24)
bool Soft_IsAltOnly_48b50();	// stock 0x48b50
bool Soft_IsShiftOnly_48a50();	// stock 0x48a50
void Soft_GetCursorPos_48bd0( int &x, int &y );	// stock 0x48bd0
long Soft_GetVGuiTimeMillis();	// stock 0x48c10: g_pVGuiSystem->GetTimeMillis()

class CSoftComicDrawingContext;
class CSoftComicObject;

class CSoftComicObjectData
{
public:
	void Unk_f590();	// stock 0xf590
	// out-of-line bounds getters (ICF-folded with other float getters)
	float Unk_f2b0();	// stock 0xf2b0: left
	float Unk_4d6b0();	// stock 0x4d6b0: right
	float Unk_4ecb0();	// stock 0x4ecb0: top
	float Unk_f2e0();	// stock 0xf2e0: bottom
	float Unk_f2f0();	// stock 0xf2f0: horizontal center
	float Unk_f310();	// stock 0xf310: vertical center
	float Unk_f2c0();	// stock 0xf2c0: width
	float Unk_f2d0();	// stock 0xf2d0: height
};
// the hover/selected object at CComicPageView+0x254 seen through its slots 18..21 (CDmeComicMetaObject)
class CSoftComicHoverSub : public CSoftVPad_20
{
public:
	virtual void Unk20( void *pHit, int nIndex );
	virtual void *Unk21();
	void Unk_19ee0( int n );	// stock 0x19ee0 (drag finished)
};
class CSoftComicHoverOps : public CSoftVPad_18
{
public:
	virtual void Unk18( bool b );	// highlight on/off
	virtual void Unk19( CSoftComicHoverSub *pSub );
	virtual CSoftComicHoverSub *Unk20();
	virtual void Unk21(); virtual void Unk22(); virtual void Unk23(); virtual void Unk24();
	virtual void *Unk25( float x, float y, float flTolerance, int *pIndex, CSoftComicHoverSub **ppSub );	// slot 25: hit test
};
// the object at CComicPageView+0x254
class CSoftComicObject : public CSoftVPad_47
{
public:
	virtual CSoftComicObjectData *Unk47();	// slot 47: the bounds element
	virtual class CSoftComicTextOps *Unk48();	// slot 48: the text box (NULL if none)
	virtual void Unk49();
	virtual void Unk50( float x, float y, int n );	// slot 50: move to (slot 298)
	virtual void Unk51( float dx, float dy, bool bAlt, int n );	// slot 51: move by
	virtual void Unk52( float x, float y, bool bShift, bool b );	// slot 52 (CComicPageView slot 293)
	virtual void Unk53();
	virtual void Unk54();
	virtual void Unk55( float sx, float sy, float x, float y, int a5, int a6, int a7, int a8 );	// slot 55: scale about (x, y)
	virtual void Unk56();
	virtual void Unk57();
	virtual void Unk58();
	virtual void Unk59( class CComicDrawingContext *pContext, float flScale, bool b1, bool b2 );	// slot 59: draw (hovered object, CComicPageView slot 301)
};
// a comic layer viewed through its slot 82 (the ordered child-object array)
class CSoftComicLayerOps : public CSoftVPad_82
{
public:
	virtual CDmaElementArray< CDmeComicMetaObject > *Unk82();
	virtual void Unk83( CDmeComicMetaObject *pObject, int nIndex );	// slot 83: insert object (-1 = append)
	virtual void Unk84( CDmeComicMetaObject *pObject );	// slot 84: remove object
};
// text selection on a text box (CSoftComicObject slot 48 result, slots 99..102)
class CSoftComicTextSelOps : public CSoftVPad_99
{
public:
	virtual int Unk99( float x, float y );	// character index at (x, y), -1 if none
	virtual void Unk100( int nStart, int nEnd );	// select range
	virtual int Unk101();	// selection start
	virtual int Unk102();	// selection end
};
// the handle object at CComicPageView+0x2e4
class CSoftComicHandle : public CSoftVPad_18
{
public:
	virtual int Unk18();	// handle type (2 path point, 3/4 tail)
	virtual void Unk19(); virtual void Unk20(); virtual void Unk21(); virtual void Unk22(); virtual void Unk23();
	virtual void Unk24(); virtual void Unk25(); virtual void Unk26(); virtual void Unk27(); virtual void Unk28();
	virtual void Unk29(); virtual void Unk30(); virtual void Unk31(); virtual void Unk32(); virtual void Unk33();
	virtual void Unk34(); virtual void Unk35(); virtual void Unk36(); virtual void Unk37(); virtual void Unk38();
	virtual void Unk39(); virtual void Unk40();
	virtual CSoftComicObject *Unk41();	// slot 41: the owning object
};
class CSoftComicHandleEdit : public CSoftVPad_39
{
public:
	virtual void Unk39( CSoftComicHandle *pHandle, int a, float x, float y, int b );	// move handle to (x, y)
};
class CSoftComicHandleOwner : public CSoftVPad_23
{
public:
	virtual CSoftComicHandleEdit *Unk23();
};
// CDmeComicTail slots 82..84
class CSoftComicTailOps : public CSoftVPad_82
{
public:
	virtual void Unk82( bool b );
	virtual void Unk83( float flDelta );
	virtual void Unk84( float flDelta );
};
// CDmeComicMetaObject slots 63..67 (dragging)
class CSoftComicDragOps : public CSoftVPad_63
{
public:
	virtual bool Unk63( float x, float y, bool bAlt );	// slot 63: object-specific drag (returns true if handled)
	virtual void Unk64(); virtual void Unk65(); virtual void Unk66();
	virtual void Unk67();	// slot 67: begin drag
};
// CDmeComicPage slot 33: hit test
class CSoftComicPageHit : public CSoftVPad_33
{
public:
	virtual CDmeComicMetaObject *Unk33( float x, float y, float flTolerance, CUtlVector< CDmeComicMetaObject * > *pSelection, bool a, bool b );
};
// CDmeComicMetaObject slots 64..66 (mouse clicks on an object)
class CSoftComicClickOps : public CSoftVPad_64
{
public:
	virtual void Unk64( int code, float x, float y, int n );	// slot 64
	virtual void Unk65( int code, float x, float y, int n );	// slot 65
	virtual void Unk66( int code, float x, float y, int n );	// slot 66: triple click
};
// CDmeComicPanel slot 84: the panel's content (NULL if empty)
class CSoftComicPanelContent : public CSoftVPad_84
{
public:
	virtual void *Unk84();
};
// the object at CComicPageView+0x414 (slot 241), sent action messages through its slot 281
class CSoftComicPageOwner : public CSoftVPad_281
{
public:
	virtual void Unk281( KeyValues *pParams );
};
bool Soft_Unk_47550();	// stock 0x47550
// text box operations (CSoftComicObject slot 48)
class CSoftComicTextOps : public CSoftVPad_113
{
public:
	virtual void Unk113();
	virtual void Unk114(); virtual void Unk115(); virtual void Unk116(); virtual void Unk117(); virtual void Unk118();
	virtual void Unk119(); virtual void Unk120(); virtual void Unk121(); virtual void Unk122(); virtual void Unk123();
	virtual void Unk124(); virtual void Unk125(); virtual void Unk126(); virtual void Unk127(); virtual void Unk128();
	virtual void Unk129();
	virtual void Unk130();	// slot 130: toggle bold
};
// balloon connection operations (CDmeComicMetaObject slots 71..82)
class CSoftComicConnectOps : public CSoftVPad_71
{
public:
	virtual void Unk71( CDmeComicMetaObject *pObject );	// connect to
	virtual void Unk72( CDmeComicMetaObject *pObject );	// disconnect
	virtual CDmeComicMetaObject *Unk73();	// current connection
	virtual void Unk74(); virtual void Unk75(); virtual void Unk76(); virtual void Unk77(); virtual void Unk78();
	virtual void Unk79(); virtual void Unk80(); virtual void Unk81();
	virtual bool Unk82();
};

// panel operations (CDmeComicPanel slot 95)
class CSoftComicPanelOps : public CSoftVPad_95
{
public:
	virtual void Unk95( float x, float y, int bShift );	// "Split panel"
};
// colour accessors (CDmeComicMetaObject slots 26..33, Color returned by value)
class CSoftComicColorOps : public CSoftVPad_26
{
public:
	virtual Color Unk26();	// background
	virtual void Unk27( Color c );
	virtual bool Unk28();
	virtual void Unk29( bool b );
	virtual Color Unk30();	// foreground
	virtual void Unk31( Color c );
	virtual Color Unk32();	// frame
	virtual void Unk33( Color c );
	virtual void Unk34();
	virtual void Unk35();
	virtual bool Unk36();	// slot 296: frame enabled
	virtual void Unk37( bool b );
};
// CDmeComicPage slot 23: the page background object (slot 296 sets its colour)
class CSoftComicPageBackground : public CSoftVPad_23
{
public:
	virtual CSoftComicColorOps *Unk23();
	virtual class CSoftComicLayerOps *Unk24();	// panel layer (slot 299)
};
// CDmeComicPanel slots 81/84 (slot 299: drop panel)
class CSoftComicPanelDrop : public CSoftVPad_81
{
public:
	virtual void Unk81();
	virtual void Unk82();
	virtual void Unk83();
	virtual void *Unk84();	// shot (passed to stock 0x47ff0)
};
// key handling on a selected object (CDmeComicMetaObject slots 60/61)
class CSoftComicKeyOps : public CSoftVPad_60
{
public:
	virtual bool Unk60( int nCode );	// key code (0x41 = select all text)
	virtual bool Unk61( wchar_t unichar );	// typed character
};
// page state (CDmeComicPage slot 31)
class CSoftComicPageState : public CSoftVPad_31
{
public:
	virtual bool Unk31();
};
// page layer access (CDmeComicPage slots 26..30)
class CSoftComicPageLayers : public CSoftVPad_26
{
public:
	virtual class CSoftComicLayerOps *Unk26();	// active layer
	virtual void Unk27();
	virtual void Unk28();
	virtual void Unk29();
	virtual void Unk30( bool b );	// mark dirty / rebuild
};
class CSoftComicPathPoint;
// the path editing interface (CComicPageView slot 265 -> slot 23)
class CSoftComicPathOps : public CSoftVPad_33
{
public:
	virtual void Unk33( CSoftComicPathPoint *pPoint, CSoftComicPathPoint *pPoint2 );	// "Remove selected point"
	virtual void Unk34();
	virtual void Unk35( float x, float y, CSoftComicPathPoint *pPoint, bool bFlag );	// "Add line"
	virtual void Unk36( float x, float y, CSoftComicPathPoint *pPoint, bool bFlag );	// "Add curve"
	virtual void Unk37( CSoftComicPathPoint *pPoint, int nType );	// "Change point to line/curve"
};
class CSoftComicPathHolder : public CSoftVPad_23
{
public:
	virtual CSoftComicPathOps *Unk23();
};

// the panel editor CComicPageView keeps in its PHandle at +0x4bc (created by CComicPageView::Unk_2fc10)
class CSoftComicPanelEditor : public CSoftVPad_305
{
public:
	virtual void Unk305( CDmeComicPage *pPage, float x, float y );
	virtual void Unk306( CDmeComicPanel *pPanel );
};
// CComicSelectContentForPanelDialog (stock ctor 0x3d110, 0x320 bytes), as CComicPageView creates it
class CSoftComicSelectContentDialog : public vgui::Panel
{
public:
	CSoftComicSelectContentDialog( vgui::Panel *pParent, const char *pName );
	int Unk_3c7d0();	// stock 0x3c7d0
	char m_pad180[ 0x320 - 0x180 ];
};
// a balloon shape of CSoftComicBalloonShapes (name at +0x14)
struct CSoftComicBalloonShape
{
	const char *GetName() const { return m_Name.String(); }

	char m_pad0[ 0x14 ];
	CUtlSymbolLarge m_Name;
};
// the singleton at 0xf29720 (getter 0x72e0)
class CSoftComicBalloonShapes
{
public:
	void Unk_6ac0( CDmeComicBalloon *pBalloon, const char *pShape );	// stock 0x6ac0
	CSoftComicBalloonShape *FindShape( const char *pName );	// stock 0x6860
	const char *GetNextShapeName( const char *pName );	// stock 0x68c0
	CUtlVector< CSoftComicBalloonShape * > &GetShapes();	// stock 0x2f7670 (ICF-folded `return this`)

	CUtlVector< CSoftComicBalloonShape * > m_Shapes;	// +0x0
	CUtlString m_DefaultShape;	// +0x14
};
CSoftComicBalloonShapes *Soft_GetBalloonShapes();	// stock 0x72e0
void Soft_Unk_233b0( CDmeComicPanel *pPanel, bool b );	// stock 0x233b0

// CDmeComicPage slots 34..37 (z-order operations on an object; return the object to select)
class CSoftComicPageOps : public CSoftVPad_34
{
public:
	virtual CSoftComicObject *Unk34( CDmeComicMetaObject *pObject, bool a, bool b, bool c );
	virtual CSoftComicObject *Unk35( CDmeComicMetaObject *pObject, bool a, bool b, bool c );
	virtual CSoftComicObject *Unk36( CDmeComicMetaObject *pObject, bool a, bool b, bool c );
	virtual CSoftComicObject *Unk37( CDmeComicMetaObject *pObject, bool a, bool b, bool c );
};

// CDmeComicTextBox slots 144/145 (bool queries; the generated header declares 144 as int)
class CSoftComicTextBoxQuery : public CSoftVPad_144
{
public:
	virtual bool Unk144();
	virtual bool Unk145();
};

// CDmeComicBalloon slot 75: collects the connected balloons
class CSoftComicBalloonQuery : public CSoftVPad_75
{
public:
	virtual void Unk75( CUtlVector< CDmeComicBalloon * > &balloons, bool b );
};
// CDmeComicPage non-virtual 0x15690: collects the page's balloons
class CSoftComicPageBalloons
{
public:
	void Unk_15690( CUtlVector< CDmeComicBalloon * > &balloons );
};

// the parts of CIFMTool's vftable the comic view calls (g_pIFMTool via stock 0x47520)
class CSoftIFMToolComic : public CSoftVPad_306
{
public:
	virtual void Unk306();
	virtual void Unk307();
};
CSoftIFMToolComic *Soft_GetIFMTool();	// stock 0x47520

// CDmeComicBalloon slot 70: the tails array (slot 288: "Add connected balloon" needs none)
class CSoftComicBalloonTails : public CSoftVPad_70
{
public:
	virtual CUtlVector< CDmElement * > *Unk70();
};
// CDmeComicPage non-virtual drawing helpers (CComicPageView slot 301)
class CSoftComicPageDraw
{
public:
	void Unk_13590( class CComicDrawingContext *pContext, float flScale, bool b1, bool b2 );	// stock 0x13590: draw the page
	void Unk_12ac0( class CComicDrawingContext *pContext, float flScale, bool b1, bool b2, CUtlVector< CDmeComicMetaObject * > *pSelection );	// stock 0x12ac0: draw the selection
};
void Soft_Unk_23480( CDmeComicPage *pPage );	// stock 0x23480 (called when the drawn page changes)
void Soft_DrawNoPage_35e40( class CComicDrawingContext *pContext, int w, int h );	// stock 0x35e40

// the 0xa0-byte object at CComicPageView+0x418 (drag / pan helper)
struct CSoftComicDragState
{
	bool Unk_2f81f0();	// stock 0x2f81f0
	bool Unk_3b430( vgui::MouseCode code );	// stock 0x3b430 (mouse released)
	bool Unk_3b880( int delta );	// stock 0x3b880 (mouse wheeled)
	void Unk_2dbe0();	// stock 0x2dbe0
	void Unk_27450( float flScale, bool bIn );	// stock 0x27450 (zoom step)
	void Unk_27b90( int n );	// stock 0x27b90
	void Unk_2dd50( float a, float b, float c, float d, float e, float f, float flDelta );	// stock 0x2dd50
	void Unk_36500( int nAxis, bool bShift );	// stock 0x36500 (Alt + X/Y/Z: axis 0/1/2)
	bool Unk_36600( vgui::KeyCode code );	// stock 0x36600: key handling (OnKeyCodeTyped)
	void Reset()
	{
		m_b0 = false;
		m_b1 = false;
		m_b8 = false;
		m_b3 = false;
		m_pPanel->SetAllowKeyBindingChainToParent( true );
		m_n30 = -1;
		m_n2c = -1;
		Unk_2dbe0();
	}
	bool m_b0;
	bool m_b1;
	bool m_b2;
	bool m_b3;
	char m_pad4[ 4 ];
	bool m_b8;	// +0x8
	char m_pad9[ 0x2c - 0x9 ];
	int m_n2c;	// +0x2c
	int m_n30;	// +0x30
	char m_pad34[ 0x84 - 0x34 ];
	bool m_b84;	// +0x84
	char m_pad85[ 0x9c - 0x85 ];
	vgui::Panel *m_pPanel;	// +0x9c
};
// the drag helper's panel seen through its slot 273
class CSoftComicDragPanel : public CSoftVPad_273
{
public:
	virtual bool Unk273();	// zoom-with-wheel mode
	virtual class CSoftComicManipSettings *Unk274();	// manipulator settings (stock 0x36500)
	virtual void Unk275();
};
// the drag helper's panel seen through its slot 271 (stock 0x36500)
class CSoftComicToolState
{
public:
	void Unk_317db0();	// stock 0x317db0
};
class CSoftComicDragPanelState : public CSoftVPad_271
{
public:
	virtual CSoftComicToolState *Unk271();
};
// manipulator settings element (same layout as tools3d CManipSettings_Unknown)
class CSoftComicManipSettings
{
public:
	struct VecAttr_t { CDmAttribute *m_pAttr; Vector m_Value; };	// a CDmaVar<Vector>
	char m_pad0[ 0x128 ];
	bool m_b128;
	char m_pad129[ 0x13c - 0x129 ];
	VecAttr_t m_Vecs[ 6 ];	// +0x13c
	char m_pad19c[ 0x1cc - 0x19c ];
	CDmAttribute *m_pAxisAttr;	// +0x1cc (int)
};
// CDmeComicMetaObject slot 62: mouse wheel on the selected object
class CSoftComicWheelOps : public CSoftVPad_62
{
public:
	virtual bool Unk62( int delta, bool bHover );
};
// CDmeComicBook slot 19: page count (the generated header guesses int Slot19)
class CSoftComicBookPageCount : public CSoftVPad_19
{
public:
	virtual int Unk19();
};
// DECOMP: endsoft

#endif // COMICVIEW_TYPES_H
