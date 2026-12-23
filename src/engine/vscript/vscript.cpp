//========== Copyright © 2008, Valve Corporation, All rights reserved. ========
//
// Purpose:
//
//=============================================================================

#include "interface.h"
#include "vscript/ivscript.h"
#if VGM_ENABLED
#include "languages/gm/vgm/vgm.h"
#endif
#include "languages/squirrel/vsquirrel/vsquirrel.h"
#include "languages/lua/vlua/vlua.h"
#include "vstdlib/random.h"
#include "tier1/tier1.h"


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
class CScriptManager : public CTier1AppSystem<IScriptManager>
{
public:
	CScriptManager()
	{
	}

	IScriptVM *CreateVM( ScriptLanguage_t language )
	{
		IScriptVM *pVM = NULL;

		if ( language == SL_SQUIRREL )
		{
			pVM = ScriptCreateSquirrelVM();
		}
		else if ( language == SL_LUA )
		{
			pVM = ScriptCreateLuaVM();
		}
#if VGM_ENABLED
		else if ( language == SL_GAMEMONKEY )
		{
			pVM = ScriptCreateGameMonkeyVM();
		}
#endif

		AssertMsg( pVM, "Unknown script language\n" );
		if ( pVM )
		{
			pVM->Init();
			ScriptRegisterFunction( pVM, RandomFloat, "Generate a random floating point number within a range, inclusive" );
			ScriptRegisterFunction( pVM, RandomInt, "Generate a random integer within a range, inclusive" );
		}
		return pVM;
	}

	void DestroyVM( IScriptVM *p )
	{
		if ( p )
		{
			p->Shutdown();
			if ( p->GetLanguage() == SL_SQUIRREL )
			{
				ScriptDestroySquirrelVM( p );
			}
			else if ( p->GetLanguage() == SL_LUA )
			{
				ScriptDestroyLuaVM( p );
			}
#if VGM_ENABLED
			else if ( p->GetLanguage() == SL_GAMEMONKEY )
			{
				ScriptDestroyGameMonkeyVM( p );
			}
#endif
			else
				AssertMsg( 0, "Unknown script language\n" );
		}
	}
};

//-----------------------------------------------------------------------------
// Singleton
//-----------------------------------------------------------------------------
CScriptManager g_ScriptManager;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CScriptManager, IScriptManager, VSCRIPT_INTERFACE_VERSION, g_ScriptManager );


