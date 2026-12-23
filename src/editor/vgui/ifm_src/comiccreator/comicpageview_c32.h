// c32 local copy of include/comicview/comicpageview.h (read-only lane header) for the destructor 0x2da40:
// adds the five base-slot overrides the lane header lacks (slots 110 111 136 179 202), so the emitted
// vftable resolves against stock. Same include guard: include this INSTEAD of the lane header.
// CComicPageView (stock ctor 0x2c380, dtor 0x2da40, vftable 0xa8ecc4, 424 slots, size 0x4c0): the vgui
// comic page view (comicview lane). panels/panels_panels.h (generated) declares the class with guessed slot
// signatures and absolute-offset field guesses that do not fit the real base size (CMouseDraggablePanel is
// 0x1cc bytes), so this header hides the generated declaration and redeclares the class with corrected
// signatures and fields. Base slot names come from the overlay Panel.h layout (/d1reportSingleClassLayout).
// Every method name is a guess (access/signatures inferred), so the whole class is soft.
#ifndef COMICVIEW_COMICPAGEVIEW_H
#define COMICVIEW_COMICPAGEVIEW_H

#include "comicview/comicview_panels.h"

#include "comicview/comicview_types.h"
#include "comicview/comicdrawingcontext.h"

// DECOMP: soft
class CSoftComicSelectionNotify : public CSoftVPad_15
{
public:
	virtual void Unk15( CUtlVector< CDmeComicMetaObject * > *pSelection, int n );
	virtual void Unk16();
	virtual void Unk17();
	virtual void Unk18();
	virtual void Unk19( int nMode, float x, float y, float *pA, float *pB, float *pC, float *pD );	// slot 19: drag frame (slot 292)
	virtual void Unk20();	// slot 20: drag finished (slot 290)
	virtual void Unk21();
	virtual void Unk22( CComicDrawingContext *pContext, float flScale, bool b1, bool b2 );	// slot 22: draw (slot 301)
};
class CComicPageView : public CMouseDraggablePanel
{
	DECLARE_CLASS_SIMPLE( CComicPageView, CMouseDraggablePanel );
public:
	virtual ~CComicPageView();	// slot 37, stock 0x2da40 (??_G)

	virtual void Repaint();	// slot 4, stock 0x22820
	virtual void OnSizeChanged( int wide, int tall );	// slot 11, stock 0x22570
	virtual void OnTick();	// slot 31, stock 0x26c50
	virtual void OnCursorEntered();	// slot 110, stock 0x239c20 (c32)
	virtual void OnCursorExited();	// slot 111, stock 0x239c20 (c32)
	virtual void PaintBackground();	// slot 136, stock 0x6d6c60 (c32)
	virtual bool IsBeingDragged();	// slot 179, stock 0x5c8c90 (c32)
	virtual void OnStartDragging();	// slot 202, stock 0x34f10 (c32)
	virtual vgui::HCursor GetCursor();	// slot 69, stock 0x279e0
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );	// slot 94, stock 0x2e6ba0 (folded)
	virtual void OnMouseCaptureLost();	// slot 104, stock 0x39fb0
	virtual void OnSetFocus();	// slot 105, stock 0x26ca0
	virtual void OnDelete();	// slot 107, stock 0x30640
	virtual void OnThink();	// slot 108, stock 0x2ea80
	virtual void OnCursorMoved( int x, int y );	// slot 109, stock 0x3a370
	virtual void OnMousePressed( vgui::MouseCode code );	// slot 114, stock 0x39ff0
	virtual void OnMouseDoublePressed( vgui::MouseCode code );	// slot 115, stock 0x3b4a0
	virtual void OnMouseReleased( vgui::MouseCode code );	// slot 116, stock 0x3b7a0
	virtual void OnMouseWheeled( int delta );	// slot 117, stock 0x3b9e0
	virtual void OnMouseTriplePressed( vgui::MouseCode code );	// slot 120, stock 0x3a0f0
	virtual void OnKeyCodePressed( vgui::KeyCode code );	// slot 130, stock 0x36420
	virtual void OnKeyCodeTyped( vgui::KeyCode code );	// slot 131, stock 0x36740
	virtual void OnKeyTyped( wchar_t unichar );	// slot 132, stock 0x364a0
	virtual void OnKeyCodeReleased( vgui::KeyCode code );	// slot 133, stock 0x36460
	virtual void Paint();	// slot 137, stock 0x35fe0
	virtual bool IsDroppable( CUtlVector< KeyValues * > &msglist );	// slot 171, stock 0x357b0
	virtual void OnPanelDropped( CUtlVector< KeyValues * > &msglist );	// slot 174, stock 0x35080

	// ---- new slots 234..423 (placeholders; signatures fixed where a body was decompiled) ----
	virtual void Slot234_26b00( bool b );	// slot 234, stock 0x10026b00
	virtual bool Slot235_26b10();	// slot 235, stock 0x10026b10
	virtual void Slot236_26b20( CComicDrawingContext *pContext );	// slot 236, stock 0x10026b20
	virtual int Slot237_1e33f0();	// slot 237, stock 0x101e33f0
	virtual int Slot238_9fa9f0();	// slot 238, stock 0x109fa9f0
	virtual void Slot239_1f3e50( int a1 );	// slot 239, stock 0x101f3e50
	virtual CDmeComicPage *Slot240_26b30();	// slot 240, stock 0x10026b30
	virtual void Slot241_26c30( int n );	// slot 241, stock 0x10026c30
	virtual void Slot242_39cc0( vgui::MouseCode code, bool bDown, int x, int y );	// slot 242, stock 0x10039cc0
	virtual void Slot243_38290();	// slot 243, stock 0x10038290
	virtual void Slot244_38300();	// slot 244, stock 0x10038300
	virtual bool Slot245_26cc0();	// slot 245, stock 0x10026cc0
	virtual void Slot246_35e30();	// slot 246, stock 0x10035e30
	virtual void Slot247_3ba70( bool *pA, bool *pB );	// slot 247, stock 0x1003ba70
	virtual void Slot248_3be70();	// slot 248, stock 0x1003be70
	virtual void Slot249_3c020( CDmeComicMetaObject *pObject, int a2, int a3 );	// slot 249, stock 0x1003c020
	virtual void Slot250_3bad0( int a1, int a2 );	// slot 250, stock 0x1003bad0
	virtual void Slot251_3c200( int a1, int a2, int a3 );	// slot 251, stock 0x1003c200
	virtual void Slot252_3c320( CSoftComicObject *pObject );	// slot 252, stock 0x1003c320
	virtual void Slot253_3c3a0( int a1 );	// slot 253, stock 0x1003c3a0
	virtual void Slot254_3c480( CUtlVector< CDmeComicMetaObject * > &src, CUtlVector< CDmeComicMetaObject * > &dst );	// slot 311: selection -> objects to copy	// slot 254, stock 0x1003c480
	virtual CUtlVector< CDmeComicMetaObject * > *Slot255_3baf0();	// returns &m_Selection	// slot 255, stock 0x1003baf0
	virtual bool Slot256_3bc80();	// slot 256, stock 0x1003bc80
	virtual int Slot257_3bc90();	// slot 257, stock 0x1003bc90
	virtual bool Slot258_3bca0();	// "has selection"	// slot 258, stock 0x1003bca0
	virtual bool Slot259_3bcb0();	// slot 259, stock 0x1003bcb0
	virtual void Slot260_3bcc0( int a1 );	// slot 260, stock 0x1003bcc0
	virtual void Slot261_3c670();	// drops selected objects without a layer	// slot 261, stock 0x1003c670
	virtual bool Slot262_3bb00();	// slot 262, stock 0x1003bb00
	virtual void Slot263_3bb10();	// slot 263, stock 0x1003bb10
	virtual void Slot264_3bb70( CDmeComicMetaObject *pObject );	// slot 264, stock 0x1003bb70
	virtual CSoftComicPathHolder *Slot265_3bbb0();	// slot 265, stock 0x1003bbb0
	virtual bool Slot266_3bbc0();	// slot 266, stock 0x1003bbc0
	virtual CSoftComicPathPoint *Slot267_3bc00();	// slot 267, stock 0x1003bc00
	virtual CSoftComicPathPoint *Slot268_3bc40();	// slot 268, stock 0x1003bc40
	virtual bool Slot269_26c40();	// slot 269, stock 0x10026c40
	virtual float Slot270_2c2b0();	// slot 270, stock 0x1002c2b0
	virtual float Slot271_2c2c0();	// slot 271, stock 0x1002c2c0
	virtual float Slot272_2c2c0();	// slot 272, stock 0x1002c2c0
	virtual float Slot273_2c2d0();	// slot 273, stock 0x1002c2d0
	virtual float Slot274_2c2e0();	// slot 274, stock 0x1002c2e0
	virtual float Slot275_2c2f0();	// slot 275, stock 0x1002c2f0
	virtual bool Slot276_27730();	// slot 276, stock 0x10027730
	virtual float Slot277_2c300();	// slot 277, stock 0x1002c300
	virtual bool Slot278_5c8c90();	// slot 278, stock 0x105c8c90
	virtual float Slot279_26ba0();	// page scale	// slot 279, stock 0x10026ba0
	virtual int Slot280_26c10();	// slot 280, stock 0x10026c10
	virtual void Slot281_26b50( int x, int y, float *pX, float *pY );	// slot 281, stock 0x10026b50
	virtual void Slot282_26980();	// slot 282, stock 0x10026980
	virtual int Slot283_38210();	// slot 283, stock 0x10038210
	virtual void Slot284_38250();	// slot 284, stock 0x10038250
	virtual void Slot285_39190( int a1 );	// slot 285, stock 0x10039190
	virtual void Slot286_37e40( int nMode );	// slot 286, stock 0x10037e40
	virtual void Slot287_37d60();	// slot 287, stock 0x10037d60
	virtual void Slot288_38940( vgui::Menu *pMenu );	// slot 288, stock 0x10038940
	virtual void Slot289_39f40( int a1, int a2 );	// slot 289, stock 0x10039f40
	virtual void Slot290_3a3f0();	// slot 290, stock 0x1003a3f0
	virtual void Slot291_3a820( int dx, int dy, bool bRepaint );	// slot 291, stock 0x1003a820
	virtual void Slot292_3a930( int dx, int dy, bool bRepaint, int nMode );	// slot 292, stock 0x1003a930
	virtual void Slot293_39db0( int x, int y, bool b );	// slot 293, stock 0x10039db0
	virtual void Slot294_3a1f0( int dx, int dy, bool bRepaint );	// slot 294, stock 0x1003a1f0
	virtual void Slot295_39e40( int a1, int a2 );	// slot 295, stock 0x10039e40
	virtual void Slot296_34f20( Color c, CSoftComicColorOps *pObject );	// set colour (Alt: fg, Shift: frame, else bg; NULL: page)	// slot 296, stock 0x10034f20
	virtual void Slot297_35160( CDmeClip *pShot, CDmElement *pObject, float x, float y );	// drop a shot (new panel unless onto a panel)	// slot 297, stock 0x10035160
	virtual void Slot298_34fe0( CDmeComicMetaObject *pObject, int a2, float x, float y );	// add object to the active layer	// slot 298, stock 0x10034fe0
	virtual void Slot299_35250( CDmeComicMetaObject *pPanel, int a2, float x, float y );	// "Drop panel"	// slot 299, stock 0x10035250
	virtual void Slot300_35890( CUtlVector< KeyValues * > &data, int a2, float x, float y, int a5 );	// paste at	// slot 300, stock 0x10035890
	virtual void Slot301_36220( CComicDrawingContext *pContext, float flScale, bool b1, bool b2 );	// draw the page into a context	// slot 301, stock 0x10036220
	virtual bool Slot302_35f70( int a1, int a2 );	// slot 302, stock 0x10035f70
	virtual void Slot303_36140( int w, int h );	// render the page into the (re)sized drawing context	// slot 303, stock 0x10036140
	virtual void Slot304_35c70( int w, int h );	// (re)create the page texture	// slot 304, stock 0x10035c70
	virtual void Slot305_35dc0();	// slot 305, stock 0x10035dc0
	virtual void Slot306_2eaa0();	// slot 306, stock 0x1002eaa0
	virtual void Slot307_34d70();	// slot 307, stock 0x10034d70
	virtual void Slot308_30340();	// slot 308, stock 0x10030340
	virtual void Slot309_34600();	// slot 309, stock 0x10034600
	virtual void Slot310_2eae0();	// slot 310, stock 0x1002eae0
	virtual void Slot311_34e40();	// slot 311, stock 0x10034e40
	virtual void Slot312_34380( float x, float y );	// paste	// slot 312, stock 0x10034380
	virtual void Slot313_343f0();	// slot 313, stock 0x100343f0
	virtual void Slot314_30a10();	// slot 314, stock 0x10030a10
	virtual void Slot315_30b20();	// slot 315, stock 0x10030b20
	virtual void Slot316_30c30();	// slot 316, stock 0x10030c30
	virtual void Slot317_30d80();	// slot 317, stock 0x10030d80
	virtual void Slot318_30ed0();	// slot 318, stock 0x10030ed0
	virtual void Slot319_31020();	// slot 319, stock 0x10031020
	virtual void Slot320_31170();	// slot 320, stock 0x10031170
	virtual void Slot321_312c0();	// slot 321, stock 0x100312c0
	virtual void Slot322_31410();	// slot 322, stock 0x10031410
	virtual void Slot323_31580();	// slot 323, stock 0x10031580
	virtual void Slot324_31860();	// slot 324, stock 0x10031860
	virtual void Slot325_318e0();	// slot 325, stock 0x100318e0
	virtual void Slot326_31960();	// slot 326, stock 0x10031960
	virtual void Slot327_2ed50();	// slot 327, stock 0x1002ed50
	virtual void Slot328_2efb0();	// slot 328, stock 0x1002efb0
	virtual void Slot329_319e0();	// slot 329, stock 0x100319e0
	virtual void Slot330_40a40();	// slot 330, stock 0x10040a40
	virtual int Slot331_2ec40();	// slot 331, stock 0x1002ec40
	virtual int Slot332_2ec50();	// slot 332, stock 0x1002ec50
	virtual void Slot333_33b50( int nUnk );	// slot 333, stock 0x10033b50
	virtual void Slot334_30220();	// slot 334, stock 0x10030220
	virtual void Slot335_30220();	// slot 335, stock 0x10030220
	virtual void Slot336_30280();	// slot 336, stock 0x10030280
	virtual void Slot337_31a10( KeyValues *pParams );	// slot 337, stock 0x10031a10
	virtual void Slot338_31b10();	// slot 338, stock 0x10031b10
	virtual void Slot339_2f200();	// slot 339, stock 0x1002f200
	virtual void Slot340_2f2e0();	// slot 340, stock 0x1002f2e0
	virtual void Slot341_2f3c0();	// slot 341, stock 0x1002f3c0
	virtual void Slot342_2f4a0();	// slot 342, stock 0x1002f4a0
	virtual void Slot343_2f560();	// slot 343, stock 0x1002f560
	virtual void Slot344_2eb10();	// slot 344, stock 0x1002eb10
	virtual void Slot345_2f620();	// slot 345, stock 0x1002f620
	virtual void Slot346_2f700();	// slot 346, stock 0x1002f700
	virtual void Slot347_31b50();	// slot 347, stock 0x10031b50
	virtual void Slot348_31d50();	// slot 348, stock 0x10031d50
	virtual void Slot349_31e60();	// slot 349, stock 0x10031e60
	virtual void Slot350_31f30();	// slot 350, stock 0x10031f30
	virtual int Slot351_2eb70();	// slot 351, stock 0x1002eb70
	virtual void Slot352_33bd0( KeyValues *pParams );	// slot 352, stock 0x10033bd0
	virtual void Slot353_6d6c60();	// slot 353, stock 0x106d6c60
	virtual void Slot354_30050();	// slot 354, stock 0x10030050
	virtual void Slot355_300d0();	// slot 355, stock 0x100300d0
	virtual void Slot356_30140();	// slot 356, stock 0x10030140
	virtual void Slot357_301a0();	// slot 357, stock 0x100301a0
	virtual void Slot358_32070();	// slot 358, stock 0x10032070
	virtual void Slot359_320e0();	// slot 359, stock 0x100320e0
	virtual void Slot360_32150();	// slot 360, stock 0x10032150
	virtual void Slot361_408b0();	// slot 361, stock 0x100408b0
	virtual int Slot362_2ebe0();	// slot 362, stock 0x1002ebe0
	virtual int Slot363_2ec00();	// slot 363, stock 0x1002ec00
	virtual int Slot364_2ec20();	// slot 364, stock 0x1002ec20
	virtual int Slot365_2faa0();	// slot 365, stock 0x1002faa0
	virtual void Slot366_2f7e0();	// slot 366, stock 0x1002f7e0
	virtual void Slot367_2f890();	// slot 367, stock 0x1002f890
	virtual void Slot368_2f940();	// slot 368, stock 0x1002f940
	virtual int Slot369_2f9f0();	// slot 369, stock 0x1002f9f0
	virtual void Slot370_32270();	// slot 370, stock 0x10032270
	virtual void Slot371_32360();	// slot 371, stock 0x10032360
	virtual void Slot372_32450();	// slot 372, stock 0x10032450
	virtual void Slot373_32560();	// slot 373, stock 0x10032560
	virtual void Slot374_32970();	// slot 374, stock 0x10032970
	virtual void Slot375_329d0();	// slot 375, stock 0x100329d0
	virtual void Slot376_32a30();	// slot 376, stock 0x10032a30
	virtual void Slot377_32a90();	// slot 377, stock 0x10032a90
	virtual void Slot378_32af0();	// slot 378, stock 0x10032af0
	virtual void Slot379_32b50();	// slot 379, stock 0x10032b50
	virtual void Slot380_32d50();	// slot 380, stock 0x10032d50
	virtual void Slot381_32c80( int m, int n );	// slot 381, stock 0x10032c80
	virtual void Slot382_32bb0( int m, int n );	// slot 382, stock 0x10032bb0
	virtual void Slot383_32670();	// slot 383, stock 0x10032670
	virtual void Slot384_326d0();	// slot 384, stock 0x100326d0
	virtual void Slot385_32730();	// slot 385, stock 0x10032730
	virtual void Slot386_32790();	// slot 386, stock 0x10032790
	virtual void Slot387_327f0();	// slot 387, stock 0x100327f0
	virtual void Slot388_32850();	// slot 388, stock 0x10032850
	virtual void Slot389_328b0();	// slot 389, stock 0x100328b0
	virtual void Slot390_32910();	// slot 390, stock 0x10032910
	virtual void Slot391_30950();	// slot 391, stock 0x10030950
	virtual void Slot392_34100();	// slot 392, stock 0x10034100
	virtual void Slot393_34270();	// slot 393, stock 0x10034270
	virtual void Slot394_33f20();	// slot 394, stock 0x10033f20
	virtual void Slot395_34010();	// slot 395, stock 0x10034010
	virtual void Slot396_30590();	// slot 396, stock 0x10030590
	virtual void Slot397_2eac0();	// slot 397, stock 0x1002eac0
	virtual void Slot398_32e70();	// slot 398, stock 0x10032e70
	virtual void Slot399_32f20();	// slot 399, stock 0x10032f20
	virtual void Slot400_33900( float flSize );	// slot 400, stock 0x10033900
	virtual void Slot401_33850( float flDelta );	// slot 401, stock 0x10033850
	virtual void Slot402_337a0( const char *pFace );	// slot 402, stock 0x100337a0
	virtual void Slot403_32fd0();	// slot 403, stock 0x10032fd0
	virtual void Slot404_33090();	// slot 404, stock 0x10033090
	virtual void Slot405_33230();	// slot 405, stock 0x10033230
	virtual void Slot406_332f0( float flDelta );	// slot 406, stock 0x100332f0
	virtual void Slot407_333b0( float flWidth );	// slot 407, stock 0x100333b0
	virtual void Slot408_33460();	// slot 408, stock 0x10033460
	virtual void Slot409_33600();	// slot 409, stock 0x10033600
	virtual void Slot410_33a80( int nAlignment );	// slot 410, stock 0x10033a80
	virtual void Slot411_339b0( int nAlignment );	// slot 411, stock 0x100339b0
	virtual void Slot412_2fb30();	// slot 412, stock 0x1002fb30
	virtual void Slot413_2fba0();	// slot 413, stock 0x1002fba0
	virtual void Slot414_2fc80( int a1 );	// slot 414, stock 0x1002fc80
	virtual void Slot415_2fda0();	// slot 415, stock 0x1002fda0
	virtual void Slot416_2fe00( KeyValues *pParams );	// slot 416, stock 0x1002fe00
	virtual void Slot417_2ff00();	// slot 417, stock 0x1002ff00
	virtual void Slot418_39af0( int &x, int &y, float *pX, float *pY );	// slot 418, stock 0x10039af0
	virtual int Slot419_39d80( int a1 );	// slot 419, stock 0x10039d80
	virtual void Slot420_3afc0( vgui::MouseCode code, bool bDown, int x, int y, float fx, float fy );	// slot 420, stock 0x1003afc0
	virtual void Slot421_39b40( vgui::MouseCode code, bool bDown, int x, int y, float fx, float fy );	// slot 421, stock 0x10039b40
	virtual void Slot422_2ec60();	// slot 422, stock 0x1002ec60
	virtual void Slot423_2ec90();	// slot 423, stock 0x1002ec90

public:
	vgui::Menu *Unk_369f0( vgui::Panel *pParent );	// stock 0x369f0: builds the "#CC_Menu_Export" submenu (slot 285)
	vgui::Menu *Unk_36850( vgui::Panel *pParent, void *pDisable );	// stock 0x36850: "#CC_Menu_Edit" submenu (items enabled when pDisable is NULL)
	vgui::Menu *Unk_36ab0( vgui::Panel *pParent );	// stock 0x36ab0: "#CC_Menu_VerticalAlignment" submenu
	vgui::Menu *Unk_36bd0( vgui::Panel *pParent );	// stock 0x36bd0: "#CC_Menu_HorizontalAlignment" submenu
	vgui::Menu *Unk_36d30( vgui::Panel *pParent );	// stock 0x36d30: "#CC_Menu_Arrange" submenu
	vgui::Menu *Unk_37100( vgui::Panel *pParent );	// stock 0x37100: "#CC_Menu_CopySplitPanel" submenu
	vgui::Menu *Unk_37610( vgui::Panel *pParent );	// stock 0x37610: "#CC_Menu_SplitPanel" submenu
	vgui::Menu *Unk_37b20( vgui::Panel *pParent, void *pDisable );	// stock 0x37b20: "#CC_Menu_Panel" submenu
	vgui::Menu *Unk_38380( vgui::Panel *pParent );	// stock 0x38380: "#CC_Menu_FontFace" submenu
	vgui::Menu *Unk_38400( vgui::Panel *pParent );	// stock 0x38400: "#CC_Menu_FontSize" submenu
	vgui::Menu *Unk_38520( vgui::Panel *pParent );	// stock 0x38520: "#CC_Menu_BalloonShape" submenu
	vgui::Menu *Unk_387f0( vgui::Panel *pParent );	// stock 0x387f0: "#CC_Menu_Page" submenu
	vgui::Menu *Unk_38630( vgui::Panel *pParent, void *pDisable );	// stock 0x38630: "#CC_Menu_Balloon" submenu
	vgui::Menu *Unk_38c90( vgui::Panel *pParent );	// stock 0x38c90: "#CC_Menu_FrameSize" submenu
	vgui::Menu *Unk_38e60( vgui::Panel *pParent, int nTextMode );	// stock 0x38e60: "#CC_Menu_Format" submenu
	void Unk_2fc10();	// stock 0x2fc10: creates the panel editor (+0x4bc) if needed
	void Unk_316f0( bool bWidth, bool bHeight );	// stock 0x316f0: make selected objects same width/height/size

public:
	// ---- fields (0x1cc = sizeof( CMouseDraggablePanel )) ----
	char m_pad1cf[ 0x240 - 0x1cf ];	// DECLARE_CLASS_SIMPLE adds 3 bytes at 0x1cc
	CUtlVector< CDmeComicMetaObject * > m_Selection;	// +0x240 (first element is the primary selection)
	CSoftComicObject *m_pUnk254;	// +0x254
	bool m_bUnk258;	// +0x258 (slots 234/235; ctor sets true)
	char m_pad259[ 0x25c - 0x259 ];
	void *m_pUnk25c;	// +0x25c (slot 302)
	int m_nTextureWide;	// +0x260 (slot 304: size of the m_pUnk25c texture)
	int m_nTextureTall;	// +0x264
	char m_pad268[ 0x26c - 0x268 ];
	int m_nUnk26c;	// +0x26c (slot 302: cached x)
	int m_nUnk270;	// +0x270 (slot 302: cached y)
	CComicDrawingContext *m_pDrawingContext;	// +0x274 (slot 236; freed in the dtor, dtor 0x21350)
	int m_nContextWide;	// +0x278 (slot 303: size of m_pDrawingContext)
	int m_nContextTall;	// +0x27c
	char m_pad280[ 0x2c0 - 0x280 ];
	CDmeComicPage *m_pUnk2c0;	// +0x2c0 (slot 302: cached page)
	bool m_bUnk2c4;	// +0x2c4 (slot 245)
	bool m_bUnk2c5;	// +0x2c5 (slots 289/293)
	bool m_bAltDown;	// +0x2c6 (OnMousePressed)
	bool m_bShiftDown;	// +0x2c7 (OnMousePressed; passed to the hover object slot 52)
	bool m_bCtrlDown;	// +0x2c8 (OnMousePressed)
	bool m_bUnk2c9;	// +0x2c9 (OnMousePressed clears it)
	bool m_bRepaintPending;	// +0x2ca (OnTick)
	char m_pad2cb;
	long m_nLastRepaintTime;	// +0x2cc (OnTick)
	int m_nPressX;	// +0x2d0 (slot 289)
	int m_nPressY;	// +0x2d4
	int m_nLastX;	// +0x2d8 (slots 289/295)
	int m_nLastY;	// +0x2dc
	int m_nDragMode;	// +0x2e0 (slot 295: 7, 8, other)
	class CSoftComicHandle *m_pUnk2e4;	// +0x2e4 (slot 294: the dragged handle; slot 18 = handle type)
	float m_flHandleX;	// +0x2e8 (slot 290: handle position at drag start, for the undo)
	float m_flHandleY;	// +0x2ec
	CDmElement *m_pUnk2f0;	// +0x2f0 (slot 294: the handle's element, a CDmeComicTail for types 3/4)
	int m_nTextAnchor;	// +0x2f4 (slot 291: text selection anchor)
	CSoftComicSelectionNotify *m_pUnk2f8;	// +0x2f8 (slot 15 notified after align/move ops)
	vgui::PHandle m_hContextMenu;	// +0x2fc (slots 243/244: the page-view context menu)
	char m_pad300[ 0x404 - 0x300 ];
	float m_flUnk404;	// +0x404
	float m_flUnk408;	// +0x408
	int m_nUnk40c;	// +0x40c
	bool m_bUnk410;	// +0x410
	char m_pad411[ 0x414 - 0x411 ];
	int m_nUnk414;	// +0x414 (slot 241)
	CSoftComicDragState m_DragState;	// +0x418 (0xa0 bytes; slot 276 thunks to 0x2f81f0 on it)
	bool m_bUnk4b8;	// +0x4b8
	char m_pad4b9[ 0x4bc - 0x4b9 ];
	vgui::PHandle m_hUnk4bc;	// +0x4bc
};
// DECOMP: endsoft

#endif // COMICVIEW_COMICPAGEVIEW_H
