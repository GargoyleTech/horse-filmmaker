#undef PropertySheet
#undef MessageBox
#include "vgui/VGUI.h"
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

#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "engine/ivmodelrender.h"
#include "ivrenderview.h"
#include "vphysics_interface.h"
#include "ienginevgui.h"
#include "engine/ivdebugoverlay.h"
#include "tier0/memdbgon.h"
extern IVModelInfoClient *modelinfoclient;
extern IVModelRender *modelrender;
extern IVRenderView *render;
extern IPhysicsSurfaceProps* physprops;
extern class IVEngineClient *engineClient;
extern CreateInterfaceFn g_pToolsFactory;
extern CIFMTool *g_pMovieMaker;
extern CIFMTool *g_pIFMTool;
CIFMTool::CIFMTool( const char *panelName ) :
	CBaseToolSystem( panelName ),
	m_HDRMode( HDR_TYPE_NONE ),
	m_bAutoKeyBookmarksModeEnabled( false ),
	m_bPlaybackHeadFixed( false ),
	m_pAnimationSetController( NULL )
{
	m_CachedWorldToScreenMatrix.Identity();

	m_bTransformBeingDragged = false;
	m_bCreatedInitialDoc = false;

	m_pDoc = NULL;
	m_bRenderingOffscreenSamples = false;

	SetPaintEnabled(false);
	SetPaintBorderEnabled(false);

	AddActionSignalTarget( this );
	
	SetupUISettings();
	CDmeUserSettings::SharedUserSettings()->AddUserSettingsChangedListener( this );
}
void CIFMTool::SetupUISettings()
{
	CDmeUserSettings::InitSettingsValue( "uiSettings\\toolWindowStickyEdges", true );
	CDmeUserSettings::InitSettingsValue( "uiSettings\\animationSetOverlayBackground", Color( 0, 0, 0, 192 ) );

	CDmeUserSettings::InitSettingsValue( "uiSettings\\standardColors\\color1", Color( 0, 0, 0, 128 ) );
	CDmeUserSettings::InitSettingsValue( "uiSettings\\standardColors\\color2", Color( 194, 120, 0, 128 ) );
	CDmeUserSettings::InitSettingsValue( "uiSettings\\standardColors\\color3", Color( 255, 0, 100, 128 ) );
	CDmeUserSettings::InitSettingsValue( "uiSettings\\standardColors\\color4", Color( 200, 200, 255, 128 ) );
	CDmeUserSettings::InitSettingsValue( "uiSettings\\standardColors\\color5", Color( 255, 255, 255, 128 ) );
}
// IToolSystem secondary table in Win32 ifm.dll at RVA 0xaeb01c. This
// concrete host uses existing named fields so offsets follow the AMD64 ABI.
class CNativeIFMTool final : public CIFMTool
{
public:
    explicit CNativeIFMTool(const char *name) : CIFMTool(name) {}
    void SFM_Unknown_ToolSlot46(bool input, bool fullscreen) override { SetMode(input,fullscreen); }
    bool SFM_Unknown_ToolSlot47() override { return IsFullscreen(); }
    bool SFM_Unknown_ToolSlot48() override { return IsGameInputEnabled(); }
    void SFM_Unknown_ToolSlot49(bool enabled) override { EnableFullscreenToolMode(enabled); }
    bool SFM_Unknown_ToolSlot50() override { return IsActiveTool(); }
    bool SFM_Unknown_ToolSlot51() override {
        CMovieDoc *doc=GetDocument();
        return doc && doc->IsLayingOffMovie();
    }
};
static_assert(sizeof(CNativeIFMTool)==sizeof(CIFMTool), "tool storage changed");
void CreateTools()
{
	g_pMovieMaker = g_pIFMTool = new CNativeIFMTool( "#CIFMTool" );
}
