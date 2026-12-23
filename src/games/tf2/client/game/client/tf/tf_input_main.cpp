//========= Copyright © 1996-2001, Valve LLC, All rights reserved. ============
//
// Purpose: TF2 specific input handling
//
// $NoKeywords: $
//=============================================================================
#include "cbase.h"
#include "kbutton.h"
#include "input.h"
#ifdef SFM_TF_GAME
#include "weapon_input.h"
#endif

#ifdef SFM_TF_GAME
extern "C" int SfmCloseTfLoadout();	// backpack.cpp
extern void SfmBeginTfGame();		// backpack.cpp

static kbutton_t in_inspect;
int g_nSfmTfInspectPresses = 0;	// Game Mode hooks trace (sfm_tf_game_mode_hooks.cpp)
static void IN_InspectDown( const CCommand &args ) { ++g_nSfmTfInspectPresses; KeyDown( &in_inspect, args[1] ); }
static void IN_InspectUp( const CCommand &args ) { KeyUp( &in_inspect, args[1] ); }
static ConCommand startinspect( "+inspect", IN_InspectDown, "Inspect the active TF weapon" );
static ConCommand endinspect( "-inspect", IN_InspectUp, "Lower the inspected TF weapon" );

// Editor Game Mode enter/leave (in_mouse.cpp SfmGameMouse).
static void SfmTfGameModeInput( bool bEnable )
{
	if ( bEnable )
	{
		SfmBeginTfGame();
	}
	else
	{
		KeyUp( &in_inspect, NULL );
		SfmCloseTfLoadout();
	}
}
#endif

//-----------------------------------------------------------------------------
// Purpose: TF Input interface
//-----------------------------------------------------------------------------
class CTFInput : public CInput
{
public:
#ifdef SFM_TF_GAME
	CTFInput()
	{
		IN_RegisterGameButton( SfmTf::InspectButton, &in_inspect );
		IN_RegisterGameModeHook( SfmTfGameModeInput );
	}
#endif
};

static CTFInput g_Input;

// Expose this interface
IInput *input = ( IInput * )&g_Input;

