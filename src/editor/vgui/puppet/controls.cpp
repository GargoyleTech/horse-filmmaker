#include "cbase.h"
#include "vgui_controls/Frame.h"
#include "vgui_controls/BuildGroup.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "tier1/KeyValues.h"
#include "vstdlib/IKeyValuesSystem.h"
using namespace vgui;

// The public constructor does not own a layout-region dictionary. Use
// Panel's overlay and wheel behavior until native layout support is added.
void EditablePanel::PostChildPaint() { BaseClass::PostChildPaint(); }

int EditablePanel::SFM_Unknown_ClientSlot23()
{
    // The inherited contract is int, so never truncate a resource name pointer.
    return BaseClass::SFM_Unknown_ClientSlot23();
}

void EditablePanel::OnMouseWheeled(int delta)
{
    BaseClass::OnMouseWheeled(delta);
}

void EditablePanel::OnLayoutFileChanged(const char *file)
{
    const char *resource = _buildGroup ? _buildGroup->GetResourceName() : nullptr;
    if (file && resource && *resource && !V_stricmp(file,resource)) {
        _buildGroup->ReloadCompiledLayout();
        ForceSubPanelsToUpdateWithNewDialogVariables();
    }
    InvalidateLayout(false,false);
    Repaint();
    BaseClass::OnLayoutFileChanged(file);
}

const char *Frame::SFM_Unknown_PanelSlot201() { return "Frame"; }
class SfmBuildGroupLayoutKey
{
public:
	__declspec(noinline) explicit SfmBuildGroupLayoutKey( const char *name )
		: symbol( KeyValuesSystem()->GetSymbolForString( name ) ) {}
	HKeySymbol symbol;
}
;
void ApplyPanelResourceKey(vgui::Panel *, KeyValues *);
#include "vgui_controls/Tooltip.h"
bool Panel::SFM_Unknown_ApplySettingsSubKey( KeyValues *pSubKey )
{
	static SfmBuildGroupLayoutKey tabPositionKey( "tabposition" );
	static SfmBuildGroupLayoutKey visibleKey( "visible" );
	static SfmBuildGroupLayoutKey enabledKey( "enabled" );
	static SfmBuildGroupLayoutKey styleKey( "style" );
	static SfmBuildGroupLayoutKey zposKey( "zpos" );
	static SfmBuildGroupLayoutKey mouseInputKey( "mouseinputenabled" );
	static SfmBuildGroupLayoutKey keyboardInputKey( "keyboardinputenabled" );
	static SfmBuildGroupLayoutKey groupKey( "group" );
	static SfmBuildGroupLayoutKey tooltipKey( "tooltiptext" );
	static SfmBuildGroupLayoutKey paintBackgroundKey( "paintbackground" );
	static SfmBuildGroupLayoutKey paintBorderKey( "paintborder" );
	static SfmBuildGroupLayoutKey borderKey( "border" );
	static SfmBuildGroupLayoutKey roundedCornersKey( "RoundedCorners" );
	static SfmBuildGroupLayoutKey navUpKey( "navUp" );
	static SfmBuildGroupLayoutKey navDownKey( "navDown" );
	static SfmBuildGroupLayoutKey navLeftKey( "navLeft" );
	static SfmBuildGroupLayoutKey navRightKey( "navRight" );

	for ( int i = 0; i < m_OverridableColorEntries.Count(); ++i )
	{
		const char *scriptName = m_OverridableColorEntries[i].m_pszScriptName;
		if ( !Q_stricmp( scriptName, pSubKey->GetName() ) )
		{
			ApplyPanelResourceKey(this, pSubKey);
			return true;
		}
	}

	HKeySymbol key = tabPositionKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetTabPosition( pSubKey->GetInt() );
		return true;
	}
	key = enabledKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetEnabled( pSubKey->GetInt() != 0 );
		return true;
	}
	key = visibleKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		const int visible = pSubKey->GetInt();
		if ( visible == 0 )
			SetVisible( false );
		else if ( visible == 1 )
			SetVisible( true );
		return true;
	}
	key = styleKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetStyle( pSubKey->GetString() );
		return true;
	}
	key = zposKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		const int zpos = pSubKey->GetInt();
		ipanel()->SetZPos( GetVPanel(), zpos );
		return true;
	}
	key = mouseInputKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetMouseInputEnabled( pSubKey->GetInt() != 0 );
		return true;
	}
	key = keyboardInputKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetKeyBoardInputEnabled( pSubKey->GetInt() != 0 );
		return true;
	}
	key = groupKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SFM_Unknown_SetGroup( pSubKey->GetString() );
		return true;
	}
	key = tooltipKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		const char *text = pSubKey->GetString();
		GetTooltip()->SetText( text );
		return true;
	}
	key = borderKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		SetBorder( pScheme->GetBorder( pSubKey->GetString() ) );
		return true;
	}
	key = paintBorderKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetPaintBorderEnabled( pSubKey->GetInt() != 0 );
		return true;
	}
	key = paintBackgroundKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetPaintBackgroundEnabled( pSubKey->GetInt() != 0 );
		return true;
	}
	key = roundedCornersKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetRoundedCorners( pSubKey->GetInt() );
		return true;
	}
	key = navUpKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetNavUp( pSubKey->GetString() );
		return true;
	}
	key = navDownKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetNavDown( pSubKey->GetString() );
		return true;
	}
	key = navLeftKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetNavLeft( pSubKey->GetString() );
		return true;
	}
	key = navRightKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetNavRight( pSubKey->GetString() );
	}
	else
	{
		KeyValues *copied = pSubKey->MakeCopy();
		PostMessage( this, copied, 0.0f );
	}
	return true;
}
bool Frame::SFM_Unknown_ApplySettingsSubKey( KeyValues *pSubKey )
{
	static SfmBuildGroupLayoutKey titleBarVisibleKey( "settitlebarvisible" );
	static SfmBuildGroupLayoutKey titleKey( "title" );
	static SfmBuildGroupLayoutKey titleFontKey( "title_font" );
	static SfmBuildGroupLayoutKey clientInsetXKey( "clientinsetx_override" );

	HKeySymbol key = titleBarVisibleKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		if ( !pSubKey->GetInt() )
		{
			SetTitleBarVisible( false );
			return true;
		}
	}
	else
	{
		key = titleKey.symbol;
		if ( pSubKey->GetNameSymbol() == key )
		{
			SetTitle( pSubKey->GetString(), true );
			return true;
		}
		key = titleFontKey.symbol;
		if ( pSubKey->GetNameSymbol() == key )
		{
			IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
			if ( pScheme )
			{
				m_hCustomTitleFont = pScheme->GetFont( pSubKey->GetString() );
				return true;
			}
		}
		else
		{
			key = clientInsetXKey.symbol;
			if ( pSubKey->GetNameSymbol() == key )
			{
				m_iClientInsetX = pSubKey->GetInt();
				m_iClientInsetXOverridden = true;
				return true;
			}
			BaseClass::SFM_Unknown_ApplySettingsSubKey( pSubKey );
		}
	}
	return true;
}
