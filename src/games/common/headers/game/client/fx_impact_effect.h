//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: the one "Impact" client effect and its Game Mode seam.
//
// Every game DLL registers exactly one "Impact" effect (fx_impact_effect.cpp, common), so effect
// dispatch never depends on link order and a recording replays the same impacts in every game.
// A Game Mode that has its own rules for which impacts are drawn (TF: same-team projectile hits,
// disguised spies) or extra feedback on a hit (TF: ricochet) installs an IImpactEffectGameHooks.
// With no hooks installed the effect is the stock HL2/Portal 2 behaviour.
//
//=============================================================================//
#ifndef FX_IMPACT_EFFECT_H
#define FX_IMPACT_EFFECT_H
#ifdef _WIN32
#pragma once
#endif

class CEffectData;
class C_BaseEntity;
class Vector;

abstract_class IImpactEffectGameHooks
{
public:
	// False when the Game Mode's rules say this impact is not drawn. pEntity is never NULL.
	virtual bool ShouldDrawImpact( const CEffectData &data, C_BaseEntity *pEntity ) = 0;
	// Called once Impact() reported a surface hit and the custom effects were drawn.
	virtual void OnImpactHit( const Vector &vecOrigin, int iDamageType ) = 0;
};

// One hooks object per client DLL; NULL restores the neutral behaviour.
void SetImpactEffectGameHooks( IImpactEffectGameHooks *pHooks );

#endif // FX_IMPACT_EFFECT_H
