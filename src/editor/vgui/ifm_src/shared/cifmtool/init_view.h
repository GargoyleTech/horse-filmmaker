// Local soft views for CIFMTool::Init (0x2cb030). Read-only use of other lanes' headers.
#pragma once
#include "tier1/utlvector.h"
#include "tier1/interface.h"
#include "vgui_controls/EditablePanel.h"
#include "ifmtool_cls/sfmtoolmanager.h"

class IParticleSystemQuery;
class ConVar;

#define INIT_V10( p ) virtual void p##0(); virtual void p##1(); virtual void p##2(); virtual void p##3(); virtual void p##4(); \
	virtual void p##5(); virtual void p##6(); virtual void p##7(); virtual void p##8(); virtual void p##9();
#define INIT_V100( p ) INIT_V10( p##0 ) INIT_V10( p##1 ) INIT_V10( p##2 ) INIT_V10( p##3 ) INIT_V10( p##4 ) \
	INIT_V10( p##5 ) INIT_V10( p##6 ) INIT_V10( p##7 ) INIT_V10( p##8 ) INIT_V10( p##9 )

// Hard-named classes whose generated headers do not declare these constructors.
class CAnimationSetControl
{
public:
	CAnimationSetControl();
	void *m_pad[ 0xc8 / 4 ];
};
class CToolViewportFullscreenPage : public vgui::EditablePanel
{
public:
	CToolViewportFullscreenPage( vgui::Panel *pParent, const char *pName );
	void *m_pad[ ( 0x2a4 - sizeof( vgui::EditablePanel ) ) / 4 ];
};
class CToolViewportPage : public vgui::EditablePanel
{
public:
	CToolViewportPage( vgui::Panel *pParent, const char *pName );
	void *m_pad[ ( 0x2a4 - sizeof( vgui::EditablePanel ) ) / 4 ];
};
class CClipEditorTimelinePage : public vgui::EditablePanel
{
public:
	CClipEditorTimelinePage( vgui::Panel *pParent, const char *pName );
	void *m_pad[ ( 0x3d8 - sizeof( vgui::EditablePanel ) ) / 4 ];
};
class CClipBrowserPage : public vgui::EditablePanel
{
public:
	CClipBrowserPage( vgui::Panel *pParent, const char *pName );
	void *m_pad[ ( 0x278 - sizeof( vgui::EditablePanel ) ) / 4 ];
};
class CDmePanel : public vgui::EditablePanel
{
public:
	CDmePanel( vgui::Panel *pParent, const char *pName, bool bComboBoxVisible );
	void SetDefaultEditorType( const char *pEditorType );
	void *m_pad[ ( 0x318 - sizeof( vgui::EditablePanel ) ) / 4 ];
};
class CFileListManager : public vgui::EditablePanel
{
public:
	CFileListManager( vgui::Panel *pParent );
	void *m_pad[ ( 0x29c - sizeof( vgui::EditablePanel ) ) / 4 ];
};
class CInfoPage : public vgui::EditablePanel
{
public:
	CInfoPage( vgui::Panel *pParent, const char *pName );
	void *m_pad[ ( 0x260 - sizeof( vgui::EditablePanel ) ) / 4 ];
};

void SetDmeBaseParticleSystemQuery( IParticleSystemQuery *pQuery );
bool PuppetCollision_Init();
extern CreateInterfaceFn g_pToolsFactory;

// DECOMP: soft
// The SFM animation set editor page (ctor 0x1d0de0).
class CSFMAnimSetEditorInit_Soft : public vgui::EditablePanel
{
public:
	CSFMAnimSetEditorInit_Soft( vgui::Panel *pParent, const char *pName, CAnimationSetControl *pController );	// 0x1d0de0
	void *m_pad[ ( 0x30c - sizeof( vgui::EditablePanel ) ) / 4 ];
};
class CAnimSetEditorInitVt_Soft
{
public:
	INIT_V100( A ) INIT_V100( B ) INIT_V10( C0 ) INIT_V10( C1 ) INIT_V10( C2 ) INIT_V10( C3 ) INIT_V10( C4 )
	virtual void C50(); virtual void C51(); virtual void C52(); virtual void C53(); virtual void C54(); virtual void C55(); virtual void C56(); virtual void C57();
	virtual void CreateToolsSubPanels_258();
};
// Comic pages: HasContextMenu at slot 259 (editor / templates) and 262 (page transport).
class CComicPageInitVt_Soft
{
public:
	INIT_V100( A ) INIT_V100( B ) INIT_V10( C0 ) INIT_V10( C1 ) INIT_V10( C2 ) INIT_V10( C3 ) INIT_V10( C4 )
	virtual void C50(); virtual void C51(); virtual void C52(); virtual void C53(); virtual void C54(); virtual void C55(); virtual void C56(); virtual void C57(); virtual void C58();
	virtual bool HasContextMenu_259();
	virtual void D0(); virtual void D1();
	virtual bool HasContextMenu_262();
};
class CComicBookControllerInit_Soft
{
public:
	void Unk_1020();										// 0x1020
	void CreatePages_3530();								// 0x3530
	CComicPageInitVt_Soft *GetEditorPage_3680();			// 0x3680
	CComicPageInitVt_Soft *GetPageTransportPage_3690();		// 0x3690
	CComicPageInitVt_Soft *GetTemplatesPage_36a0();			// 0x36a0
};
extern IParticleSystemQuery *g_pDmeParticleSystemQuery_e93fd0;	// 0xe93fd0
class CParticleSystemMgrInit_Soft
{
public:
	void DecommitTempMemory_5e3f20();						// 0x5e3f20 (thunk)
};
class IPhonemeExtractorInit_Soft
{
public:
	virtual void V0();
	virtual bool Init();
};
extern IPhonemeExtractorInit_Soft *sfm_phonemeextractor_effe64;	// 0xeffe64
void SetScriptInterfaceFactory_72f470( CreateInterfaceFn factory );	// 0x72f470 (CSFMScriptMgr::SetInterfaceFactory)
extern ConVar replay_editor_test_f326b8;					// 0xf326b8
bool Unk_163ab0();											// 0x163ab0
class CQGraphEditorWindowInit_Soft
{
public:
	void Unk_d6720();										// 0xd6720
	void Unk_d66a0();										// 0xd66a0
};
struct CQGraphEditorControllerInit_Soft
{
	void *m_pad[ 6 ];
	CQGraphEditorWindowInit_Soft *m_pWindow;				// +0x18
};
class CQSFMControllerInit_Soft
{
public:
	void RestoreApplicationState_9b010();					// 0x9b010
	CQGraphEditorControllerInit_Soft *GetGraphEditorController_5029b0();	// 0x5029b0
};
class SFMToolManagerInit_Soft
{
public:
	SFMToolManager::SFMToolInfo_t *Get( int i ) { return &m_ToolInfo[ i ]; }
	int Count() const { return m_ToolInfo.Count(); }
	CUtlVector< SFMToolManager::SFMToolInfo_t > m_ToolInfo;
};
class IMatHWConfigInit_Soft
{
public:
	INIT_V10( A ) INIT_V10( B )
	virtual void C0(); virtual void C1(); virtual void C2(); virtual void C3();
	virtual int GetDXSupportLevel_24();
};
class CIFMToolInit_Soft
{
public:
	void AddDocumentChangedListener_2c92d0( vgui::Panel *pPanel );	// 0x2c92d0
	void RegisterToolWindow_98ba90( vgui::PHandle h );	// 0x98ba90
};
// DECOMP: endsoft
