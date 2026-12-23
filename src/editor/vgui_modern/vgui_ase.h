#pragma once
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/TreeView.h"
#include "vgui_controls/Slider.h"
#include "vgui_controls/ListPanel.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/TextEntry.h"
#include <vector>
#include <utility>

namespace sfm_vgui {

class VguiAsePanel : public vgui::EditablePanel {
    DECLARE_CLASS_SIMPLE(VguiAsePanel, vgui::EditablePanel);
public:
    VguiAsePanel(vgui::Panel *parent, const char *name);

    void PerformLayout() override;
    void OnCommand(const char *command) override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;
    void OnThink() override;
    MESSAGE_FUNC(OnSliderMoved, "SliderMoved");
    MESSAGE_FUNC_INT(OnTreeItemSelected, "TreeViewItemSelected", itemIndex);
    MESSAGE_FUNC(OnFilterChanged, "TextChanged");

    void rebuildTree();
    void rebuildPresets();

private:
    vgui::TextEntry *m_filterEdit = nullptr;
    vgui::Label *m_filterLabel = nullptr;
    vgui::TreeView *m_tree = nullptr;
    vgui::ListPanel *m_presetList = nullptr;
    vgui::Label *m_presetHeading = nullptr;
    vgui::Label *m_controlHeading = nullptr;
    vgui::Slider *m_presetSlider = nullptr;
    vgui::Button *m_applyPresetBtn = nullptr;
    vgui::Button *m_capturePresetBtn = nullptr;
    vgui::Label *m_controlLabel = nullptr;
    vgui::Slider *m_controlSlider = nullptr;
    vgui::Label *m_valueLabel = nullptr;
    std::vector<std::pair<int, int>> m_presetRefs;
    size_t m_lastLogCount = size_t(-1);
    int m_lastClipRevision = -1;
    bool m_hadSceneItems = false;
};

} // namespace sfm_vgui
