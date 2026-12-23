#pragma once
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Slider.h"
#include "vgui_controls/ScrollBar.h"
#include <string>
#include <utility>
#include <vector>

namespace sfm_vgui {

// Transport play/pause button that draws its own icon (triangle / pause bars) in the scheme's button color.
class VguiPlayButton : public vgui::Button {
    DECLARE_CLASS_SIMPLE(VguiPlayButton, vgui::Button);
public:
    VguiPlayButton(vgui::Panel *parent, const char *name, vgui::Panel *target, const char *cmd)
        : BaseClass(parent, name, "", target, cmd) {}
    void setPlaying(bool p) { m_playing = p; }
    void setIconColor(const Color &c) { m_color = c; }
    void Paint() override;
private:
    bool m_playing = false;
    Color m_color{255, 153, 35, 255};
};

// Stock-style clip player strip: VCR buttons centered under the viewport.
class VguiTransportBar : public vgui::EditablePanel {
    DECLARE_CLASS_SIMPLE(VguiTransportBar, vgui::EditablePanel);
public:
    static constexpr int kHeight = 76;
    VguiTransportBar(vgui::Panel *parent, const char *name, vgui::Panel *timeline);
    void PerformLayout() override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;
    void OnThink() override;
    void OnCommand(const char *command) override;
private:
    MESSAGE_FUNC_INT(OnScrubberMoved, "SliderMoved", position);
    vgui::Panel *m_timeline;
    vgui::Button *m_firstBtn, *m_prevBtn, *m_nextBtn, *m_lastBtn;
    vgui::Button *m_prevShotBtn, *m_nextShotBtn, *m_recordBtn, *m_loopBtn;
    vgui::Slider *m_scrubber;
    VguiPlayButton *m_playBtn;
    vgui::HFont m_vcrFont = vgui::INVALID_FONT;
    int m_lastCount = -1;
    double m_lastFps = 0.0;
};

class VguiTimelinePanel : public vgui::EditablePanel {
    DECLARE_CLASS_SIMPLE(VguiTimelinePanel, vgui::EditablePanel);
public:
    VguiTimelinePanel(vgui::Panel *parent, const char *name);

    void PerformLayout() override;
    void Paint() override;
    void ApplySchemeSettings(vgui::IScheme *scheme) override;
    void OnCommand(const char *command) override;
    void OnThink() override;
    void OnMousePressed(vgui::MouseCode code) override;
    void OnMouseReleased(vgui::MouseCode code) override;
    void OnCursorMoved(int x, int y) override;
    void OnMouseWheeled(int delta) override;

    void refreshReadout();
    void frameSession();

private:
    const Color &laneBandColor(int lane) const;
    void updateTrackScroll();
    std::vector<std::pair<int, int>> visibleRows(int y, int h) const;
    void paintFilmBands(int x, int y, int w, int h, const std::vector<std::pair<int, int>> &rows);
    void paintRuler(int x, int y, int w, int h, bool bottom);
    void paintClipMode(int x, int y, int w, int h);
    void paintMotionMode(int x, int y, int w, int h);
    void paintGraphMode(int x, int y, int w, int h);
    int tickFromX(int px, int x, int w) const;
    int xFromTick(int tick, int x, int w) const;

    vgui::Button *m_clipBtn = nullptr;
    vgui::Button *m_motionBtn = nullptr;
    vgui::Button *m_graphBtn = nullptr;
    vgui::Button *m_bladeBtn = nullptr;
    vgui::Button *m_deleteBtn = nullptr;
    vgui::Button *m_mergeBtn = nullptr;
    vgui::Button *m_compactBtn = nullptr;
    vgui::Button *m_keyBtn = nullptr;
    vgui::Button *m_flatBtn = nullptr;
    vgui::Label *m_timeLabel = nullptr;
    vgui::ScrollBar *m_trackScroll = nullptr;
    int m_scrollRange = -1, m_scrollWindow = -1;

    vgui::HFont m_font = vgui::INVALID_FONT;
    Color m_frameBg{66, 66, 66, 255};
    int m_lastFrame = -1;
    bool m_lastPlaying = false;
    // Legacy BoxRocket.res palette (defaults match the retail scheme)
    Color m_tickMajor{255, 255, 63, 192};
    Color m_tickMinor{255, 255, 63, 127};
    Color m_tickLabel{255, 255, 255, 127};
    Color m_scrubber{100, 150, 255, 192};
    Color m_timelineBg{0, 0, 0, 128};
    Color m_clipSelected{255, 155, 0, 255};
    Color m_clipUnselected{150, 150, 150, 255};
    Color m_clipBackground{180, 180, 180, 128};
    Color m_clipText{220, 220, 220, 255};
    Color m_trackBorder{0, 0, 0, 255};
    Color m_previewColor{0, 200, 0, 127};
    // FilmStrip.* palette (retail film-strip track bands)
    Color m_filmBg{75, 75, 220, 128};
    Color m_audioBg{75, 220, 75, 128};
    Color m_fxBg{220, 75, 75, 128};
    Color m_channelsBg{220, 200, 75, 128};
    Color m_sprocket{31, 31, 31, 128};
    Color m_graphBackground{128, 128, 128, 255};
    Color m_graphGrid{64, 64, 64, 255};
    Color m_graphFont{255, 255, 255, 255};
    Color m_graphCurve{32, 192, 192, 255};
    Color m_graphKey{0, 0, 0, 255};
    Color m_graphAxes[3]{{255, 0, 0, 255}, {0, 255, 0, 255}, {0, 0, 255, 255}};
    Color m_otherLayer{150, 150, 150, 255};
    Color m_motionBase{0, 255, 255, 255};
    Color m_motionWrite{220, 200, 50, 255};
    int m_viewMinTick = 0;
    int m_viewMaxTick = 100000;
    bool m_scrubbing = false;
    bool m_draggingClip = false;
    std::string m_dragClipGuid;
    int m_dragStartX = 0;
    int m_dragProposedTick = 0;
};

} // namespace sfm_vgui
