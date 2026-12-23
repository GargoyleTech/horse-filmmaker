// c32 local copy of include/comicview/comicviewportarea.h (read-only lane header) adding the constructor
// (stock 0x3f980), the 23 MESSAGE_FUNC register members and the cc_exitviewportmode key binding members
// in the 0x453..0x470 gap. Same include guard: include INSTEAD of the lane header.
// CComicViewPortArea (CViewPortArea subclass, ctor 0x3f980, dtor 0x3e6d0, vftable 0xa90c44, 289 slots, 0x48c
// bytes): the comic editor's 3D viewport. The generated declaration (panels/panels_panels.h) is hidden and
// redeclared. CViewPortArea (not this lane) declares slots up to 262; new slots start at 263. Whole class soft.
#ifndef COMICVIEW_COMICVIEWPORTAREA_H
#define COMICVIEW_COMICVIEWPORTAREA_H

#include "comicview/comicview_panels.h"
#include "comicview/comicview_types.h"
#include "datamodel/dmehandle.h"

class CDmeComicPanel;
class CDmeCamera;
class CDmElement;

// DECOMP: soft
// the document view CViewPortArea::Unk_313220 returns (viewport draw flags)
class CSoftComicDocView
{
public:
	bool Unk_28d070( int n );	// game mask visible
	void Unk_2987f0( int n, bool b );
	bool Unk_28d000( int n );	// tool mask visible
	void Unk_2b2790( int n, bool b );
	void Unk_277620( bool b );
	bool Unk_2776e0();	// lighting
	void Unk_2b2850( bool b );
	bool Unk_277660();	// HUD
	void Unk_277640( bool b );
	bool Unk_275ec0();	// focal plane
	void Unk_278830( bool b );
	bool Unk_275ed0();	// camera frustum
	void Unk_278850( bool b );
	bool Unk_275ee0();	// view targets
	void Unk_278870( bool b );
	bool Unk_2776d0();
	void Unk_2776b0( bool b );
	void Unk_276850();
	void Unk_27ade0( int n );
	void Unk_2b4a00();
	void Unk_276790( CDmeCamera *pCamera );

	char m_pad0[ 0x6cc ];
	bool m_bUnk6cc : 1;	// +0x6cc bit 0 (draw puppets in game)
};
// CViewPortArea non-virtual members, called on this
class CSoftViewPortAreaOps
{
public:
	CSoftComicDocView *Unk_313220();
	void Unk_3141a0( bool b );
	void Unk_3142f0();
	CDmElement *Unk_3151f0();
};
class CSoftIFMToolViewport : public CSoftVPad_305
{
public:
	virtual void Unk305();
};
extern "C" CSoftIFMToolViewport *ifm_g_pIFMTool;	// stock 0x10f32568
extern bool g_bSoftComicDrawGameEntities;	// stock 0x10e93fd4

class CComicViewPortArea : public CViewPortArea
{
	DECLARE_CLASS_SIMPLE( CComicViewPortArea, CViewPortArea );
public:
	CComicViewPortArea( vgui::Panel *parent, const char *panelName, bool b );	// stock 0x3f980 (c32)
	virtual ~CComicViewPortArea();
	virtual void OnSizeChanged( int wide, int tall );
	virtual void OnSetFocus();
	virtual void OnThink();	// slot 108, 0x3d460
	virtual void OnMousePressed( vgui::MouseCode code );	// slot 114, 0x3d4a0
	virtual void OnMouseDoublePressed( vgui::MouseCode code );	// slot 115, 0x3d4f0
	virtual void OnKeyCodePressed( vgui::KeyCode code );	// slot 130, 0x3d480

	virtual void CloseContextMenu();	// slot 263, 0x3df00
	virtual void OpenContextMenu();	// slot 264, 0x3df40
	virtual void ToggleGameMask( int n );	// slot 265, 0x3dbe0
	virtual void ToggleToolMask( int n );	// slot 266, 0x3dba0
	virtual void ToggleDrawPuppetsInGame();	// slot 267, 0x3dc20
	virtual void ToggleDrawGameEntities();	// slot 268, 0x3dc50
	virtual void ToggleLighting();	// slot 269, 0x3dc60
	virtual void ToggleHUD();	// slot 270, 0x3dc90
	virtual void ToggleFocalPlane();	// slot 271, 0x3dcc0
	virtual void ToggleCameraFrustum();	// slot 272, 0x3dcf0
	virtual void ToggleViewTargets();	// slot 273, 0x3dd20
	virtual void Slot274();	// slot 274, 0x3dd50
	virtual void Slot275();	// slot 275, 0x3e680
	virtual void Slot276();	// slot 276, 0x3dd90
	virtual void SetTimeDisplayMode( int n );	// slot 277, 0x3ddb0
	virtual void Slot278();	// slot 278, 0x3dde0
	virtual void Slot279();	// slot 279, 0x3eaa0
	virtual void Slot280();	// slot 280, 0x3eac0
	virtual void Slot281();	// slot 281, 0x3da20
	virtual void Slot282();	// slot 282, 0x3db80
	virtual void Slot283( KeyValues *pParams );	// slot 283, 0x3e5f0
	virtual void Slot284( KeyValues *pParams );	// slot 284 (0x3da10, folded with 285)
	virtual void Slot285( KeyValues *pParams );	// slot 285, 0x3da10
	virtual void Slot286( KeyValues *pParams );	// slot 286, 0x3d9c0
	virtual void SetPanel( CDmeComicPanel *pPanel );	// slot 287, 0x3ea50
	virtual void Slot288();	// slot 288, 0x3e810

	CSoftViewPortAreaOps *Ops() { return reinterpret_cast< CSoftViewPortAreaOps * >( this ); }

public:
	class PanelMessageFunc_Slot264_3df40;
	friend class PanelMessageFunc_Slot264_3df40;
	class PanelMessageFunc_Slot264_3df40
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot264_3df40() { PanelMessageFunc_Slot264_3df40::InitVar(); }
	};
	PanelMessageFunc_Slot264_3df40 m_Slot264_3df40_register;
	class PanelMessageFunc_Slot265_3dbe0;
	friend class PanelMessageFunc_Slot265_3dbe0;
	class PanelMessageFunc_Slot265_3dbe0
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot265_3dbe0() { PanelMessageFunc_Slot265_3dbe0::InitVar(); }
	};
	PanelMessageFunc_Slot265_3dbe0 m_Slot265_3dbe0_register;
	class PanelMessageFunc_Slot266_3dba0;
	friend class PanelMessageFunc_Slot266_3dba0;
	class PanelMessageFunc_Slot266_3dba0
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot266_3dba0() { PanelMessageFunc_Slot266_3dba0::InitVar(); }
	};
	PanelMessageFunc_Slot266_3dba0 m_Slot266_3dba0_register;
	class PanelMessageFunc_Slot267_3dc20;
	friend class PanelMessageFunc_Slot267_3dc20;
	class PanelMessageFunc_Slot267_3dc20
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot267_3dc20() { PanelMessageFunc_Slot267_3dc20::InitVar(); }
	};
	PanelMessageFunc_Slot267_3dc20 m_Slot267_3dc20_register;
	class PanelMessageFunc_Slot268_3dc50;
	friend class PanelMessageFunc_Slot268_3dc50;
	class PanelMessageFunc_Slot268_3dc50
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot268_3dc50() { PanelMessageFunc_Slot268_3dc50::InitVar(); }
	};
	PanelMessageFunc_Slot268_3dc50 m_Slot268_3dc50_register;
	class PanelMessageFunc_Slot269_3dc60;
	friend class PanelMessageFunc_Slot269_3dc60;
	class PanelMessageFunc_Slot269_3dc60
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot269_3dc60() { PanelMessageFunc_Slot269_3dc60::InitVar(); }
	};
	PanelMessageFunc_Slot269_3dc60 m_Slot269_3dc60_register;
	class PanelMessageFunc_Slot270_3dc90;
	friend class PanelMessageFunc_Slot270_3dc90;
	class PanelMessageFunc_Slot270_3dc90
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot270_3dc90() { PanelMessageFunc_Slot270_3dc90::InitVar(); }
	};
	PanelMessageFunc_Slot270_3dc90 m_Slot270_3dc90_register;
	class PanelMessageFunc_Slot271_3dcc0;
	friend class PanelMessageFunc_Slot271_3dcc0;
	class PanelMessageFunc_Slot271_3dcc0
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot271_3dcc0() { PanelMessageFunc_Slot271_3dcc0::InitVar(); }
	};
	PanelMessageFunc_Slot271_3dcc0 m_Slot271_3dcc0_register;
	class PanelMessageFunc_Slot272_3dcf0;
	friend class PanelMessageFunc_Slot272_3dcf0;
	class PanelMessageFunc_Slot272_3dcf0
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot272_3dcf0() { PanelMessageFunc_Slot272_3dcf0::InitVar(); }
	};
	PanelMessageFunc_Slot272_3dcf0 m_Slot272_3dcf0_register;
	class PanelMessageFunc_Slot273_3dd20;
	friend class PanelMessageFunc_Slot273_3dd20;
	class PanelMessageFunc_Slot273_3dd20
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot273_3dd20() { PanelMessageFunc_Slot273_3dd20::InitVar(); }
	};
	PanelMessageFunc_Slot273_3dd20 m_Slot273_3dd20_register;
	class PanelMessageFunc_Slot274_3dd50;
	friend class PanelMessageFunc_Slot274_3dd50;
	class PanelMessageFunc_Slot274_3dd50
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot274_3dd50() { PanelMessageFunc_Slot274_3dd50::InitVar(); }
	};
	PanelMessageFunc_Slot274_3dd50 m_Slot274_3dd50_register;
	class PanelMessageFunc_Slot275_3e680;
	friend class PanelMessageFunc_Slot275_3e680;
	class PanelMessageFunc_Slot275_3e680
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot275_3e680() { PanelMessageFunc_Slot275_3e680::InitVar(); }
	};
	PanelMessageFunc_Slot275_3e680 m_Slot275_3e680_register;
	class PanelMessageFunc_Slot276_3dd90;
	friend class PanelMessageFunc_Slot276_3dd90;
	class PanelMessageFunc_Slot276_3dd90
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot276_3dd90() { PanelMessageFunc_Slot276_3dd90::InitVar(); }
	};
	PanelMessageFunc_Slot276_3dd90 m_Slot276_3dd90_register;
	class PanelMessageFunc_Slot277_3ddb0;
	friend class PanelMessageFunc_Slot277_3ddb0;
	class PanelMessageFunc_Slot277_3ddb0
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot277_3ddb0() { PanelMessageFunc_Slot277_3ddb0::InitVar(); }
	};
	PanelMessageFunc_Slot277_3ddb0 m_Slot277_3ddb0_register;
	class PanelMessageFunc_Slot278_3dde0;
	friend class PanelMessageFunc_Slot278_3dde0;
	class PanelMessageFunc_Slot278_3dde0
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot278_3dde0() { PanelMessageFunc_Slot278_3dde0::InitVar(); }
	};
	PanelMessageFunc_Slot278_3dde0 m_Slot278_3dde0_register;
	class PanelMessageFunc_Slot279_3eaa0;
	friend class PanelMessageFunc_Slot279_3eaa0;
	class PanelMessageFunc_Slot279_3eaa0
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot279_3eaa0() { PanelMessageFunc_Slot279_3eaa0::InitVar(); }
	};
	PanelMessageFunc_Slot279_3eaa0 m_Slot279_3eaa0_register;
	class PanelMessageFunc_Slot280_3eac0;
	friend class PanelMessageFunc_Slot280_3eac0;
	class PanelMessageFunc_Slot280_3eac0
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot280_3eac0() { PanelMessageFunc_Slot280_3eac0::InitVar(); }
	};
	PanelMessageFunc_Slot280_3eac0 m_Slot280_3eac0_register;
	class PanelMessageFunc_Slot281_3da20;
	friend class PanelMessageFunc_Slot281_3da20;
	class PanelMessageFunc_Slot281_3da20
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot281_3da20() { PanelMessageFunc_Slot281_3da20::InitVar(); }
	};
	PanelMessageFunc_Slot281_3da20 m_Slot281_3da20_register;
	class PanelMessageFunc_Slot282_3db80;
	friend class PanelMessageFunc_Slot282_3db80;
	class PanelMessageFunc_Slot282_3db80
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot282_3db80() { PanelMessageFunc_Slot282_3db80::InitVar(); }
	};
	PanelMessageFunc_Slot282_3db80 m_Slot282_3db80_register;
	class PanelMessageFunc_Slot283_3e5f0;
	friend class PanelMessageFunc_Slot283_3e5f0;
	class PanelMessageFunc_Slot283_3e5f0
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot283_3e5f0() { PanelMessageFunc_Slot283_3e5f0::InitVar(); }
	};
	PanelMessageFunc_Slot283_3e5f0 m_Slot283_3e5f0_register;
	class PanelMessageFunc_Slot284_3da10;
	friend class PanelMessageFunc_Slot284_3da10;
	class PanelMessageFunc_Slot284_3da10
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot284_3da10() { PanelMessageFunc_Slot284_3da10::InitVar(); }
	};
	PanelMessageFunc_Slot284_3da10 m_Slot284_3da10_register;
	class PanelMessageFunc_Slot285_3da10;
	friend class PanelMessageFunc_Slot285_3da10;
	class PanelMessageFunc_Slot285_3da10
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot285_3da10() { PanelMessageFunc_Slot285_3da10::InitVar(); }
	};
	PanelMessageFunc_Slot285_3da10 m_Slot285_3da10_register;
	class PanelMessageFunc_Slot286_3d9c0;
	friend class PanelMessageFunc_Slot286_3d9c0;
	class PanelMessageFunc_Slot286_3d9c0
	{
	public:
		static void InitVar();	// out of line in stock
		PanelMessageFunc_Slot286_3d9c0() { PanelMessageFunc_Slot286_3d9c0::InitVar(); }
	};
	PanelMessageFunc_Slot286_3d9c0 m_Slot286_3d9c0_register;
	_KBMapFuncCommonFunc( cc_exitviewportmode, KEY_ESCAPE, 0, Slot279, "", NULL, false );
	KEYBINDING_ADDBINDING( cc_exitviewportmode, KEY_BACKSPACE, 0 );
	KEYBINDING_ADDBINDING_MULTIPLE( cc_exitviewportmode, KEY_SPACE, 0, cc_exitviewportmode_space );
	char m_pad453[ 0x470 - 0x453 - 26 ];
	CDmeHandle< CDmeComicPanel > m_hPanel;	// +0x470
	char m_pad47c[ 0x484 - 0x470 - sizeof( CDmeHandle< CDmeComicPanel > ) ];
	bool m_bUnk484;	// +0x484
	char m_pad485[ 0x488 - 0x485 ];
	vgui::PHandle m_hContextMenu;	// +0x488
};
// DECOMP: endsoft

#endif // COMICVIEW_COMICVIEWPORTAREA_H
