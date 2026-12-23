//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "damagemodifier.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// ENABLE_DAMAGE_MODIFIERS adds CBaseEntity::m_DamageModifiers. Without it (every SFM game DLL
// today) a modifier still tracks its target and scale, but is not linked into the entity, so it
// has no effect on damage. One implementation either way: only the list link is conditional.
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDamageModifier::CDamageModifier()
{
	m_flModifier = 1;
	m_bDoneToMe = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDamageModifier::AddModifierToEntity( CBaseEntity *pEntity )
{
	RemoveModifier();

#if defined(ENABLE_DAMAGE_MODIFIERS)
	pEntity->m_DamageModifiers.AddToTail( this );
#endif
	m_hEnt = pEntity;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDamageModifier::RemoveModifier()
{
	if ( m_hEnt.Get() )
	{
#if defined(ENABLE_DAMAGE_MODIFIERS)
		m_hEnt->m_DamageModifiers.FindAndRemove( this );
#endif
		m_hEnt = 0;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDamageModifier::SetModifier( float flScale )
{
	m_flModifier = flScale;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
float CDamageModifier::GetModifier() const
{
	return m_flModifier;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CBaseEntity* CDamageModifier::GetCharacter() const
{
	return m_hEnt.Get();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDamageModifier::SetDoneToMe( bool bDoneToMe )
{
	m_bDoneToMe = bDoneToMe;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CDamageModifier::IsDamageDoneToMe() const
{
	return m_bDoneToMe;
}
