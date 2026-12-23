// Soft view for 0x1d2b60 CAnimationSetEditor::OpenTreeViewContextMenu: SFM callees with no known names.
#pragma once
#include "movieobjects/dmeanimationset.h"
#include "movieobjects/dmecontrolgroup.h"
#include "movieobjects/dmedag.h"
#include "dme_controls/baseanimationseteditorcontroller.h"

// The SFM CAnimationSetControl (CAnimationSetEditor +0x264); hard names of its non-virtual members.
class CAnimationSetControl : public CBaseAnimationSetControl
{
public:
	void GetAnimationSetScriptList( CUtlVector< CUtlString > &scriptList );	// 0x1deda0
	bool AreMultipleTransformsSelected();										// 0x1e0390
	void GetSelectedDagNodes( CUtlVector< CDmeDag * > &dagList );				// 0x1e11b0
	void GetDagScriptList( CUtlVector< CUtlString > &scriptList );				// 0x1e1eb0
};

bool ContainsTransformControls( CDmeControlGroup *pGroup, bool bRecursive );	// 0x5cbf60

// DECOMP: soft
bool Unk_728df0();								// 0x728df0: clipboard holds animation sets that can be pasted
bool HasLockedRigs_72ee00( CDmeAnimationSet *pAnimSet );	// 0x72ee00
CDmeDag *Unk_003a3240( CDmeDag *pGameModel );	// 0x3a3240: the renderable dag of a game model (NULL when none)
class SoftAnimsetMocapSystem_25fa30
{
public:
	int FindAnimationSet_25fa30( CDmeAnimationSet *pAnimSet );	// 0x25fa30 (< 0 when the set is not driven)
};
extern SoftAnimsetMocapSystem_25fa30 *g_pAnimsetMocapSystem_f31d28;	// 0xf31d28
class SoftMocapDevices_f31d2c;
extern SoftMocapDevices_f31d2c *g_pMocapDevices_f31d2c;				// 0xf31d2c
int SixenseGetMaxControllers_25eff0();				// 0x25eff0
bool SixenseIsControllerEnabled_25f000( int i );	// 0x25f000
bool SixenseIsControllerInUse_25f660( int i );		// 0x25f660
class SoftAnimsetMocapDoc_276570
{
public:
	bool IsMocapActive_276570();	// 0x276570 (CMovieDoc, cached at CAnimationSetEditor +0x308)
};
// CDmeProjectedLight: draw-frustum flag (CDmaVar< bool > at +0x14c)
struct SoftProjectedLightFrustum_1d2b60
{
	char m_pad0[ 0x14c ];
	bool m_bDrawFrustum;
};
// DECOMP: endsoft
