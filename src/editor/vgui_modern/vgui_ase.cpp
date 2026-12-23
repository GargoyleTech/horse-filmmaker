#include "viewmodel/editor_controller.h"
#include "vgui_ase.h"
#include "tier1/KeyValues.h"
#include "vgui/IScheme.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <map>

namespace sfm_vgui {

VguiAsePanel::VguiAsePanel(vgui::Panel *parent, const char *name)
    : BaseClass(parent, name) {
    SetPaintBackgroundEnabled(true);
    m_filterLabel = new vgui::Label(this, "FilterLabel", "Search:");
    m_filterEdit = new vgui::TextEntry(this, "AseFilter");
    m_filterEdit->AddActionSignalTarget(this);
    m_tree = new vgui::TreeView(this, "AseTree");
    m_tree->AddActionSignalTarget(this);

    m_presetHeading = new vgui::Label(this, "PresetHeading", "Presets");
    m_presetList = new vgui::ListPanel(this, "PresetList");
    m_presetList->SetSize(220, 160);
    m_presetList->AddColumnHeader(0, "preset", "Preset", 136, vgui::ListPanel::COLUMN_RESIZEWITHWINDOW);
    m_presetList->AddColumnHeader(1, "group", "Group", 82, vgui::ListPanel::COLUMN_FIXEDSIZE);
    m_presetSlider = new vgui::Slider(this, "PresetSlider");
    m_presetSlider->SetRange(0, 100);
    m_presetSlider->SetValue(100);
    m_applyPresetBtn = new vgui::Button(this, "ApplyPreset", "Apply Preset", this, "apply_preset");
    m_capturePresetBtn = new vgui::Button(this, "CapturePreset", "Capture", this, "capture_preset");

    m_controlHeading = new vgui::Label(this, "ControlHeading", "Controls");
    m_controlLabel = new vgui::Label(this, "CtrlLabel", "Control: (none)");
    m_controlSlider = new vgui::Slider(this, "CtrlSlider");
    m_controlSlider->SetRange(0, 1000);
    m_controlSlider->SetValue(0);
    m_controlSlider->SetEnabled(false);
    m_controlSlider->AddActionSignalTarget(this);
    m_valueLabel = new vgui::Label(this, "CtrlValue", "0.000");

    rebuildPresets();
}

void VguiAsePanel::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    SetBgColor(scheme ? scheme->GetColor("Frame.BgColor", Color(66, 66, 66, 255)) : Color(66, 66, 66, 255));
    if (scheme) {
        const auto font = scheme->GetFont("DefaultVerySmall", false);
        if (font != vgui::INVALID_FONT) {
            m_tree->SetFont(font);
            m_presetList->SetFont(font);
            m_filterEdit->SetFont(font);
            for (auto *label : {m_filterLabel, m_presetHeading, m_controlHeading, m_controlLabel, m_valueLabel})
                label->SetFont(font);
        }
        m_presetList->SetColumnHeaderHeight(16);
        m_tree->SetTreeIndent(12);
    }
}

void VguiAsePanel::PerformLayout() {
    BaseClass::PerformLayout();
    int w = 0, h = 0;
    GetSize(w, h);
    // CBaseAnimationSetEditor defaults to LAYOUT_SPLIT: groups on the
    // left, preset faders above the attribute controls on the right.
    const bool stacked = w < 360;
    const int leftW = stacked ? w : w / 2;
    const int leftH = stacked ? h * 2 / 5 : h;
    const int rightX = stacked ? 4 : leftW + 4;
    const int rightY = stacked ? leftH + 4 : 4;
    const int rightW = std::max(1, w - rightX - 4);
    const int rightH = std::max(1, h - rightY - 4);
    const int presetH = rightH * 3 / 5;
    m_filterLabel->SetBounds(4, 4, 44, 18);
    m_filterEdit->SetBounds(50, 4, std::max(1, leftW - 54), 18);
    m_tree->SetBounds(4, 26, std::max(1, leftW - 8), std::max(1, leftH - 30));

    m_presetHeading->SetBounds(rightX, rightY, rightW, 18);
    m_presetList->SetBounds(rightX, rightY + 20, rightW, std::max(1, presetH - 70));
    m_presetSlider->SetBounds(rightX, rightY + presetH - 48, rightW, 22);
    const int bw = std::max(1, (rightW - 4) / 2);
    m_applyPresetBtn->SetBounds(rightX, rightY + presetH - 24, bw, 20);
    m_capturePresetBtn->SetBounds(rightX + bw + 4, rightY + presetH - 24, bw, 20);

    const int controlY = rightY + presetH + 4;
    m_controlHeading->SetBounds(rightX, controlY, rightW, 18);
    m_controlLabel->SetBounds(rightX, controlY + 20, rightW, 18);
    m_controlSlider->SetBounds(rightX, controlY + 40, std::max(1, rightW - 54), 22);
    m_valueLabel->SetBounds(rightX + rightW - 50, controlY + 40, 50, 20);
}

static std::string lower(std::string text) {
    for (char &ch : text) ch = char(std::tolower(static_cast<unsigned char>(ch)));
    return text;
}

void VguiAsePanel::rebuildTree() {
    m_tree->RemoveAll(false);
    auto &ctrl = sfm_core::EditorController::instance();
    const auto &s = ctrl.session();
    m_lastClipRevision = s.clipRevision;
    m_lastLogCount = s.floatLogs.size();
    m_hadSceneItems = !s.items.empty();
    auto addNode = [&](const std::string &name, int parent, int logIndex) {
        KeyValues *kv = new KeyValues("Item");
        kv->SetString("Text", name.c_str());
        kv->SetInt("logIndex", logIndex);
        int node = m_tree->AddItem(kv, parent);
        kv->deleteThis();
        return node;
    };
    const int root = addNode("Animation Sets", -1, -1);
    char filterText[128]{};
    m_filterEdit->GetText(filterText, sizeof(filterText));
    const std::string filter = lower(filterText);
    std::map<int, std::string> modelNames;
    std::map<int, int> modelNodes;
    std::map<std::string, int> namedNodes;
    std::map<std::pair<int, std::string>, int> groupNodes;
    for (const auto &item : s.items) {
        if (item.kind != 0) continue;
        if (item.id >= 0) modelNames.emplace(item.id, item.name);
        if (s.floatLogs.empty() && lower(item.name).find(filter) != std::string::npos && !namedNodes.count(item.name))
            namedNodes[item.name] = addNode(item.name, root, -1);
    }
    for (size_t i = 0; i < s.floatLogs.size(); ++i) {
        const auto &fl = s.floatLogs[i];
        const auto model = modelNames.find(fl.model);
        const std::string modelName = model == modelNames.end() ? (fl.group.empty() ? "Controls" : fl.group) : model->second;
        if (!filter.empty() && lower(modelName + " " + fl.group + " " + fl.name).find(filter) == std::string::npos) continue;
        int parent = root;
        if (fl.model < 0) {
            // Camera and light logs do not carry a model handle. Their
            // channel group name identifies the animation set instead.
            if (!namedNodes.count(modelName)) namedNodes[modelName] = addNode(modelName, root, -1);
            parent = namedNodes[modelName];
        } else {
            if (!modelNodes.count(fl.model)) modelNodes[fl.model] = addNode(modelName, root, -1);
            parent = modelNodes[fl.model];
        }
        if (!fl.group.empty() && fl.group != modelName) {
            const auto key = std::make_pair(fl.model, fl.group);
            if (!groupNodes.count(key)) groupNodes[key] = addNode(fl.group, parent, -1);
            parent = groupNodes[key];
        }
        addNode(fl.name, parent, int(i));
    }
    m_tree->ExpandItem(root, true);
    for (const auto &model : modelNodes) m_tree->ExpandItem(model.second, true);
    for (const auto &model : namedNodes) m_tree->ExpandItem(model.second, true);
    if (!filter.empty()) for (const auto &group : groupNodes) m_tree->ExpandItem(group.second, true);
}

void VguiAsePanel::OnFilterChanged() { rebuildTree(); }

void VguiAsePanel::OnThink() {
    BaseClass::OnThink();
    const auto &s = sfm_core::EditorController::instance().session();
    if (m_lastLogCount != s.floatLogs.size() || m_lastClipRevision != s.clipRevision || (!m_hadSceneItems && !s.items.empty()))
        rebuildTree();
}

void VguiAsePanel::rebuildPresets() {
    m_presetList->DeleteAllItems();
    m_presetRefs.clear();
    auto &pe = sfm_core::EditorController::instance().presets();
    int first = -1;
    auto addPreset = [&](int groupIndex, int presetIndex, const std::string &name, const std::string &group) {
        KeyValues *kv = new KeyValues("Preset", "preset", name.c_str());
        kv->SetString("group", group.c_str());
        const int item = m_presetList->AddItem(kv, m_presetRefs.size(), false, false);
        if (first < 0) first = item;
        m_presetRefs.emplace_back(groupIndex, presetIndex);
        kv->deleteThis();
    };
    for (size_t i = 0; i < pe.proceduralPresets().size(); ++i)
        addPreset(-1, int(i), pe.proceduralPresets()[i].name, "Procedural");
    for (size_t g = 0; g < pe.userGroups().size(); ++g) {
        const auto &group = pe.userGroups()[g];
        for (size_t p = 0; p < group.presets.size(); ++p) {
            addPreset(int(g), int(p), group.presets[p].name, group.name);
        }
    }
    if (first >= 0) m_presetList->SetSingleSelectedItem(first);
}

void VguiAsePanel::OnTreeItemSelected(int itemIndex) {
    if (itemIndex < 0) return;
    KeyValues *data = m_tree->GetItemData(itemIndex);
    if (!data) return;
    const int logIdx = data->GetInt("logIndex", -1);
    auto &ctrl = sfm_core::EditorController::instance();
    ctrl.selection().selectedLogIndices.clear();
    if (logIdx >= 0 && size_t(logIdx) < ctrl.session().floatLogs.size()) {
        ctrl.selection().selectedLogIndices.insert(size_t(logIdx));
        const auto &fl = ctrl.session().floatLogs[size_t(logIdx)];
        const int headTick = int(std::llround(double(ctrl.session().frame) * 10000.0 / std::max(1.0, ctrl.session().fps)));
        const float val = sfm_core::GraphCurveModel::evaluateFloatKeys(fl.times, fl.values, headTick, fl.neutral);
        m_controlLabel->SetText(fl.name.c_str());
        m_controlSlider->SetEnabled(true);
        m_controlSlider->SetValue(std::clamp(int(std::llround(val * 1000.f)), 0, 1000), false);
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%.3f", val);
        m_valueLabel->SetText(buf);
    } else {
        m_controlLabel->SetText("Control: (none)");
        m_controlSlider->SetEnabled(false);
        m_valueLabel->SetText("0.000");
    }
}

void VguiAsePanel::OnSliderMoved() {
    auto &ctrl = sfm_core::EditorController::instance();
    if (ctrl.selection().selectedLogIndices.empty()) return;
    const float val = float(m_controlSlider->GetValue()) / 1000.f;
    char buf[32]{};
    std::snprintf(buf, sizeof(buf), "%.3f", val);
    m_valueLabel->SetText(buf);
    for (size_t idx : ctrl.selection().selectedLogIndices) {
        ctrl.setControlValue(idx, val);
    }
}

void VguiAsePanel::OnCommand(const char *cmd) {
    auto &ctrl = sfm_core::EditorController::instance();
    if (!_stricmp(cmd, "apply_preset")) {
        if (!m_presetList->GetSelectedItemsCount()) return;
        const auto sel = m_presetList->GetItemUserData(m_presetList->GetSelectedItem(0));
        if (sel >= m_presetRefs.size()) return;
        const float weight = float(m_presetSlider->GetValue()) / 100.f;
        const auto ref = m_presetRefs[sel];
        auto &presets = ctrl.presets();
        if (ref.first < 0 && size_t(ref.second) < presets.proceduralPresets().size())
            ctrl.applyPreset(presets.proceduralPresets()[ref.second], weight);
        else if (size_t(ref.first) < presets.userGroups().size()) {
            const auto &group = presets.userGroups()[ref.first];
            if (size_t(ref.second) < group.presets.size()) ctrl.applyPreset(group.presets[ref.second], weight);
        }
    } else if (!_stricmp(cmd, "capture_preset")) {
        ctrl.capturePreset("User", "Pose");
        rebuildPresets();
    } else {
        BaseClass::OnCommand(cmd);
    }
}

} // namespace sfm_vgui
