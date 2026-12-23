#include "vgui_controls/Button.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "tier1/KeyValues.h"
using namespace vgui;
const char *Button::SFM_Unknown_PanelSlot201() { return "Button"; }
class SfmBuildGroupLayoutKey
{
public:
	__declspec(noinline) explicit SfmBuildGroupLayoutKey( const char *name )
		: symbol( KeyValuesSystem()->GetSymbolForString( name ) ) {}
	HKeySymbol symbol;
}
;
int Button::SFM_Unknown_PanelSlot197()
{
	return GetTall();
}
bool Button::SFM_Unknown_ApplySettingsSubKey( KeyValues *pSubKey )
{
	static SfmBuildGroupLayoutKey soundArmed( "sound_armed" );
	static SfmBuildGroupLayoutKey soundDepressed( "sound_depressed" );
	static SfmBuildGroupLayoutKey soundReleased( "sound_released" );
	static SfmBuildGroupLayoutKey selected( "selected" );
	static SfmBuildGroupLayoutKey defaultButton( "default" );
	static SfmBuildGroupLayoutKey command( "command" );

	HKeySymbol key = soundArmed.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetArmedSound( pSubKey->GetString() );
		return true;
	}
	key = soundDepressed.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetDepressedSound( pSubKey->GetString() );
		return true;
	}
	key = soundReleased.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetReleasedSound( pSubKey->GetString() );
		return true;
	}
	key = selected.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetSelected( pSubKey->GetInt() != 0 );
		m_bSelectionStateSaved = true;
		return true;
	}
	key = defaultButton.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		bool isDefault = pSubKey->GetInt() != 0;
		if ( isDefault && !CanBeDefaultButton() )
			isDefault = false;
		SetAsDefaultButton( isDefault );
		return true;
	}
	key = command.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetCommand( pSubKey->GetString() );
		return true;
	}
	return BaseClass::SFM_Unknown_ApplySettingsSubKey( pSubKey );
}
bool Label::SFM_Unknown_ApplySettingsSubKey( KeyValues *pSubKey )
{
	static SfmBuildGroupLayoutKey labelTextKey( "labeltext" );
	static SfmBuildGroupLayoutKey centerWrapKey( "centerwrap" );
	static SfmBuildGroupLayoutKey wrapKey( "wrap" );
	static SfmBuildGroupLayoutKey associateKey( "associate" );
	static SfmBuildGroupLayoutKey textAlignmentKey( "textalignment" );
	static SfmBuildGroupLayoutKey fontKey( "font" );

	HKeySymbol key = fontKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		const char *overrideFont = pSubKey->GetString();
		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		if ( *overrideFont )
		{
			delete [] _fontOverrideName;
			int len = Q_strlen( overrideFont ) + 1;
			_fontOverrideName = new char[len];
			Q_strncpy( _fontOverrideName, overrideFont, len );
			SetFont( pScheme->GetFont( _fontOverrideName, IsProportional() ) );
		}
		else if ( _fontOverrideName )
		{
			delete [] _fontOverrideName;
			_fontOverrideName = NULL;
			SetFont( pScheme->GetFont( "Default", IsProportional() ) );
		}
		goto handled;
	}
	key = labelTextKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		const char *labelText = pSubKey->GetString();
		if ( labelText )
		{
			if ( labelText[0] == '%' && labelText[strlen( labelText ) - 1] == '%' )
			{
				wchar_t unicodeVar[256];
				g_pVGuiLocalize->ConvertANSIToUnicode( labelText, unicodeVar, sizeof( unicodeVar ) );
				char var[256];
				_snprintf( var, sizeof( var ), "#var_%s", labelText );
				g_pVGuiLocalize->AddString( var + 1, unicodeVar, "" );
				SetText( var );
			}
			else
			{
				SetText( labelText );
			}
		}
		goto handled;
	}
	key = centerWrapKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetCenterWrap( pSubKey->GetInt() != 0 );
		goto handled;
	}
	key = wrapKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		SetWrap( pSubKey->GetInt() != 0 );
		goto handled;
	}
	key = associateKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		_associateName = pSubKey->GetString();
		_associate = static_cast<Panel *>( NULL );
		goto handled;
	}
	key = textAlignmentKey.symbol;
	if ( pSubKey->GetNameSymbol() == key )
	{
		const char *alignment = pSubKey->GetString();
		int align = -1;
		if ( !Q_stricmp( alignment, "north-west" ) )
			align = a_northwest;
		else if ( !Q_stricmp( alignment, "north" ) )
			align = a_north;
		else if ( !Q_stricmp( alignment, "north-east" ) )
			align = a_northeast;
		else if ( !Q_stricmp( alignment, "west" ) )
			align = a_west;
		else if ( !Q_stricmp( alignment, "center" ) )
			align = a_center;
		else if ( !Q_stricmp( alignment, "east" ) )
			align = a_east;
		else if ( !Q_stricmp( alignment, "south-west" ) )
			align = a_southwest;
		else if ( !Q_stricmp( alignment, "south" ) )
			align = a_south;
		else if ( !Q_stricmp( alignment, "south-east" ) )
			align = a_southeast;
		if ( align != -1 )
			SetContentAlignment( (Alignment)align );
		goto handled;
	}
	return BaseClass::SFM_Unknown_ApplySettingsSubKey( pSubKey );
handled:
	return true;
}
void Label::SFM_Unknown_PanelSlot211( int style )
{
	SFM_IPanelStyle *pStyle = SFM_Unknown_PanelSlot198();
    if (!pStyle) { BaseClass::SFM_Unknown_PanelSlot211(style); return; }
	IImage *pImage = pStyle->SFM_Unknown7();
	if ( pImage || m_bNoShortcutSyntax )
	{
		if ( pImage != GetImageAtIndex( 0 ) )
		{
			SetImageAtIndex( 0, pImage, 0 );
			InvalidateLayout();
		}
		m_bNoShortcutSyntax = true;
	}

	const char *pFontName = pStyle->GetFontName();
	if ( pFontName && pFontName[0] )
	{
		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		if ( pScheme )
		{
			SetFont( pScheme->GetFont( pFontName, IsProportional() ) );
		}
	}
	BaseClass::SFM_Unknown_PanelSlot211( style );
}
