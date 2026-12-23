//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Material proxies that game assets (TF2 player, weapon, cosmetic and
// building models; HL2 vortigaunt and helicopter; Portal 2 cores and floor
// buttons) need in every game. One implementation is registered by every
// client DLL, so a model renders the same whichever game the session runs in.
//
// Entity state comes from CSfmMaterialStateSource (sfm_material_state.h); each
// game describes its own entities there. See that header for the rules on
// unbound (recorded puppet) draws and neutral values.
//
//=============================================================================

#include "cbase.h"
#include "sfm_material_state.h"
#include "functionproxy.h"
#include "proxyentity.h"
#include "c_baseviewmodel.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include "materialsystem/materialsystemutil.h"
#include "mathlib/vmatrix.h"
#include "tier1/KeyValues.h"
#include "imaterialproxydict.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// State source registry
//-----------------------------------------------------------------------------
static CSfmMaterialStateSource *&SfmMaterialStateHead()
{
	static CSfmMaterialStateSource *s_pHead = NULL;
	return s_pHead;
}

CSfmMaterialStateSource::CSfmMaterialStateSource()
{
	m_pNext = SfmMaterialStateHead();
	SfmMaterialStateHead() = this;
}

CSfmMaterialStateSource::~CSfmMaterialStateSource()
{
	for ( CSfmMaterialStateSource **ppLink = &SfmMaterialStateHead(); *ppLink; ppLink = &( *ppLink )->m_pNext )
	{
		if ( *ppLink == this )
		{
			*ppLink = m_pNext;
			break;
		}
	}
}

CSfmMaterialStateSource *CSfmMaterialStateSource::First()
{
	return SfmMaterialStateHead();
}

namespace
{

// The first source that answers wins. Games register at most a few sources.
template < typename Query >
bool AskSources( Query query )
{
	for ( CSfmMaterialStateSource *pSource = CSfmMaterialStateSource::First(); pSource; pSource = pSource->Next() )
	{
		if ( query( pSource ) )
			return true;
	}
	return false;
}

// Unlike CResultProxy::BindArgToEntity this accepts a NULL bind argument and a
// renderable without an IClientUnknown (model panels, recorded puppets).
C_BaseEntity *BoundEntity( void *pArg )
{
	IClientRenderable *pRenderable = static_cast< IClientRenderable * >( pArg );
	IClientUnknown *pUnknown = pRenderable ? pRenderable->GetIClientUnknown() : NULL;
	return pUnknown ? pUnknown->GetBaseEntity() : NULL;
}

IMaterialVar *FindOptionalVar( IMaterial *pMaterial, const char *pName )
{
	bool bFound = false;
	IMaterialVar *pVar = pMaterial->FindVar( pName, &bFound, false );
	return bFound ? pVar : NULL;
}

//-----------------------------------------------------------------------------
// Result proxy whose OnBind only runs for a bound entity.
//-----------------------------------------------------------------------------
class CEntityResultProxy : public CResultProxy
{
public:
	virtual void OnBind( void *pArg )
	{
		C_BaseEntity *pEnt = BoundEntity( pArg );
		if ( pEnt && m_pResult )
			OnBindEntity( pEnt );
	}

protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt ) = 0;

	void SetColorResult( const Vector &vecColor )
	{
		m_pResult->SetVecValue( vecColor.x, vecColor.y, vecColor.z );
	}
};

//-----------------------------------------------------------------------------
// Entity result proxy whose neutral value is a scalar 0, written at Init. TF
// player and weapon VMTs ship small non-zero values in these result vars (the
// burn overlay's $detailblendfactor), and unbound draws never overwrite them,
// so without this every recorded puppet showed a faint overlay.
//-----------------------------------------------------------------------------
class CZeroNeutralResultProxy : public CEntityResultProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		if ( !CResultProxy::Init( pMaterial, pKeyValues ) || !m_pResult )
			return false;
		SetFloatResult( 0.0f );
		return true;
	}
};

//=============================================================================
// Team Fortress 2
//=============================================================================

//-----------------------------------------------------------------------------
// Spy cloak: spy_invis (player skins), Invis (items), weapon_invis (weapons).
// Neutral: not cloaked; the tint keeps its value.
//-----------------------------------------------------------------------------
class CCloakProxy : public IMaterialProxy
{
public:
	CCloakProxy() : m_pCloakFactor( NULL ), m_pCloakTint( NULL ) {}

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		m_pCloakFactor = FindOptionalVar( pMaterial, "$cloakfactor" );
		m_pCloakTint = FindOptionalVar( pMaterial, "$cloakColorTint" );
		return m_pCloakFactor != NULL;
	}

	virtual void OnBind( void *pArg )
	{
		C_BaseEntity *pEnt = BoundEntity( pArg );
		if ( !pEnt )
			return;

		float flLevel = 0.0f;
		Vector vecTint;
		if ( AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetCloak( pEnt, flLevel, vecTint ); } ) )
		{
			m_pCloakFactor->SetFloatValue( flLevel );
			if ( m_pCloakTint )
				m_pCloakTint->SetVecValue( vecTint.x, vecTint.y, vecTint.z );
			return;
		}
		m_pCloakFactor->SetFloatValue( 0.0f );
	}

	virtual IMaterial *GetMaterial() { return m_pCloakFactor ? m_pCloakFactor->GetOwningMaterial() : NULL; }
	virtual void Release() { delete this; }

private:
	IMaterialVar *m_pCloakFactor;
	IMaterialVar *m_pCloakTint;
};
EXPOSE_MATERIAL_PROXY( CCloakProxy, spy_invis );
typedef CCloakProxy CItemCloakProxy;
EXPOSE_MATERIAL_PROXY( CItemCloakProxy, Invis );
typedef CCloakProxy CWeaponCloakProxy;
EXPOSE_MATERIAL_PROXY( CWeaponCloakProxy, weapon_invis );

//-----------------------------------------------------------------------------
// vm_invis: first-person view model cloak. Neutral: not cloaked.
//-----------------------------------------------------------------------------
class CViewModelCloakProxy : public IMaterialProxy
{
public:
	CViewModelCloakProxy() : m_pCloakFactor( NULL ) {}

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		m_pCloakFactor = FindOptionalVar( pMaterial, "$cloakfactor" );
		return m_pCloakFactor != NULL;
	}

	virtual void OnBind( void *pArg )
	{
		C_BaseEntity *pEnt = BoundEntity( pArg );
		if ( !pEnt )
			return;

		float flLevel = 0.0f;
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetViewModelCloak( pEnt, flLevel ); } );
		m_pCloakFactor->SetFloatValue( flLevel );
	}

	virtual IMaterial *GetMaterial() { return m_pCloakFactor ? m_pCloakFactor->GetOwningMaterial() : NULL; }
	virtual void Release() { delete this; }

private:
	IMaterialVar *m_pCloakFactor;
};
EXPOSE_MATERIAL_PROXY( CViewModelCloakProxy, vm_invis );

//-----------------------------------------------------------------------------
// BurnLevel: neutral 0 (not burning).
//-----------------------------------------------------------------------------
class CBurnLevelProxy : public CZeroNeutralResultProxy
{
protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		float flLevel = 0.0f;
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetBurnLevel( pEnt, flLevel ); } );
		SetFloatResult( flLevel );
	}
};
EXPOSE_MATERIAL_PROXY( CBurnLevelProxy, BurnLevel );

//-----------------------------------------------------------------------------
// InvulnLevel: neutral 0 (not invulnerable).
//-----------------------------------------------------------------------------
class CInvulnLevelProxy : public CZeroNeutralResultProxy
{
protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		float flLevel = 0.0f;
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetInvulnLevel( pEnt, flLevel ); } );
		SetFloatResult( flLevel );
	}
};
EXPOSE_MATERIAL_PROXY( CInvulnLevelProxy, InvulnLevel );

//-----------------------------------------------------------------------------
// YellowLevel: neutral (1,1,1). Some HWM head materials declare the result as
// a scalar zero and copy it into $color2 with an Equals proxy, which would
// bake black before the first entity bind, so Init writes the neutral value.
//-----------------------------------------------------------------------------
class CYellowLevelProxy : public CEntityResultProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		if ( !CResultProxy::Init( pMaterial, pKeyValues ) || !m_pResult )
			return false;
		SetColorResult( Vector( 1.0f, 1.0f, 1.0f ) );
		return true;
	}

protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		Vector vecColor( 1.0f, 1.0f, 1.0f );
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetYellowLevel( pEnt, vecColor ); } );
		SetColorResult( vecColor );
	}
};
EXPOSE_MATERIAL_PROXY( CYellowLevelProxy, YellowLevel );

//-----------------------------------------------------------------------------
// ItemTintColor: neutral (0,0,0) = unpainted; SelectFirstIfNonZero then picks
// the VMT's $colortint_base.
//-----------------------------------------------------------------------------
class CItemTintProxy : public CEntityResultProxy
{
protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		Vector vecColor( 0.0f, 0.0f, 0.0f );
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetItemTint( pEnt, vecColor ); } );
		SetColorResult( vecColor );
	}
};
EXPOSE_MATERIAL_PROXY( CItemTintProxy, ItemTintColor );

//-----------------------------------------------------------------------------
// SelectFirstIfNonZero: result = srcVar1 if any component is non-zero, else
// srcVar2. A pure function of material vars; it also runs for unbound draws,
// except that it never overwrites a puppet's $color2 (the editor's
// PuppetMaterials sets $color2 itself).
//-----------------------------------------------------------------------------
class CSelectFirstIfNonZeroProxy : public CFunctionProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		return CFunctionProxy::Init( pMaterial, pKeyValues ) && m_pSrc2;
	}

	virtual void OnBind( void *pArg )
	{
		if ( !BoundEntity( pArg ) && !Q_stricmp( m_pResult->GetName(), "$color2" ) )
			return;

		if ( m_pSrc1->GetType() == MATERIAL_VAR_TYPE_VECTOR )
		{
			float flValue[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			m_pSrc1->GetVecValue( flValue, clamp( m_pSrc1->VectorSize(), 1, 4 ) );
			bool bNonZero = flValue[0] != 0.0f || flValue[1] != 0.0f || flValue[2] != 0.0f || flValue[3] != 0.0f;
			m_pResult->CopyFrom( bNonZero ? m_pSrc1 : m_pSrc2 );
		}
		else
		{
			IMaterialVar *pSource = m_pSrc1->GetFloatValue() != 0.0f ? m_pSrc1 : m_pSrc2;
			SetFloatResult( pSource->GetFloatValue() );
		}
	}
};
EXPOSE_MATERIAL_PROXY( CSelectFirstIfNonZeroProxy, SelectFirstIfNonZero );

//-----------------------------------------------------------------------------
// ModelGlowColor: neutral (1,1,1) = no crit glow.
//-----------------------------------------------------------------------------
class CModelGlowColorProxy : public CEntityResultProxy
{
protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		Vector vecColor( 1.0f, 1.0f, 1.0f );
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetModelGlowColor( pEnt, vecColor ); } );
		SetColorResult( vecColor );
	}
};
EXPOSE_MATERIAL_PROXY( CModelGlowColorProxy, ModelGlowColor );

//-----------------------------------------------------------------------------
// CustomSteamImageOnModel: a bound entity always draws the VMT's own texture,
// so a texture another draw of the shared VMT left never leaks. Unbound draws
// (recorded puppets) keep the texture the editor set. WeaponSkin, the War
// Paint variant, is registered by sfm_weapon_paint.cpp.
//-----------------------------------------------------------------------------
class CCustomImageProxy : public IMaterialProxy
{
public:
	CCustomImageProxy() : m_pBaseTexture( NULL ) {}

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		m_pBaseTexture = FindOptionalVar( pMaterial, "$basetexture" );
		if ( !m_pBaseTexture )
			return false;
		RememberOriginal();
		return true;
	}

	virtual void OnBind( void *pArg )
	{
		// During async loading the var can still be a string.
		if ( !m_pBaseTexture->IsTexture() || !BoundEntity( pArg ) )
			return;
		ITexture *pOriginal = m_Original;
		if ( !pOriginal )
			RememberOriginal();
		else if ( m_pBaseTexture->GetTextureValue() != pOriginal )
			m_pBaseTexture->SetTextureValue( pOriginal );
	}

	virtual IMaterial *GetMaterial() { return m_pBaseTexture ? m_pBaseTexture->GetOwningMaterial() : NULL; }
	virtual void Release() { delete this; }

private:
	void RememberOriginal()
	{
		if ( !m_pBaseTexture->IsTexture() )
			return;
		ITexture *pTexture = m_pBaseTexture->GetTextureValue();
		if ( !IsErrorTexture( pTexture ) )
			m_Original.Init( pTexture );
	}

	IMaterialVar *m_pBaseTexture;
	CTextureReference m_Original;
};
EXPOSE_MATERIAL_PROXY( CCustomImageProxy, CustomSteamImageOnModel );

//-----------------------------------------------------------------------------
// AnimatedWeaponSheen / AnimateWeaponSheen: killstreak sheen. Matches SDK
// CProxyAnimatedWeaponSheen::RunNoProxy; the legacy shader has no killstreak
// pass and some materials omit individual parameters.
//-----------------------------------------------------------------------------
class CWeaponSheenProxy : public IMaterialProxy
{
public:
	CWeaponSheenProxy() : m_pMaterial( NULL ), m_pTint( NULL ), m_pFrame( NULL ), m_pIndex( NULL ) {}

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		m_pMaterial = pMaterial;
		m_pTint = FindOptionalVar( pMaterial, "$sheenmaptint" );
		m_pIndex = FindOptionalVar( pMaterial, "$sheenindex" );
		m_pFrame = FindOptionalVar( pMaterial, pKeyValues->GetString( "animatedtextureframenumvar", "$sheenmapmaskframe" ) );
		Reset();
		return true;
	}

	virtual void OnBind( void *pArg )
	{
		if ( BoundEntity( pArg ) )
			Reset();
	}

	virtual IMaterial *GetMaterial() { return m_pMaterial; }
	virtual void Release() { delete this; }

private:
	void Reset()
	{
		if ( m_pTint )
			m_pTint->SetVecValue( 0.0f, 0.0f, 0.0f );
		if ( m_pFrame )
			m_pFrame->SetIntValue( 0 );
		if ( m_pIndex )
			m_pIndex->SetIntValue( 0 );
	}

	IMaterial *m_pMaterial;
	IMaterialVar *m_pTint;
	IMaterialVar *m_pFrame;
	IMaterialVar *m_pIndex;
};
EXPOSE_MATERIAL_PROXY( CWeaponSheenProxy, AnimatedWeaponSheen );
typedef CWeaponSheenProxy CWeaponSheenAltProxy;
EXPOSE_MATERIAL_PROXY( CWeaponSheenAltProxy, AnimateWeaponSheen );

//-----------------------------------------------------------------------------
// CommunityWeapon: neutral 0.
//-----------------------------------------------------------------------------
class CCommunityWeaponProxy : public CZeroNeutralResultProxy
{
protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		bool bCommunity = false;
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->IsCommunityWeapon( pEnt, bCommunity ); } );
		m_pResult->SetIntValue( bCommunity ? 1 : 0 );
	}
};
EXPOSE_MATERIAL_PROXY( CCommunityWeaponProxy, CommunityWeapon );

//-----------------------------------------------------------------------------
// StickybombGlowColor: neutral (1,1,1).
//-----------------------------------------------------------------------------
class CStickybombGlowProxy : public CEntityResultProxy
{
protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		Vector vecColor( 1.0f, 1.0f, 1.0f );
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetStickybombGlowColor( pEnt, vecColor ); } );
		SetColorResult( vecColor );
	}
};
EXPOSE_MATERIAL_PROXY( CStickybombGlowProxy, StickybombGlowColor );

//-----------------------------------------------------------------------------
// BuildingRescueLevel: scrolling metal trace on the Rescue Ranger screen.
// Only the owner's own screen is driven; any other draw keeps the VMT value.
//-----------------------------------------------------------------------------
class CBuildingRescueLevelProxy : public CEntityResultProxy
{
public:
	CBuildingRescueLevelProxy() : m_flScrollRate( -0.1f ) {}

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		m_flScrollRate = pKeyValues->GetFloat( "screenScrollRate", -0.1f );
		return CResultProxy::Init( pMaterial, pKeyValues );
	}

protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		float flScale = 1.0f;
		if ( !AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetBuildingRescueScale( pEnt, flScale ); } ) )
			return;

		// Center the trace vertically and compress it as the owner runs out of metal.
		const float flScroll = gpGlobals->curtime * m_flScrollRate;
		VMatrix transform;
		MatrixBuildScale( transform, 1.0f, flScale, 1.0f );
		transform[0][3] = flScroll - floorf( flScroll );
		transform[1][3] = 0.5f * ( 1.0f - flScale );
		m_pResult->SetMatrixValue( transform );
	}

private:
	float m_flScrollRate;
};
EXPOSE_MATERIAL_PROXY( CBuildingRescueLevelProxy, BuildingRescueLevel );

//-----------------------------------------------------------------------------
// building_invis: buildings have no separate cloak fraction; they stay visible
// even while the engineer carrying one is cloaked.
//-----------------------------------------------------------------------------
class CBuildingCloakProxy : public CEntityResultProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		m_pResult = FindOptionalVar( pMaterial, "$cloakfactor" );
		m_ResultVecComp = -1;
		return m_pResult != NULL;
	}

protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt ) { m_pResult->SetFloatValue( 0.0f ); }
};
EXPOSE_MATERIAL_PROXY( CBuildingCloakProxy, building_invis );

//-----------------------------------------------------------------------------
// WheatlyEyeGlow (sapper): no speech state; the SDK's resting brightness.
//-----------------------------------------------------------------------------
class CSapperEyeProxy : public CEntityResultProxy
{
protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt ) { SetFloatResult( 0.4f ); }
};
EXPOSE_MATERIAL_PROXY( CSapperEyeProxy, WheatlyEyeGlow );

//-----------------------------------------------------------------------------
// StatTrak: no per-instance kill counter. Match the SDK's missing-score frame
// and its fixed view model illumination without inventing a score.
//-----------------------------------------------------------------------------
class CStatTrakDigitProxy : public CEntityResultProxy
{
protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt ) { SetFloatResult( 0.0f ); }
};
EXPOSE_MATERIAL_PROXY( CStatTrakDigitProxy, StatTrakDigit );

class CStatTrakIllumProxy : public CEntityResultProxy
{
protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		if ( dynamic_cast< C_BaseViewModel * >( pEnt->GetMoveParent() ) )
			SetFloatResult( 0.75f );
	}
};
EXPOSE_MATERIAL_PROXY( CStatTrakIllumProxy, StatTrakIllum );

//-----------------------------------------------------------------------------
// TeamTexture: $frame = render team - 2 (red 0, blue 1). Unassigned and
// spectator entities (team 0/1) and frames past the texture's last frame are
// clamped instead of selecting an invalid animation frame.
//-----------------------------------------------------------------------------
class CTeamTextureProxy : public CEntityMaterialProxy
{
public:
	CTeamTextureProxy() : m_pFrameVar( NULL ), m_pBaseTexture( NULL ) {}

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		m_pFrameVar = FindOptionalVar( pMaterial, "$frame" );
		m_pBaseTexture = FindOptionalVar( pMaterial, "$basetexture" );
		return true;
	}

	virtual void OnBind( C_BaseEntity *pEnt )
	{
		if ( !m_pFrameVar )
			return;

		int nFrame = MAX( pEnt->GetRenderTeamNumber() - 2, 0 );
		if ( m_pBaseTexture && m_pBaseTexture->IsTexture() )
		{
			ITexture *pTexture = m_pBaseTexture->GetTextureValue();
			if ( pTexture && !IsErrorTexture( pTexture ) )
				nFrame = MIN( nFrame, MAX( pTexture->GetNumAnimationFrames() - 1, 0 ) );
		}
		m_pFrameVar->SetIntValue( nFrame );
	}

	virtual IMaterial *GetMaterial() { return m_pFrameVar ? m_pFrameVar->GetOwningMaterial() : NULL; }

private:
	IMaterialVar *m_pFrameVar;
	IMaterialVar *m_pBaseTexture;
};
EXPOSE_MATERIAL_PROXY( CTeamTextureProxy, TeamTexture );

//-----------------------------------------------------------------------------
// ObjectPower: writes the material's "scale" input for any bound entity.
//-----------------------------------------------------------------------------
class CObjectPowerProxy : public CEntityResultProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		return CResultProxy::Init( pMaterial, pKeyValues ) && m_Factor.Init( pMaterial, pKeyValues, "scale", 1 );
	}

protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt ) { SetFloatResult( m_Factor.GetFloat() ); }

private:
	CFloatInput m_Factor;
};
EXPOSE_MATERIAL_PROXY( CObjectPowerProxy, ObjectPower );

//=============================================================================
// Half-Life 2 / Episodic
//=============================================================================

//-----------------------------------------------------------------------------
// VortEmissive: emissive lightning layer of the vortigaunt. Neutral 0 (green),
// the value Valve used for any non-vortigaunt (e.g. a ragdoll).
//-----------------------------------------------------------------------------
class CVortEmissiveProxy : public CEntityMaterialProxy
{
public:
	CVortEmissiveProxy() : m_pEmissiveStrength( NULL ), m_pDetailBlendStrength( NULL ) {}

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		m_pEmissiveStrength = FindOptionalVar( pMaterial, "$emissiveblendstrength" );
		if ( !m_pEmissiveStrength )
			return false;
		m_pDetailBlendStrength = FindOptionalVar( pMaterial, "$detailblendfactor" );
		return true;
	}

	virtual void OnBind( C_BaseEntity *pEnt )
	{
		float flBlend = 0.0f;
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetVortEmissive( pEnt, flBlend ); } );
		m_pEmissiveStrength->SetFloatValue( flBlend );
		if ( m_pDetailBlendStrength )
			m_pDetailBlendStrength->SetFloatValue( flBlend );
	}

	virtual IMaterial *GetMaterial() { return m_pEmissiveStrength ? m_pEmissiveStrength->GetOwningMaterial() : NULL; }

private:
	IMaterialVar *m_pEmissiveStrength;
	IMaterialVar *m_pDetailBlendStrength;
};
EXPOSE_MATERIAL_PROXY( CVortEmissiveProxy, VortEmissive );

//-----------------------------------------------------------------------------
// HeliBlade: rotor blades fade in (or out with "$fadeout") as a helicopter
// starts. Neutral: fully visible.
//-----------------------------------------------------------------------------
class CHeliBladeProxy : public CEntityMaterialProxy
{
public:
	CHeliBladeProxy() : m_pAlpha( NULL ), m_bFadeOut( false ) {}

	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		m_pAlpha = FindOptionalVar( pMaterial, "$alpha" );
		m_bFadeOut = pKeyValues->GetInt( "$fadeout", 0 ) != 0;
		pMaterial->SetMaterialVarFlag( MATERIAL_VAR_ALPHA_MODIFIED_BY_PROXY, true );
		return m_pAlpha != NULL;
	}

	virtual void OnBind( C_BaseEntity *pEnt )
	{
		float flFadeIn = 1.0f;
		if ( AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetHeliBladeFade( pEnt, flFadeIn ); } ) )
		{
			flFadeIn = clamp( flFadeIn, 0.0f, 1.0f );
			m_pAlpha->SetFloatValue( m_bFadeOut ? 1.0f - flFadeIn : flFadeIn );
			return;
		}
		m_pAlpha->SetFloatValue( 1.0f );
	}

	virtual IMaterial *GetMaterial() { return m_pAlpha ? m_pAlpha->GetOwningMaterial() : NULL; }

private:
	IMaterialVar *m_pAlpha;
	bool m_bFadeOut;
};
EXPOSE_MATERIAL_PROXY( CHeliBladeProxy, HeliBlade );

//=============================================================================
// Portal 2
//=============================================================================

//-----------------------------------------------------------------------------
// LightedFloorButton: neutral 0 (unlit).
//-----------------------------------------------------------------------------
class CLightedFloorButtonProxy : public CEntityResultProxy
{
protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		float flLight = 0.0f;
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetFloorButtonLight( pEnt, flLight ); } );
		SetFloatResult( flLight );
	}
};
EXPOSE_MATERIAL_PROXY( CLightedFloorButtonProxy, LightedFloorButton );

//-----------------------------------------------------------------------------
// LightedMouth: personality core / Wheatley / GLaDOS mouth light. Neutral 1
// (fully lit), also written at Init so unbound draws start from it.
//-----------------------------------------------------------------------------
class CLightedMouthProxy : public CEntityResultProxy
{
public:
	virtual bool Init( IMaterial *pMaterial, KeyValues *pKeyValues )
	{
		if ( !CResultProxy::Init( pMaterial, pKeyValues ) || !m_pResult )
			return false;
		SetFloatResult( 1.0f );
		return true;
	}

protected:
	virtual void OnBindEntity( C_BaseEntity *pEnt )
	{
		float flLight = 1.0f;
		AskSources( [&]( CSfmMaterialStateSource *pSource ) { return pSource->GetMouthLight( pEnt, flLight ); } );
		SetFloatResult( flLight );
	}
};
EXPOSE_MATERIAL_PROXY( CLightedMouthProxy, LightedMouth );

} // namespace
