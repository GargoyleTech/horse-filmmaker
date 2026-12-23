#include "viewmodel/editor_controller.h"
#include "vgui_tools.h"
#include "base/core_util.h"
#include "tier1/KeyValues.h"
#include "vgui/IScheme.h"
#include "vgui/KeyCode.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstdio>

namespace sfm_vgui {

static std::string lowerText(std::string text) {
    for (char &ch : text) ch = char(std::tolower(static_cast<unsigned char>(ch)));
    return text;
}

static void applyConsoleScheme(vgui::IScheme *scheme, vgui::RichText *output, vgui::TextEntry *entry) {
    if (!scheme) return;
    const auto font = scheme->GetFont("ConsoleText", false);
    if (font != vgui::INVALID_FONT) {
        output->SetFont(font);
        entry->SetFont(font);
    }
    auto *border = scheme->GetBorder("DepressedButtonBorder");
    output->SetBorder(border);
    entry->SetBorder(border);
    const Color bg = scheme->GetColor("Console.BgColor", Color(34, 34, 34, 255));
    output->SetBgColor(bg);
    entry->SetBgColor(bg);
    output->SetFgColor(scheme->GetColor("IFMConsole.TextColor", Color(220, 220, 220, 255)));
}

// --- VguiConsolePanel ---
VguiConsolePanel::VguiConsolePanel(vgui::Panel *parent, const char *name) : BaseClass(parent, name) {
    m_history = new vgui::RichText(this, "ConsoleHistory");
    m_input = new vgui::TextEntry(this, "ConsoleInput");
    m_input->SendNewLine(true);
    m_input->AddActionSignalTarget(this);
    m_submitBtn = new vgui::Button(this, "ConsoleSubmit", "Run", this, "submit");
    m_clearBtn = new vgui::Button(this, "ConsoleClear", "Clear", this, "clear");
}
void VguiConsolePanel::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    applyConsoleScheme(scheme, m_history, m_input);
}
void VguiConsolePanel::PerformLayout() {
    BaseClass::PerformLayout();
    int w = 0, h = 0; GetSize(w, h);
    m_history->SetBounds(8, 8, std::max(1, w - 16), std::max(1, h - 44));
    m_input->SetBounds(8, h - 30, std::max(1, w - 144), 22);
    m_submitBtn->SetBounds(w - 132, h - 30, 60, 22);
    m_clearBtn->SetBounds(w - 68, h - 30, 60, 22);
}
void VguiConsolePanel::OnConsoleEnter() { OnCommand("submit"); }
void VguiConsolePanel::OnCommand(const char *cmd) {
    auto &ctrl = sfm_core::EditorController::instance();
    if (!_stricmp(cmd, "submit")) {
        char buf[512]{};
        m_input->GetText(buf, sizeof(buf));
        if (buf[0]) {
            ctrl.submitConsoleCommand(buf);
            m_input->SetText("");
        }
    } else if (!_stricmp(cmd, "clear")) {
        m_history->SetText("");
        ctrl.clearConsoleLog();
    } else BaseClass::OnCommand(cmd);
}
void VguiConsolePanel::appendLine(const std::string &text, int r, int g, int b) {
    m_history->InsertColorChange(Color(r, g, b, 255));
    m_history->InsertString(text.c_str());
    if (text.empty() || text.back() != '\n') m_history->InsertString("\n");
}

// --- VguiScriptPanel ---
VguiScriptPanel::VguiScriptPanel(vgui::Panel *parent, const char *name) : BaseClass(parent, name) {
    m_output = new vgui::RichText(this, "ScriptOutput");
    m_editor = new vgui::TextEntry(this, "ScriptEdit");
    m_editor->SetMultiline(true);
    m_editor->SetVerticalScrollbar(true);
    m_editor->SetText("# SFM Python 2.7 Script (sfm_editor_core)\n");
    m_runBtn = new vgui::Button(this, "ScriptRun", "Run Python", this, "run_script");
    m_status = new vgui::Label(this, "ScriptStatus", "Ready");
}
void VguiScriptPanel::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    applyConsoleScheme(scheme, m_output, m_editor);
}
void VguiScriptPanel::PerformLayout() {
    BaseClass::PerformLayout();
    int w = 0, h = 0; GetSize(w, h);
    // The classic script editor puts the output over the script entry and
    // the submit button in the lower right corner.
    const int editH = std::max(1, (h - 48) / 2);
    m_output->SetBounds(8, 12, std::max(1, w - 16), editH);
    m_editor->SetBounds(8, 20 + editH, std::max(1, w - 16), editH);
    m_runBtn->SetBounds(w - 102, h - 27, 88, 20);
    m_status->SetBounds(8, h - 27, std::max(1, w - 118), 20);
}
void VguiScriptPanel::OnCommand(const char *cmd) {
    if (!_stricmp(cmd, "run_script")) {
        char buf[8192]{};
        m_editor->GetText(buf, sizeof(buf));
        m_output->SetText("");
        m_running = true;
        const bool ok = sfm_core::EditorController::instance().runPythonScript(buf, "<vgui_script>");
        m_running = false;
        m_status->SetText(ok ? "Completed." : "Error (see output or Console).");
    } else BaseClass::OnCommand(cmd);
}

void VguiScriptPanel::appendOutput(const std::string &text, int r, int g, int b) {
    if (!m_running) return;
    m_output->InsertColorChange(Color(r, g, b, 255));
    m_output->InsertString(text.c_str());
}

// --- VguiElementViewerPanel ---
class PropertyList : public vgui::ListPanel {
    DECLARE_CLASS_SIMPLE(PropertyList, vgui::ListPanel);
public:
    PropertyList(vgui::Panel *parent, const char *name) : BaseClass(parent, name) {}
    void OnKeyCodeTyped(vgui::KeyCode code) override {
        if (code == KEY_ENTER) PostActionSignal(new KeyValues("Command", "command", "open_element"));
        else BaseClass::OnKeyCodeTyped(code);
    }
};

VguiElementViewerPanel::VguiElementViewerPanel(vgui::Panel *parent, const char *name) : BaseClass(parent, name) {
    m_editorName = new vgui::Label(this, "EditorName", "Dme Element Editor");
    m_upBtn = new vgui::Button(this, "ElemRoot", "Up", this, "up");
    m_backBtn = new vgui::Button(this, "ElemBack", "Back", this, "back");
    m_forwardBtn = new vgui::Button(this, "ElemForward", "Forward", this, "forward");
    m_refreshBtn = new vgui::Button(this, "ElemRefresh", "Refresh", this, "refresh");
    m_openBtn = new vgui::Button(this, "ElemOpen", "Open", this, "open_element");
    m_searchLabel = new vgui::Label(this, "SearchLabel", "Search:");
    m_searchEdit = new vgui::TextEntry(this, "Search");
    m_searchEdit->AddActionSignalTarget(this);
    m_list = new PropertyList(this, "ElementList");
    m_list->AddActionSignalTarget(this);
    m_list->SetSize(570, 360);
    m_list->AddColumnHeader(0, "name", "Tree", 180, 130, 500, 0);
    m_list->AddColumnHeader(1, "value", "Data", 270, 70, 2000, vgui::ListPanel::COLUMN_RESIZEWITHWINDOW);
    m_list->AddColumnHeader(2, "kind", "Type", 100, vgui::ListPanel::COLUMN_FIXEDSIZE);
    m_list->SetEmptyListText("No element selected");
    updateNavigation();
}
void VguiElementViewerPanel::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    if (!scheme) return;
    const auto propertyFont = scheme->GetFont("DmePropertyVerySmall", false);
    if (propertyFont != vgui::INVALID_FONT) m_list->SetFont(propertyFont);
    const auto small = scheme->GetFont("DefaultVerySmall", false);
    if (small != vgui::INVALID_FONT) {
        for (auto *label : {m_editorName, m_searchLabel}) label->SetFont(small);
        for (auto *button : {m_upBtn, m_backBtn, m_forwardBtn, m_refreshBtn, m_openBtn}) button->SetFont(small);
        m_searchEdit->SetFont(small);
    }
    m_editorName->SetBorder(scheme->GetBorder("DepressedButtonBorder"));
    m_list->SetColumnHeaderHeight(16);
}
void VguiElementViewerPanel::PerformLayout() {
    BaseClass::PerformLayout();
    int w = 0, h = 0; GetSize(w, h);
    m_editorName->SetBounds(4, 3, std::max(1, w - 8), 18);
    int x = 4;
    auto place = [&](vgui::Button *button, int width) {
        button->SetBounds(x, 24, width, 18);
        x += width + 3;
    };
    place(m_upBtn, 40);
    place(m_backBtn, 48);
    place(m_forwardBtn, 60);
    place(m_refreshBtn, 52);
    place(m_openBtn, 46);
    m_searchLabel->SetBounds(x + 4, 24, 44, 18);
    m_searchEdit->SetBounds(x + 48, 24, std::max(1, w - x - 52), 18);
    m_list->SetBounds(4, 46, std::max(1, w - 8), std::max(1, h - 50));
}
void VguiElementViewerPanel::OnCommand(const char *cmd) {
    if (!_stricmp(cmd, "refresh")) refresh();
    else if (!_stricmp(cmd, "open_element")) openSelectedElement();
    else if (!_stricmp(cmd, "up") || !_stricmp(cmd, "back")) {
        if (m_historyIndex > 0) { --m_historyIndex; refresh(); }
    } else if (!_stricmp(cmd, "forward")) {
        if (m_historyIndex + 1 < m_history.size()) { ++m_historyIndex; refresh(); }
    }
    else BaseClass::OnCommand(cmd);
}
void VguiElementViewerPanel::OnSearchChanged() { refresh(); }
void VguiElementViewerPanel::OnRowSelected() { updateNavigation(); }
void VguiElementViewerPanel::openSelectedElement() {
    if (!m_list->GetSelectedItemsCount()) return;
    auto *data = m_list->GetItem(m_list->GetSelectedItem(0));
    const int handle = data ? data->GetInt("handle", -1) : -1;
    if (handle < 0 || handle == m_history[m_historyIndex]) return;
    m_history.resize(m_historyIndex + 1);
    m_history.push_back(handle);
    ++m_historyIndex;
    refresh();
}
void VguiElementViewerPanel::updateNavigation() {
    m_backBtn->SetEnabled(m_historyIndex > 0);
    m_upBtn->SetEnabled(m_historyIndex > 0);
    m_forwardBtn->SetEnabled(m_historyIndex + 1 < m_history.size());
    auto *data = m_list->GetSelectedItemsCount() ? m_list->GetItem(m_list->GetSelectedItem(0)) : nullptr;
    m_openBtn->SetEnabled(data && data->GetInt("handle", -1) >= 0);
}
void VguiElementViewerPanel::OnThink() {
    BaseClass::OnThink();
    const auto &s = sfm_core::EditorController::instance().session();
    const bool changed = m_lastSession != s.file || m_lastClipRevision != s.clipRevision;
    if (changed) {
        m_history.assign(1, -1);
        m_historyIndex = 0;
        m_lastSession = s.file;
        m_lastClipRevision = s.clipRevision;
    }
    if (changed || (!m_hadScene && !s.sequence.empty())) refresh();
    m_hadScene = !s.sequence.empty();
}
void VguiElementViewerPanel::refresh() {
    m_list->DeleteAllItems();
    const auto rows = sfm_core::EditorController::instance().inspectElement(m_history[m_historyIndex]);
    char query[128]{};
    m_searchEdit->GetText(query, sizeof(query));
    const auto filter = lowerText(query);
    for (const auto &r : rows) {
        if (!filter.empty() && lowerText(r.name + " " + r.kind + " " + r.value).find(filter) == std::string::npos) continue;
        KeyValues *kv = new KeyValues("Row");
        kv->SetString("name", r.name.c_str());
        kv->SetString("kind", r.kind.c_str());
        kv->SetString("value", r.value.c_str());
        kv->SetInt("handle", r.element);
        m_list->AddItem(kv, 0, false, false);
        kv->deleteThis();
    }
    updateNavigation();
}

// --- VguiGameModeBar ---
VguiGameModeBar::VguiGameModeBar(vgui::Panel *parent, const char *name) : BaseClass(parent, name) {
    m_toggleBtn = new vgui::Button(this, "GameToggle", "Game Mode (F11)", this, "toggle_game");
    m_teleportBtn = new vgui::Button(this, "GameTeleport", "Teleport", this, "teleport");
    m_recordBtn = new vgui::Button(this, "GameRecord", "Record", this, "record");
    m_stopKeepBtn = new vgui::Button(this, "GameStop", "Stop & Keep", this, "stop_keep");
    m_status = new vgui::Label(this, "GameStatus", "Editor Mode");
}
void VguiGameModeBar::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    if (scheme) {
        const auto font = scheme->GetFont("DefaultVerySmall", false);
        if (font != vgui::INVALID_FONT) {
            for (auto *button : {m_toggleBtn, m_teleportBtn, m_recordBtn, m_stopKeepBtn}) button->SetFont(font);
            m_status->SetFont(font);
        }
    }
}
void VguiGameModeBar::PerformLayout() {
    BaseClass::PerformLayout();
    int w = 0, h = 0; GetSize(w, h);
    int x = 4;
    const int buttonH = std::min(h - 4, 20);
    const int y = std::max(0, (h - buttonH) / 2);
    m_toggleBtn->SetBounds(x, y, 104, buttonH); x += 108;
    m_teleportBtn->SetBounds(x, y, 64, buttonH); x += 68;
    m_recordBtn->SetBounds(x, y, 54, buttonH); x += 58;
    m_stopKeepBtn->SetBounds(x, y, 80, buttonH); x += 84;
    m_status->SetBounds(x, y, std::max(0, w - x - 4), buttonH);
}
void VguiGameModeBar::OnCommand(const char *cmd) {
    auto &ctrl = sfm_core::EditorController::instance();
    if (!_stricmp(cmd, "toggle_game")) ctrl.requestGameMode(!ctrl.isInGameMode());
    else if (!_stricmp(cmd, "teleport")) ctrl.teleportPlayerToWorkCamera();
    else if (!_stricmp(cmd, "record")) {
        GameRecordSettings cfg{};
        cfg.parts = GameRecordSettings::Position | GameRecordSettings::Rotation | GameRecordSettings::Fov;
        cfg.entities = GameRecordSettings::Players | GameRecordSettings::Props;
        ctrl.startGameRecording(cfg);
    } else if (!_stricmp(cmd, "stop_keep")) ctrl.stopGameRecording(true);
    else BaseClass::OnCommand(cmd);
}
void VguiGameModeBar::setStatus(bool active, const std::string &text) {
    m_toggleBtn->SetText(active ? "Exit Game (F11)" : "Game Mode (F11)");
    m_status->SetText(text.c_str());
}

// --- VguiSessionHomePanel ---
VguiSessionHomePanel::VguiSessionHomePanel(vgui::Panel *parent, const char *name) : BaseClass(parent, name) {
    SetPaintBackgroundEnabled(true);
    m_title = new vgui::Label(this, "HomeTitle", "Source Filmmaker");
    m_newHeading = new vgui::Label(this, "NewHeading", "New Session");
    m_nameLabel = new vgui::Label(this, "SessionNameLabel", "Session name:");
    m_mapLabel = new vgui::Label(this, "MapLabel", "Map:");
    m_openHeading = new vgui::Label(this, "OpenHeading", "Open Session");
    m_pathLabel = new vgui::Label(this, "PathLabel", "Session file:");
    m_nameEdit = new vgui::TextEntry(this, "NewName"); m_nameEdit->SetText("untitled_vgui");
    m_mapEdit = new vgui::TextEntry(this, "NewMap"); m_mapEdit->SetText("stage");
    m_newBtn = new vgui::Button(this, "NewBtn", "New Session", this, "new_session");
    m_openEdit = new vgui::TextEntry(this, "OpenPath"); m_openEdit->SetText("");
    m_openBtn = new vgui::Button(this, "OpenBtn", "Open DMX", this, "open_session");
    m_errorLabel = new vgui::Label(this, "HomeErr", "");
    m_recentList = new vgui::ListPanel(this, "RecentList");
    m_recentList->AddColumnHeader(0, "path", "Recent Sessions", 460, vgui::ListPanel::COLUMN_RESIZEWITHWINDOW);
    m_recentList->AddActionSignalTarget(this);
}
void VguiSessionHomePanel::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    if (!scheme) return;
    const auto title = scheme->GetFont("Trebuchet24", false);
    const auto normal = scheme->GetFont("DefaultVerySmall", false);
    if (title != vgui::INVALID_FONT) m_title->SetFont(title);
    if (normal != vgui::INVALID_FONT) {
        for (auto *label : {m_nameLabel, m_mapLabel, m_pathLabel, m_errorLabel}) label->SetFont(normal);
        m_recentList->SetFont(normal);
    }
    m_recentList->SetColumnHeaderHeight(16);
    SetBgColor(scheme->GetColor("Frame.BgColor", Color(66, 66, 66, 255)));
}
void VguiSessionHomePanel::PerformLayout() {
    BaseClass::PerformLayout();
    int w = 0, h = 0; GetSize(w, h);
    const int cw = std::max(1, std::min(560, w - 40));
    const int x = (w - cw) / 2;
    int y = std::max(8, (h - 386) / 2);
    m_title->SetBounds(x, y, cw, 30); y += 40;
    m_newHeading->SetBounds(x, y, cw, 18); y += 20;
    m_nameLabel->SetBounds(x, y, 100, 22);
    m_nameEdit->SetBounds(x + 102, y, std::max(1, cw - 212), 22); y += 26;
    m_mapLabel->SetBounds(x, y, 100, 22);
    m_mapEdit->SetBounds(x + 102, y, std::max(1, cw - 212), 22);
    m_newBtn->SetBounds(x + cw - 104, y, 104, 22); y += 34;
    m_openHeading->SetBounds(x, y, cw, 18); y += 20;
    m_pathLabel->SetBounds(x, y, 100, 22);
    m_openEdit->SetBounds(x + 102, y, std::max(1, cw - 212), 22);
    m_openBtn->SetBounds(x + cw - 104, y, 104, 22); y += 28;
    m_errorLabel->SetBounds(x, y, cw, 20); y += 24;
    m_recentList->SetBounds(x, y, cw, std::max(1, std::min(160, h - y - 8)));
}
void VguiSessionHomePanel::OnRecentSelected() {
    if (!m_recentList->GetSelectedItemsCount()) return;
    auto *item = m_recentList->GetItem(m_recentList->GetSelectedItem(0));
    if (item) m_openEdit->SetText(item->GetString("path"));
}
void VguiSessionHomePanel::refreshRecent() {
    m_recentList->DeleteAllItems();
    for (const auto &p : sfm_core::EditorController::instance().recentSessions()) {
        KeyValues *kv = new KeyValues("Recent", "path", p.c_str());
        m_recentList->AddItem(kv, 0, false, false);
        kv->deleteThis();
    }
}
void VguiSessionHomePanel::OnCommand(const char *cmd) {
    auto &ctrl = sfm_core::EditorController::instance();
    std::string err;
    if (!_stricmp(cmd, "new_session")) {
        char name[128]{}, map[128]{};
        m_nameEdit->GetText(name, sizeof(name));
        m_mapEdit->GetText(map, sizeof(map));
        if (!ctrl.requestNewSession(name[0] ? name : "untitled_vgui", map[0] ? map : "stage", 24.f, 10, err)) {
            m_errorLabel->SetText(err.c_str());
        }
    } else if (!_stricmp(cmd, "open_session")) {
        char path[512]{};
        m_openEdit->GetText(path, sizeof(path));
        if (!ctrl.requestOpenSession(path, err)) {
            m_errorLabel->SetText(err.c_str());
        }
    } else BaseClass::OnCommand(cmd);
}

// --- VguiExportDialog ---
VguiExportDialog::VguiExportDialog(vgui::Panel *parent, const char *name) : BaseClass(parent, name) {
    SetTitle("Export Movie / Poster", true);
    SetSize(478, 306);
    SetDeleteSelfOnClose(false);
    SetSizeable(false);

    m_pathLabel = new vgui::Label(this, "PathLabel", "Output file:");
    m_kindLabel = new vgui::Label(this, "KindLabel", "Export type:");
    m_codecLabel = new vgui::Label(this, "CodecLabel", "Movie format:");
    m_imageLabel = new vgui::Label(this, "ImageLabel", "Image format:");
    m_widthLabel = new vgui::Label(this, "WidthLabel", "Width:");
    m_heightLabel = new vgui::Label(this, "HeightLabel", "Height:");

    m_kindCombo = new vgui::ComboBox(this, "ExpKind", 4, false);
    m_kindCombo->AddItem("Movie", nullptr);
    m_kindCombo->AddItem("Image Sequence", nullptr);
    m_kindCombo->AddItem("Poster", nullptr);
    m_kindCombo->ActivateItem(0);

    m_codecCombo = new vgui::ComboBox(this, "ExpCodec", 4, false);
    m_codecCombo->AddItem("H.264 (MP4)", nullptr);
    m_codecCombo->AddItem("MPEG4 (MP4)", nullptr);
    m_codecCombo->AddItem("Uncompressed", nullptr);
    m_codecCombo->AddItem("Cinepak (AVI)", nullptr);
    m_codecCombo->ActivateItem(0);

    m_imageCombo = new vgui::ComboBox(this, "ExpImg", 4, false);
    m_imageCombo->AddItem("PNG", nullptr);
    m_imageCombo->AddItem("JPEG", nullptr);
    m_imageCombo->AddItem("TGA", nullptr);
    m_imageCombo->AddItem("EXR", nullptr);
    m_imageCombo->ActivateItem(0);

    m_widthEdit = new vgui::TextEntry(this, "ExpW"); m_widthEdit->SetText("1280");
    m_heightEdit = new vgui::TextEntry(this, "ExpH"); m_heightEdit->SetText("720");
    m_pathEdit = new vgui::TextEntry(this, "ExpPath"); m_pathEdit->SetText("output.mp4");
    m_audioCheck = new vgui::CheckButton(this, "ExpAudio", "Include Audio"); m_audioCheck->SetSelected(true);
    m_stereoCheck = new vgui::CheckButton(this, "ExpStereo", "Stereoscopic");
    m_progress = new vgui::ProgressBar(this, "ExpProgress");
    m_status = new vgui::Label(this, "ExpStatus", "Ready");
    m_exportBtn = new vgui::Button(this, "ExpGo", "Export", this, "do_export");
    m_cancelBtn = new vgui::Button(this, "ExpCancel", "Cancel", this, "cancel_export");
}
void VguiExportDialog::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    if (scheme) {
        const auto font = scheme->GetFont("DefaultVerySmall", false);
        if (font != vgui::INVALID_FONT) {
            for (auto *label : {m_pathLabel, m_kindLabel, m_codecLabel, m_imageLabel, m_widthLabel, m_heightLabel, m_status})
                label->SetFont(font);
        }
    }
}
void VguiExportDialog::PerformLayout() {
    BaseClass::PerformLayout();
    int w = 0, h = 0; GetSize(w, h);
    const int labelW = 98;
    int y = 32;
    auto row = [&](vgui::Label *label, vgui::Panel *control) {
        label->SetBounds(16, y, labelW, 22);
        control->SetBounds(120, y, w - 136, 22);
        y += 28;
    };
    row(m_pathLabel, m_pathEdit);
    row(m_kindLabel, m_kindCombo);
    m_codecLabel->SetBounds(16, y, labelW, 22);
    m_codecCombo->SetBounds(120, y, 144, 22);
    m_imageLabel->SetBounds(272, y, 76, 22);
    m_imageCombo->SetBounds(350, y, w - 366, 22); y += 28;
    m_widthLabel->SetBounds(16, y, labelW, 22);
    m_widthEdit->SetBounds(120, y, 100, 22);
    m_heightLabel->SetBounds(236, y, 66, 22);
    m_heightEdit->SetBounds(302, y, 100, 22); y += 28;
    m_audioCheck->SetBounds(120, y, 142, 22);
    m_stereoCheck->SetBounds(272, y, 140, 22); y += 32;
    m_progress->SetBounds(16, y, w - 32, 18); y += 22;
    m_status->SetBounds(16, y, w - 32, 20);
    m_exportBtn->SetBounds(w - 180, h - 38, 80, 24);
    m_cancelBtn->SetBounds(w - 92, h - 38, 76, 24);
}
void VguiExportDialog::setProgress(int current, int total, bool finished, const std::string &error) {
    m_progress->SetProgress(total > 0 ? float(current) / float(total) : 0.f);
    if (!error.empty()) m_status->SetText(error.c_str());
    else if (finished) m_status->SetText("Export complete.");
    else {
        char buf[64]{};
        std::snprintf(buf, sizeof(buf), "Exporting %d / %d...", current, total);
        m_status->SetText(buf);
    }
}
void VguiExportDialog::OnCommand(const char *cmd) {
    auto &ctrl = sfm_core::EditorController::instance();
    if (!_stricmp(cmd, "do_export")) {
        sfm_core::ExportSettings cfg;
        const int ki = m_kindCombo->GetActiveItem();
        cfg.kind = ki == 1 ? sfm_core::ExportKind::ImageSequence : (ki == 2 ? sfm_core::ExportKind::Poster : sfm_core::ExportKind::Movie);
        const int ci = m_codecCombo->GetActiveItem();
        cfg.codec = ci == 1 ? sfm_core::MovieCodec::Mpeg4 : (ci == 2 ? sfm_core::MovieCodec::Uncompressed : (ci == 3 ? sfm_core::MovieCodec::Cinepak : sfm_core::MovieCodec::H264));
        const int ii = m_imageCombo->GetActiveItem();
        cfg.imageFormat = ii == 1 ? sfm_core::ImageFormat::JPEG : (ii == 2 ? sfm_core::ImageFormat::TGA : (ii == 3 ? sfm_core::ImageFormat::EXR : sfm_core::ImageFormat::PNG));
        char buf[512]{};
        m_widthEdit->GetText(buf, sizeof(buf)); cfg.width = std::atoi(buf);
        m_heightEdit->GetText(buf, sizeof(buf)); cfg.height = std::atoi(buf);
        m_pathEdit->GetText(buf, sizeof(buf)); cfg.outputPath = sfm_core::toNativePath(buf);
        cfg.exportAudio = m_audioCheck->IsSelected();
        cfg.stereo = m_stereoCheck->IsSelected();
        std::string err;
        if (!ctrl.beginExport(cfg, err)) m_status->SetText(err.c_str());
        else m_status->SetText("Export started...");
    } else if (!_stricmp(cmd, "cancel_export")) {
        ctrl.cancelExport();
        m_status->SetText("Canceled.");
        SetVisible(false);
    } else BaseClass::OnCommand(cmd);
}

} // namespace sfm_vgui
