#include "cbase.h"
#include "MovieDoc.h"
#include "moviemaker.h"
#include "vgui/IPanel.h"
#include "vgui_controls/Panel.h"
#include "tier1/keyvalues.h"
#include "movieobjects/dmeclip.h"
#include "tier0/icommandline.h"
#include "toolutils/enginetools_int.h"
#include "datamodel/idatamodel.h"
#include "filesystem.h"

void CIFMTool::OnDocumentChanged(CMovieDoc *doc)
{
    CAppDisableUndoScopeGuard guard("CIFMTool::OnDocumentChanged", NOTIFY_CHANGE_OTHER | NOTIFY_CHANGE_TOPOLOGICAL);
    m_pDoc=doc;
    for (int i=m_ChangeListeners.Count()-1;i>=0;--i)
    {
        vgui::Panel *panel=m_ChangeListeners[i].Get();
        if (!panel)
        {
            m_ChangeListeners.Remove(i);
            continue;
        }
        KeyValues *kv=new KeyValues("DocumentChanged");
        kv->SetPtr("document",doc);
        vgui::ipanel()->SendMessage(panel->GetVPanel(),kv,0);
    }
}

bool CIFMTool::LoadDocument(const char *path)
{
    if (!path || !*path || !g_pDataModel || !g_pFileSystem || !enginetools)
        return false;
    if (m_pDoc)
    {
        if (m_pDoc->IsDirty() || m_pDoc->IsLayingOffMovie())
            return false;
        OnCloseNoSave();
        if (m_pDoc) return false;
    }
    CMovieDoc *doc=new CMovieDoc(path,false);
    if (!doc->IsValid() || !doc->GetCurrentMovie())
    {
        Warning("IFM failed to load session %s\n",path);
        doc->Release();
        return false;
    }
    OnDocumentChanged(doc);
    g_pDataModel->ClearUndo();
    doc->JumpToTime(doc->GetCurrentMovie()->GetStartTime());
    UpdateTitle(false);
    return true;
}

extern "C" bool IFM_LoadSession(const char *path)
{
    return g_pMovieMaker && g_pMovieMaker->LoadDocument(path);
}

extern "C" bool IFM_BeginCommandLineLayoff()
{
    CMovieDoc *doc=g_pMovieMaker ? g_pMovieMaker->GetDocument() : nullptr;
    return doc && doc->IsValid() && !doc->IsLayingOffMovie() && doc->BeginCommandLineLayoff();
}

extern "C" bool IFM_LoadCommandLineSession()
{
    const char *path=CommandLine()->ParmValue("-sfm_loadsession");
    if (!IFM_LoadSession(path)) return false;
    // OnToolActivate creates a new document on false. Keep a loaded document
    // even when invalid export options prevent starting the render.
    if (CommandLine()->FindParm("-sfm_autolayoff") && !IFM_BeginCommandLineLayoff())
        Warning("IFM could not start command-line layoff\n");
    return true;
}

