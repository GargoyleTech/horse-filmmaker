#pragma once
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/Frame.h"
#include "vgui_controls/RichText.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/ListPanel.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/ProgressBar.h"
#include "vgui_controls/Label.h"
#include <string>
#include <vector>

namespace sfm_vgui {

class VguiConsolePanel : public vgui::EditablePanel {
    DECLARE_CLASS_SIMPLE(VguiConsolePanel, vgui::EditablePanel);
public:
    VguiConsolePanel(vgui::Panel *parent, const char *name);
    void PerformLayout() override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;
    void OnCommand(const char *command) override;
    void appendLine(const std::string &text, int r, int g, int b);
private:
    MESSAGE_FUNC(OnConsoleEnter, "TextNewLine");
    vgui::RichText *m_history = nullptr;
    vgui::TextEntry *m_input = nullptr;
    vgui::Button *m_submitBtn = nullptr;
    vgui::Button *m_clearBtn = nullptr;
};

class VguiScriptPanel : public vgui::EditablePanel {
    DECLARE_CLASS_SIMPLE(VguiScriptPanel, vgui::EditablePanel);
public:
    VguiScriptPanel(vgui::Panel *parent, const char *name);
    void PerformLayout() override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;
    void OnCommand(const char *command) override;
    void appendOutput(const std::string &text, int r, int g, int b);
private:
    vgui::RichText *m_output = nullptr;
    vgui::TextEntry *m_editor = nullptr;
    vgui::Button *m_runBtn = nullptr;
    vgui::Label *m_status = nullptr;
    bool m_running = false;
};

class VguiElementViewerPanel : public vgui::EditablePanel {
    DECLARE_CLASS_SIMPLE(VguiElementViewerPanel, vgui::EditablePanel);
public:
    VguiElementViewerPanel(vgui::Panel *parent, const char *name);
    void PerformLayout() override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;
    void OnThink() override;
    void OnCommand(const char *command) override;
    void refresh();
private:
    MESSAGE_FUNC(OnSearchChanged, "TextChanged");
    MESSAGE_FUNC(OnRowSelected, "ItemSelected");
    void openSelectedElement();
    void updateNavigation();
    vgui::ListPanel *m_list = nullptr;
    vgui::Label *m_editorName = nullptr;
    vgui::Label *m_searchLabel = nullptr;
    vgui::TextEntry *m_searchEdit = nullptr;
    vgui::Button *m_upBtn = nullptr;
    vgui::Button *m_backBtn = nullptr;
    vgui::Button *m_forwardBtn = nullptr;
    vgui::Button *m_openBtn = nullptr;
    vgui::Button *m_refreshBtn = nullptr;
    std::vector<int> m_history{-1};
    size_t m_historyIndex = 0;
    int m_lastClipRevision = -1;
    bool m_hadScene = false;
    std::string m_lastSession;
};

class VguiGameModeBar : public vgui::EditablePanel {
    DECLARE_CLASS_SIMPLE(VguiGameModeBar, vgui::EditablePanel);
public:
    VguiGameModeBar(vgui::Panel *parent, const char *name);
    void PerformLayout() override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;
    void OnCommand(const char *command) override;
    void setStatus(bool active, const std::string &text);
private:
    vgui::Button *m_toggleBtn = nullptr;
    vgui::Button *m_teleportBtn = nullptr;
    vgui::Button *m_recordBtn = nullptr;
    vgui::Button *m_stopKeepBtn = nullptr;
    vgui::Label *m_status = nullptr;
};

class VguiSessionHomePanel : public vgui::EditablePanel {
    DECLARE_CLASS_SIMPLE(VguiSessionHomePanel, vgui::EditablePanel);
public:
    VguiSessionHomePanel(vgui::Panel *parent, const char *name);
    void PerformLayout() override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;
    void OnCommand(const char *command) override;
    void refreshRecent();
private:
    MESSAGE_FUNC(OnRecentSelected, "ItemSelected");
    vgui::Label *m_title = nullptr;
    vgui::Label *m_newHeading = nullptr;
    vgui::Label *m_nameLabel = nullptr;
    vgui::Label *m_mapLabel = nullptr;
    vgui::Label *m_openHeading = nullptr;
    vgui::Label *m_pathLabel = nullptr;
    vgui::TextEntry *m_nameEdit = nullptr;
    vgui::TextEntry *m_mapEdit = nullptr;
    vgui::TextEntry *m_openEdit = nullptr;
    vgui::Button *m_newBtn = nullptr;
    vgui::Button *m_openBtn = nullptr;
    vgui::Label *m_errorLabel = nullptr;
    vgui::ListPanel *m_recentList = nullptr;
};

class VguiExportDialog : public vgui::Frame {
    DECLARE_CLASS_SIMPLE(VguiExportDialog, vgui::Frame);
public:
    VguiExportDialog(vgui::Panel *parent, const char *name);
    void PerformLayout() override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;
    void OnCommand(const char *command) override;
    void setProgress(int current, int total, bool finished, const std::string &error);
private:
    vgui::Label *m_pathLabel = nullptr;
    vgui::Label *m_kindLabel = nullptr;
    vgui::Label *m_codecLabel = nullptr;
    vgui::Label *m_imageLabel = nullptr;
    vgui::Label *m_widthLabel = nullptr;
    vgui::Label *m_heightLabel = nullptr;
    vgui::ComboBox *m_kindCombo = nullptr;
    vgui::ComboBox *m_codecCombo = nullptr;
    vgui::ComboBox *m_imageCombo = nullptr;
    vgui::TextEntry *m_widthEdit = nullptr;
    vgui::TextEntry *m_heightEdit = nullptr;
    vgui::TextEntry *m_pathEdit = nullptr;
    vgui::CheckButton *m_audioCheck = nullptr;
    vgui::CheckButton *m_stereoCheck = nullptr;
    vgui::ProgressBar *m_progress = nullptr;
    vgui::Label *m_status = nullptr;
    vgui::Button *m_exportBtn = nullptr;
    vgui::Button *m_cancelBtn = nullptr;
};

} // namespace sfm_vgui
