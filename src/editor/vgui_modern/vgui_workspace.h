#pragma once
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/Frame.h"
#include "vgui_controls/MenuBar.h"
#include "vgui_controls/Splitter.h"
#include "vgui_controls/PropertySheet.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/TextEntry.h"
#include <map>

#include <string>

namespace sfm_vgui {

// Abstract panel hosting seam so Phase 4 can swap in D3D9 additional-swapchain
// OS-detachable HWNDs without rewriting any VGUI editor panels.
class IDockHost {
public:
    virtual ~IDockHost() = default;
    virtual void registerPanel(const char *id, const char *title, vgui::Panel *panel) = 0;
    virtual bool detachPanel(const char *id) = 0;
    virtual bool redockPanel(const char *id) = 0;
    virtual bool isDetached(const char *id) const = 0;
};

class VguiFloaterFrame : public vgui::Frame {
    DECLARE_CLASS_SIMPLE(VguiFloaterFrame, vgui::Frame);
public:
    VguiFloaterFrame(vgui::Panel *parent, const char *panelId, const char *title, IDockHost *host);
    void OnClose() override;
    void PerformLayout() override;
    void SetContent(vgui::Panel *panel);
private:
    std::string m_panelId;
    IDockHost *m_host = nullptr;
    vgui::Panel *m_content = nullptr;
};

class VguiViewportPanel;
class VguiTransportBar;
class VguiAsePanel;
class VguiTimelinePanel;
class VguiConsolePanel;
class VguiScriptPanel;
class VguiElementViewerPanel;
class VguiGameModeBar;
class VguiSessionHomePanel;
class VguiExportDialog;

class VguiWorkspace : public vgui::EditablePanel, public IDockHost {
    DECLARE_CLASS_SIMPLE(VguiWorkspace, vgui::EditablePanel);
public:
    VguiWorkspace(vgui::Panel *parent, const char *name, vgui::HScheme scheme);
    ~VguiWorkspace() override;

    void PerformLayout() override;
    void OnCommand(const char *command) override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;
    void OnThink() override;

    // IDockHost
    void registerPanel(const char *id, const char *title, vgui::Panel *panel) override;
    bool detachPanel(const char *id) override;
    bool redockPanel(const char *id) override;
    bool isDetached(const char *id) const override;

    void loadLayout();
    void saveLayout() const;

    void showHome(bool show);
    void setStatus(const std::string &text);
    void refreshAll();
    void presentFrame(const unsigned char *bgr, int w, int h, int frame, bool secondary, int pass, int total);
    void appendConsoleLine(const std::string &text, int r, int g, int b);
    void setExportProgress(int current, int total, bool finished, const std::string &error);
    void setGameModeStatus(bool active, const std::string &status);

    VguiViewportPanel *primaryViewport() const { return m_primaryView; }
    VguiViewportPanel *secondaryViewport() const { return m_secondaryView; }

private:
    struct HostedPanel {
        std::string title;
        vgui::Panel *panel = nullptr;
        vgui::Panel *homeParent = nullptr;
        VguiFloaterFrame *floater = nullptr;
        int homeIndex = -1;
    };

    void buildMenuBar();
    void toggleExportDialog();
    void resetDockSizes();
    MESSAGE_FUNC(OnConsoleEnter, "TextNewLine");

    vgui::MenuBar *m_menuBar = nullptr;
    vgui::Label *m_sessionTitle = nullptr;
    vgui::EditablePanel *m_statusBar = nullptr;
    vgui::Label *m_consoleLabel = nullptr;
    vgui::TextEntry *m_consoleEntry = nullptr;
    vgui::Label *m_sessionInfo = nullptr;
    vgui::Label *m_statusLabel = nullptr;
    VguiGameModeBar *m_gameBar = nullptr;
    VguiSessionHomePanel *m_homePanel = nullptr;

    vgui::EditablePanel *m_dockRoot = nullptr;
    vgui::Splitter *m_vertSplit = nullptr;
    vgui::Splitter *m_topSplitLeft = nullptr;
    vgui::PropertySheet *m_leftTabs = nullptr;
    vgui::PropertySheet *m_timelineTabs = nullptr;
    vgui::Panel *m_primaryPage = nullptr;
    vgui::Panel *m_secondaryPage = nullptr;

    VguiAsePanel *m_asePanel = nullptr;
    VguiViewportPanel *m_primaryView = nullptr;
    VguiViewportPanel *m_secondaryView = nullptr;
    VguiTimelinePanel *m_timelinePanel = nullptr;
    vgui::PropertySheet *m_rightTabs = nullptr;
    VguiElementViewerPanel *m_elementViewer = nullptr;
    VguiConsolePanel *m_consolePanel = nullptr;
    VguiScriptPanel *m_scriptPanel = nullptr;
    VguiExportDialog *m_exportDialog = nullptr;

    std::map<std::string, HostedPanel> m_hosted;
    double m_topFraction = -1.0, m_leftFraction = -1.0;
    bool m_dockSizesSet = false;
    std::string m_lastSessionTitle, m_lastSessionInfo;
    bool m_homeVisible = false;
};

} // namespace sfm_vgui
