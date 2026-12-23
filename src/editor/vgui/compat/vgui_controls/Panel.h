//===== Copyright 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#ifndef PANEL_H
#define PANEL_H

#ifdef _WIN32
#pragma once
#endif

#include "tier1/utlflags.h"
#include "vgui/vgui.h"
#include "vgui/dar.h"
#include "vgui_controls/messagemap.h"
#if defined( VGUI_USEKEYBINDINGMAPS )
#include "vgui_controls/keybindingmap.h"
#endif
#include "vgui/iclientpanel.h"
#include "vgui/ischeme.h"
#include "vgui_controls/controls.h"
#include "vgui_controls/phandle.h"
#include "vgui_controls/panelanimationvar.h"
#include "color.h"
#include "tier1/keyvalues.h"
#include "vstdlib/ikeyvaluessystem.h"
#include "tier1/utlsymbol.h"
#include "vgui_controls/buildgroup.h"
#include "dmxloader/dmxelement.h"

// undefine windows function macros that overlap 
#ifdef PostMessage
#undef PostMessage
#endif

#ifdef SetCursor
#undef SetCursor
#endif

//-----------------------------------------------------------------------------
// Forward declarations
//-----------------------------------------------------------------------------
class CUtlBuffer;
struct DmxElementUnpackStructure_t;

namespace vgui
{

#define VGUI_USEDRAGDROP 1

#if defined( VGUI_USEKEYBINDINGMAPS )
struct PanelKeyBindingMap;
#endif
//-----------------------------------------------------------------------------
// Purpose: Helper functions to construct vgui panels
//
//  SETUP_PANEL - will make a panel ready for use right now (i.e setup its colors, borders, fonts, etc)
//
template< class T >
inline T *SETUP_PANEL(T *panel)
{
	panel->MakeReadyForUse();
	return panel;
}

//
// CREATE_PANEL - creates a panel that is ready to use right now
//
//   example of use = to set the FG Color of a panel inside of a constructor (i.e before ApplySchemeSettings() has been run on the child)
//
#define CREATE_PANEL(type, parent, name) (SETUP_PANEL(new type(parent, name)))

//-----------------------------------------------------------------------------
// Purpose: Drag/drop support context info (could defined within Panel...)
//-----------------------------------------------------------------------------
#if defined( VGUI_USEDRAGDROP )
struct DragDrop_t;
class Menu;
#endif



class Panel;

struct SizerAddArgs_t
{
	SizerAddArgs_t()
	{
		m_flExpandFactor = 0.0f;
		m_nPadding = 5;
		m_bMinorExpand = true;
		m_nMinX = -1;
		m_nMinY = -1;
		m_bIgnoreMemberMin = false;
	}

	SizerAddArgs_t& Expand( float flExpandFactor ) { m_flExpandFactor = flExpandFactor; return *this; }
	SizerAddArgs_t& Padding( int nPadding ) { m_nPadding = nPadding; return *this; }
	SizerAddArgs_t& MinorExpand( bool bMinorExpand ) { m_bMinorExpand = bMinorExpand; return *this; }
	SizerAddArgs_t& MinSize( int nMinX, int nMinY ) { m_nMinX = nMinX; m_nMinY = nMinY; return *this; }
	SizerAddArgs_t& MinX( int nMinX ) { m_nMinX = nMinX; return *this; }
	SizerAddArgs_t& MinY( int nMinY ) { m_nMinY = nMinY; return *this; }

	// IgnoreMemberMin --> MinX and MinY (when set) are the only criteria for minimum size; member-requested min size is ignored
	SizerAddArgs_t& IgnoreMemberMin( bool bIgnoreMemberMin = true ) { m_bIgnoreMemberMin = bIgnoreMemberMin; return *this; }

	SizerAddArgs_t& FixedSize( int nX, int nY )
	{
		IgnoreMemberMin( true );
		MinSize( nX, nY );
		Expand( 0.f );
		MinorExpand( false );
		return *this;
	}

	float m_flExpandFactor;
	int m_nPadding;
	bool m_bMinorExpand;
	int m_nMinX;
	int m_nMinY;
	bool m_bIgnoreMemberMin;
};


enum SizerLayoutDirection_t
{
	ESLD_HORIZONTAL, // major axis = X
	ESLD_VERTICAL	 // major axis = Y
};

enum SizerElementType_t
{
	ESET_SIZER,
	ESET_PANEL,
	ESET_SPACER,
};

class CSizerBase
{
public:
	CSizerBase( );
	virtual ~CSizerBase( );

	int GetElementCount() { return m_Members.Count(); }
	SizerElementType_t GetElementType( int i );
	Panel *GetPanel( int i );

	void SetElementArgs( int nIndex, const SizerAddArgs_t& args ) { m_Members[nIndex].Fill( args ); }

	// The containing panel's layout should be invalidated if members are added to this sizer.

	// Inserts a panel/sizer/spacer at the specified index and shifts remaining elements down
	void InsertPanel( int nIndex, Panel *pPanel, const SizerAddArgs_t& args );
	void InsertSizer( int nIndex, CSizerBase *pSizer, const SizerAddArgs_t& args );
	void InsertSpacer( int nIndex, const SizerAddArgs_t& args );

	void AddPanel( Panel *pPanel, const SizerAddArgs_t& args ) { InsertPanel( GetElementCount(), pPanel, args ); }
	void AddSizer( CSizerBase *pSizer, const SizerAddArgs_t& args ) { InsertSizer( GetElementCount(), pSizer, args ); }
	void AddSpacer( const SizerAddArgs_t& args ) { InsertSpacer( GetElementCount(), args ); }

	void RemoveElement( int i, bool bDelete );
	void RemoveAllMembers( bool bDelete );

	void GetMinSize( int &OutX, int &OutY );

	// Called by Panel on PerformLayout() so that sizer client size computations are up-to-date
	void RecursiveInvalidateCachedSize();

	virtual void DoLayout( int BaseX, int BaseY, int SizeX, int SizeY ) = 0;
	virtual void CalculateSize() = 0;
	
protected:
	class CSizerMember
	{
		friend class CSizerBase; // allow CSizerBase to populate the private members directly

	public:
		SizerElementType_t GetElementType() const;
		Panel *GetPanel() const;

		void GetMemberMinSize( int &OutX, int &OutY );
		void RecursiveInvalidateCachedSize();
		void Place( int BaseX, int BaseY, int SizeX, int SizeY );

		float GetExpandFactor() { return m_flExpandFactor; }
		bool GetMinorExpand() { return m_bMinorExpand; }

		void DiscardOwnedSizer();

		bool IsVisible();

		void Fill( const SizerAddArgs_t& args );

	private:
		void RecursiveRemove( bool bDelete );

		Panel *m_pPanel;
		CSizerBase *m_pSizer;
		
		int m_nPadding; // if m_pPanel and m_pSizer are both NULL, this is the spacer min size
		float m_flExpandFactor;
		bool m_bMinorExpand;
		bool m_bIgnoreMemberMin;
		int m_nMinX;
		int m_nMinY;
	};

	CUtlVector<CSizerMember> m_Members;
	int m_nMinXSize;
	int m_nMinYSize;
};

inline int SizerMajorAxis( SizerLayoutDirection_t Dir, int X, int Y ) { return (Dir == ESLD_HORIZONTAL) ? X : Y; }
inline int SizerMinorAxis( SizerLayoutDirection_t Dir, int X, int Y ) {	return (Dir == ESLD_VERTICAL) ? X : Y; }
inline int SizerXAxis( SizerLayoutDirection_t Dir, int MajorAxis, int MinorAxis ) { return (Dir == ESLD_HORIZONTAL) ? MajorAxis : MinorAxis; }
inline int SizerYAxis( SizerLayoutDirection_t Dir, int MajorAxis, int MinorAxis ) { return (Dir == ESLD_VERTICAL) ? MajorAxis : MinorAxis; }

class CBoxSizer: public CSizerBase
{
public:
	CBoxSizer( SizerLayoutDirection_t LayoutDirection );

	virtual void CalculateSize();
	virtual void DoLayout( int BaseX, int BaseY, int SizeX, int SizeY );

protected:
	SizerLayoutDirection_t m_LayoutDirection;
};


//-----------------------------------------------------------------------------
// Purpose: Macro to handle Colors that can be overridden in .res files
//-----------------------------------------------------------------------------
struct OverridableColorEntry
{
	char const *name() { return m_pszScriptName; }

	char const	*m_pszScriptName;
	Color		*m_pColor;
	Color		m_colFromScript;
	UtlSymId_t	m_sColorNameFromScript;
	bool		m_bOverridden;
};

#define REGISTER_COLOR_AS_OVERRIDABLE( name, scriptname )			\
	AddToOverridableColors( &name, scriptname );


//-----------------------------------------------------------------------------
// Macros for unpacking vgui panels
//-----------------------------------------------------------------------------
#define DECLARE_VGUI_UNPACK()	\
	DECLARE_DMXELEMENT_UNPACK()	\
	private: \
		static DmxElementUnpackStructure_t *s_pUnpackParams; \
	public:	 \
		virtual const DmxElementUnpackStructure_t* GetUnpackStructure() const { return s_pUnpackParams; }

#define DECLARE_VGUI_UNPACK_NAMESPACE( _namespace ) \
	template <typename T> friend DmxElementUnpackStructure_t *DmxElementUnpackInit##_namespace(T *); \
	private: \
		static DmxElementUnpackStructure_t *s_pUnpackParams; \
	public:	 \
		virtual const DmxElementUnpackStructure_t* GetUnpackStructure() const { return s_pUnpackParams; }

#define BEGIN_VGUI_UNPACK( _structName ) BEGIN_DMXELEMENT_UNPACK( _structName )
#define END_VGUI_UNPACK( _structName ) \
	END_DMXELEMENT_UNPACK( _structName, s_pUnpackParams ) \
 	DmxElementUnpackStructure_t *_structName::s_pUnpackParams = _structName##_UnpackInit::s_pUnpack; 

#define BEGIN_VGUI_UNPACK_NAMESPACE( _nameSpace, _structName ) BEGIN_DMXELEMENT_UNPACK_NAMESPACE( _nameSpace, _structName )
#define END_VGUI_UNPACK_NAMESPACE( _nameSpace, _structName ) \
	END_DMXELEMENT_UNPACK_NAMESPACE( _nameSpace, _structName, s_pUnpackParams ) \
 	DmxElementUnpackStructure_t *_structName::s_pUnpackParams = _namespace##_structName##_UnpackInit::s_pUnpack; 


//-----------------------------------------------------------------------------
// Purpose: For hudanimations.txt scripting of vars
//-----------------------------------------------------------------------------
class IPanelAnimationPropertyConverter
{
public:
	virtual void GetData( Panel *panel, KeyValues *kv, PanelAnimationMapEntry *entry ) = 0;
	virtual void SetData( Panel *panel, KeyValues *kv, PanelAnimationMapEntry *entry ) = 0;
	virtual void InitFromDefault( Panel *panel, PanelAnimationMapEntry *entry ) = 0;
};

#if defined( VGUI_USEKEYBINDINGMAPS )
enum KeyBindingContextHandle_t
{
	INVALID_KEYBINDINGCONTEXT_HANDLE = 0xffffffff,
};
#endif

//=============================================================================
// HPE_BEGIN:
// [tj] bitwise defines for rounded corners
//=============================================================================
#define PANEL_ROUND_CORNER_TOP_LEFT		(1 << 0)
#define PANEL_ROUND_CORNER_TOP_RIGHT	(1 << 1)
#define PANEL_ROUND_CORNER_BOTTOM_LEFT	(1 << 2)
#define PANEL_ROUND_CORNER_BOTTOM_RIGHT (1 << 3)
#define PANEL_ROUND_CORNER_ALL			PANEL_ROUND_CORNER_TOP_LEFT | PANEL_ROUND_CORNER_TOP_RIGHT | PANEL_ROUND_CORNER_BOTTOM_LEFT | PANEL_ROUND_CORNER_BOTTOM_RIGHT
//=============================================================================
// HPE_END
//=============================================================================//-----------------------------------------------------------------------------
// Purpose: Base interface to all vgui windows
//			All vgui controls that receive message and/or have a physical presence
//			on screen are be derived from Panel.
//			This is designed as an easy-access to the vgui-functionality; for more
//			low-level access to vgui functions use the IPanel/IClientPanel interfaces directly
//
//			We need Panel to use virtual inheritance so that
//			pointers to its members are max size.
//			This is due to a limitation in C++ with ahead
//			declarations of points to members as used in MessageMap.
//
//-----------------------------------------------------------------------------
// SFM: Panel keeps the hl2_src-era virtual base (stock evidence: Panel ctor 0x109a8380 takes the most-derived flag and
// stores vbtable 0x10defd58 at +4; all Panel members sit 4 bytes later than in the csgo donor)
class IForceVirtualInheritancePanel
{
	// We need Panel to use virtual inheritance so that
	// pointers to its members are max size.
};

// SFM: 8-byte member type at Panel+0x18; constructed (both dwords zeroed) between the "LayoutFileChanged" and "CursorMoved"
// registrations in ctor 0x109a8380; returned by value from ISchemeManager slot 25 in Panel slot 198 0x109a4230. Real type unknown.
// SFM: trivially-constructible stand-in for CUtlSymbol m_sBorderName (see the member for evidence)
struct SFM_BorderNameShim_t
{
	UtlSymId_t m_Id;
	SFM_BorderNameShim_t &operator=( const char *pString ) { m_Id = CUtlSymbol( pString ); return *this; }
	SFM_BorderNameShim_t &operator=( UtlSymId_t id ) { m_Id = id; return *this; }
	bool IsValid() const { return m_Id != UTL_INVAL_SYMBOL; }
	const char *String() const { return CUtlSymbol( m_Id ).String(); }
};

// SFM: style object returned by Panel slot 198 0x109a4230 (from ISchemeManager slot 26) and cached at Panel+0x130. Slot 0 paints
// a rect (Panel slot 138 0x109948b0 calls it with 0, 0, wide, tall), slot 11 returns a bool that makes PaintBackground
// skip the stock background (stock 0x10998e30). Real name and the other slots unknown.
class SFM_IPanelStyle
{
public:
	virtual void Paint( int x, int y, int wide, int tall ) = 0;
	virtual void PaintSFMUnknown1( int x, int y, int wide, int tall ) = 0; // SFM: drawn by Panel slot 139 (stock 0x10994970)
	virtual void GetInset( int &left, int &top, int &right, int &bottom ) = 0; // SFM: used by GetPaintSize (stock 0x10995ed0)
	virtual void SFM_Unknown3() = 0;
	virtual void SFM_Unknown4() = 0;
	virtual void SFM_Unknown5() = 0;
	virtual Color GetColor( int nState ) = 0; // SFM: text color per state (0 normal, 2 disabled shadow, 3 associated; stock Label::Paint 0x109ca950)
	virtual IImage *SFM_Unknown7() = 0; // SFM: image that Label slot 211 puts at image index 0 (stock 0x109c9d10); name unknown
	virtual int GetAlpha() = 0; // SFM: Panel::ApplySchemeSettings copies it into m_flAlpha (stock 0x109a4540); name guessed
	virtual const char *GetFontName() = 0; // SFM: font for Label::ApplySchemeSettings 0x109caf40; name guessed
	virtual void GetTextPadding( int &left, int &top, int &right, int &bottom ) = 0; // SFM: Label::SetTextInset 0x109c9450; name guessed
	virtual bool OverridesBackground() = 0;
};

struct SFM_PanelUnknown8_t
{
	SFM_PanelUnknown8_t() : m_nLow( 0 ), m_nHigh( 0 ) {}
	unsigned int m_nLow;
	unsigned int m_nHigh;
};

class Panel : public IClientPanel, protected virtual IForceVirtualInheritancePanel
{
	DECLARE_CLASS_SIMPLE_NOBASE( Panel );
	DECLARE_DMXELEMENT_UNPACK_NAMESPACE(vgui);

public:
	// SFM: IClientPanel overrides for the SFM-era extra IClientPanel slots (stock evidence: Panel vtable 0x10de14c4 slots 7, 8, 23, 27)
	virtual void SFM_Unknown_ClientSlot7(int &a, int &b, int &c, int &d);
	virtual void SFM_Unknown_ClientSlot8(int &a, int &b, int &c, int &d);
	virtual int SFM_Unknown_ClientSlot23();
	virtual bool HandleMouseCode( MouseCode code ) { return true; }
	// SFM: first new Panel virtual, ahead of the message/anim/keybinding map getters; zeroes the 8-byte member at +0x18
	// and takes two dword args (stock evidence: Panel vtable 0x10de14c4 slot 32 = 0x109946d0). Real name unknown.
	virtual void SFM_Unknown_PanelSlot32(int a, int b);
	// SFM: sets the style name (a KeyValues symbol kept at +0x134, written out as "style" by GetSettings) and resets the cached
	// style state of the whole subtree (stock 0x10999d80, used by ScrollBar's ctor 0x109c89b0 with "ScrollBarButton.Up" etc.).
	// Name guessed.
	void SetStyle( const char *pStyleName );
	// SFM: clears the 8-byte member at +0x18 on this panel and recursively on every child (stock 0x10996800). Name guessed.
	void SFM_Unknown_ResetStyleCacheRecursive();

	// For property mapping
	static void InitPropertyConverters( void );
	static void AddPropertyConverter( char const *typeName, IPanelAnimationPropertyConverter *converter );

	//-----------------------------------------------------------------------------
	// CONSTRUCTORS
	// these functions deal with the creation of the Panel
	// the Panel automatically gets a handle to a vgui-internal panel, the ipanel(), upon construction
	// vgui interfaces deal only with ipanel(), not Panel directly
	Panel();
	Panel(Panel *parent);
	Panel(Panel *parent, const char *panelName);
	Panel(Panel *parent, const char *panelName, HScheme scheme);

	virtual ~Panel();

	// returns pointer to Panel's vgui VPanel interface handle
	virtual VPANEL GetVPanel() { return _vpanel; }
	HPanel ToHandle() const;


	//-----------------------------------------------------------------------------
	// PANEL METHODS
	// these functions all manipulate panels
	// they cannot be derived from
	void SetName(const char *panelName);  // sets the name of the panel - used as an identifier
	const char *GetName();		// returns the name of this panel... never NULL
	const char *GetClassName(); // returns the class name of the panel (eg. Panel, Label, Button, etc.)

	void MakeReadyForUse(); // fully construct this panel so its ready for use right now (i.e fonts loaded, colors set, default label text set, ...)

	// panel position & size
	// all units are in pixels
	void SetPos(int x,int y);		// sets position of panel, in local space (ie. relative to parent's position)
	void GetPos(int &x,int &y);		// gets local position of panel
	void SetSize(int wide,int tall);	// sets size of panel
	void GetSize(int &wide, int &tall);	// gets size of panel
	void SetBounds(int x, int y, int wide, int tall);		// combination of SetPos/SetSize
	void GetBounds(int &x, int &y, int &wide, int &tall);	// combination of GetPos/GetSize
	int  GetWide();	// returns width of panel
	void SetWide(int wide);	// sets width of panel
	int  GetTall();	// returns height of panel
	void SetTall(int tall);	// sets height of panel
	void SetMinimumSize(int wide,int tall);		// sets the minimum size the panel can go
	void GetMinimumSize(int& wide,int& tall);	// gets the minimum size
	bool IsBuildModeEditable();	  // editable in the buildModeDialog?
	void SetBuildModeEditable(bool state);  // set buildModeDialog editable
	bool IsBuildModeDeletable();  // deletable in the buildModeDialog?
	void SetBuildModeDeletable(bool state);	// set buildModeDialog deletable
	bool IsBuildModeActive();	// true if we're currently in edit mode
	void SetZPos(int z);	// sets Z ordering - lower numbers are always behind higher z's
	int  GetZPos( void );
	void SetAlpha(int alpha);	// sets alpha modifier for panel and all child panels [0..255]
	int GetAlpha();	// returns the current alpha

	// panel visibility
	// invisible panels and their children do not drawn, updated, or receive input messages
	virtual void SetVisible(bool state);
	virtual bool IsVisible();
	virtual bool IsFullyVisible();		// checks parent panels are IsVisible too

	// painting
	virtual VPANEL IsWithinTraverse(int x, int y, bool traversePopups);	// recursive; returns a pointer to the panel at those coordinates
	MESSAGE_FUNC( Repaint, "Repaint" );							// marks the panel as needing to be repainted
	virtual void PostMessage(VPANEL target, KeyValues *message, float delaySeconds = 0.0f);

	bool IsWithin(int x, int y); //in screen space
	void LocalToScreen(int &x, int &y);
	void ScreenToLocal(int &x, int &y);
	void ParentLocalToScreen(int &x, int &y);
	void MakePopup(bool showTaskbarIcon = true,bool disabled = false);		// turns the panel into a popup window (ie. can draw outside of it's parents space)
	virtual void OnMove();

	// panel hierarchy
	virtual Panel *GetParent();
	virtual VPANEL GetVParent();
	virtual void SetParent(Panel *newParent);
	virtual void SetParent(VPANEL newParent);
	virtual bool HasParent(VPANEL potentialParent);
	
	int GetChildCount();
	Panel *GetChild(int index);
	int FindChildIndexByName( const char *childName );
	Panel *FindChildByName(const char *childName, bool recurseDown = false);
	Panel *FindSiblingByName(const char *siblingName);
	void CallParentFunction(KeyValues *message);

	virtual bool LookupElementBounds( const char *elementName, int &x, int &y, int &wide, int &tall ) { return false; }

	virtual void SetAutoDelete(bool state);		// if set to true, panel automatically frees itself when parent is deleted
	virtual bool IsAutoDeleteSet();
	virtual void DeletePanel();				// simply does a  { delete this; }

	// messaging
	virtual void AddActionSignalTarget(Panel *messageTarget);
	virtual void AddActionSignalTarget(VPANEL messageTarget);
	virtual void RemoveActionSignalTarget(Panel *oldTarget);
	virtual void PostActionSignal(KeyValues *message);			// sends a message to the current actionSignalTarget(s)
	virtual bool RequestInfoFromChild(const char *childName, KeyValues *outputData);
	virtual void PostMessageToChild(const char *childName, KeyValues *messsage);
	virtual void PostMessage(Panel *target, KeyValues *message, float delaySeconds = 0.0f);
	virtual bool RequestInfo(KeyValues *outputData);				// returns true if output is successfully written.  You should always chain back to the base class if info request is not handled
	virtual bool SetInfo(KeyValues *inputData);						// sets a specified value in the control - inverse of the above
	virtual void SetSilentMode( bool bSilent );						//change the panel's silent mode; if silent, the panel will not post any action signals

	// install a mouse handler
	virtual void InstallMouseHandler( Panel *pHandler );	// mouse events will be send to handler panel instead of this panel

	// drawing state
	virtual void   SetEnabled(bool state);
	virtual bool   IsEnabled();
	virtual bool   IsPopup();	// has a parent, but is in it's own space
	virtual void   GetClipRect(int &x0, int &y0, int &x1, int &y1);
	virtual void   MoveToFront();

	// pin positions for auto-layout
	enum PinCorner_e 
	{
		PIN_TOPLEFT = 0,
		PIN_TOPRIGHT,
		PIN_BOTTOMLEFT,
		PIN_BOTTOMRIGHT,
		PIN_NO,

		// For sibling pinning
		PIN_CENTER_TOP,
		PIN_CENTER_RIGHT,
		PIN_CENTER_BOTTOM,
		PIN_CENTER_LEFT,
	};

	// specifies the auto-resize directions for the panel
	enum AutoResize_e
	{
		AUTORESIZE_NO = 0,
		AUTORESIZE_RIGHT,
		AUTORESIZE_DOWN,
		AUTORESIZE_DOWNANDRIGHT,
	};

	// Sets the pin corner for non-resizing panels
	void SetPinCorner( PinCorner_e pinCorner, int nOffsetX, int nOffsetY );

	// Sets the pin corner + resize mode for resizing panels
	void SetAutoResize( PinCorner_e pinCorner, AutoResize_e resizeDir, int nPinOffsetX, int nPinOffsetY, int nUnpinnedCornerOffsetX, int nUnpinnedCornerOffsetY );

	AutoResize_e GetAutoResize();
	PinCorner_e GetPinCorner();

	// Gets the relative offset of the control from the pinned + non-pinned corner (for resizing)
	void GetPinOffset( int &dx, int &dy );
	void GetResizeOffset( int &dx, int &dy );

	void PinToSibling( const char *pszSibling, PinCorner_e pinOurCorner, PinCorner_e pinSibling );
	void UpdateSiblingPin( void );
	// SFM: re-resolves the sibling pins of every direct child (stock 0x10999cf0, called from BuildGroup). Name guessed.
	void SFM_Unknown_UpdateChildSiblingPins();
	// SFM: sets the group name symbol at +0x13c (stock 0x10996be0, called from ApplySettings). Name guessed.
	void SFM_Unknown_SetGroup( const char *pGroupName );
	// SFM: feeds every subkey to the slot-96 hook (stock 0x109967c0, called from BuildGroup). Name guessed.
	void SFM_Unknown_ApplySubKeys( KeyValues *pResourceData );
	void SFM_ApplyPanelPositionSettings( KeyValues *pResourceData );
	// SFM: enables the four short limits at +0x142 (stock 0x10995a00). Name guessed.
	void SFM_Unknown_SetLimits( int a, int b, int c, int d );

	// colors
	virtual void SetBgColor(Color color);
	virtual void SetFgColor(Color color);
	virtual Color GetBgColor();
	virtual Color GetFgColor();
	// SFM: style color for a state, falling back to the foreground color (inlined in stock Label::Paint 0x109ca950). Name guessed.
	FORCEINLINE Color GetStyleColor( int nState ) { SFM_IPanelStyle *pStyle = SFM_Unknown_PanelSlot198(); if ( pStyle ) return pStyle->GetColor( nState ); return GetFgColor(); }

	virtual void SetCursor(HCursor cursor);
	virtual HCursor GetCursor();
	virtual void RequestFocus(int direction = 0);
	virtual bool HasFocus();
	virtual void InvalidateLayout(bool layoutNow = false, bool reloadScheme = false);
	virtual bool RequestFocusPrev(VPANEL panel = NULL);
	virtual bool RequestFocusNext(VPANEL panel = NULL);
	// tab positioning
	virtual void   SetTabPosition(int position);
	virtual int    GetTabPosition();
	// border
	virtual void SetBorder(IBorder *border);
	virtual IBorder *GetBorder();
	virtual void SetPaintBorderEnabled(bool state);
	// SFM: bool setter for a new panel flag 0x10000 (stock evidence: Panel vtable 0x10de14c4 slot 76 = 0x10999850). Real name unknown.
	virtual void SFM_Unknown_SetFlag10000(bool state);
	virtual void SetPaintBackgroundEnabled(bool state);
	virtual void SetPaintEnabled(bool state);
	virtual void SetPostChildPaintEnabled(bool state);
	virtual void SetPaintBackgroundType(int type);  // 0 for normal(opaque), 1 for single texture from Texture1, and 2 for rounded box w/ four corner textures
	virtual void GetInset(int &left, int &top, int &right, int &bottom);
	virtual void GetPaintSize(int &wide, int &tall);
	virtual void SetBuildGroup(BuildGroup *buildGroup);
	virtual bool IsBuildGroupEnabled();
	virtual bool IsCursorNone();
	virtual bool IsCursorOver();		// returns true if the cursor is currently over the panel
	virtual void MarkForDeletion();		// object will free it's memory next tick
	virtual bool IsLayoutInvalid();		// does this object require a perform layout?
	virtual Panel *HasHotkey(wchar_t key);			// returns the panel that has this hotkey
	virtual bool IsOpaque();
	bool IsRightAligned();		// returns true if the settings are aligned to the right of the screen
	bool IsBottomAligned();		// returns true if the settings are aligned to the bottom of the screen
	bool IsPercentage();		// returns true if the settings are a percentage of screen size

	// scheme access functions
	virtual HScheme GetScheme();
	virtual void SetScheme(const char *tag);
	virtual void SetScheme(HScheme scheme);
	virtual Color GetSchemeColor(const char *keyName,IScheme *pScheme);
	virtual Color GetSchemeColor(const char *keyName, Color defaultColor,IScheme *pScheme);

	// called when scheme settings need to be applied; called the first time before the panel is painted
	virtual void ApplySchemeSettings(IScheme *pScheme);

	// interface to build settings
	// takes a group of settings and applies them to the control
	virtual void ApplySettings(KeyValues *inResourceData);
	// SFM: per-subkey hook; stock ApplySettings ends with for(kv=GetFirstSubKey..) this->slot96(kv)
	// (stock evidence: Panel vtable 0x10de14c4 slot 96 = 0x1099ca60, called from slot 95 = 0x109a8b90 at 0x109a8da2). Real name unknown.
	virtual bool SFM_Unknown_ApplySettingsSubKey(KeyValues *pSubKey);
	virtual void OnUnserialized( CDmxElement *pElement );

	// records the settings into the resource data
	virtual void GetSettings(KeyValues *outResourceData);

	// gets a description of the resource for use in the UI
	// format: <type><whitespace | punctuation><keyname><whitespace| punctuation><type><whitespace | punctuation><keyname>...
	// unknown types as just displayed as strings in the UI (for future UI expansion)
	virtual const char *GetDescription();

	// returns the name of the module that this instance of panel was compiled into
	virtual const char *GetModuleName();

	// user configuration settings
	// this is used for any control details the user wants saved between sessions
	// eg. dialog positions, last directory opened, list column width
	virtual void ApplyUserConfigSettings(KeyValues *userConfig);

	// returns user config settings for this control
	virtual void GetUserConfigSettings(KeyValues *userConfig);

	// optimization, return true if this control has any user config settings
	virtual bool HasUserConfigSettings();

	// message handlers
	// override to get access to the message
	// override to get access to the message
	virtual void OnMessage(const KeyValues *params, VPANEL fromPanel);	// called when panel receives message; must chain back
	MESSAGE_FUNC_CHARPTR( OnCommand, "Command", command );	// called when a panel receives a command
	MESSAGE_FUNC( OnMouseCaptureLost, "MouseCaptureLost" );	// called after the panel loses mouse capture
	MESSAGE_FUNC( OnSetFocus, "SetFocus" );			// called after the panel receives the keyboard focus
	MESSAGE_FUNC( OnKillFocus, "KillFocus" );		// called after the panel loses the keyboard focus
	MESSAGE_FUNC( OnDelete, "Delete" );				// called to delete the panel; Panel::OnDelete() does simply { delete this; }
	virtual void OnThink();							// called every frame before painting, but only if panel is visible
	virtual void OnChildAdded(VPANEL child);		// called when a child has been added to this panel
	virtual void OnSizeChanged(int newWide, int newTall);	// called after the size of a panel has been changed
	
	// called every frame if ivgui()->AddTickSignal() is called
	virtual void OnTick();

	// input messages
	MESSAGE_FUNC_INT_INT( OnCursorMoved, "OnCursorMoved", x, y );
	virtual void OnCursorEntered();
	virtual void OnCursorExited();
	// SFM: two empty no-arg virtuals after OnCursorExited (InternalCursorEntered 0x10994e10 calls +0x1b8, Exited calls +0x1bc)
	// (stock evidence: Panel vtable 0x10de14c4 slots 112/113 = 0x106d6c60 "ret"). Real names unknown.
	virtual void SFM_Unknown_PanelSlot112() {}
	virtual void SFM_Unknown_PanelSlot113() {}
	virtual void OnMousePressed(MouseCode code);
	virtual void OnMouseDoublePressed(MouseCode code);
	virtual void OnMouseReleased(MouseCode code);
	virtual void OnMouseWheeled(int delta);

	// Trip pressing (e.g., select all text in a TextEntry) requires this to be enabled
	virtual void SetTriplePressAllowed( bool state );
	virtual bool IsTriplePressAllowed() const;
	virtual void OnMouseTriplePressed( MouseCode code );

	static char const	*KeyCodeToString( KeyCode code );
	static wchar_t const *KeyCodeToDisplayString( KeyCode code );
	static wchar_t const *KeyCodeModifiersToDisplayString( KeyCode code, int modifiers ); // L"Ctrl+Alt+Shift+Backspace"

	static KeyCode		StringToKeyCode( char const *str );
#if defined( VGUI_USEKEYBINDINGMAPS )
	static KeyBindingContextHandle_t   CreateKeyBindingsContext( char const *filename, char const *pathID = 0 );
	virtual void		SetKeyBindingsContext( KeyBindingContextHandle_t handle );
	virtual KeyBindingContextHandle_t	GetKeyBindingsContext() const;
	virtual bool		IsValidKeyBindingsContext() const;

	static int			GetPanelsWithKeyBindingsCount( KeyBindingContextHandle_t handle );
	static Panel		*GetPanelWithKeyBindings( KeyBindingContextHandle_t handle, int index );

	static void			RevertKeyBindings( KeyBindingContextHandle_t handle );

	static void			ReloadKeyBindings( KeyBindingContextHandle_t handle );
	static void			SaveKeyBindings( KeyBindingContextHandle_t handle );
	static void			SaveKeyBindingsToFile( KeyBindingContextHandle_t handle, char const *filename, char const *pathID = 0 );
	static void			LoadKeyBindings( KeyBindingContextHandle_t handle );
	static void			LoadKeyBindingsForOnePanel( KeyBindingContextHandle_t handle, Panel *panelOfInterest );

	// OnKeyCodeTyped hooks into here for action
	virtual bool		IsKeyRebound( KeyCode code, int modifiers );
	// If a panel implements this and returns true, then the IsKeyRebound check will fail and OnKeyCodeTyped messages will pass through..
	//  sort of like setting the SetAllowKeyBindingChainToParent flag to false for specific keys
	virtual bool		IsKeyOverridden( KeyCode code, int modifiers );

	virtual void		AddKeyBinding( char const *bindingName, int keycode, int modifiers );

	KeyBindingMap_t		*LookupBinding( char const *bindingName );
	KeyBindingMap_t		*LookupBindingByKeyCode( KeyCode code, int modifiers );
	void				LookupBoundKeys( char const *bindingName, CUtlVector< BoundKey_t * >& list );
	BoundKey_t			*LookupDefaultKey( char const *bindingName );
	PanelKeyBindingMap	*LookupMapForBinding( char const *bindingName );

	// Returns the number of keybindings
	int				GetKeyMappingCount( );

	void			RevertKeyBindingsToDefault();
	void			RemoveAllKeyBindings();
	void			ReloadKeyBindings(); 
	virtual void	EditKeyBindings();

	// calls RevertKeyBindingsToDefault() and then LoadKeyBindingsForOnePanel( GetKeyBindingsContext(), this );
	void			SaveKeyBindingsToBuffer( int level, CUtlBuffer& buf );
	bool			ParseKeyBindings( KeyValues *kv );

	virtual char const *GetKeyBindingsFile() const;
	virtual char const *GetKeyBindingsFilePathID() const;

	// Set this to false to disallow IsKeyRebound chaining to GetParent() Panels...
	void			SetAllowKeyBindingChainToParent( bool state );
	bool			IsKeyBindingChainToParentAllowed() const;
#endif // VGUI_USEKEYBINDINGMAPS

	// base implementation forwards Key messages to the Panel's parent 
	// - override to 'swallow' the input
	virtual void OnKeyCodePressed(KeyCode code);
	virtual void OnKeyCodeTyped(KeyCode code);
	virtual void OnKeyTyped(wchar_t unichar);
	virtual void OnKeyCodeReleased(KeyCode code);
	virtual void OnKeyFocusTicked(); // every window gets key ticked events

	// forwards mouse messages to the panel's parent
	MESSAGE_FUNC( OnMouseFocusTicked, "OnMouseFocusTicked" );

	// message handlers that don't go through the message pump
	virtual void PaintBackground();
	virtual void Paint();
	// SFM: two paint helpers between Paint and PaintBorder; draw the object at +0x130 via its slot 0 / slot 1 under
	// the surface alpha multiplier (stock evidence: Panel vtable 0x10de14c4 slots 138/139 = 0x109948b0/0x10994970; PaintTraverse 0x1099b8d0 calls +0x228/+0x22c).
	virtual void SFM_Unknown_PaintSlot138();
	virtual void SFM_Unknown_PaintSlot139();
	virtual void PaintBorder();
	virtual void PaintBuildOverlay();		// the extra drawing for when in build mode
	virtual void PostChildPaint();
	virtual void PerformLayout();

	// this enables message mapping for this class - requires matching IMPLEMENT_PANELDESC() in the .cpp file
	DECLARE_PANELMAP();

	virtual VPANEL GetCurrentKeyFocus();

	// returns a pointer to the tooltip object associated with the panel
	// creates a new one if none yet exists
	BaseTooltip *GetTooltip();
	void	SetTooltip( BaseTooltip *pToolTip, const char *pszText );

	// proportional mode settings
	virtual bool IsProportional() { return _flags.IsFlagSet( IS_PROPORTIONAL ); }
	virtual void SetProportional(bool state);

	// input interest
	virtual void SetMouseInputEnabled( bool state );
	virtual void SetKeyBoardInputEnabled( bool state );
	virtual bool IsMouseInputEnabled();
	virtual bool IsKeyBoardInputEnabled();

	// allows you to disable for this panel but not children
	void		DisableMouseInputForThisPanel( bool bDisable );
	bool		IsMouseInputDisabledForThisPanel() const;

	virtual void DrawTexturedBox( int x, int y, int wide, int tall, Color color, float normalizedAlpha );
	virtual void DrawBox(int x, int y, int wide, int tall, Color color, float normalizedAlpha, bool hollow = false );
	virtual void DrawBoxFade(int x, int y, int wide, int tall, Color color, float normalizedAlpha, unsigned int alpha0, unsigned int alpha1, bool bHorizontal, bool hollow = false );
	virtual void DrawHollowBox(int x, int y, int wide, int tall, Color color, float normalizedAlpha );
	//=============================================================================
	// HPE_BEGIN:
	//=============================================================================
	 
	// [menglish] Draws a hollow box similar to the already existing draw hollow box function, but takes the indents as params
	virtual void DrawHollowBox( int x, int y, int wide, int tall, Color color, float normalizedAlpha, int cornerWide, int cornerTall );

	// [tj] Simple getters and setters to decide which corners to draw rounded
    unsigned char GetRoundedCorners() { return m_roundedCorners; }
	void SetRoundedCorners (unsigned char cornerFlags) { m_roundedCorners = cornerFlags; }
	bool ShouldDrawTopLeftCornerRounded() { return 0 != ( m_roundedCorners & PANEL_ROUND_CORNER_TOP_LEFT ); }
	bool ShouldDrawTopRightCornerRounded() { return 0 != ( m_roundedCorners & PANEL_ROUND_CORNER_TOP_RIGHT ); }
	bool ShouldDrawBottomLeftCornerRounded() { return 0 != ( m_roundedCorners & PANEL_ROUND_CORNER_BOTTOM_LEFT ); }
	bool ShouldDrawBottomRightCornerRounded() { return 0 != ( m_roundedCorners & PANEL_ROUND_CORNER_BOTTOM_RIGHT ); }
	 
	//=============================================================================
	// HPE_END
	//=============================================================================

// Drag Drop Public interface

	virtual void SetDragEnabled( bool enabled );
	virtual bool IsDragEnabled() const;

	virtual void SetShowDragHelper( bool enabled );

	// Called if drag drop is started but not dropped on top of droppable panel...
	virtual void OnDragFailed( CUtlVector< KeyValues * >& msglist );

	// Use this to prevent chaining up from a parent which can mess with mouse functionality if you don't want to chain up from a child panel to the best
	//  draggable parent.
	virtual void SetBlockDragChaining( bool block );
	virtual bool IsBlockingDragChaining() const;

	virtual int GetDragStartTolerance() const;
	virtual void SetDragSTartTolerance( int nTolerance );

	// If hover context time is non-zero, then after the drop cursor is hovering over the panel for that amount of time
	// the Show hover context menu function will be invoked
	virtual void SetDropEnabled( bool enabled, float m_flHoverContextTime = 0.0f );
	virtual bool IsDropEnabled() const;

	// Called if m_flHoverContextTime was non-zero, allows droppee to preview the drop data and show an appropriate menu
	// Return false if not using context menu
	virtual bool GetDropContextMenu( Menu *menu, CUtlVector< KeyValues * >& msglist );
	virtual void OnDropContextHoverShow( CUtlVector< KeyValues * >& msglist );
	virtual void OnDropContextHoverHide( CUtlVector< KeyValues * >& msglist );

#if defined( VGUI_USEDRAGDROP )
	virtual DragDrop_t *GetDragDropInfo();
#endif
	// For handling multiple selections...
	virtual void OnGetAdditionalDragPanels( CUtlVector< Panel * >& dragabbles );

	virtual void OnCreateDragData( KeyValues *msg );
	// Called to see if a drop enabled panel can accept the specified data blob
	virtual bool IsDroppable( CUtlVector< KeyValues * >& msglist );

	// Mouse is on draggable panel and has started moving, but is not over a droppable panel yet
	virtual void OnDraggablePanelPaint();
	// Mouse is now over a droppable panel
	virtual void OnDroppablePanelPaint( CUtlVector< KeyValues * >& msglist, CUtlVector< Panel * >& dragPanels );

	virtual void OnPanelDropped( CUtlVector< KeyValues * >& msglist );

	// called on droptarget when draggable panel entered/exited droptarget
	virtual void OnPanelEnteredDroppablePanel( CUtlVector< KeyValues * >& msglist );
	virtual void OnPanelExitedDroppablePanel ( CUtlVector< KeyValues * >& msglist );

	// Chains up to any parent marked DropEnabled
	virtual Panel *GetDropTarget( CUtlVector< KeyValues * >& msglist );
	// Chains up to first parent marked DragEnabled
	virtual Panel *GetDragPanel();
	virtual bool	IsBeingDragged();
	virtual HCursor GetDropCursor( CUtlVector< KeyValues * >& msglist );
	virtual HCursor GetDragFailCursor( CUtlVector< KeyValues * >& msglist ) { return dc_no; }

	Color GetDropFrameColor();
	Color GetDragFrameColor();

	// Can override to require custom behavior to start the drag state
	virtual bool	CanStartDragging( int startx, int starty, int mx, int my );

	// Draws a filled rect of specified bounds, but omits the bounds of the skip panel from those bounds
	virtual void FillRectSkippingPanel( const Color clr, int x, int y, int w, int h, Panel *skipPanel );

	virtual int	GetPaintBackgroundType();
	virtual void GetCornerTextureSize( int& w, int& h );

	bool		IsChildOfModalSubTree();
	bool		IsChildOfSurfaceModalPanel();

	bool		ShouldHandleInputMessage();

	virtual void SetSkipChildDuringPainting( Panel *child );

	// If this is set, then the drag drop won't occur until the mouse leaves the drag panels current rectangle
	void		SetStartDragWhenMouseExitsPanel( bool state );
	bool		IsStartDragWhenMouseExitsPanel() const;

	// Forces context ID for this panel and all children below it
	void		SetMessageContextId_R( int nContextID );

	void		PostMessageToAllSiblings( KeyValues *msg, float delaySeconds = 0.0f );
	template< class S >
	void		PostMessageToAllSiblingsOfType( KeyValues *msg, float delaySeconds = 0.0f );

	void		SetConsoleStylePanel( bool bConsoleStyle );
	bool		IsConsoleStylePanel() const;

	// For 360: support directional navigation between UI controls via dpad
	enum NAV_DIRECTION { ND_UP, ND_DOWN, ND_LEFT, ND_RIGHT, ND_BACK, ND_NONE };
	virtual Panel* NavigateUp();
	virtual Panel* NavigateDown();
	virtual Panel* NavigateLeft();
	virtual Panel* NavigateRight();
	virtual void NavigateTo();
	virtual void NavigateFrom();
	virtual void NavigateToChild( Panel *pNavigateTo ); //mouse support

	Panel* SetNavUp( Panel* navUp );
	Panel* SetNavDown( Panel* navDown );
	Panel* SetNavLeft( Panel* navLeft );
	Panel* SetNavRight( Panel* navRight );
	NAV_DIRECTION GetLastNavDirection();
	MESSAGE_FUNC_CHARPTR( OnNavigateTo, "OnNavigateTo", panelName );
	MESSAGE_FUNC_CHARPTR( OnNavigateFrom, "OnNavigateFrom", panelName );

	// SFM: six virtuals between OnNavigateFrom and OnStartDragging (stock evidence: Panel vtable 0x10de14c4 slots 196-201 =
	// 0x10996c30, 0x10996cc0, 0x109a4230, 0x10995c80, 0x10995cf0, 0x10995ce0 (the last returns "Panel")). Real names unknown.
public:
	// SFM: slot 196 is GetContentSize, moved up from Label into Panel (stock evidence: Label::SizeToContents 0x109c9600 calls
	// +0x310 where the donor calls Label::GetContentSize; Label vtable 0x10de7924 overrides slot 196 with 0x109ca560 and has
	// no slot of its own for it; Panel's 0x10996c30 starts from GetSize)
	virtual void GetContentSize(int &wide, int &tall);
	virtual int SFM_Unknown_PanelSlot197();
	virtual SFM_IPanelStyle *SFM_Unknown_PanelSlot198(); // SFM: returns the panel's style object (stock 0x109a4230)
	virtual int SFM_Unknown_PanelSlot199();
	virtual void *SFM_Unknown_PanelSlot200();
	virtual const char *SFM_Unknown_PanelSlot201();

// Drag Drop protected/internal interface
protected:

	virtual void OnStartDragging();
	virtual void OnContinueDragging();
	virtual void OnFinishDragging( bool mousereleased, MouseCode code, bool aborted = false );

	virtual void DragDropStartDragging();

	virtual void GetDragData( CUtlVector< KeyValues * >& list );
	virtual void CreateDragData();

	virtual void PaintTraverse(bool Repaint, bool allowForce = true);

protected:
	MESSAGE_FUNC_ENUM_ENUM( OnRequestFocus, "OnRequestFocus", VPANEL, subFocus, VPANEL, defaultPanel);
	MESSAGE_FUNC_INT_INT( OnScreenSizeChanged, "OnScreenSizeChanged", oldwide, oldtall );
	// SFM: three virtuals after OnScreenSizeChanged (stock evidence: Panel vtable 0x10de14c4 slots 210-212 = 0x10999370 (posts "LayoutFileChanged"
	// with "file" to each child), 0x101f3e50 "ret 4", 0x1097c360 "mov al,1; ret"). Real names unknown.
	// SFM: slot 210 is a message handler: stock Panel ctor 0x109a8380 registers "LayoutFileChanged" (param "file") right after
	// "OnScreenSizeChanged" via 0x109a7820. Function name guessed.
	MESSAGE_FUNC_CHARPTR( OnLayoutFileChanged, "LayoutFileChanged", file );
	virtual void SFM_Unknown_PanelSlot211(int a); // SFM: out of line: Label slot 211 (stock 0x109c9d10) calls this empty body (0x101f3e50, folded by LINK)
	virtual bool SFM_Unknown_PanelSlot212() { return true; }
	virtual void *QueryInterface(EInterfaceID id);

	void AddToOverridableColors( Color *pColor, char const *scriptname )
	{
		int iIdx = m_OverridableColorEntries.AddToTail();
		m_OverridableColorEntries[iIdx].m_pszScriptName = scriptname;
		m_OverridableColorEntries[iIdx].m_pColor = pColor;
		m_OverridableColorEntries[iIdx].m_bOverridden = false;
	}

	void ApplyOverridableColors( IScheme *pScheme );
	void SetOverridableColor( Color *pColor, const Color &newColor );

protected:
	void SetNavUp( const char* controlName );
	void SetNavDown( const char* controlName );
	void SetNavLeft( const char* controlName );
	void SetNavRight( const char* controlName );

public:
	/*
	Will recursively look for the next visible panel in the navigation chain, parameters are for internal use.
	It will stop looking if first == nextpanel (to prevent infinite looping).
	*/
	Panel* GetNavUp( Panel *first = NULL ); 
	Panel* GetNavDown( Panel *first = NULL );
	Panel* GetNavLeft( Panel *first = NULL );
	Panel* GetNavRight( Panel *first = NULL );

	// if set, Panel gets PerformLayout called after the camera and the renderer's m_matrixWorldToScreen has been setup, so panels can be correctly attached to entities in the world
	inline void SetWorldPositionCurrentFrame( bool bWorldPositionCurrentFrame ) { m_bWorldPositionCurrentFrame = bWorldPositionCurrentFrame; }
	inline bool GetWorldPositionCurrentFrame() { return m_bWorldPositionCurrentFrame; }

protected:
	//this will return m_NavDown and will not look for the next visible panel
	Panel* GetNavUpPanel();
	Panel* GetNavDownPanel();
	Panel* GetNavLeftPanel();
	Panel* GetNavRightPanel();

	// SFM: new 8-byte member before m_PassUnhandledInput (stock evidence: ctor 0x109a8380 zeroes +0x18/+0x1c; slot 32 0x109946d0
	// and slot 210 0x10999370 clear it; m_PassUnhandledInput is at +0x20 and m_LastNavDirection at +0x24 in stock).
	SFM_PanelUnknown8_t m_SFMUnknown18;
	bool m_PassUnhandledInput;
	NAV_DIRECTION m_LastNavDirection;

	void InternalInitDefaultValues( PanelAnimationMap *map );


private:
	enum BuildModeFlags_t
	{
		BUILDMODE_EDITABLE					= 0x01,
		BUILDMODE_DELETABLE					= 0x02,
		BUILDMODE_SAVE_XPOS_RIGHTALIGNED	= 0x04,
		BUILDMODE_SAVE_XPOS_CENTERALIGNED	= 0x08,
		BUILDMODE_SAVE_YPOS_BOTTOMALIGNED	= 0x10,
		BUILDMODE_SAVE_YPOS_CENTERALIGNED	= 0x20,
		BUILDMODE_SAVE_WIDE_FULL			= 0x40,
		BUILDMODE_SAVE_TALL_FULL			= 0x80,
		BUILDMODE_SAVE_PROPORTIONAL_TO_PARENT = 0x100,
		BUILDMODE_SAVE_PERCENTAGE			= 0x200,
	};

	enum PanelFlags_t
	{
		MARKED_FOR_DELETION					= 0x0001,
		NEEDS_REPAINT						= 0x0002,
		PAINT_BORDER_ENABLED				= 0x0004,
		PAINT_BACKGROUND_ENABLED			= 0x0008,
		PAINT_ENABLED						= 0x0010,
		POST_CHILD_PAINT_ENABLED			= 0x0020,
		AUTODELETE_ENABLED					= 0x0040,
		NEEDS_LAYOUT						= 0x0080,
		NEEDS_SCHEME_UPDATE					= 0x0100,
		NEEDS_DEFAULT_SETTINGS_APPLIED		= 0x0200,
#if defined( VGUI_USEKEYBINDINGMAPS )
		ALLOW_CHAIN_KEYBINDING_TO_PARENT	= 0x0400,
#endif
		IN_PERFORM_LAYOUT					= 0x0800,
		IS_PROPORTIONAL						= 0x1000,
		TRIPLE_PRESS_ALLOWED				= 0x2000,
		DRAG_REQUIRES_PANEL_EXIT			= 0x4000,
		IS_MOUSE_DISABLED_FOR_THIS_PANEL_ONLY = 0x8000,
		ALL_FLAGS							= 0xFFFF,
		// SFM: set by Init and cleared (together with the +0x18 cache) by the style refresh at 0x1099b7a0 (stock Panel::Init 0x109a31d0
		// "or [esi+0x78], 0x207dc"; 0x1099b7a0 tests bit 17 and clears it). Name guessed.
		SFM_NEEDS_STYLE_UPDATE				= 0x20000,
		// SFM: set/cleared by the bool setter in Panel slot 76 (stock 0x10999850). Name guessed.
		SFM_FLAG_10000						= 0x10000,
	};

	// used to get the Panel * for users with only IClientPanel
	virtual Panel *GetPanel() { return this; }

	// private methods
	void Think();
	void PerformApplySchemeSettings();

	void InternalPerformLayout();
	void InternalSetCursor();

	MESSAGE_FUNC_INT_INT( InternalCursorMoved, "CursorMoved", xpos, ypos );
	MESSAGE_FUNC( InternalCursorEntered, "CursorEntered" );
	MESSAGE_FUNC( InternalCursorExited, "CursorExited" );
	// SFM: two non-virtual message handlers registered after "CursorExited" (stock evidence: ctor 0x109a8380 calls 0x109a7a80
	// "CursorEnteredChild" -> handler 0x10994f10 and 0x109a7b10 "CursorExitedChild" -> handler 0x10994f60). Function names guessed.
	_MessageFuncCommon( InternalCursorEnteredChild, "CursorEnteredChild", 0, 0, 0, 0, 0 );	void InternalCursorEnteredChild( void );
	_MessageFuncCommon( InternalCursorExitedChild, "CursorExitedChild", 0, 0, 0, 0, 0 );	void InternalCursorExitedChild( void );
	
	MESSAGE_FUNC_INT( InternalMousePressed, "MousePressed", code );
	MESSAGE_FUNC_INT( InternalMouseDoublePressed, "MouseDoublePressed", code );
	// Triple presses are synthesized
	MESSAGE_FUNC_INT( InternalMouseTriplePressed, "MouseTriplePressed", code );
	MESSAGE_FUNC_INT( InternalMouseReleased, "MouseReleased", code );
	MESSAGE_FUNC_INT( InternalMouseWheeled, "MouseWheeled", delta );
	MESSAGE_FUNC_INT( InternalKeyCodePressed, "KeyCodePressed", code );
	MESSAGE_FUNC_INT( InternalKeyCodeTyped, "KeyCodeTyped", code );
	MESSAGE_FUNC_INT( InternalKeyTyped, "KeyTyped", unichar );
	MESSAGE_FUNC_INT( InternalKeyCodeReleased, "KeyCodeReleased", code );

	MESSAGE_FUNC( InternalKeyFocusTicked, "KeyFocusTicked" );
	MESSAGE_FUNC( InternalMouseFocusTicked, "MouseFocusTicked" );

	MESSAGE_FUNC( InternalInvalidateLayout, "Invalidate" );

	MESSAGE_FUNC( InternalMove, "Move" );
	virtual void InternalFocusChanged(bool lost);	// called when the focus gets changed

	void Init( int x, int y, int wide, int tall );
	void PreparePanelMap( PanelMap_t *panelMap );

	bool InternalRequestInfo( PanelAnimationMap *map, KeyValues *outputData );
	bool InternalSetInfo( PanelAnimationMap *map, KeyValues *inputData );

	PanelAnimationMapEntry *FindPanelAnimationEntry( char const *scriptname, PanelAnimationMap *map );

	// Recursively invoke settings for PanelAnimationVars
	void InternalApplySettings( PanelAnimationMap *map, KeyValues *inResourceData);

	// Purpose: Loads panel details related to autoresize from the resource info
	void ApplyAutoResizeSettings(KeyValues *inResourceData);

	void FindDropTargetPanel_R( CUtlVector< VPANEL >& panelList, int x, int y, VPANEL check );
	Panel *FindDropTargetPanel();

	int GetProportionalScaledValue( int rootTall, int normalizedValue );

#if defined( VGUI_USEDRAGDROP )
	DragDrop_t		*m_pDragDrop;
	Color			m_clrDragFrame;
	Color			m_clrDropFrame;
#endif

	BaseTooltip		*m_pTooltips;
	bool			m_bToolTipOverridden;

	PHandle			m_SkipChild;
	long			m_lLastDoublePressTime;
	HFont			m_infoFont;	 // this is used exclusively by drag drop panels

#if defined( VGUI_USEKEYBINDINGMAPS )
	KeyBindingContextHandle_t m_hKeyBindingsContext;
#endif

	// data
	VPANEL			_vpanel;	// handle to a vgui panel
	CUtlString		_panelName;		// string name of the panel - only unique within the current context
	IBorder			*_border;

	CUtlFlags< unsigned int > _flags;	// see PanelFlags_t // SFM: 32-bit flags (stock evidence: slot 76 0x10999850 does "or dword [ecx+0x78], 0x10000")
	Dar<HPanel>		_actionSignalTargetDar;	// the panel to direct notify messages to ("Command", "TextChanged", etc.)

	CUtlVector<OverridableColorEntry>	m_OverridableColorEntries;

	Color			_fgColor;		// foreground color
	Color			_bgColor;		// background color

	HBuildGroup		_buildGroup;

	short			m_nPinDeltaX;		// Relative position of the pinned corner to the edge
	short			m_nPinDeltaY;
	short			m_nResizeDeltaX;	// Relative position of the non-pinned corner to the edge
	short			m_nResizeDeltaY;

	HCursor			_cursor;
	unsigned short	_buildModeFlags; // flags that control how the build mode dialog handles this panel

	byte			_pinCorner : 4;	// the corner of the dialog this panel is pinned to
	byte			_autoResizeDirection : 4; // the directions in which the panel will auto-resize to

	GCC_DIAG_PUSH_OFF(overflow)

	DECLARE_DMXELEMENT_BITFIELD( _pinCorner, byte, Panel )
	DECLARE_DMXELEMENT_BITFIELD( _autoResizeDirection, byte, Panel )

	GCC_DIAG_POP()

	unsigned char	_tabPosition;		// the panel's place in the tab ordering
	HScheme			 m_iScheme; // handle to the scheme to use

	bool			m_bIsDMXSerialized : 1; // Is this a DMX panel?
	bool			m_bUseSchemeColors : 1; // Should we use colors from the scheme?
	bool			m_bIsSilent : 1; // should this panel PostActionSignals?
	bool			m_bIsConsoleStylePanel : 1;

	DECLARE_DMXELEMENT_BITFIELD( m_bUseSchemeColors, bool, Panel )
	DECLARE_DMXELEMENT_BITFIELD( m_bIsSilent, bool, Panel )

	// Sibling pinning
	char			*_pinToSibling;				// string name of the sibling panel we're pinned to
	byte			_pinToSiblingCorner;		// the corner of the sibling panel we're pinned to
	byte			_pinCornerToSibling;		// the corner of our panel that we're pinning to our sibling
	PHandle			m_pinSibling;

	char			*_tooltipText;		// Tool tip text for panels that share tooltip panels with other panels

	PHandle			m_hMouseEventHandler;

	bool			m_bWorldPositionCurrentFrame;		// if set, Panel gets PerformLayout called after the camera and the renderer's m_matrixWorldToScreen has been setup, so panels can be correctly attached to entities in the world
	// SFM: stock has no constructed CUtlSymbol here (stock evidence: ctor 0x109a8380 never stores 0xffff to +0xde, the csgo
	// donor ctor does); hl2_src has no m_sBorderName at all. Kept as a trivially-constructible stand-in so donor Panel.cpp compiles.
	SFM_BorderNameShim_t	m_sBorderName;
	
protected:
	CUtlString	m_sNavUpName;
	PHandle		m_NavUp;

	CUtlString m_sNavDownName;
	PHandle m_NavDown;

	CUtlString m_sNavLeftName;
	PHandle m_NavLeft;

	CUtlString m_sNavRightName;
	PHandle m_NavRight;
	// SFM: 24 bytes of new members between m_NavRight (+0x12c) and m_flAlpha (+0x14c) (stock evidence: +0x130 is an object
	// drawn through its slots 0/1 by Panel slots 138/139 0x109948b0/0x10994970 and cleared by slot 210 0x10999370; +0x134/+0x138
	// are symbol ids compared against -1 in slot 200 0x10995cf0). Real names and types unknown.
	SFM_IPanelStyle *m_pSFMUnknown130;
	int m_nSFMUnknown134;
	int m_nSFMUnknown138;
	// SFM (verifier correction; stock evidence: Panel ctor init 0x109a31d0 writes dword +0x13c=-1, byte +0x140=0,
	// dword +0x142=0, dword +0x146=0x7fff7fff): an int, a bool, then four shorts (likely min/max sizes) at +0x142..+0x149.
	friend class EditablePanel;
	int m_nSFMUnknown13C;
	bool m_bSFMUnknown140;
	short m_nSFMUnknown142[4];
protected:
	static int s_NavLock; 

private:
	
	CPanelAnimationVar( float, m_flAlpha, "alpha", "255" );

	// 1 == Textured (TextureId1 only)
	// 2 == Rounded Corner Box
	CPanelAnimationVar( int, m_nPaintBackgroundType, "PaintBackgroundType", "0" );
	CPanelAnimationVarAliasType( int, m_nBgTextureId1, "Texture1", "vgui/hud/800corner1", "textureid" );
	CPanelAnimationVarAliasType( int, m_nBgTextureId2, "Texture2", "vgui/hud/800corner2", "textureid" );
	CPanelAnimationVarAliasType( int, m_nBgTextureId3, "Texture3", "vgui/hud/800corner3", "textureid" );
	CPanelAnimationVarAliasType( int, m_nBgTextureId4, "Texture4", "vgui/hud/800corner4", "textureid" );

	//=============================================================================
	// HPE_BEGIN:
	// [tj] A bitset of flags to determine which corners should be rounded
	//=============================================================================
	unsigned char m_roundedCorners;
	//=============================================================================
	// HPE_END
	//=============================================================================	
	friend class BuildGroup;
	friend class BuildModeDialog;
	friend class PHandle;

	// obselete, remove soon
	void OnOldMessage(KeyValues *params, VPANEL ifromPanel);

public:

	virtual void GetSizerMinimumSize(int &wide, int &tall);
	virtual void GetSizerClientArea(int &x, int &y, int &wide, int &tall);
	CSizerBase *GetSizer();
	void SetSizer( CSizerBase* pSizer );

protected:

	CSizerBase *m_pSizer;
};

inline void Panel::DisableMouseInputForThisPanel( bool bDisable )
{
	_flags.SetFlag( IS_MOUSE_DISABLED_FOR_THIS_PANEL_ONLY, bDisable );
}

inline bool	Panel::IsMouseInputDisabledForThisPanel() const
{
	return _flags.IsFlagSet( IS_MOUSE_DISABLED_FOR_THIS_PANEL_ONLY );
}

	template< class S >
	inline void Panel::PostMessageToAllSiblingsOfType( KeyValues *msg, float delaySeconds /*= 0.0f*/ )
	{
		Panel *parent = GetParent();
		if ( parent )
		{
			int nChildCount = parent->GetChildCount();
			for ( int i = 0; i < nChildCount; ++i )
			{
				Panel *sibling = parent->GetChild( i );
				if ( sibling == this )
					continue;
				if ( dynamic_cast< S * >( sibling ) )
				{
					PostMessage( sibling->GetVPanel(), msg->MakeCopy(), delaySeconds );
				}
			}
		}

		msg->deleteThis();
	}

} // namespace vgui


#endif // PANEL_H
