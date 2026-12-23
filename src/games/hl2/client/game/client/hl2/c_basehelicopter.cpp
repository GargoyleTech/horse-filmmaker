//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "c_basehelicopter.h"
#include "proxyentity.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "KeyValues.h"

#include "imaterialproxydict.h"
#include "sfm_material_state.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( C_BaseHelicopter, DT_BaseHelicopter, CBaseHelicopter )
	RecvPropTime( RECVINFO( m_flStartupTime ) ),
END_RECV_TABLE()


C_BaseHelicopter::C_BaseHelicopter()
{
}


//-----------------------------------------------------------------------------
// Chopper blade fade-in time
//-----------------------------------------------------------------------------
#define FADE_IN_TIME	2.0f


//-----------------------------------------------------------------------------
// Fade of the blades when the chopper starts up, for the shared HeliBlade
// material proxy (game/client/sfm/game_material_proxies.cpp).
//-----------------------------------------------------------------------------
class CHeliMaterialStateSource : public CSfmMaterialStateSource
{
public:
	virtual bool GetHeliBladeFade( C_BaseEntity *pEnt, float &flFadeIn )
	{
		C_BaseHelicopter *pHeli = dynamic_cast< C_BaseHelicopter * >( pEnt );
		if ( !pHeli )
			return false;

		flFadeIn = clamp( ( gpGlobals->curtime - pHeli->StartupTime() ) / FADE_IN_TIME, 0.0f, 1.0f );
		return true;
	}
};
static CHeliMaterialStateSource s_HeliMaterialStateSource;

