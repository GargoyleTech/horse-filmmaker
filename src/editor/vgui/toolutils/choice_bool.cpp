#undef PropertySheet
#undef MessageBox
#include "vgui/VGUI.h"
//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//

#include "dme_controls/AttributeBoolChoicePanel.h"
#include "tier1/KeyValues.h"
#include "vgui_controls/ComboBox.h"
#include "datamodel/dmelement.h"
#include "movieobjects/dmeeditortypedictionary.h"
#include "datamodel/dmelementfactoryhelper.h"
#include "dme_controls/inotifyui.h"
#include "dme_controls/dmecontrols.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


using namespace vgui;


//-----------------------------------------------------------------------------
// Expose DmeEditorAttributeInfo to the scene database 
//-----------------------------------------------------------------------------
IMPLEMENT_ELEMENT_FACTORY( DmeEditorBoolChoicesInfo, CDmeEditorBoolChoicesInfo );


//-----------------------------------------------------------------------------
// Constructor, destructor
//-----------------------------------------------------------------------------
void CDmeEditorBoolChoicesInfo::OnConstruction()
{
	// Add a true + false method, default
	CreateChoice( "false" );
	CreateChoice( "true" );
}

void CDmeEditorBoolChoicesInfo::OnDestruction()
{
}


//-----------------------------------------------------------------------------
// Add a choice
//-----------------------------------------------------------------------------
void CDmeEditorBoolChoicesInfo::SetFalseChoice( const char *pChoiceString )
{
	//m_Choices[0]->SetValue<CUtlString>( "string", pChoiceString );
	CUtlSymbolLarge symbol = g_pDataModel->GetSymbol( pChoiceString );
	m_Choices[0]->SetValue<CUtlSymbolLarge>( "string", symbol );
}

void CDmeEditorBoolChoicesInfo::SetTrueChoice( const char *pChoiceString )
{
	CUtlSymbolLarge symbol = g_pDataModel->GetSymbol( pChoiceString );
	m_Choices[0]->SetValue<CUtlSymbolLarge>( "string", symbol );
}


//-----------------------------------------------------------------------------
// Gets the choices
//-----------------------------------------------------------------------------
const char *CDmeEditorBoolChoicesInfo::GetFalseChoiceString( ) const
{
	return GetChoiceString( 0 );
}

const char *CDmeEditorBoolChoicesInfo::GetTrueChoiceString( ) const
{
	return GetChoiceString( 1 );
}


//-----------------------------------------------------------------------------
//
// Constructor
//
//-----------------------------------------------------------------------------
