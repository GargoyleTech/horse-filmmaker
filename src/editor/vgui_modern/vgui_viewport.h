#pragma once
#include "vgui_controls/Panel.h"
#include <vector>

namespace sfm_vgui {

class VguiViewportPanel : public vgui::Panel {
    DECLARE_CLASS_SIMPLE(VguiViewportPanel, vgui::Panel);
public:
    VguiViewportPanel(vgui::Panel *parent, const char *name, bool secondary);
    ~VguiViewportPanel() override;

    void updateFrameBgr(const unsigned char *bgr, int w, int h, int frame, int pass, int total);
    int presentedFrame() const { return m_frame; }
    int currentPass() const { return m_pass; }
    int totalPasses() const { return m_total; }
    void Paint() override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;

    void OnMousePressed(vgui::MouseCode code) override;
    void OnMouseReleased(vgui::MouseCode code) override;
    void OnCursorMoved(int x, int y) override;
    void OnMouseWheeled(int delta) override;
    void OnKeyCodePressed(vgui::KeyCode code) override;

private:
    bool m_secondary = false;
    int m_texId = -1;
    int m_texW = 0, m_texH = 0;
    int m_frame = 0, m_pass = 1, m_total = 1;
    std::vector<unsigned char> m_rgba;
    vgui::HFont m_font = vgui::INVALID_FONT;
    vgui::HFont m_warningFont = vgui::INVALID_FONT;
    bool m_dragging = false;
    int m_dragButton = 0;
    int m_lastX = 0, m_lastY = 0;
};

} // namespace sfm_vgui
