//========= Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side default physgun launch velocity.
//
// IPlayerPickupVPhysics::PhysGunLaunchVelocity (player_pickup.h) calls
// Pickup_DefaultPhysGunLaunchVelocity, so every client DLL that links a class
// implementing the interface (C_BreakableProp, C_PhysicsProp, ...) needs a definition.
// Portal 2 defines it in game/shared/portal2/player_pickup.cpp; games without a
// client-side pickup implementation (TF2, HL2) list this unit instead.
// The physcannon force rules stay on the server (game/server/player_pickup.cpp).
//
//=============================================================================//
#include "cbase.h"
#include "player_pickup.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Vector Pickup_DefaultPhysGunLaunchVelocity( const Vector &vecForward, float flMass )
{
	return vecForward * flMass;
}
