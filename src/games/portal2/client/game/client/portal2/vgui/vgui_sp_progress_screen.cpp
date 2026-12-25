//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//==========================================================================//
#include "cbase.h"
#include "vgui/vgui_base_progress_screen.h"
#include "vgui_controls/label.h"
#include <vgui/isurface.h>


using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: The single player light board screen
//-----------------------------------------------------------------------------
class CVGUI_SP_ProgressSignScreen : public CVGUI_Base_ProgressSignScreen
{
	DECLARE_CLASS( CVGUI_SP_ProgressSignScreen, CVGUI_Base_ProgressSignScreen );
public:
	CVGUI_SP_ProgressSignScreen( Panel *parent, const char *panelName );

	virtual bool Init( KeyValues *pKeyValues, VGuiScreenInitData_t *pInitData );
	virtual void ApplySchemeSettings( IScheme *pScheme );

	virtual void OnTick( void );

	virtual void Paint( void );

protected:

private:
	void UpdateLevelData( void );
	void DoStartupSequence( void );


	Label *m_pLevelProgressLabel;

	bool m_bInitializedLevelLabel;

	char m_pszCurrentLevelName[128];
	int m_nCurrentLevel;
	int m_nTotalLevels;
};

DECLARE_VGUI_SCREEN_FACTORY( CVGUI_SP_ProgressSignScreen, "sp_progress_sign" );


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CVGUI_SP_ProgressSignScreen::CVGUI_SP_ProgressSignScreen( Panel *parent, const char *panelName )
				: BaseClass( parent, "CVGUI_SP_ProgressSignScreen" ),
				  m_pLevelProgressLabel( NULL ),
				  m_nCurrentLevel( 0 ),
				  m_nTotalLevels( 0 ),
				  m_bInitializedLevelLabel( false )
{
	memset( m_pszCurrentLevelName, 0, sizeof( m_pszCurrentLevelName ) );

}


//-----------------------------------------------------------------------------
// Purpose: Initialization
//-----------------------------------------------------------------------------
bool CVGUI_SP_ProgressSignScreen::Init( KeyValues *pKeyValues, VGuiScreenInitData_t *pInitData )
{
	if( BaseClass::Init( pKeyValues, pInitData ) == false )
	{
		return false;
	}

	//Set the default alphas for the different elements
	m_flGreyedIconAlpha = 112.0f;
	m_nMaxBGAlpha = 100;

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Loads the scheme settings for the screen
//-----------------------------------------------------------------------------
void CVGUI_SP_ProgressSignScreen::ApplySchemeSettings( IScheme *pScheme )
{
	assert( pScheme );
	BaseClass::ApplySchemeSettings( pScheme );

	m_pLevelProgressLabel = (Label*)FindChildByName( "LevelProgressLabel" );

	if( m_pLevelProgressLabel )
	{
		m_pLevelProgressLabel->SetFgColor( Color( 0, 0, 0, 255 ) );
	}


	m_bInitializedLevelLabel = true;

	UpdateLevelData();
}


//-----------------------------------------------------------------------------
// Purpose: Gets the icon data for the current map
//-----------------------------------------------------------------------------
void CVGUI_SP_ProgressSignScreen::UpdateLevelData( void )
{
	// Community (puzzle maker / workshop) maps are online-only and not supported in this build.
	bool bIsCommunityMap = false;
	

	//Don't update the icon data when in a non-community multiplayer map
	if( !m_bInitializedLevelLabel || ( !bIsCommunityMap && g_pGameRules->IsMultiplayer() ) )
	{
		return;
	}

	const char *pszCurrentLevelName = engine->GetLevelNameShort();
	//Don't update the icon data if the map has not changed
	if( !Q_stricmp( m_pszCurrentLevelName, pszCurrentLevelName ) )
	{
		return;
	}
	else
	{
		//Store the current level name
		Q_strcpy( m_pszCurrentLevelName, pszCurrentLevelName );
	}

	//Reset the data
	ResetLevelData();


	KeyValues *pIconKeysFile = g_ProgressSignScreenKeys.GetSPIconKeyValues();
	if( pIconKeysFile )
	{
		KeyValues *pAllMapsKey = pIconKeysFile->FindKey( "Maps" );
		if( !pAllMapsKey )
		{
			return;
		}

		KeyValues *pMapKey = pAllMapsKey->FindKey( pszCurrentLevelName );
		if( pMapKey )
		{
			//Get the level number of the map
			KeyValues *pLevelNumberKey = pMapKey->FindKey( "level_number" );
			if( pLevelNumberKey )
			{
				m_nCurrentLevel = pLevelNumberKey->GetInt();
			}

			//Get the total number of levels for this group of maps
			KeyValues *pTotalLevelsKey = pMapKey->FindKey( "total_levels" );
			if( pTotalLevelsKey )
			{
				m_nTotalLevels = pTotalLevelsKey->GetInt();
			}

			//Update the level progress label
			char szProgressNumbers[128];
			V_snprintf( szProgressNumbers, sizeof( szProgressNumbers ), "%02d/%02d", m_nCurrentLevel, m_nTotalLevels );
			if( m_pLevelProgressLabel && m_bInitializedLevelLabel )
			{
				m_pLevelProgressLabel->SetText( szProgressNumbers );
			}

			//Get the startup sequence to use for this map
			KeyValues *pStartupKey = pMapKey->FindKey( "startup" );
			if( pStartupKey )
			{
				m_nStartupSequenceIndex = g_ProgressSignScreenKeys.FindStartupSequenceIndex( pStartupKey->GetString() );
			}
			else //No startup sequence specified, use default one
			{
				m_nStartupSequenceIndex = g_ProgressSignScreenKeys.FindStartupSequenceIndex( DEFAULT_INFO_PANEL_STARTUP_SEQUENCE );
			}

			//Get the dirt overlay type to be used
			KeyValues *pDirtKey = pMapKey->FindKey( "dirt" );
			if( pDirtKey )
			{
				m_nDirtOverlayID = pDirtKey->GetInt();
				m_nDirtOverlayID = clamp( m_nDirtOverlayID, 0, DIRT_OVERLAY_TEXTURE_COUNT - 1 );
			}

			//Get the icons to be used in this map
			KeyValues *pIconsKey = pMapKey->FindKey( "icons" );
			if( pIconsKey )
			{
				//Loop for each icon defined for this map
				int nIconNum = 0;
				for( KeyValues *pIcon = pIconsKey->GetFirstSubKey(); pIcon; pIcon = pIcon->GetNextKey() )
				{
					//If too many icons have been defined for this map
					if( nIconNum > ( MAX_LIGHTBOARD_ICONS - 1 ) )
					{
						DevWarning( "Too many lightboard icons defined for map %s\n", pszCurrentLevelName );
						break;
					}

					//See if the icon requested is defined in the global list of icons
					int iIcon = 0;
					while( g_pszLightboardIcons[iIcon] != NULL )
					{
						//If the icon is found on the list
						if( !Q_stricmp( pIcon->GetName(), g_pszLightboardIcons[iIcon] ) )
						{
							//Set this icon to be displayed and highlighted if needed
							m_nDisplayedIcons[nIconNum] = iIcon;
							m_bHighlightedIcons[nIconNum] = pIcon->GetBool();

							break;
						}
						iIcon++;
					}

					nIconNum++;

				}//for each icon defined in this map
			}//if pIconsKey
		}//if pMapsKey
	} //if pIconKeysFile
}

//-----------------------------------------------------------------------------
// Purpose: Draws all the elements of the sign
//-----------------------------------------------------------------------------
void CVGUI_SP_ProgressSignScreen::Paint( void )
{
	float flCurrentAlpha = 255.0f;
	flCurrentAlpha = UpdateStartupSequence();

	RenderBackground();

	RenderLevelNumber( m_nCurrentLevel, flCurrentAlpha );

	m_pLevelProgressLabel->SetFgColor( Color( 0, 0, 0, flCurrentAlpha ) );
	RenderLevelProgress( m_nCurrentLevel, m_nTotalLevels, flCurrentAlpha );

	RenderIcons();

	if( m_nDirtOverlayID != -1 )
	{
		RenderDirtOverlays();
	}

	BaseClass::Paint();
}


//-----------------------------------------------------------------------------
// Purpose: Updates the data for the screen
//-----------------------------------------------------------------------------
void CVGUI_SP_ProgressSignScreen::OnTick( void )
{
	UpdateLevelData();

	BaseClass::OnTick();
}


