//======= Copyright (c) 1996-2009, Valve Corporation, All rights reserved. ======
//
//===============================================================================

#include "cbase.h"
#include "MovieDoc.h"
#include "KeyValues.h"
#include "vgui_controls/Panel.h"
#include "toolviewportpage.h"
#include "ViewPortArea.h"
#include "FileSystem.h"
#include "tier0/icommandline.h"
#include "toolutils/enginetools_int.h"
#include "const.h"
#include "engine/ivmodelinfo.h"
#include "engine/ienginetrace.h"
#include "engine/ivdebugoverlay.h"
#include "iclientrenderable.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/itexture.h"
#include "materialsystem/icolorcorrection.h"
#include "engine/ivmodelinfo.h"
#include "engine/iclientleafsystem.h"
#include "studio.h"
#include "moviemaker.h"
#include "DmePuppet.h"
#include "tools/bonelist.h"
#include "vgui/ivgui.h"
#include "vgui/IInput.h"
#include "vgui_controls/menu.h"
#include "vgui_controls/messagebox.h"
#include "vgui/ISurface.h"
#include "toolframework/ienginetool.h"
#include "datamodel/idatamodel.h"
#include "toolutils/attributeelementchoicelist.h"
#include "datamodel/dmelement.h"
#include "ienginevgui.h"
#include "moviemaker.h"
#include "cdll_int.h"
#include "vgui/isurface.h"
#include "movieobjects/dmebookmark.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "movieobjects/dmetimeframe.h"
#include "movieobjects/dmecamera.h"
#include "movieobjects/dmetransform.h"
#include "movieobjects/dmegamemodel.h"
#include "movieobjects/dmesound.h"
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmematerialoverlayfxclip.h"
#include "movieobjects/dmeexpressionoperator.h"
#include "movieobjects/dmematerial.h"
#include "movieobjects/dmeanimationset.h"
#include "sfmobjects/dmeprojectedlight.h"
#include "dmeparticlesystem.h"
#include "dmegametempent.h"
#include "dmegamecommand.h"
#include "dmegameparticlesystem.h"
#include "bitmap/TGALoader.h"
#include "bitmap/TGAWriter.h"
#include "ifm_dragdrop.h"
#include "vstdlib/random.h"
#include "icliententity.h"
#include "iserverentity.h"
#include "toolframework/itoolframework.h"
#include "clipeditorstoryboardpage.h"
#include "clipeditortimelinepage.h"
#include "dmetransformpath.h"
#include "tier1/strtools.h"
#include "tier2/tier2.h"
#include "materialsystem/imaterialvar.h"
#include "dme_controls/dmecontrols.h"
#include "movieobjects/dmetimeselection.h"
#include "movieobjects/dmerig.h" // SFM: CollectRigsOnAnimationSet (PrepareMocap 0x297370 +0x146)
#include "dmepuppet.h" // SFM: lane copy (3-arg ctor), must come before any donor include of it
#include "dmepuppetcollide.h"
#include "AnimationSetEditor.h"
#include "sfm_utils.h"
#include "midiutils.h"
#include "soundemittersystem/isoundemittersystembase.h"
#include "movielayoff.h"
#include "sfm_poisson.h"
#include "createsfmanimation.h"
#include "ipreviewchangedlistener.h"
#include "renderparm.h"
#include "bitmap/floatbitmap.h"
#include "mathlib/halton.h"
#include "engine/SndInfo.h"
#include "shaderapi/ishaderapi.h"
#include "comiccreator/comicbookcontroller.h"
#include "soundchars.h"
#include "SetProgressiveRefinementDialog.h"
#include "sfmobjects/sfmanimationsetutils.h"
#include "tier2/fileutils.h"
#include "movieobjects/dmeusersettings.h"
#include "qtremotematerial.h"
#include "videocachectrl.h"
#include "tier0/stacktools.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// DECOMP: soft
// SFM: CDmeFilmClip::GetScene() lost the bCreateIfNull argument; the no-arg version is the folded 0x4bc1f0
// (soft name shared with animation_logic/animsetutils4.cpp).
class SoftRigHandleOwner : public CDmeFilmClip
{
public:
	CDmeDag *Unk_4bc1f0() const;
};
// DECOMP: endsoft
// DECOMP: soft
// SFM: stock 0x8bac0, MatrixInvert variant for scaled matrices (callers 0x29ccb0+0x2fa, 0x29d0c0, 0x299040)
void MatrixInvertWithScale( const matrix3x4_t &in, matrix3x4_t &out );
// SFM: stock 0x1a0680, VectorITransform variant for scaled matrices (RecordBaseFlex 0x290040 +0xb2; name from controller_qt)
void VectorInverseTransformWithScale( const Vector &point, const matrix3x4_t &matrix, Vector &out );
// DECOMP: endsoft
#include "ifmtool_vslots_soft.h"	// SFM: CIFMTool vftable differs from the donor
#define SFM_GetScene( pClip ) ( ( ( SoftRigHandleOwner * )( CDmeFilmClip * )( pClip ) )->Unk_4bc1f0() )

#define IFM_SNAP_SOUND "tools/ifm/ifm_snap.wav"

using namespace vgui;
bool IsFilmClipFlag_a75d0( CDmElement *pElement );	// hard fact 0xa75d0
