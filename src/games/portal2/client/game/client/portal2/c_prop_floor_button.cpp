//===== Copyright © Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
//================================================================//

#include "cbase.h"
#include "c_props.h"
#include "functionproxy.h"
#include "imaterialproxydict.h"
#include "sfm_material_state.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


//
// Floor Button
//

class C_PropFloorButton : public C_DynamicProp
{
public:
	DECLARE_CLASS( C_PropFloorButton, C_DynamicProp );
	DECLARE_CLIENTCLASS();

	bool IsPressed();

	virtual void Spawn( void )
	{
		BaseClass::Spawn();
	}

private:
	CNetworkVar( bool, m_bButtonState );
};


bool C_PropFloorButton::IsPressed()
{
	return m_bButtonState;
}


//--------------------------------------------------------------------------------------------------------
// Floor button state for the shared LightedFloorButton material proxy
// (game/client/sfm/game_material_proxies.cpp). Valve lit the button whether or not it is pressed.
//--------------------------------------------------------------------------------------------------------
class CFloorButtonMaterialStateSource : public CSfmMaterialStateSource
{
public:
	virtual bool GetFloorButtonLight( C_BaseEntity *pEnt, float &flLight )
	{
		if ( !dynamic_cast< C_PropFloorButton * >( pEnt ) )
			return false;

		flLight = 1.0f;
		return true;
	}
};
static CFloorButtonMaterialStateSource s_FloorButtonMaterialStateSource;

//--------------------------------------------------------------------------------------------------------
void RecvProxy_ButtonStateChange( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	bool state = *((bool *)&pData->m_Value.m_Int);

	*(bool *)pOut = state;
}

IMPLEMENT_CLIENTCLASS_DT( C_PropFloorButton, DT_PropFloorButton, CPropFloorButton )

RecvPropInt( RECVINFO( m_bButtonState ), 0, RecvProxy_ButtonStateChange ),

END_RECV_TABLE()