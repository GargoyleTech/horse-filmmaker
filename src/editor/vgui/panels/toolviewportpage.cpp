//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "MovieDoc.h"
#include "moviemaker.h"
#include "compat/ClipEditorTimelinePage.h"
#include "moviemaker.h" // SFM: lane copies of donor headers, must precede the donor headers that include them
#include "ToolViewportPage.h"
#include "vgui/ISurface.h"
#include "vgui_controls/PropertySheet.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;



//-----------------------------------------------------------------------------
//
// Version of the tool viewport which is in a tool window
//
//-----------------------------------------------------------------------------
CToolViewportPage::CToolViewportPage( Panel *parent, const char *panelName ) :
	BaseClass( parent, panelName, false )
{
	// SFM: no g_pViewport store (ctor 0x30b680 ends with LoadControlSettings only)
	LoadControlSettings( "resource/BxViewport.res" );
}

CToolViewportPage::~CToolViewportPage()
{
	// SFM: no g_pViewport reset here (??_G 0x30b760 only restores the vftable and calls ??1CToolViewportBase)
}

void MovieMaker_GetViewport( bool& enabled, int& x, int& y, int& w, int& h )
{
	if ( g_pMovieMaker->IsFullscreen() )
	{
		enabled = true;
		x = y = 0;
		surface()->GetScreenSize( w, h );
		return;
	}

	enabled = false;
	x = y = w = h = 0;

	CToolViewportPage *g_pViewport = g_pMovieMaker->GetViewport();
	if ( !g_pViewport )
		return;

	if ( g_pViewport->GetParent() )
	{
		PropertySheet *sheet = dynamic_cast< PropertySheet * >( g_pViewport->GetParent() );

		enabled = true;
		if ( sheet && sheet->GetActivePage() == g_pViewport )
		{
			int screenw, screenh;
			surface()->GetScreenSize( screenw, screenh );

			g_pViewport->GetEngineBounds( x, y, w, h );

			y = screenh - ( y + h );
		}
		else
		{
			// HACK HACK:  Passing in all zeros, even with enabled = true, causes the engine to render full screen!!!
			// This draws a single pixel in the lower left corner of the screen.  Should fix this!!!
			y = 1;
			w = 1;
			h = 1;
		}
	}
}