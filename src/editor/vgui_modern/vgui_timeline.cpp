#include "viewmodel/editor_controller.h"
#include "vgui_timeline.h"
#include "math/time_display.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/IInput.h"
#include "vgui/MouseCode.h"
#include "vgui/KeyCode.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <set>
#include <vector>

namespace sfm_vgui {

static constexpr int kToolbarH = 26;
// The classic timeline uses a 16px tick track plus a 4px border, a 25px
// head inset, 50px film clips, and 26px ordinary clips. See cliptimeline.cpp
// and clipeditorbasepage.h in editor/vgui.
static constexpr int kRulerH = 20;
static constexpr int kTimeInset = 25;
static constexpr int kGroupH = 18;
static constexpr int kFilmClipH = 50;
static constexpr int kFilmPadding = 24;
static constexpr int kFilmLaneH = kGroupH + 2 * kFilmPadding + kFilmClipH;
static constexpr int kOtherLaneH = kGroupH + 26 + 4;
static int laneHeight(int lane) { return lane <= 0 ? kFilmLaneH : kOtherLaneH; }
static int clipInset(int lane) { return kGroupH + (lane == 0 ? kFilmPadding : 2); }
static int clipBottomInset(int lane) { return lane == 0 ? kFilmPadding : 2; }

static std::vector<int> visibleLanes(const sfm_core::EditorSession &s) {
    std::set<int> lanes;
    if (s.pictureVisible) lanes.insert(0);
    for (const auto &track : s.tracks) {
        const auto group = s.timelineGroups.find(track.second.groupKey);
        if (group == s.timelineGroups.end() || group->second.visible) lanes.insert(track.first);
    }
    for (const auto &c : s.clips)
        if (c.lane > 0 && !s.tracks.count(c.lane)) lanes.insert(c.lane);
    return {lanes.begin(), lanes.end()};
}

static Color composite(Color foreground, Color background) {
    const int alpha = foreground.a();
    return Color((foreground.r() * alpha + background.r() * (255 - alpha)) / 255,
                 (foreground.g() * alpha + background.g() * (255 - alpha)) / 255,
                 (foreground.b() * alpha + background.b() * (255 - alpha)) / 255, 255);
}

static Color shade(Color color, int delta) {
    return Color(std::clamp(color.r() + delta, 0, 255),
                 std::clamp(color.g() + delta, 0, 255),
                 std::clamp(color.b() + delta, 0, 255), color.a());
}

// Draw only text that fits its own clip or track, including when zoomed out.
static void timelineText(vgui::HFont font, const std::string &text, Color color, int x, int y, int maxWidth) {
    if (font == vgui::INVALID_FONT || text.empty() || maxWidth <= 0) return;
    wchar_t label[256]{};
    if (!MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, label, 256)) return;
    auto *surf = vgui::surface();
    int width = 0, height = 0;
    size_t length = wcslen(label);
    surf->GetTextSize(font, label, width, height);
    while (width > maxWidth && length > 0) {
        label[--length] = 0;
        surf->GetTextSize(font, label, width, height);
    }
    surf->DrawSetTextFont(font);
    surf->DrawSetTextColor(color);
    surf->DrawSetTextPos(x, y);
    surf->DrawPrintText(label, int(length));
}

static void drawCurve(const std::vector<sfm_core::CurvePoint> &points, int x, int y, int w, int h,
                      Color color, bool dashed = false) {
    auto *surface = vgui::surface();
    surface->DrawSetColor(color);
    for (size_t i = 1; i < points.size(); ++i) {
        if (dashed && i % 2 == 0) continue;
        const auto &a = points[i - 1];
        const auto &b = points[i];
        if (!std::isfinite(a.x) || !std::isfinite(a.y) || !std::isfinite(b.x) || !std::isfinite(b.y)) continue;
        const auto pixelX = [&](float value) { return x + int(std::clamp(value, 0.f, float(w))); };
        const auto pixelY = [&](float value) { return y + int(std::clamp(value, 0.f, float(h))); };
        surface->DrawLine(pixelX(a.x), pixelY(a.y), pixelX(b.x), pixelY(b.y));
    }
}

VguiTimelinePanel::VguiTimelinePanel(vgui::Panel *parent, const char *name)
    : BaseClass(parent, name) {
    SetPaintBackgroundEnabled(true);
    SetMouseInputEnabled(true);

    m_clipBtn = new vgui::Button(this, "ModeClip", "Clip", this, "mode_clip");
    m_motionBtn = new vgui::Button(this, "ModeMotion", "Motion", this, "mode_motion");
    m_graphBtn = new vgui::Button(this, "ModeGraph", "Graph", this, "mode_graph");
    m_bladeBtn = new vgui::Button(this, "BladeBtn", "Blade", this, "blade");
    m_deleteBtn = new vgui::Button(this, "DeleteBtn", "Del", this, "delete_clips");
    m_mergeBtn = new vgui::Button(this, "MergeBtn", "Merge", this, "merge_clips");
    m_compactBtn = new vgui::Button(this, "CompactBtn", "Compact", this, "compact");
    m_keyBtn = new vgui::Button(this, "KeyBtn", "+Key", this, "insert_key");
    m_flatBtn = new vgui::Button(this, "FlatBtn", "Flatten", this, "flatten_layers");
    m_timeLabel = new vgui::Label(this, "TimeReadout", "00:00:00:00 (0)");
    m_trackScroll = new vgui::ScrollBar(this, "TrackScroll", true);
    m_trackScroll->SetButtonPressedScrollValue(1);
    m_trackScroll->SetVisible(false);
    m_clipBtn->SetSelected(true);
}

void VguiTimelinePanel::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    SetBgColor(Color(66, 66, 66, 255));
    if (scheme) {
        m_tickMajor = scheme->GetColor("IFM.TimeLineTickMajor", m_tickMajor);
        m_tickMinor = scheme->GetColor("IFM.TimeLineTickMinor", m_tickMinor);
        m_tickLabel = scheme->GetColor("IFM.TimeLineTickLabelColor", m_tickLabel);
        m_scrubber = scheme->GetColor("IFM.CurrentTimeScrubber", m_scrubber);
        m_timelineBg = scheme->GetColor("IFM.TimeLineBgColor", m_timelineBg);
        m_clipSelected = scheme->GetColor("Clip.Selected", m_clipSelected);
        m_clipUnselected = scheme->GetColor("Clip.Unselected", m_clipUnselected);
        m_clipText = scheme->GetColor("Label.TextColor", m_clipText);
        m_trackBorder = scheme->GetColor("Clip.TrackBorder", m_trackBorder);
        m_previewColor = scheme->GetColor("IFM.TimeLinePreviewColor", m_previewColor);
        m_frameBg = scheme->GetColor("Frame.BgColor", m_frameBg);
        m_filmBg = scheme->GetColor("FilmStrip.FilmBgColor", m_filmBg);
        m_audioBg = scheme->GetColor("FilmStrip.AudioBgColor", m_audioBg);
        m_fxBg = scheme->GetColor("FilmStrip.FXBgColor", m_fxBg);
        m_channelsBg = scheme->GetColor("FilmStrip.ChannelsBgColor", m_channelsBg);
        m_sprocket = scheme->GetColor("FilmStrip.FgColor", m_sprocket);
        m_graphBackground = scheme->GetColor("SFM.GraphEditorBackgroundColor", m_graphBackground);
        m_graphGrid = scheme->GetColor("SFM.GraphEditorGridColor", m_graphGrid);
        m_graphFont = scheme->GetColor("SFM.GraphEditorFontColor", m_graphFont);
        m_graphCurve = scheme->GetColor("SFM.GraphEditorCurveColor", m_graphCurve);
        m_graphKey = scheme->GetColor("SFM.GraphEditorKeyColor", m_graphKey);
        m_graphAxes[0] = scheme->GetColor("SFM.GraphEditorCurveColorX", m_graphAxes[0]);
        m_graphAxes[1] = scheme->GetColor("SFM.GraphEditorCurveColorY", m_graphAxes[1]);
        m_graphAxes[2] = scheme->GetColor("SFM.GraphEditorCurveColorZ", m_graphAxes[2]);
        m_otherLayer = scheme->GetColor("IFM.CurveOtherLayer", m_otherLayer);
        m_motionBase = scheme->GetColor("IFM.CurveBaseLayer", m_motionBase);
        m_motionWrite = scheme->GetColor("IFM.CurveWriteLayer", m_motionWrite);
        m_font = scheme->GetFont("DefaultVerySmall", IsProportional());
        if (m_font == vgui::INVALID_FONT) m_font = scheme->GetFont("DefaultSmall", IsProportional());
        if (m_font == vgui::INVALID_FONT) m_font = scheme->GetFont("Default", IsProportional());
    }
}

void VguiTimelinePanel::PerformLayout() {
    BaseClass::PerformLayout();
    int w = 0, h = 0;
    GetSize(w, h);
    int x = 4;
    auto place = [&](vgui::Panel *p, int bw) {
        p->SetBounds(x, 2, bw, kToolbarH - 4);
        x += bw + 3;
    };
    place(m_clipBtn, 46);
    place(m_motionBtn, 54);
    place(m_graphBtn, 48);
    x += 8;
    place(m_bladeBtn, 48);
    place(m_deleteBtn, 38);
    place(m_mergeBtn, 48);
    place(m_compactBtn, 60);
    place(m_keyBtn, 44);
    place(m_flatBtn, 56);
    m_timeLabel->SetBounds(x + 8, 2, std::max(120, w - x - 12), kToolbarH - 4);
    m_trackScroll->SetBounds(std::max(0, w - 21), kToolbarH + kRulerH + 4, 16,
                             std::max(0, h - kToolbarH - 2 * kRulerH - 8));
    updateTrackScroll();
}

void VguiTimelinePanel::updateTrackScroll() {
    auto &ctrl = sfm_core::EditorController::instance();
    const auto lanes = visibleLanes(ctrl.session());
    const int bodyH = std::max(1, GetTall() - kToolbarH - 2 * kRulerH - 8);
    // Find how many complete rows fit at the bottom. The position indexes
    // rows so dragging the scrollbar never chops a film strip in half.
    int count = 0, height = 0;
    for (auto it = lanes.rbegin(); it != lanes.rend(); ++it) {
        if (count && height + laneHeight(*it) > bodyH) break;
        height += laneHeight(*it);
        ++count;
    }
    const int range = int(lanes.size());
    int totalHeight = 0;
    for (int lane : lanes) totalHeight += laneHeight(lane);
    const bool visible = ctrl.selection().mode == sfm_core::EditorMode::Clip && totalHeight > bodyH && range > 1;
    const int window = std::max(1, std::min(count, range - (visible ? 1 : 0)));
    if (m_scrollRange != range || m_scrollWindow != window) {
        m_trackScroll->SetRange(0, std::max(1, range));
        m_trackScroll->SetRangeWindow(window);
        m_scrollRange = range;
        m_scrollWindow = window;
    }
    if (m_trackScroll->IsVisible() != visible) m_trackScroll->SetVisible(visible);
    if (!visible && ctrl.selection().mode == sfm_core::EditorMode::Clip && m_trackScroll->GetValue() != 0)
        m_trackScroll->SetValue(0);
}

std::vector<std::pair<int, int>> VguiTimelinePanel::visibleRows(int y, int h) const {
    const auto lanes = visibleLanes(sfm_core::EditorController::instance().session());
    const int start = m_trackScroll->IsVisible() ? m_trackScroll->GetValue() : 0;
    const int end = y + h;
    std::vector<std::pair<int, int>> rows;
    for (size_t i = size_t(std::max(0, start)); i < lanes.size() && y + kGroupH <= end; ++i) {
        rows.emplace_back(lanes[i], y);
        y += laneHeight(lanes[i]);
    }
    return rows;
}

void VguiTimelinePanel::refreshReadout() {
    auto &ctrl = sfm_core::EditorController::instance();
    const auto &s = ctrl.session();
    const std::string tc = sfm_core::TimeDisplay::fromFrame(s.frame, s.fps, sfm_core::TimeDisplay::Timecode);
    char buf[128]{};
    std::snprintf(buf, sizeof(buf), "%s  [F%d / %d]  %.3g fps", tc.c_str(), s.frame, s.count, s.fps);
    m_timeLabel->SetText(buf);
}

void VguiTimelinePanel::frameSession() {
    const auto &s = sfm_core::EditorController::instance().session();
    const double seconds = double(s.count) / std::max(1.0, s.fps);
    m_viewMinTick = 0;
    m_viewMaxTick = int(std::clamp(seconds * 15000.0, 100000.0, 1200000.0));
    m_trackScroll->SetValue(0);
}

void VguiTimelinePanel::OnCommand(const char *cmd) {
    auto &ctrl = sfm_core::EditorController::instance();
    std::string err;
    if (!_stricmp(cmd, "mode_clip")) ctrl.selection().mode = sfm_core::EditorMode::Clip;
    else if (!_stricmp(cmd, "mode_motion")) ctrl.selection().mode = sfm_core::EditorMode::Motion;
    else if (!_stricmp(cmd, "mode_graph")) ctrl.selection().mode = sfm_core::EditorMode::Graph;
    else if (!_stricmp(cmd, "blade")) ctrl.bladeAtPlayhead(false, err);
    else if (!_stricmp(cmd, "delete_clips")) ctrl.deleteSelectedClips(false, err);
    else if (!_stricmp(cmd, "merge_clips")) ctrl.mergeSelectedClips(err);
    else if (!_stricmp(cmd, "compact")) ctrl.compactPictureTrack(err);
    else if (!_stricmp(cmd, "insert_key")) ctrl.insertGraphKeyAtPlayhead();
    else if (!_stricmp(cmd, "flatten_layers")) ctrl.flattenSelectedLayers();
    else {
        BaseClass::OnCommand(cmd);
        return;
    }
    m_clipBtn->SetSelected(ctrl.selection().mode == sfm_core::EditorMode::Clip);
    m_motionBtn->SetSelected(ctrl.selection().mode == sfm_core::EditorMode::Motion);
    m_graphBtn->SetSelected(ctrl.selection().mode == sfm_core::EditorMode::Graph);
    updateTrackScroll();
    refreshReadout();
}

int VguiTimelinePanel::tickFromX(int px, int x, int w) const {
    if (w <= 0) return m_viewMinTick;
    const float u = std::clamp(float(px - x) / float(w), 0.f, 1.f);
    return m_viewMinTick + int(std::llround(double(u) * double(m_viewMaxTick - m_viewMinTick)));
}

int VguiTimelinePanel::xFromTick(int tick, int x, int w) const {
    if (m_viewMaxTick <= m_viewMinTick) return x;
    const double u = (double(tick) - m_viewMinTick) / double(m_viewMaxTick - m_viewMinTick);
    // Motion ranges can use infinite sentinels, so keep offscreen coordinates
    // representable before converting back to integer drawing positions.
    return x + int(std::llround(std::clamp(u * double(w), -1000000.0, 1000000.0)));
}

void VguiTimelinePanel::paintRuler(int x, int y, int w, int h, bool bottom) {
    auto *surf = vgui::surface();
    // CClipEditorTimelinePage::PaintBackground chooses a decimal subdivision
    // with at least three pixels per minor tick and labels every tenth tick.
    const double pixelsPerSecond = double(w) * 10000.0 / std::max(1, m_viewMaxTick - m_viewMinTick);
    const int power = int(std::ceil(std::log10(3.0 / pixelsPerSecond)));
    const int step = std::max(1, int(std::llround(std::pow(10.0, power) * 10000.0)));
    const int decimals = std::clamp(-power - 1, 0, 4);
    const int fontH = m_font == vgui::INVALID_FONT ? 0 : surf->GetFontTall(m_font);
    const int first = (m_viewMinTick / step) * step;
    for (int t = first; t <= m_viewMaxTick; t += step) {
        const int tx = xFromTick(t, x, w);
        if (tx < x || tx > x + w) continue;
        const int index = t / step;
        const bool major = index % 10 == 0;
        const int tickHeight = major ? 6 : index % 5 == 0 ? 5 : 3;
        surf->DrawSetColor(major ? m_tickMajor : m_tickMinor);
        const int tickY = bottom ? y + h - tickHeight : y + 1;
        surf->DrawFilledRect(tx, tickY, tx + 1, tickY + tickHeight - 1);
        if (major && fontH > 0) {
            wchar_t label[32]{};
            std::swprintf(label, 32, L"%.*f", decimals, double(t) / 10000.0);
            int labelW = 0, labelH = 0;
            surf->GetTextSize(m_font, label, labelW, labelH);
            const int labelX = tx - labelW / 2;
            if (labelX < 0 || labelX + labelW > x + w) continue;
            surf->DrawSetTextFont(m_font);
            surf->DrawSetTextColor(m_tickLabel);
            surf->DrawSetTextPos(labelX, bottom ? y + h - fontH - 6 : y + 6);
            surf->DrawPrintText(label, int(wcslen(label)));
        }
    }
}


const Color &VguiTimelinePanel::laneBandColor(int lane) const {
    if (lane == 0) return m_filmBg;
    const auto &tracks = sfm_core::EditorController::instance().session().tracks;
    auto it = tracks.find(lane);
    if (it != tracks.end()) {
        switch (it->second.kind) {
        case 0: return m_channelsBg;
        case 2: return m_fxBg;
        case 3: return m_filmBg;
        default: break;
        }
    }
    return m_audioBg;
}

// Draw the group heading and inset film strip over the dark timeline canvas.
void VguiTimelinePanel::paintFilmBands(int x, int y, int w, int h, const std::vector<std::pair<int, int>> &rows) {
    auto *surf = vgui::surface();
    const auto &s = sfm_core::EditorController::instance().session();
    constexpr int boxSize = 4, xGap = 12;
    const int movieEnd = int(std::llround(double(s.count) * 10000.0 / std::max(1.0, s.fps)));
    const int mx0 = std::clamp(xFromTick(0, x, w), x, x + w);
    const int mx1 = std::clamp(xFromTick(movieEnd, x, w), x, x + w);

    for (const auto &rowInfo : rows) {
        const int row = rowInfo.first;
        const int laneH = laneHeight(row);
        const int ly = rowInfo.second;
        if (ly + kGroupH > y + h) break;
        std::string name = row == 0 ? (s.pictureName.empty() ? "Film" : s.pictureName) : "";
        auto it = s.tracks.find(row);
        if (it != s.tracks.end()) name = it->second.name;
        const Color band = laneBandColor(row);
        const int bot = std::min(ly + laneH, y + h);

        surf->DrawSetColor(m_frameBg);
        surf->DrawFilledRect(8, ly, x + w, ly + kGroupH);
        surf->DrawSetColor(shade(m_frameBg, 36));
        surf->DrawLine(8, ly, x + w, ly);
        timelineText(m_font, name, m_clipText, 18, ly + 3, x + w - 22);

        const int stripY = std::min(ly + kGroupH, bot);
        // CClipTimeline::PaintFilmStrip uses the track-type color over the
        // movie interval and alpha 32 beyond either end. Composite explicitly
        // to keep the same relationship across the modern surface paths.
        const Color outside(band.r(), band.g(), band.b(), 32);
        surf->DrawSetColor(composite(outside, m_frameBg));
        surf->DrawFilledRect(8, stripY, x + w, bot);
        if (mx1 > mx0) {
            surf->DrawSetColor(composite(band, m_frameBg));
            surf->DrawFilledRect(mx0, stripY, mx1, bot);
        }

        // CFilmStripPanel uses 4px holes on 12px centers, inset 4px
        // from the strip edges and phase-locked to the time origin.
        surf->DrawSetColor(composite(m_sprocket, composite(band, m_frameBg)));
        const int zeroX = xFromTick(0, x, w);
        int sx = zeroX + ((mx0 - zeroX + xGap - 1) / xGap) * xGap + 4;
        for (; sx + boxSize <= mx1; sx += xGap) {
            if (stripY + 4 + boxSize <= bot) surf->DrawFilledRect(sx, stripY + 4, sx + boxSize, stripY + 4 + boxSize);
            // The bottom edge belongs to the strip, not the clipped window.
            if (ly + laneH <= y + h) surf->DrawFilledRect(sx, bot - 4 - boxSize, sx + boxSize, bot - 4);
        }
        if (row == 0 && mx1 > mx0 && stripY + 22 <= bot)
            timelineText(m_font, s.sequence, m_clipText, mx0 + 4, stripY + 10, mx1 - mx0 - 8);
        // Black track separator
        surf->DrawSetColor(m_trackBorder.r(), m_trackBorder.g(), m_trackBorder.b(), 255);
        surf->DrawLine(x, bot - 1, x + w, bot - 1);
    }
}

void VguiTimelinePanel::paintClipMode(int x, int y, int w, int h) {
    auto *surf = vgui::surface();
    auto &ctrl = sfm_core::EditorController::instance();
    const auto &s = ctrl.session();
    const auto rows = visibleRows(y, h);
    paintFilmBands(x, y, w, h, rows);

    for (const auto &c : s.clips) {
        const int laneIdx = c.lane ? c.lane : 0;
        const int laneH = laneHeight(laneIdx);
        const auto row = std::find_if(rows.begin(), rows.end(), [laneIdx](const auto &r) { return r.first == laneIdx; });
        if (row == rows.end()) continue;
        const int ly = row->second;
        if (ly >= y + h) continue;
        const int cx0 = std::max(x, xFromTick(c.begin, x, w));
        const int cx1 = std::min(x + w, xFromTick(c.end, x, w));
        if (cx1 <= cx0) continue;
        const bool selected = ctrl.selection().selectedClipGuids.count(c.id) > 0;
        const int clipTop = ly + clipInset(laneIdx);
        const int clipBottom = std::min(ly + laneH - clipBottomInset(laneIdx), y + h);
        if (clipBottom <= clipTop) continue;
        const Color fill = composite(m_clipBackground, composite(laneBandColor(laneIdx), m_frameBg));
        surf->DrawSetColor(fill);
        surf->DrawFilledRect(cx0, clipTop, cx1, clipBottom);
        // The classic clip painter brightens the upper/left border and darkens
        // the lower/right border. Its selection color frames the clip name.
        const Color border = selected ? m_clipSelected : m_clipUnselected;
        surf->DrawSetColor(shade(border, 31));
        surf->DrawFilledRect(cx0, clipTop, cx1, clipTop + 1);
        surf->DrawFilledRect(cx0, clipTop, cx0 + 1, clipBottom);
        surf->DrawSetColor(shade(border, -31));
        surf->DrawFilledRect(cx0, clipBottom - 1, cx1, clipBottom);
        surf->DrawFilledRect(cx1 - 1, clipTop, cx1, clipBottom);
        const int nameHeight = m_font == vgui::INVALID_FONT ? 10 : surf->GetFontTall(m_font);
        if (selected && cx1 - cx0 > 2) surf->DrawFilledRect(cx0 + 1, clipTop + 1, cx1 - 1, std::min(clipTop + nameHeight + 1, clipBottom));

        // Waveform overlay for sound clips
        bool drewWave = false;
        if (c.lane && !c.wave.empty() && (c.showWave || selected)) {
            auto wit = s.waves.find(c.wave);
            if (wit != s.waves.end()) {
                std::vector<float> lo, hi;
                const int buckets = std::clamp(cx1 - cx0, 4, 256);
                sfm_core::computeWavePeaks(wit->second, buckets, lo, hi);
                const int waveTop = std::min(clipTop + nameHeight + 1, clipBottom);
                const int mid = (waveTop + clipBottom) / 2;
                const float amp = float(std::max(0, (clipBottom - waveTop) / 2 - 1));
                surf->DrawSetColor(255, 255, 255, 255);
                for (int b = 0; b < buckets; ++b) {
                    const int px = cx0 + (b * (cx1 - cx0)) / buckets;
                    surf->DrawLine(px, mid - int(hi[size_t(b)] * amp), px, mid - int(lo[size_t(b)] * amp));
                }
                drewWave = true;
            }
        }
        if (clipBottom - clipTop >= nameHeight && cx1 - cx0 > 4) {
            timelineText(m_font, c.name, selected ? Color(0, 5, 226, 255) : m_clipText,
                         cx0 + 2, clipTop, cx1 - cx0 - 4);
        }
        if (!drewWave && clipBottom - clipTop >= 2 * nameHeight + 4) {
            char info[128]{};
            std::snprintf(info, sizeof(info), "scale %.2f  offset %.3f  duration %.3f", c.ref.scale,
                          double(c.state.offset) / 10000.0, double(c.end - c.begin) / 10000.0);
            timelineText(m_font, info, m_clipText, cx0 + 2, clipBottom - nameHeight - 2, cx1 - cx0 - 4);
        }
    }

    if (m_draggingClip && !m_dragClipGuid.empty()) {
        const auto p = ctrl.computeClipSnapPreview(m_dragClipGuid, m_dragProposedTick, 1200);
        const int gx = xFromTick(p.proposedStart, x, w);
        surf->DrawSetColor(239, 171, 70, 220);
        surf->DrawLine(gx, y, gx, y + h);
    }
}

void VguiTimelinePanel::paintMotionMode(int x, int y, int w, int h) {
    auto *surf = vgui::surface();
    auto &ctrl = sfm_core::EditorController::instance();
    const auto &sel = ctrl.motion().selection;

    const Color background = composite(m_timelineBg, m_frameBg);
    surf->DrawSetColor(background);
    surf->DrawFilledRect(x, y, x + w, y + h);

    if (h < 16) return;

    // CAnimSetTimelineOverlayPanel::DrawTimeSelection uses a green hold
    // area, lighter falloff regions, and 2px bars at selection edges.
    if (sel.enabled) {
        const Color falloff = composite(Color(200, 200, 250, 31), background);
        const Color hold = composite(Color(0, 200, 0, 63), background);
        int edges[4];
        for (int i = 0; i < 4; ++i) edges[i] = std::clamp(xFromTick(sel.ticks[i], x, w), x, x + w);
        auto span = [&](int a, int b, Color color) {
            if (b <= a) return;
            surf->DrawSetColor(color);
            surf->DrawFilledRect(a, y, b, y + h);
        };
        span(edges[0], edges[1], falloff);
        span(edges[1], edges[2], hold);
        span(edges[2], edges[3], falloff);
        std::vector<sfm_core::CurvePoint> pts;
        ctrl.motion().tessellateFalloffOverlay(ctrl.host(), m_viewMinTick, m_viewMaxTick, w, h - 16, pts);
        drawCurve(pts, x, y + 8, w, h - 16, Color(87, 188, 0, 255));
        for (int i = 0; i < 4; ++i) {
            if (edges[i] <= x || edges[i] >= x + w) continue;
            surf->DrawSetColor(i == 1 || i == 2 ? Color(128, 200, 64, 255) : Color(128, 128, 128, 255));
            surf->DrawFilledRect(edges[i] - 1, y, edges[i] + 1, y + h);
        }
    }

    const auto &logs = ctrl.session().floatLogs;
    const auto indices = ctrl.selection().logIndexVector();
    for (size_t index : indices) {
        if (index >= logs.size()) continue;
        const auto &log = logs[index];
        const auto bounds = sfm_core::GraphCurveModel::computeBounds(log);
        std::vector<sfm_core::CurvePoint> lower, points;
        sfm_core::GraphCurveModel::tessellateLowerLayer(ctrl.host(), log, m_viewMinTick, m_viewMaxTick,
            bounds.minValue, bounds.maxValue, w, h - 16, lower);
        sfm_core::GraphCurveModel::tessellateFloatCurve(log, m_viewMinTick, m_viewMaxTick,
            bounds.minValue, bounds.maxValue, w, h - 16, points);
        drawCurve(lower, x, y + 8, w, h - 16, m_otherLayer, true);
        drawCurve(points, x, y + 8, w, h - 16, ctrl.motion().hasActiveGesture() ? m_motionWrite : m_motionBase);
    }
}

void VguiTimelinePanel::paintGraphMode(int x, int y, int w, int h) {
    auto *surf = vgui::surface();
    auto &ctrl = sfm_core::EditorController::instance();
    const auto &s = ctrl.session();

    surf->DrawSetColor(m_graphBackground);
    surf->DrawFilledRect(x, y, x + w, y + h);
    if (h < 16) return;

    auto indices = ctrl.selection().logIndexVector();
    if (indices.empty() && !s.floatLogs.empty()) {
        indices.push_back(0);
    }
    // CLogGraph uses decimal time grid spacing, with one grid line at
    // least every 30 pixels. The curve colors come from BoxRocket.res.
    const double pxPerSecond = double(w) * 10000.0 / std::max(1, m_viewMaxTick - m_viewMinTick);
    const int timeStep = std::max(1, int(std::llround(std::pow(10.0, std::ceil(std::log10(30.0 / pxPerSecond))) * 10000.0)));
    surf->DrawSetColor(m_graphGrid);
    for (int tick = (m_viewMinTick / timeStep) * timeStep; tick <= m_viewMaxTick; tick += timeStep) {
        const int gx = xFromTick(tick, x, w);
        if (gx >= x && gx <= x + w) surf->DrawLine(gx, y, gx, y + h);
    }

    float minValue = 0.f, maxValue = 1.f;
    if (indices.size() == 1 && indices.front() < s.floatLogs.size()) {
        const auto bounds = sfm_core::GraphCurveModel::computeBounds(s.floatLogs[indices.front()]);
        minValue = bounds.minValue;
        maxValue = bounds.maxValue;
    }
    if (!std::isfinite(minValue) || !std::isfinite(maxValue) || maxValue <= minValue) {
        minValue = 0.f;
        maxValue = 1.f;
    }
    const double span = std::max(1e-4, double(maxValue) - minValue);
    const double valueStep = std::pow(10.0, std::ceil(std::log10(30.0 * span / std::max(1, h - 12))));
    const int decimals = std::clamp(int(-std::floor(std::log10(valueStep) + 0.001)), 0, 5);
    for (double value = std::ceil(double(minValue) / valueStep) * valueStep; value <= maxValue; value += valueStep) {
        const int gy = y + 6 + int((double(maxValue) - value) / span * (h - 12));
        surf->DrawSetColor(m_graphGrid);
        surf->DrawLine(x, gy, x + w, gy);
        char label[32]{};
        std::snprintf(label, sizeof(label), "%.*f", decimals, value);
        timelineText(m_font, label, m_graphFont, x + 4, gy + 2, 90);
    }
    const Color palette[] = {m_graphCurve, m_graphAxes[0], m_graphAxes[1], m_graphAxes[2]};
    int ci = 0;
    for (size_t idx : indices) {
        if (idx >= s.floatLogs.size()) continue;
        const auto &log = s.floatLogs[idx];
        const auto bounds = sfm_core::GraphCurveModel::computeBounds(log);
        const Color col = palette[ci++ % 4];

        // Dashed lower-layer reference curve
        std::vector<sfm_core::CurvePoint> lower;
        sfm_core::GraphCurveModel::tessellateLowerLayer(
            ctrl.host(), log, m_viewMinTick, m_viewMaxTick, bounds.minValue, bounds.maxValue, w, h - 12, lower);
        drawCurve(lower, x, y + 6, w, h - 12, m_otherLayer, true);

        // Main smooth curve polyline
        std::vector<sfm_core::CurvePoint> pts;
        sfm_core::GraphCurveModel::tessellateFloatCurve(
            log, m_viewMinTick, m_viewMaxTick, bounds.minValue, bounds.maxValue, w, h - 12, pts);
        drawCurve(pts, x, y + 6, w, h - 12, col);

        // Keyframe handles
        const float valSpan = std::max(1e-4f, bounds.maxValue - bounds.minValue);
        surf->DrawSetColor(m_graphKey);
        for (size_t k = 0; k < std::min(log.times.size(), log.values.size()); ++k) {
            const int kx = xFromTick(log.times[k], x, w);
            if (kx < x || kx > x + w) continue;
            const int ky = y + 6 + int((1.f - (log.values[k] - bounds.minValue) / valSpan) * float(h - 12));
            surf->DrawFilledRect(kx - 3, ky - 3, kx + 3, ky + 3);
        }
    }
}

void VguiTimelinePanel::Paint() {
    auto *surf = vgui::surface();
    if (!surf) return;
    int w = 0, h = 0;
    GetSize(w, h);
    surf->DrawSetColor(m_frameBg.r(), m_frameBg.g(), m_frameBg.b(), 255);
    surf->DrawFilledRect(0, 0, w, h);

    const int rx = kTimeInset;
    const int rw = std::max(1, w - 2 * kTimeInset);
    const int ry = kToolbarH;
    const int bodyY = ry + kRulerH;
    const int bodyH = std::max(1, h - bodyY - kRulerH);

    // Classic timeline page draws a recessed frame around the client surface.
    surf->DrawSetColor(32, 32, 32, 255);
    surf->DrawFilledRect(4, bodyY, w - 4, bodyY + bodyH);
    surf->DrawSetColor(composite(m_timelineBg, m_frameBg));
    surf->DrawFilledRect(8, bodyY + 4, w - 8, bodyY + bodyH - 4);

    paintRuler(rx, ry, rw, kRulerH, false);
    paintRuler(rx, bodyY + bodyH, rw, kRulerH, true);
    auto mode = sfm_core::EditorController::instance().selection().mode;
    if (mode == sfm_core::EditorMode::Clip) paintClipMode(rx, bodyY + 4, rw, std::max(1, bodyH - 8));
    else if (mode == sfm_core::EditorMode::Motion) paintMotionMode(rx, bodyY + 4, rw, std::max(1, bodyH - 8));
    else paintGraphMode(rx, bodyY + 4, rw, std::max(1, bodyH - 8));

    // Playhead vertical line
    const auto &s = sfm_core::EditorController::instance().session();
    const int headTick = int(std::llround(double(s.frame) * 10000.0 / std::max(1.0, s.fps)));
    const int hx = xFromTick(headTick, rx, rw);
    if (hx >= rx && hx <= rx + rw) {
        surf->DrawSetColor(m_scrubber.r(), m_scrubber.g(), m_scrubber.b(), 255);
        surf->DrawLine(hx, ry, hx, h);
        // Match the classic paired head handles, pointing into the timeline.
        for (int row = 0; row < kRulerH; ++row) {
            const int halfWidth = row < kRulerH / 2 ? 8 : std::max(1, kRulerH - row - 2);
            surf->DrawFilledRect(hx - halfWidth, ry + row, hx + halfWidth + 1, ry + row + 1);
            surf->DrawFilledRect(hx - halfWidth, h - row - 1, hx + halfWidth + 1, h - row);
        }
    }
}

void VguiTimelinePanel::OnMousePressed(vgui::MouseCode code) {
    if (code != MOUSE_LEFT) return;
    int cx = 0, cy = 0;
    vgui::input()->GetCursorPos(cx, cy);
    ScreenToLocal(cx, cy);
    int w = 0, h = 0;
    GetSize(w, h);
    if (cx < kTimeInset || cx > w - kTimeInset) return;
    const int tick = tickFromX(cx, kTimeInset, std::max(1, w - 2 * kTimeInset));
    auto &ctrl = sfm_core::EditorController::instance();
    const auto &s = ctrl.session();
    if ((cy >= kToolbarH && cy < kToolbarH + kRulerH) || cy >= h - kRulerH) {
        m_scrubbing = true;
        vgui::input()->SetMouseCapture(GetVPanel());
        ctrl.setFrame(int(std::llround(double(tick) * s.fps / 10000.0)));
        refreshReadout();
    } else if (cy >= kToolbarH + kRulerH + 4 && ctrl.selection().mode == sfm_core::EditorMode::Clip) {
        const int bodyY = kToolbarH + kRulerH + 4;
        const auto rows = visibleRows(bodyY, std::max(1, h - kToolbarH - 2 * kRulerH - 8));
        const auto row = std::find_if(rows.begin(), rows.end(), [cy](const auto &r) {
            return cy >= r.second && cy < r.second + laneHeight(r.first);
        });
        if (row == rows.end()) return;
        const int laneIdx = row->first;
        const int localY = cy - row->second;
        if (localY < clipInset(laneIdx) || localY >= laneHeight(laneIdx) - clipBottomInset(laneIdx)) return;
        for (const auto &c : s.clips) {
            if (c.lane == laneIdx && tick >= c.begin && tick <= c.end) {
                ctrl.selection().selectedClipGuids.clear();
                ctrl.selection().selectedClipGuids.insert(c.id);
                break;
            }
        }
    }
}

void VguiTimelinePanel::OnMouseReleased(vgui::MouseCode code) {
    if (code == MOUSE_LEFT && (m_scrubbing || m_draggingClip)) {
        m_scrubbing = false;
        m_draggingClip = false;
        vgui::input()->SetMouseCapture(NULL);
    }
}

void VguiTimelinePanel::OnCursorMoved(int x, int) {
    if (!m_scrubbing) return;
    int w = 0, h = 0;
    GetSize(w, h);
    const int tick = tickFromX(x, kTimeInset, std::max(1, w - 2 * kTimeInset));
    auto &ctrl = sfm_core::EditorController::instance();
    ctrl.setFrame(int(std::llround(double(tick) * ctrl.session().fps / 10000.0)));
    refreshReadout();
}

void VguiTimelinePanel::OnMouseWheeled(int delta) {
    if (m_trackScroll->IsVisible() && (vgui::input()->IsKeyDown(KEY_LSHIFT) || vgui::input()->IsKeyDown(KEY_RSHIFT))) {
        m_trackScroll->SetValue(m_trackScroll->GetValue() - delta);
        return;
    }
    const int span = m_viewMaxTick - m_viewMinTick;
    const int mid = (m_viewMinTick + m_viewMaxTick) / 2;
    const int nextSpan = std::clamp(delta > 0 ? (span * 4) / 5 : (span * 5) / 4, 5000, 1200000);
    m_viewMinTick = std::max(0, mid - nextSpan / 2);
    m_viewMaxTick = m_viewMinTick + nextSpan;
}

} // namespace sfm_vgui

namespace sfm_vgui {

void VguiTimelinePanel::OnThink() {
    BaseClass::OnThink();
    const auto &s = sfm_core::EditorController::instance().session();
    updateTrackScroll();
    if (s.frame != m_lastFrame || s.playing != m_lastPlaying) {
        m_lastFrame = s.frame;
        m_lastPlaying = s.playing;
        refreshReadout();
    }
}

void VguiPlayButton::Paint() {
    int w = 0, h = 0;
    GetSize(w, h);
    auto *surf = vgui::surface();
    Color col = m_color;
    if (!IsEnabled()) col = Color(142, 142, 142, 255);
    else if (IsDepressed()) col = Color(col.r(), col.g(), col.b(), 196);
    surf->DrawSetColor(col.r(), col.g(), col.b(), col.a());
    const int half = h / 4 + 1;                 // half height of the icon
    const int cy = h / 2;
    if (m_playing) {
        const int bw = std::max(3, w / 8);
        const int gap = bw;
        const int x0 = (w - (2 * bw + gap)) / 2;
        surf->DrawFilledRect(x0, cy - half, x0 + bw, cy + half + 1);
        surf->DrawFilledRect(x0 + bw + gap, cy - half, x0 + 2 * bw + gap, cy + half + 1);
    } else {
        const int tw = half * 2 - 2;            // triangle width
        const int x0 = (w - tw) / 2 + 1;
        for (int i = 0; i < tw; ++i) {
            const int hh = (half * (tw - i)) / tw;
            surf->DrawFilledRect(x0 + i, cy - hh, x0 + i + 1, cy + hh + 1);
        }
    }
}

VguiTransportBar::VguiTransportBar(vgui::Panel *parent, const char *name, vgui::Panel *timeline)
    : BaseClass(parent, name), m_timeline(timeline) {
    SetPaintBackgroundEnabled(true);
    m_scrubber = new vgui::Slider(this, "ClipSlider");
    m_scrubber->SetDragOnRepositionNob(true);
    m_scrubber->SetNumTicks(24);
    m_scrubber->SetThumbWidth(8);
    m_scrubber->AddActionSignalTarget(this);
    // Glyphs come from the scheme's "VCRControls" font (same letters as BxClipPlayer.res).
    m_firstBtn = new vgui::Button(this, "FirstFrame", "W", this, "first_frame");
    m_prevShotBtn = new vgui::Button(this, "PrevClipTop", "[", this, "prev_shot");
    m_prevBtn = new vgui::Button(this, "StepPrev", "Y", this, "step_prev");
    m_recordBtn = new vgui::Button(this, "GameRec", "Z", this, "record_game");
    m_playBtn = new VguiPlayButton(this, "PlayToggle", this, "toggle_play");
    m_nextBtn = new vgui::Button(this, "StepNext", "X", this, "step_next");
    m_nextShotBtn = new vgui::Button(this, "NextClipTop", "]", this, "next_shot");
    m_lastBtn = new vgui::Button(this, "LastFrame", "S", this, "last_frame");
    m_loopBtn = new vgui::Button(this, "RepeatType", "Loop", this, "toggle_loop");
}

void VguiTransportBar::ApplySchemeSettings(vgui::IScheme *scheme) {
    BaseClass::ApplySchemeSettings(scheme);
    SetBgColor(scheme ? scheme->GetColor("Frame.BgColor", Color(66, 66, 66, 255)) : Color(66, 66, 66, 255));
    if (!scheme) return;
    m_playBtn->setIconColor(scheme->GetColor("Button.TextColor", Color(255, 153, 35, 255)));
    m_vcrFont = scheme->GetFont("VCRControls", false);
    for (vgui::Button *b : {m_firstBtn, m_prevBtn, m_nextBtn, m_lastBtn, m_recordBtn}) {
        if (m_vcrFont != vgui::INVALID_FONT) {
            b->SetFont(m_vcrFont);
            b->SetContentAlignment(vgui::Label::a_center);
            b->SetTextInset(0, -5);
        }
    }
    if (m_vcrFont == vgui::INVALID_FONT) {
        m_firstBtn->SetText("|<"); m_prevBtn->SetText("<"); m_nextBtn->SetText(">"); m_lastBtn->SetText(">|");
        m_recordBtn->SetText("REC");
    }
    const Color red(255, 0, 0, 255), bg(0, 0, 0, 0);
    m_recordBtn->SetDefaultColor(red, bg);
    m_recordBtn->SetArmedColor(red, bg);
    m_recordBtn->SetDepressedColor(red, bg);
    for (vgui::Button *button : {m_prevShotBtn, m_nextShotBtn})
        button->SetContentAlignment(vgui::Label::a_center);
}

void VguiTransportBar::PerformLayout() {
    BaseClass::PerformLayout();
    int w = 0, h = 0;
    GetSize(w, h);
    m_scrubber->SetBounds(0, 0, w, 34);
    // BxClipPlayer: three 24px navigation buttons on either side of
    // recording and playback, with the repeat control outside that group.
    const int total = 244;
    const int x = std::max(0, (w - total) / 2);
    const int y = std::max(34, h - 40);
    m_firstBtn->SetBounds(x, y + 6, 24, 24);
    m_prevShotBtn->SetBounds(x + 27, y + 6, 24, 24);
    m_prevBtn->SetBounds(x + 54, y + 6, 24, 24);
    m_recordBtn->SetBounds(x + 88, y + 3, 30, 30);
    m_playBtn->SetBounds(x + 126, y + 3, 30, 30);
    m_nextBtn->SetBounds(x + 167, y + 6, 24, 24);
    m_nextShotBtn->SetBounds(x + 194, y + 6, 24, 24);
    m_lastBtn->SetBounds(x + 221, y + 6, 24, 24);
    m_loopBtn->SetVisible(w >= total + 100);
    m_loopBtn->SetBounds(std::max(0, w - 56), y + 6, 56, 24);
}

void VguiTransportBar::OnThink() {
    BaseClass::OnThink();
    auto &ctrl = sfm_core::EditorController::instance();
    const auto &s = ctrl.session();
    m_playBtn->setPlaying(s.playing);
    m_loopBtn->SetSelected(s.looping);
    m_recordBtn->SetSelected(ctrl.isRecordingGame());
    if (s.count != m_lastCount || s.fps != m_lastFps) {
        m_lastCount = s.count;
        m_lastFps = s.fps;
        m_scrubber->SetRange(0, std::max(1, s.count - 1));
        char end[32]{};
        std::snprintf(end, sizeof(end), "%.1f s.", double(s.count) / std::max(1.0, s.fps));
        m_scrubber->SetTickCaptions("0.0 s.", end);
    }
    if (!m_scrubber->IsDragged()) m_scrubber->SetValue(s.frame, false);
}

void VguiTransportBar::OnScrubberMoved(int position) {
    sfm_core::EditorController::instance().setFrame(position);
    if (m_timeline) static_cast<VguiTimelinePanel *>(m_timeline)->refreshReadout();
}

void VguiTransportBar::OnCommand(const char *cmd) {
    auto &ctrl = sfm_core::EditorController::instance();
    if (!_stricmp(cmd, "first_frame")) ctrl.setFrame(0);
    else if (!_stricmp(cmd, "last_frame")) ctrl.setFrame(std::max(0, ctrl.session().count - 1));
    else if (!_stricmp(cmd, "step_prev")) ctrl.stepFrame(-1);
    else if (!_stricmp(cmd, "step_next")) ctrl.stepFrame(1);
    else if (!_stricmp(cmd, "toggle_play")) ctrl.togglePlay();
    else if (!_stricmp(cmd, "toggle_loop")) ctrl.session().looping = !ctrl.session().looping;
    else if (!_stricmp(cmd, "prev_shot") || !_stricmp(cmd, "next_shot")) {
        const auto &s = ctrl.session();
        const bool next = !_stricmp(cmd, "next_shot");
        int frame = next ? std::max(0, s.count - 1) : 0;
        for (const auto &clip : s.clips) {
            if (clip.lane != 0) continue;
            const int start = int(std::llround(double(clip.begin) * s.fps / 10000.0));
            if (next && start > s.frame) frame = std::min(frame, start);
            if (!next && start < s.frame) frame = std::max(frame, start);
        }
        ctrl.setFrame(frame);
    } else if (!_stricmp(cmd, "record_game")) {
        if (ctrl.isRecordingGame()) ctrl.stopGameRecording(true);
        else {
            GameRecordSettings cfg{};
            cfg.parts = GameRecordSettings::Position | GameRecordSettings::Rotation | GameRecordSettings::Fov;
            cfg.entities = GameRecordSettings::Players | GameRecordSettings::Props;
            ctrl.startGameRecording(cfg);
        }
    }
    else {
        BaseClass::OnCommand(cmd);
        return;
    }
    if (m_timeline) static_cast<VguiTimelinePanel *>(m_timeline)->refreshReadout();
}

} // namespace sfm_vgui
