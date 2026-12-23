#include "viewmodel/editor_controller.h"
#include "vgui_viewport.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/IInput.h"
#include "vgui/MouseCode.h"
#include "vgui/KeyCode.h"
#include <algorithm>
#include <cstdio>
#include <string>

namespace sfm_vgui {

VguiViewportPanel::VguiViewportPanel(vgui::Panel *parent, const char *name, bool secondary)
    : BaseClass(parent, name), m_secondary(secondary) {
    SetPaintBackgroundEnabled(true);
    SetMouseInputEnabled(true);
    SetKeyBoardInputEnabled(true);
}

VguiViewportPanel::~VguiViewportPanel() {
    if (m_texId >= 0 && vgui::surface()) {
        vgui::surface()->DestroyTextureID(m_texId);
        m_texId = -1;
    }
}

void VguiViewportPanel::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    SetBgColor(Color(0, 0, 0, 255));
    if (scheme) {
        m_font = scheme->GetFont("DefaultVerySmall", IsProportional());
        if (m_font == vgui::INVALID_FONT) m_font = scheme->GetFont("Default", IsProportional());
        m_warningFont = scheme->GetFont("Trebuchet24", IsProportional());
        if (m_warningFont == vgui::INVALID_FONT) m_warningFont = m_font;
    }
}

void VguiViewportPanel::updateFrameBgr(const unsigned char *bgr, int w, int h, int frame, int pass, int total) {
    if (!bgr || w <= 0 || h <= 0 || !vgui::surface()) return;
    const size_t pixels = size_t(w) * size_t(h);
    m_rgba.resize(pixels * 4);
    for (size_t i = 0; i < pixels; ++i) {
        m_rgba[i * 4 + 0] = bgr[i * 3 + 2];
        m_rgba[i * 4 + 1] = bgr[i * 3 + 1];
        m_rgba[i * 4 + 2] = bgr[i * 3 + 0];
        m_rgba[i * 4 + 3] = 255;
    }
    if (m_texId < 0) m_texId = vgui::surface()->CreateNewTextureID(true);
    vgui::surface()->DrawSetTextureRGBA(m_texId, m_rgba.data(), w, h);
    m_texW = w;
    m_texH = h;
    m_frame = frame;
    m_pass = pass;
    m_total = total;
}

void VguiViewportPanel::Paint() {
    auto *surf = vgui::surface();
    if (!surf) return;
    int w = 0, h = 0;
    GetSize(w, h);
    if (w <= 0 || h <= 0) return;

    surf->DrawSetColor(0, 0, 0, 255);
    surf->DrawFilledRect(0, 0, w, h);

    if (m_texId >= 0 && m_texW > 0 && m_texH > 0) {
        // Fit image preserving aspect ratio (letterbox/pillarbox).
        const float srcAsp = float(m_texW) / float(m_texH);
        const float dstAsp = float(w) / float(h);
        int dw = w, dh = h, dx = 0, dy = 0;
        if (dstAsp > srcAsp) {
            dw = int(float(h) * srcAsp);
            dx = (w - dw) / 2;
        } else {
            dh = int(float(w) / srcAsp);
            dy = (h - dh) / 2;
        }
        surf->DrawSetColor(255, 255, 255, 255);
        surf->DrawSetTexture(m_texId);
        surf->DrawTexturedRect(dx, dy, dx + dw, dy + dh);
        // Subtle 90% title-safe guide frame
        const int sx = dx + dw / 20;
        const int sy = dy + dh / 20;
        surf->DrawSetColor(239, 171, 70, 60);
        surf->DrawOutlinedRect(sx, sy, dx + dw - dw / 20, dy + dh - dh / 20);
    } else if (m_font != vgui::INVALID_FONT) {
        const auto &ctrl = sfm_core::EditorController::instance();
        const bool noMap = ctrl.isSessionReady() && ctrl.session().map.empty() && !ctrl.isMapLoaded();
        const wchar_t *msg = noMap ? L"NO MAP LOADED!" : m_secondary ? L"Secondary Viewport (No Frame)" : L"Waiting for Frame";
        const auto font = noMap ? m_warningFont : m_font;
        int textW = 0, textH = 0;
        surf->GetTextSize(font, msg, textW, textH);
        surf->DrawSetTextFont(font);
        surf->DrawSetTextColor(noMap ? Color(255, 0, 0, 255) : Color(180, 180, 180, 255));
        surf->DrawSetTextPos(std::max(0, (w - textW) / 2), noMap ? 14 : std::max(0, (h - textH) / 2));
        surf->DrawPrintText(msg, int(wcslen(msg)));
    }
}

void VguiViewportPanel::OnMousePressed(vgui::MouseCode code) {
    RequestFocus();
    if (code == MOUSE_LEFT || code == MOUSE_RIGHT || code == MOUSE_MIDDLE) {
        m_dragging = true;
        m_dragButton = int(code);
        vgui::input()->GetCursorPos(m_lastX, m_lastY);
        vgui::input()->SetMouseCapture(GetVPanel());
        if (code == MOUSE_LEFT && !m_secondary) {
            sfm_core::EditorController::instance().setUseWorkCamera(true);
        }
    }
}

void VguiViewportPanel::OnMouseReleased(vgui::MouseCode code) {
    if (m_dragging && int(code) == m_dragButton) {
        m_dragging = false;
        vgui::input()->SetMouseCapture(NULL);
    }
}

void VguiViewportPanel::OnCursorMoved(int, int) {
    if (!m_dragging) return;
    int cx = 0, cy = 0;
    vgui::input()->GetCursorPos(cx, cy);
    const float dx = float(cx - m_lastX);
    const float dy = float(cy - m_lastY);
    m_lastX = cx;
    m_lastY = cy;
    auto &ctrl = sfm_core::EditorController::instance();
    if (m_dragButton == MOUSE_LEFT) {
        ctrl.orbitWorkCamera(-dx * 0.25f, dy * 0.25f);
    } else if (m_dragButton == MOUSE_MIDDLE || m_dragButton == MOUSE_RIGHT) {
        ctrl.panWorkCamera(-dx * 0.5f, dy * 0.5f);
    }
}

void VguiViewportPanel::OnMouseWheeled(int delta) {
    sfm_core::EditorController::instance().zoomWorkCamera(-float(delta) * 2.f);
}

void VguiViewportPanel::OnKeyCodePressed(vgui::KeyCode code) {
    auto &ctrl = sfm_core::EditorController::instance();
    switch (code) {
        case KEY_W: ctrl.moveWorkCamera(16.f, 0.f, 0.f); break;
        case KEY_S: ctrl.moveWorkCamera(-16.f, 0.f, 0.f); break;
        case KEY_A: ctrl.moveWorkCamera(0.f, -16.f, 0.f); break;
        case KEY_D: ctrl.moveWorkCamera(0.f, 16.f, 0.f); break;
        case KEY_Z: ctrl.moveWorkCamera(0.f, 0.f, -16.f); break;
        case KEY_X: ctrl.moveWorkCamera(0.f, 0.f, 16.f); break;
        case KEY_SPACE: ctrl.togglePlay(); break;
        case KEY_LEFT: ctrl.stepFrame(-1); break;
        case KEY_RIGHT: ctrl.stepFrame(1); break;
        default: BaseClass::OnKeyCodePressed(code); break;
    }
}

} // namespace sfm_vgui
