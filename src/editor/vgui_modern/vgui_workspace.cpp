#include "viewmodel/editor_controller.h"
#include "vgui_app.h"
#include "vgui_workspace.h"
#include "vgui_viewport.h"
#include "vgui_timeline.h"
#include "vgui_ase.h"
#include "vgui_tools.h"
#include "base/core_ini.h"
#include "base/core_util.h"
#include "vgui/IScheme.h"
#include "vgui_controls/Menu.h"
#include "vgui_controls/MenuButton.h"
#include <algorithm>
#include <cstdio>

namespace sfm_vgui {

static void fillParent(vgui::Panel *panel) {
    panel->SetAutoResize(vgui::Panel::PIN_TOPLEFT, vgui::Panel::AUTORESIZE_DOWNANDRIGHT, 0, 0, 0, 0);
}

static void updateLabel(vgui::Label *label, const char *text) {
    wchar_t value[512]{};
    if (MultiByteToWideChar(CP_UTF8, 0, text, -1, value, 512)) label->SetText(value);
}

// The viewport page follows BxViewport and BxTimeCode: a compact header,
// inset image, and the clip scrubber/player below the image.
class ViewportPage : public vgui::EditablePanel {
    DECLARE_CLASS_SIMPLE(ViewportPage, vgui::EditablePanel);
public:
    ViewportPage(vgui::Panel *parent, bool secondary, VguiTimelinePanel *timeline)
        : BaseClass(parent, secondary ? "SecondaryViewportPage" : "ViewportPage"), m_secondary(secondary) {
        SetPaintBackgroundEnabled(true);
        m_clipLabel = new vgui::Label(this, "ActiveClipLabel", "Active Clip:");
        m_clip = new vgui::Label(this, "ActiveClip", "<no clip>");
        m_cameraButton = new vgui::Button(this, "ActiveCameraButton", "Active Camera:", this, "toggle_camera");
        m_camera = new vgui::Label(this, "ActiveCamera", "<no camera>");
        m_globalLabel = new vgui::Label(this, "GlobalTimeLabel", "Global:");
        m_globalTime = new vgui::Label(this, "GlobalTime", "0.000");
        m_shotLabel = new vgui::Label(this, "ShotTimeLabel", "Shot:");
        m_shotTime = new vgui::Label(this, "ShotTime", "0.000");
        m_shotName = new vgui::Label(this, "ShotName", "");
        m_renderStatus = new vgui::Label(this, "RenderStatus", "");
        m_cameraButton->SetEnabled(!secondary);
        view = new VguiViewportPanel(this, secondary ? "SecondaryViewport" : "PrimaryViewport", secondary);
        transport = new VguiTransportBar(this, "Clip Player", timeline);
    }
    VguiViewportPanel *view = nullptr;
    VguiTransportBar *transport = nullptr;

    void ApplySchemeSettings(vgui::IScheme *scheme) override {
        BaseClass::ApplySchemeSettings(scheme);
        if (!scheme) return;
        SetBgColor(scheme->GetColor("Frame.BgColor", Color(66, 66, 66, 255)));
        const auto small = scheme->GetFont("DefaultVerySmall", false);
        const auto time = scheme->GetFont("Trebuchet24", false);
        for (auto *label : {m_clipLabel, m_clip, m_camera, m_globalLabel, m_shotLabel, m_renderStatus})
            if (small != vgui::INVALID_FONT) label->SetFont(small);
        if (small != vgui::INVALID_FONT) m_cameraButton->SetFont(small);
        for (auto *label : {m_globalTime, m_shotTime, m_shotName})
            if (time != vgui::INVALID_FONT) label->SetFont(time);
    }

    void PerformLayout() override {
        BaseClass::PerformLayout();
        int w = 0, h = 0;
        GetSize(w, h);
        constexpr int inset = 16;
        constexpr int headerH = 34;
        const int barH = std::min(std::max(0, h - headerH), VguiTransportBar::kHeight);
        const int imageH = std::max(0, h - headerH - barH - 4);
        const int imageW = std::max(1, w - inset * 2);
        view->SetBounds(inset, headerH, imageW, imageH);
        transport->SetBounds(inset, headerH + imageH + 4, imageW, barH);
        const int codeX = std::clamp(w / 5, 150, 210);
        const int codeWidth = std::clamp((w - codeX) / 3, 95, 180);
        m_clipLabel->SetBounds(inset + 4, 3, 84, 14);
        m_clip->SetBounds(inset + 94, 3, std::max(1, codeX - inset - 96), 14);
        m_cameraButton->SetBounds(inset, 18, 88, 16);
        m_camera->SetBounds(inset + 94, 18, std::max(1, codeX - inset - 96), 14);
        m_globalLabel->SetBounds(codeX, 4, 38, 12);
        m_globalTime->SetBounds(codeX + 38, 0, codeWidth - 38, 27);
        m_shotLabel->SetBounds(codeX + codeWidth, 4, 32, 12);
        m_shotTime->SetBounds(codeX + codeWidth + 32, 0, codeWidth - 32, 27);
        const int shotX = codeX + codeWidth * 2;
        m_shotName->SetBounds(shotX, 1, std::max(1, w - shotX - inset), 26);
        m_renderStatus->SetBounds(shotX, 22, std::max(1, w - shotX - inset), 12);
    }

    void OnThink() override {
        BaseClass::OnThink();
        const auto &ctrl = sfm_core::EditorController::instance();
        const auto &s = ctrl.session();
        updateLabel(m_clip, s.sequence.empty() ? "<no clip>" : s.sequence.c_str());
        const bool work = (m_secondary ? !s.useWorkCamera : s.useWorkCamera) && s.hasWorkPose;
        updateLabel(m_cameraButton, work ? "Work Camera:" : "Active Camera:");
        updateLabel(m_camera, work ? "Work Camera" : s.camera.empty() ? "<no camera>" : s.camera.c_str());
        updateLabel(m_shotName, s.shot.c_str());
        char global[32]{}, shot[32]{}, status[96]{};
        std::snprintf(global, sizeof(global), "%.3f", double(s.frame) / std::max(1.0, s.fps));
        std::snprintf(shot, sizeof(shot), "%.3f", double(s.shotTicks) / 10000.0);
        std::snprintf(status, sizeof(status), "F%d / %d   Refine %d / %d", view->presentedFrame(), s.count,
                      view->currentPass(), view->totalPasses());
        updateLabel(m_globalTime, global);
        updateLabel(m_shotTime, shot);
        updateLabel(m_renderStatus, status);
    }

    void OnCommand(const char *cmd) override {
        if (!_stricmp(cmd, "toggle_camera")) {
            auto &ctrl = sfm_core::EditorController::instance();
            ctrl.setUseWorkCamera(!ctrl.session().useWorkCamera);
        } else BaseClass::OnCommand(cmd);
    }

private:
    bool m_secondary;
    vgui::Label *m_clipLabel, *m_clip, *m_camera, *m_globalLabel, *m_globalTime;
    vgui::Label *m_shotLabel, *m_shotTime, *m_shotName, *m_renderStatus;
    vgui::Button *m_cameraButton;
};

VguiFloaterFrame::VguiFloaterFrame(vgui::Panel *parent, const char *panelId, const char *title, IDockHost *host)
    : BaseClass(parent, panelId), m_panelId(panelId ? panelId : ""), m_host(host) {
    SetTitle(title, true);
    SetDeleteSelfOnClose(false);
    SetSize(520, 360);
    MoveToCenterOfScreen();
}

void VguiFloaterFrame::OnClose() {
    if (m_host && !m_panelId.empty()) {
        m_host->redockPanel(m_panelId.c_str());
    }
    SetVisible(false);
}

void VguiFloaterFrame::SetContent(vgui::Panel *panel) {
    m_content = panel;
    if (panel) panel->SetParent(this);
    InvalidateLayout();
}

void VguiFloaterFrame::PerformLayout() {
    BaseClass::PerformLayout();
    if (m_content) m_content->SetBounds(6, 26, std::max(0, GetWide() - 12), std::max(0, GetTall() - 34));
}

VguiWorkspace::VguiWorkspace(vgui::Panel *parent, const char *name, vgui::HScheme scheme)
    : BaseClass(parent, name) {
    // Property sheets may lay out their first page during construction.
    // Give them the tool scheme before they create child controls.
    if (scheme) SetScheme(scheme);
    SetPaintBackgroundEnabled(true);
    SetMouseInputEnabled(true);
    SetKeyBoardInputEnabled(true);

    m_menuBar = new vgui::MenuBar(this, "MenuBar");
    buildMenuBar();

    m_gameBar = new VguiGameModeBar(this, "GameBar");
    m_sessionTitle = new vgui::Label(this, "SessionTitle", "Source Filmmaker x64");
    m_sessionTitle->SetContentAlignment(vgui::Label::a_center);
    m_statusBar = new vgui::EditablePanel(this, "StatusBar");
    m_statusBar->SetPaintBackgroundEnabled(true);
    m_consoleLabel = new vgui::Label(m_statusBar, "ConsoleLabel", "Console");
    m_consoleEntry = new vgui::TextEntry(m_statusBar, "ConsoleEntry");
    m_consoleEntry->SendNewLine(true);
    m_consoleEntry->AddActionSignalTarget(this);
    m_statusLabel = new vgui::Label(m_statusBar, "StatusMessage", "Source Filmmaker x64 — Modern VGUI2 Ready");
    m_sessionInfo = new vgui::Label(m_statusBar, "SessionInfo", "");
    m_sessionInfo->SetContentAlignment(vgui::Label::a_east);

    m_dockRoot = new vgui::EditablePanel(this, "DockRoot");
    m_vertSplit = new vgui::Splitter(m_dockRoot, "VertSplit", vgui::SPLITTER_MODE_HORIZONTAL, 1);
    m_topSplitLeft = new vgui::Splitter(m_vertSplit->GetChild(0), "TopSplitLeft", vgui::SPLITTER_MODE_VERTICAL, 1);
    fillParent(m_topSplitLeft);
    m_vertSplit->SetSplitterColor(Color(32, 32, 32, 255));
    m_topSplitLeft->SetSplitterColor(Color(32, 32, 32, 255));
    m_leftTabs = new vgui::PropertySheet(m_topSplitLeft->GetChild(0), "LeftTabs");
    m_leftTabs->SetSmallTabs(true);
    fillParent(m_leftTabs);
    m_asePanel = new VguiAsePanel(m_leftTabs, "ASE");
    m_elementViewer = new VguiElementViewerPanel(m_leftTabs, "ElementViewer");
    m_scriptPanel = new VguiScriptPanel(m_leftTabs, "ScriptEditor");
    m_leftTabs->AddPage(m_elementViewer, "Properties");
    m_leftTabs->AddPage(m_asePanel, "Animation Set Editor");
    m_leftTabs->AddPage(m_scriptPanel, "Script Editor");

    m_timelineTabs = new vgui::PropertySheet(m_vertSplit->GetChild(1), "TimelineTabs");
    m_timelineTabs->SetSmallTabs(true);
    fillParent(m_timelineTabs);
    m_timelinePanel = new VguiTimelinePanel(m_timelineTabs, "Timeline");
    m_timelineTabs->AddPage(m_timelinePanel, "Time Line");

    m_rightTabs = new vgui::PropertySheet(m_topSplitLeft->GetChild(1), "RightTabs");
    m_rightTabs->SetSmallTabs(true);
    fillParent(m_rightTabs);
    auto *viewPage = new ViewportPage(m_rightTabs, false, m_timelinePanel);
    auto *secondaryPage = new ViewportPage(m_rightTabs, true, m_timelinePanel);
    m_primaryView = viewPage->view;
    m_secondaryView = secondaryPage->view;
    m_primaryPage = viewPage;
    m_secondaryPage = secondaryPage;
    m_consolePanel = new VguiConsolePanel(m_rightTabs, "Console");
    m_rightTabs->AddPage(viewPage, "Engine Viewport");
    m_rightTabs->AddPage(m_consolePanel, "Console");
    m_rightTabs->AddPage(secondaryPage, "Secondary View");

    m_homePanel = new VguiSessionHomePanel(this, "SessionHome");
    m_homePanel->SetVisible(false);

    m_exportDialog = new VguiExportDialog(this, "ExportDialog");
    m_exportDialog->SetVisible(false);

    registerPanel("ase", "Animation Set Editor", m_asePanel);
    registerPanel("primary_view", "Engine Viewport", m_primaryPage);
    registerPanel("timeline", "Time Line", m_timelinePanel);
    registerPanel("console", "Console", m_consolePanel);
    registerPanel("script", "Script Editor", m_scriptPanel);
    registerPanel("elements", "Properties", m_elementViewer);

    loadLayout();
}

VguiWorkspace::~VguiWorkspace() {
    saveLayout();
    onWorkspaceDeleted(this);
}

void VguiWorkspace::buildMenuBar() {
    auto addMenu = [&](const char *title) {
        auto *mb = new vgui::MenuButton(m_menuBar, title, title);
        auto *menu = new vgui::Menu(mb, title);
        mb->SetMenu(menu);
        m_menuBar->AddButton(mb);
        return menu;
    };

    auto *file = addMenu("File");
    file->AddMenuItem("Home / Open...", "file_home", this);
    file->AddMenuItem("Save Session (DMX)", "file_save_dmx", this);
    file->AddMenuItem("Save Adjustments (.sfmedit)", "file_save_adj", this);
    file->AddSeparator();
    file->AddMenuItem("Export Movie / Poster...", "file_export", this);

    auto *edit = addMenu("Edit");
    edit->AddMenuItem("Undo", "edit_undo", this);
    edit->AddMenuItem("Redo", "edit_redo", this);
    edit->AddSeparator();
    edit->AddMenuItem("Blade at Playhead", "edit_blade", this);
    edit->AddMenuItem("Delete Selected Clips", "edit_delete", this);
    edit->AddMenuItem("Merge Selected Clips", "edit_merge", this);
    edit->AddMenuItem("Compact Picture Track", "edit_compact", this);

    auto *win = addMenu("Windows");
    win->AddMenuItem("Properties", "show_elements", this);
    win->AddMenuItem("Animation Set Editor", "show_ase", this);
    win->AddMenuItem("Script Editor", "show_script", this);
    win->AddMenuItem("Engine Viewport", "show_view", this);
    win->AddMenuItem("Console", "show_console", this);
    win->AddSeparator();
    win->AddMenuItem("Detach/Redock Console", "detach_console", this);
    win->AddMenuItem("Detach/Redock Script Editor", "detach_script", this);
    win->AddMenuItem("Detach/Redock Element Viewer", "detach_elements", this);
    win->AddSeparator();
    win->AddMenuItem("Default Layout", "default_layout", this);
    win->AddMenuItem("Save Layout (vgui-layout.ini)", "save_layout", this);

    auto *view = addMenu("Tools");
    view->AddMenuItem("Toggle Work Camera", "view_work_cam", this);
    view->AddMenuItem("Reset Work Camera", "view_reset_cam", this);
    view->AddMenuItem("Toggle Secondary Viewport", "view_secondary", this);
    view->AddMenuItem("Toggle Lighting", "view_lighting", this);
    view->AddMenuItem("Toggle Progressive Refinement", "view_refine", this);
}

void VguiWorkspace::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    SetBgColor(scheme ? scheme->GetColor("Frame.BgColor", Color(66, 66, 66, 255)) : Color(66, 66, 66, 255));
    if (scheme) {
        m_statusBar->SetBgColor(scheme->GetColor("StatusBar.BgColor", GetBgColor()));
        m_statusBar->SetBorder(scheme->GetBorder("ButtonBorder"));
        const auto small = scheme->GetFont("DefaultVerySmall", false);
        if (small != vgui::INVALID_FONT) {
            for (auto *label : {m_consoleLabel, m_statusLabel, m_sessionInfo}) label->SetFont(small);
            m_consoleEntry->SetFont(small);
        }
    }
}

void VguiWorkspace::PerformLayout() {
    BaseClass::PerformLayout();
    int w = 0, h = 0;
    GetSize(w, h);
    if (w <= 0 || h <= 0) return;

    constexpr int menuH = 28, statusH = 24;
    const int gameW = std::min(510, std::max(0, w - 220));
    m_menuBar->SetBounds(0, 0, 220, menuH);
    m_gameBar->SetBounds(w - gameW, 0, gameW, menuH);
    m_sessionTitle->SetBounds(220, 0, std::max(0, w - gameW - 220), menuH);
    m_statusBar->SetBounds(0, h - statusH, w, statusH);
    m_consoleLabel->SetBounds(8, 2, 43, statusH - 4);
    const int consoleWidth = std::max(0, w * 2 / 5 - 52);
    m_consoleEntry->SetBounds(51, 3, consoleWidth, statusH - 6);
    const int infoW = std::min(270, w / 4);
    m_sessionInfo->SetBounds(w - infoW - 8, 2, infoW, statusH - 4);
    m_statusLabel->SetBounds(55 + consoleWidth, 2, std::max(0, w - infoW - consoleWidth - 69), statusH - 4);

    const int bodyH = std::max(1, h - menuH - statusH - 4);
    const int bodyW = std::max(1, w - 8);
    m_dockRoot->SetBounds(4, menuH + 2, bodyW, bodyH);
    m_homePanel->SetBounds(4, menuH + 2, bodyW, bodyH);
    m_vertSplit->SetBounds(0, 0, bodyW, bodyH);
    if (!m_dockSizesSet) resetDockSizes();
    m_vertSplit->PerformLayout();
    auto *top = m_vertSplit->GetChild(0);
    auto *bottom = m_vertSplit->GetChild(1);
    m_topSplitLeft->SetBounds(0, 0, top->GetWide(), top->GetTall());
    m_topSplitLeft->PerformLayout();
    auto *left = m_topSplitLeft->GetChild(0);
    auto *right = m_topSplitLeft->GetChild(1);
    m_leftTabs->SetBounds(0, 0, left->GetWide(), left->GetTall());
    m_rightTabs->SetBounds(0, 0, right->GetWide(), right->GetTall());
    m_timelineTabs->SetBounds(0, 0, bottom->GetWide(), bottom->GetTall());
}

void VguiWorkspace::resetDockSizes() {
    const int h = std::max(1, m_vertSplit->GetTall());
    const int w = std::max(1, m_vertSplit->GetWide());
    const float top = float(m_topFraction > 0 ? m_topFraction : std::clamp(double(h - 300) / h, 0.35, 0.80));
    const float left = float(m_leftFraction > 0 ? m_leftFraction : std::clamp(double(w / 2 - 150) / w, 0.25, 0.60));
    float vertical[] = {top, 1.0f - top};
    m_vertSplit->RespaceSplitters(vertical);
    m_vertSplit->PerformLayout();
    auto *topPane = m_vertSplit->GetChild(0);
    m_topSplitLeft->SetBounds(0, 0, topPane->GetWide(), topPane->GetTall());
    float horizontal[] = {left, 1.0f - left};
    m_topSplitLeft->RespaceSplitters(horizontal);
    m_topSplitLeft->PerformLayout();
    m_dockSizesSet = true;
}

void VguiWorkspace::OnConsoleEnter() {
    char command[1024]{};
    m_consoleEntry->GetText(command, sizeof(command));
    if (command[0]) {
        sfm_core::EditorController::instance().submitConsoleCommand(command);
        m_consoleEntry->SetText("");
    }
}

void VguiWorkspace::OnThink() {
    BaseClass::OnThink();
    auto &ctrl = sfm_core::EditorController::instance();
    const auto &s = ctrl.session();
    const std::string title = s.file.empty() ? "Source Filmmaker x64" : s.file;
    if (title != m_lastSessionTitle) {
        m_sessionTitle->SetText(title.c_str());
        m_lastSessionTitle = title;
    }
    char info[96]{};
    std::snprintf(info, sizeof(info), "[frame: %d / %d]   [fps: %.3g]   [sample %d of %d]", s.frame, s.count, s.fps,
                  m_primaryView->currentPass(), m_primaryView->totalPasses());
    if (m_lastSessionInfo != info) {
        m_sessionInfo->SetText(info);
        m_lastSessionInfo = info;
    }
    const bool secondary = m_rightTabs->GetActivePage() == m_secondaryPage && !m_homeVisible;
    if (s.showSecondary != secondary) ctrl.setShowSecondary(secondary);
}

void VguiWorkspace::registerPanel(const char *id, const char *title, vgui::Panel *panel) {
    if (!id || !panel) return;
    auto *sheet = dynamic_cast<vgui::PropertySheet *>(panel->GetParent());
    m_hosted[id] = HostedPanel{title ? title : id, panel, panel->GetParent(), nullptr,
                               sheet ? sheet->FindPage(panel) : -1};
}

bool VguiWorkspace::detachPanel(const char *id) {
    auto it = m_hosted.find(id);
    if (it == m_hosted.end() || it->second.floater) return false;
    auto &hosted = it->second;
    auto *frame = new VguiFloaterFrame(this, id, hosted.title.c_str(), this);
    hosted.floater = frame;
    if (auto *sheet = dynamic_cast<vgui::PropertySheet *>(hosted.homeParent)) {
        // Remove the actual tab before reparenting. Leaving a page in its
        // sheet allows future tab switches to hide or resize the floater.
        sheet->SetActivePage(hosted.panel);
        sheet->RemovePage(hosted.panel);
        hosted.panel->RemoveActionSignalTarget(sheet);
    }
    frame->SetContent(hosted.panel);
    hosted.panel->SetVisible(true);
    frame->PerformLayout();
    frame->SetVisible(true);
    frame->Activate();
    InvalidateLayout();
    return true;
}

bool VguiWorkspace::redockPanel(const char *id) {
    auto it = m_hosted.find(id);
    if (it == m_hosted.end() || !it->second.floater) return false;
    auto &hosted = it->second;
    hosted.floater->SetContent(nullptr);
    if (auto *sheet = dynamic_cast<vgui::PropertySheet *>(hosted.homeParent)) {
        const int position = std::clamp(hosted.homeIndex, 0, sheet->GetNumPages());
        sheet->AddPage(hosted.panel, hosted.title.c_str(), nullptr, false, position);
        sheet->SetActivePage(hosted.panel);
    } else {
        hosted.panel->SetParent(hosted.homeParent);
        hosted.panel->SetVisible(true);
    }
    hosted.floater->MarkForDeletion();
    hosted.floater = nullptr;
    InvalidateLayout();
    return true;
}

bool VguiWorkspace::isDetached(const char *id) const {
    auto it = m_hosted.find(id);
    return it != m_hosted.end() && it->second.floater != nullptr;
}

void VguiWorkspace::loadLayout() {
    sfm_core::CoreIni ini;
    if (ini.loadFile(L"..\\vgui-layout.ini")) {
        const double top = ini.getDouble("Workspace/TopFraction", -1.0);
        const double left = ini.getDouble("Workspace/LeftFraction", -1.0);
        if (top >= 0.12 && top <= 0.88) m_topFraction = top;
        if (left >= 0.12 && left <= 0.88) m_leftFraction = left;
    }
}

void VguiWorkspace::saveLayout() const {
    sfm_core::CoreIni ini;
    int w = 0, h = 0;
    const_cast<VguiWorkspace *>(this)->GetSize(w, h);
    ini.setInt("Workspace/Width", w);
    ini.setInt("Workspace/Height", h);
    ini.setInt("Workspace/TimelineMode", int(sfm_core::EditorController::instance().selection().mode));
    if (m_dockSizesSet) {
        ini.setDouble("Workspace/TopFraction", double(m_vertSplit->GetChild(0)->GetTall()) / std::max(1, m_vertSplit->GetTall()));
        ini.setDouble("Workspace/LeftFraction", double(m_topSplitLeft->GetChild(0)->GetWide()) / std::max(1, m_topSplitLeft->GetWide()));
    }
    ini.saveFile(L"..\\vgui-layout.ini");
}

void VguiWorkspace::showHome(bool show) {
    m_homeVisible = show;
    m_homePanel->SetVisible(show);
    m_dockRoot->SetVisible(!show);
    if (show) m_homePanel->refreshRecent();
}

void VguiWorkspace::setStatus(const std::string &text) {
    m_statusLabel->SetText(text.c_str());
}

void VguiWorkspace::refreshAll() {
    m_asePanel->rebuildTree();
    m_asePanel->rebuildPresets();
    m_timelinePanel->refreshReadout();
    m_timelinePanel->frameSession();
    m_elementViewer->refresh();
}

void VguiWorkspace::presentFrame(const unsigned char *bgr, int w, int h, int frame, bool secondary, int pass, int total) {
    if (secondary) m_secondaryView->updateFrameBgr(bgr, w, h, frame, pass, total);
    else m_primaryView->updateFrameBgr(bgr, w, h, frame, pass, total);
}

void VguiWorkspace::appendConsoleLine(const std::string &text, int r, int g, int b) {
    m_consolePanel->appendLine(text, r, g, b);
    m_scriptPanel->appendOutput(text, r, g, b);
}

void VguiWorkspace::setExportProgress(int current, int total, bool finished, const std::string &error) {
    m_exportDialog->setProgress(current, total, finished, error);
}

void VguiWorkspace::setGameModeStatus(bool active, const std::string &status) {
    m_gameBar->setStatus(active, status);
}

void VguiWorkspace::toggleExportDialog() {
    m_exportDialog->SetVisible(!m_exportDialog->IsVisible());
    if (m_exportDialog->IsVisible()) {
        m_exportDialog->MoveToCenterOfScreen();
        m_exportDialog->Activate();
    }
}

void VguiWorkspace::OnCommand(const char *cmd) {
    auto &ctrl = sfm_core::EditorController::instance();
    std::string err;
    if (!_stricmp(cmd, "file_home")) showHome(!m_homeVisible);
    else if (!_stricmp(cmd, "file_save_dmx")) {
        if (!ctrl.saveSessionDmx(sfm_core::toNativePath(ctrl.session().file), true, err)) setStatus(err);
    } else if (!_stricmp(cmd, "file_save_adj")) {
        const std::string p = ctrl.session().file + ".sfmedit";
        if (ctrl.saveAdjustmentsFile(sfm_core::toNativePath(p), err)) setStatus("Saved " + p);
        else setStatus(err);
    } else if (!_stricmp(cmd, "file_export")) toggleExportDialog();
    else if (!_stricmp(cmd, "edit_undo")) { if (!ctrl.undo(err)) setStatus(err); }
    else if (!_stricmp(cmd, "edit_redo")) { if (!ctrl.redo(err)) setStatus(err); }
    else if (!_stricmp(cmd, "edit_blade")) { if (!ctrl.bladeAtPlayhead(false, err)) setStatus(err); }
    else if (!_stricmp(cmd, "edit_delete")) { if (!ctrl.deleteSelectedClips(false, err)) setStatus(err); }
    else if (!_stricmp(cmd, "edit_merge")) { if (!ctrl.mergeSelectedClips(err)) setStatus(err); }
    else if (!_stricmp(cmd, "edit_compact")) { if (!ctrl.compactPictureTrack(err)) setStatus(err); }
    else if (!_stricmp(cmd, "view_work_cam")) ctrl.setUseWorkCamera(!ctrl.session().useWorkCamera);
    else if (!_stricmp(cmd, "view_reset_cam")) ctrl.resetWorkCamera();
    else if (!_stricmp(cmd, "view_secondary")) {
        m_rightTabs->SetActivePage(ctrl.session().showSecondary ? m_primaryPage : m_secondaryPage);
        ctrl.setShowSecondary(m_rightTabs->GetActivePage() == m_secondaryPage);
    }
    else if (!_stricmp(cmd, "view_lighting")) ctrl.setLightingEnabled(!ctrl.session().lightingEnabled);
    else if (!_stricmp(cmd, "view_refine")) ctrl.setProgressiveRefinement(!ctrl.session().progressiveRefinement);
    else if (!_stricmp(cmd, "detach_console")) { if (!detachPanel("console")) redockPanel("console"); }
    else if (!_stricmp(cmd, "detach_script")) { if (!detachPanel("script")) redockPanel("script"); }
    else if (!_stricmp(cmd, "detach_elements")) { if (!detachPanel("elements")) redockPanel("elements"); }
    else if (!_stricmp(cmd, "show_elements")) { redockPanel("elements"); m_leftTabs->SetActivePage(m_elementViewer); }
    else if (!_stricmp(cmd, "show_ase")) { redockPanel("ase"); m_leftTabs->SetActivePage(m_asePanel); }
    else if (!_stricmp(cmd, "show_script")) { redockPanel("script"); m_leftTabs->SetActivePage(m_scriptPanel); }
    else if (!_stricmp(cmd, "show_view")) { redockPanel("primary_view"); m_rightTabs->SetActivePage(m_primaryPage); }
    else if (!_stricmp(cmd, "show_console")) { redockPanel("console"); m_rightTabs->SetActivePage(m_consolePanel); }
    else if (!_stricmp(cmd, "default_layout")) {
        m_topFraction = m_leftFraction = -1.0;
        resetDockSizes();
        InvalidateLayout();
    }
    else if (!_stricmp(cmd, "save_layout")) { saveLayout(); setStatus("Saved vgui-layout.ini"); }
    else BaseClass::OnCommand(cmd);
}

} // namespace sfm_vgui
