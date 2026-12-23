#include "dmx_ops.h"
#include "dmx_writer.h"
#include "base/core_util.h"
#include "dmx.hpp"
#include <algorithm>
#include <climits>
#include <cmath>
#include <set>
#include <sstream>
#include <stdexcept>

namespace sfm_core {

static std::string guidHex(const char *raw16) {
    return bytesToHex(reinterpret_cast<const uint8_t *>(raw16), 16);
}

static std::vector<uint8_t> cameraQuatBytes(const CameraPose &p) {
    constexpr double k = 0.008726646259971647;
    const double sp = std::sin(k * p.pitch), cp = std::cos(k * p.pitch);
    const double sy = std::sin(k * p.yaw), cy = std::cos(k * p.yaw);
    const double sr = std::sin(k * p.roll), cr = std::cos(k * p.roll);
    std::vector<uint8_t> out;
    out.reserve(16);
    DmxWriter::appendReal(out, float(sr * cp * cy - cr * sp * sy));
    DmxWriter::appendReal(out, float(cr * sp * cy + sr * cp * sy));
    DmxWriter::appendReal(out, float(cr * cp * sy - sr * sp * cy));
    DmxWriter::appendReal(out, float(cr * cp * cy + sr * sp * sy));
    return out;
}

static std::vector<uint8_t> cameraPosBytes(const CameraPose &p) {
    std::vector<uint8_t> out;
    out.reserve(12);
    DmxWriter::appendReal(out, p.x);
    DmxWriter::appendReal(out, p.y);
    DmxWriter::appendReal(out, p.z);
    return out;
}

static void writeDefaultCameraAndChannels(DmxWriter &doc, int shotNode, int ticks, const CameraPose &cam) {
    const CameraOptics optics{};
    const int scene = doc.add("DmeDag", "scene");
    const int origin = doc.add("DmeTransform", "unnamed");
    const int camera = doc.add("DmeCamera", "camera1");
    const int transform = doc.add("DmeTransform", "unnamed");

    doc.set(scene, "children", 15, DmxWriter::refs({camera}));
    doc.set(scene, "visible", 4, DmxWriter::flag(true));
    doc.set(scene, "transform", 1, DmxWriter::word(origin));
    doc.set(scene, "shape", 1, DmxWriter::word(-1));

    std::vector<uint8_t> zeroPos = DmxWriter::real(0.f);
    DmxWriter::appendReal(zeroPos, 0.f);
    DmxWriter::appendReal(zeroPos, 0.f);
    std::vector<uint8_t> idQuat = DmxWriter::real(0.f);
    DmxWriter::appendReal(idQuat, 0.f);
    DmxWriter::appendReal(idQuat, 0.f);
    DmxWriter::appendReal(idQuat, 1.f);
    doc.set(origin, "position", 10, zeroPos);
    doc.set(origin, "orientation", 13, idQuat);

    const auto posBytes = cameraPosBytes(cam);
    const auto quatBytes = cameraQuatBytes(cam);
    doc.set(camera, "transform", 1, DmxWriter::word(transform));
    doc.set(camera, "shape", 1, DmxWriter::word(-1));
    doc.set(camera, "visible", 4, DmxWriter::flag(true));
    doc.set(camera, "children", 15, DmxWriter::refs({}));
    doc.set(camera, "fieldOfView", 3, DmxWriter::real(cam.fov));
    doc.set(camera, "znear", 3, DmxWriter::real(optics.nearZ));
    doc.set(camera, "aperture", 3, DmxWriter::real(optics.extra[2]));
    doc.set(camera, "shutterSpeed", 7, DmxWriter::word(optics.shutterTicks));
    doc.set(camera, "zfar", 3, DmxWriter::real(optics.farZ));
    doc.set(camera, "focalDistance", 3, DmxWriter::real(cam.focus));
    doc.set(camera, "eyeSeparation", 3, DmxWriter::real(optics.extra[7]));
    doc.set(camera, "zeroParallaxDistance", 3, DmxWriter::real(optics.extra[8]));
    doc.set(camera, "SSAOBias", 3, DmxWriter::real(optics.extra[4]));
    doc.set(camera, "SSAOStrength", 3, DmxWriter::real(optics.extra[5]));
    doc.set(camera, "SSAORadius", 3, DmxWriter::real(optics.extra[6]));
    doc.set(camera, "bloomWidth", 3, DmxWriter::real(optics.extra[3]));
    doc.set(camera, "toneMapScale", 3, DmxWriter::real(optics.extra[0]));
    doc.set(camera, "bloomScale", 3, DmxWriter::real(optics.extra[1]));
    doc.set(transform, "position", 10, posBytes);
    doc.set(transform, "orientation", 13, quatBytes);

    const int set = doc.add("DmeAnimationSet", "camera1");
    doc.set(set, "camera", 1, DmxWriter::word(camera));

    std::vector<int> channels, controls;
    auto writeOneTimeValue = [&](int layer, int type, const std::vector<uint8_t> &val) {
        std::vector<uint8_t> t = DmxWriter::word(1);
        DmxWriter::appendWord(t, 0);
        std::vector<uint8_t> v = DmxWriter::word(1);
        DmxWriter::appendBytes(v, val);
        doc.set(layer, "times", 21, t);
        doc.set(layer, "curvetypes", 16, DmxWriter::word(0));
        doc.set(layer, "values", type, v);
        doc.set(layer, "compressed", 6, DmxWriter::word(0));
    };

    const int txCtrl = doc.add("DmeTransformControl", "transform");
    controls.push_back(txCtrl);
    for (int i = 0; i < 2; ++i) {
        const std::string field = i ? "orientation" : "position";
        const std::string attr = i ? "valueOrientation" : "valuePosition";
        const std::string type = i ? "DmeQuaternionLog" : "DmeVector3Log";
        const std::string title = i ? "quaternion log" : "vector3 log";
        const auto &val = i ? quatBytes : posBytes;
        const int ch = doc.add("DmeChannel", std::string("camera1_transform") + (i ? "_rot_channel" : "_pos_channel"));
        const int log = doc.add(type, title);
        const int layer = doc.add(type + "Layer", title);
        channels.push_back(ch);
        doc.set(txCtrl, attr, i ? 13 : 10, val);
        doc.set(txCtrl, field + "Channel", 1, DmxWriter::word(ch));
        doc.set(ch, "fromElement", 1, DmxWriter::word(txCtrl));
        doc.set(ch, "fromAttribute", 5, doc.text(attr));
        doc.set(ch, "toElement", 1, DmxWriter::word(transform));
        doc.set(ch, "toAttribute", 5, doc.text(field));
        doc.set(ch, "fromIndex", 2, DmxWriter::word(0));
        doc.set(ch, "toIndex", 2, DmxWriter::word(0));
        doc.set(ch, "mode", 2, DmxWriter::word(3));
        doc.set(ch, "log", 1, DmxWriter::word(log));
        doc.set(log, "layers", 15, DmxWriter::refs({layer}));
        doc.set(log, "curveinfo", 1, DmxWriter::word(-1));
        doc.set(log, "usedefaultvalue", 4, DmxWriter::flag(false));
        writeOneTimeValue(layer, i ? 27 : 24, val);
    }

    auto addScalar = [&](const char *name, float val) {
        const int ctrl = doc.add("DmElement", name);
        controls.push_back(ctrl);
        doc.set(ctrl, "defaultValue", 3, DmxWriter::real(val));
        doc.set(ctrl, "value", 3, DmxWriter::real(val));
        const int ch = doc.add("DmeChannel", std::string(name) + "_channel");
        const int log = doc.add("DmeFloatLog", "float log");
        const int layer = doc.add("DmeFloatLogLayer", "float log");
        channels.push_back(ch);
        doc.set(ctrl, "channel", 1, DmxWriter::word(ch));
        doc.set(ch, "fromElement", 1, DmxWriter::word(ctrl));
        doc.set(ch, "fromAttribute", 5, doc.text("value"));
        doc.set(ch, "toElement", 1, DmxWriter::word(camera));
        doc.set(ch, "toAttribute", 5, doc.text(name));
        doc.set(ch, "fromIndex", 2, DmxWriter::word(0));
        doc.set(ch, "toIndex", 2, DmxWriter::word(0));
        doc.set(ch, "mode", 2, DmxWriter::word(3));
        doc.set(ch, "log", 1, DmxWriter::word(log));
        doc.set(log, "layers", 15, DmxWriter::refs({layer}));
        doc.set(log, "curveinfo", 1, DmxWriter::word(-1));
        doc.set(log, "usedefaultvalue", 4, DmxWriter::flag(false));
        writeOneTimeValue(layer, 17, DmxWriter::real(val));
    };

    addScalar("fieldOfView", cam.fov);
    addScalar("focalDistance", cam.focus);
    addScalar("toneMapScale", optics.extra[0]);
    addScalar("aperture", optics.extra[2]);
    addScalar("SSAOBias", optics.extra[4]);
    addScalar("SSAOStrength", optics.extra[5]);
    addScalar("SSAORadius", optics.extra[6]);
    addScalar("bloomWidth", optics.extra[3]);
    addScalar("bloomScale", optics.extra[1]);
    addScalar("eyeSeparation", optics.extra[7]);
    addScalar("zeroParallaxDistance", optics.extra[8]);

    auto makeIdxList = [](const std::vector<int> &items) {
        std::vector<uint8_t> out;
        DmxWriter::appendWord(out, int(items.size()));
        for (int i : items) DmxWriter::appendWord(out, i);
        return out;
    };

    const int root = doc.add("DmeControlGroup", "rootGroup");
    doc.set(root, "children", 15, DmxWriter::refs({}));
    doc.set(root, "controls", 15, makeIdxList(controls));
    for (const char *k : {"visible", "selectable", "snappable"}) doc.set(root, k, 4, DmxWriter::flag(true));
    doc.set(set, "rootControlGroup", 1, DmxWriter::word(root));
    doc.set(set, "controls", 15, makeIdxList(controls));
    doc.set(set, "operators", 15, DmxWriter::refs({}));
    doc.set(set, "presetGroups", 15, DmxWriter::refs({}));
    doc.set(set, "phonememap", 15, DmxWriter::refs({}));

    const int clip = doc.add("DmeChannelsClip", "camera1");
    const int tf = doc.add("DmeTimeFrame", "unnamed");
    doc.set(tf, "start", 7, DmxWriter::word(0));
    doc.set(tf, "duration", 7, DmxWriter::word(ticks));
    doc.set(tf, "offset", 7, DmxWriter::word(0));
    doc.set(tf, "scale", 3, DmxWriter::real(1.f));
    doc.set(clip, "timeFrame", 1, DmxWriter::word(tf));
    doc.set(clip, "mute", 4, DmxWriter::flag(false));
    doc.set(clip, "trackGroups", 15, DmxWriter::refs({}));
    doc.set(clip, "channels", 15, makeIdxList(channels));
    doc.set(clip, "displayScale", 3, DmxWriter::real(1.f));

    const int group = doc.add("DmeTrackGroup", "channelTrackGroup");
    const int track = doc.add("DmeTrack", "animSetEditorChannels");
    doc.set(group, "tracks", 15, DmxWriter::refs({track}));
    doc.set(group, "visible", 4, DmxWriter::flag(true));
    doc.set(track, "children", 15, DmxWriter::refs({clip}));
    doc.set(track, "clipType", 2, DmxWriter::word(0));
    doc.set(track, "synched", 4, DmxWriter::flag(true));
    for (int node : {group, track}) {
        doc.set(node, "mute", 4, DmxWriter::flag(false));
        doc.set(node, "volume", 3, DmxWriter::real(1.f));
        doc.set(node, "displayScale", 3, DmxWriter::real(1.f));
    }

    doc.set(shotNode, "camera", 1, DmxWriter::word(camera));
    doc.set(shotNode, "scene", 1, DmxWriter::word(scene));
    doc.set(shotNode, "trackGroups", 15, DmxWriter::refs({group}));
    doc.set(shotNode, "animationSets", 15, DmxWriter::refs({set}));
}

TrackOwners::TrackOwners(const dmx::Document &src)
    : placements(src.nodes.size(), 0), timing(src.nodes.size(), 0) {
    for (const auto &node : src.nodes) {
        for (const auto &a : node.attrs) {
            if (a.name == "children" || a.name == "tracks" || a.name == "trackGroups") {
                for (int r : a.refs) {
                    if (r >= 0 && size_t(r) < placements.size()) ++placements[r];
                }
            }
            if (a.name == "timeFrame") {
                for (int r : a.refs) {
                    if (r >= 0 && size_t(r) < timing.size()) ++timing[r];
                }
            }
        }
    }
}

std::vector<uint8_t> buildDefaultSession(const std::string &name,
                                         const std::string &map,
                                         float fps,
                                         int seconds,
                                         const CameraPose &cam) {
    const int ticks = std::max(1, seconds) * 10000;
    DmxWriter doc;
    doc.add("DmElement", "session");                        // 0
    doc.add("DmElement", "sessionSettings");                // 1
    doc.add("DmElement", "sharedPresetGroupSettings");      // 2
    doc.add("DmElement", "movieSettings");                  // 3
    doc.add("DmElement", "posterSettings");                 // 4
    doc.add("DmElement", "renderSettings");                 // 5
    doc.add("DmElement", "ProgressiveRefinementSettings");  // 6
    doc.add("DmeProceduralPresetSettings", "proceduralPresets"); // 7
    doc.add("DmeGraphEditorState", "graphEditorState");     // 8
    doc.add("DmeTimeSelection", "timeSelection");           // 9
    doc.add("DmeFilmClip", name);                           // 10
    doc.add("DmeTrackGroup", "subClipTrackGroup");          // 11
    doc.add("DmeTrack", "Film");                            // 12
    doc.add("DmeFilmClip", "shot1");                        // 13
    doc.add("DmeBookmarkSet", "Default Set");               // 14
    doc.add("DmeTimeFrame", "unnamed");                     // 15
    doc.add("DmeBookmarkSet", "Default Set");               // 16
    doc.add("DmeTrackGroup", "Sound");                      // 17
    doc.add("DmeTrack", "Dialog");                          // 18
    doc.add("DmeTrack", "Music");                           // 19
    doc.add("DmeTrack", "Effects");                         // 20
    doc.add("DmeTrackGroup", "Overlay");                    // 21
    doc.add("DmeTrack", "Effects");                         // 22
    doc.add("DmeTimeFrame", "unnamed");                     // 23

    doc.set(0, "activeClip", 1, DmxWriter::word(10));
    doc.set(0, "miscBin", 15, DmxWriter::refs({}));
    doc.set(0, "cameraBin", 15, DmxWriter::refs({}));
    doc.set(0, "clipBin", 15, DmxWriter::refs({10}));
    doc.set(0, "settings", 1, DmxWriter::word(1));
    doc.set(1, "timeSelection", 1, DmxWriter::word(9));
    doc.set(1, "graphEditorState", 1, DmxWriter::word(8));
    doc.set(1, "proceduralPresets", 1, DmxWriter::word(7));
    doc.set(1, "renderSettings", 1, DmxWriter::word(5));
    doc.set(1, "posterSettings", 1, DmxWriter::word(4));
    doc.set(1, "movieSettings", 1, DmxWriter::word(3));
    doc.set(1, "sharedPresetGroupSettings", 1, DmxWriter::word(2));
    doc.set(2, "presetGroupInfos", 15, DmxWriter::refs({}));
    doc.set(3, "videoTarget", 2, DmxWriter::word(6));
    doc.set(3, "audioTarget", 2, DmxWriter::word(2));
    doc.set(3, "stereoscopic", 4, DmxWriter::flag(false));
    doc.set(3, "stereoSingleFile", 4, DmxWriter::flag(false));
    doc.set(3, "clearDecals", 4, DmxWriter::flag(false));
    doc.set(3, "width", 2, DmxWriter::word(1280));
    doc.set(3, "height", 2, DmxWriter::word(720));
    doc.set(3, "filename", 5, doc.text(""));
    doc.set(4, "width", 2, DmxWriter::word(1920));
    doc.set(4, "height", 2, DmxWriter::word(1080));
    doc.set(4, "DPI", 2, DmxWriter::word(300));
    doc.set(4, "units", 2, DmxWriter::word(0));
    doc.set(4, "constrainAspect", 4, DmxWriter::flag(true));
    doc.set(4, "heightInPixels", 4, DmxWriter::flag(true));
    doc.set(4, "widthInPixels", 4, DmxWriter::flag(true));
    doc.set(5, "frameRate", 3, DmxWriter::real(fps));
    doc.set(5, "lightAverage", 2, DmxWriter::word(0));
    doc.set(5, "modelLod", 2, DmxWriter::word(0));
    doc.set(5, "engineCameraEffects", 4, DmxWriter::flag(false));
    doc.set(5, "ambientOcclusionMode", 2, DmxWriter::word(1));
    doc.set(5, "showAmbientOcclusion", 2, DmxWriter::word(0));
    doc.set(5, "drawGameRenderablesMask", 2, DmxWriter::word(216));
    doc.set(5, "drawToolRenderablesMask", 2, DmxWriter::word(15));
    doc.set(5, "toneMapScale", 3, DmxWriter::real(1.f));
    doc.set(5, "ProgressiveRefinement", 1, DmxWriter::word(6));
    doc.set(6, "on", 4, DmxWriter::flag(true));
    doc.set(6, "useDepthOfField", 4, DmxWriter::flag(true));
    doc.set(6, "overrideDepthOfFieldQuality", 4, DmxWriter::flag(false));
    doc.set(6, "overrideDepthOfFieldQualityValue", 2, DmxWriter::word(1));
    doc.set(6, "useMotionBlur", 4, DmxWriter::flag(true));
    doc.set(6, "overrideMotionBlurQuality", 4, DmxWriter::flag(false));
    doc.set(6, "overrideMotionBlurQualityValue", 2, DmxWriter::word(1));
    doc.set(6, "useAntialiasing", 4, DmxWriter::flag(true));
    doc.set(6, "overrideShutterSpeed", 4, DmxWriter::flag(false));
    doc.set(6, "overrideShutterSpeedValue", 3, DmxWriter::real(0.020833334f));
    doc.set(7, "jitterscale", 3, DmxWriter::real(1.f));
    doc.set(7, "smoothscale", 3, DmxWriter::real(1.f));
    doc.set(7, "jitterscale_vector", 3, DmxWriter::real(2.5f));
    doc.set(7, "smoothscale_vector", 3, DmxWriter::real(2.5f));
    doc.set(7, "jitteriterations", 2, DmxWriter::word(5));
    doc.set(7, "smoothiterations", 2, DmxWriter::word(5));
    doc.set(7, "staggerinterval", 7, DmxWriter::word(833));
    doc.set(8, "displayGrid", 4, DmxWriter::flag(true));
    doc.set(9, "enabled", 4, DmxWriter::flag(false));
    doc.set(9, "relative", 4, DmxWriter::flag(false));
    doc.set(9, "falloff_left", 7, DmxWriter::word(-2147483647));
    doc.set(9, "falloff_right", 7, DmxWriter::word(2147483647));
    doc.set(9, "hold_left", 7, DmxWriter::word(-2147483647));
    doc.set(9, "hold_right", 7, DmxWriter::word(2147483647));
    doc.set(9, "interpolator_left", 2, DmxWriter::word(6));
    doc.set(9, "interpolator_right", 2, DmxWriter::word(6));
    doc.set(9, "threshold", 3, DmxWriter::real(0.000500000024f));
    doc.set(9, "resampleinterval", 7, DmxWriter::word(100));
    doc.set(9, "recordingstate", 2, DmxWriter::word(3));
    doc.set(10, "timeFrame", 1, DmxWriter::word(23));
    doc.set(10, "color", 8, DmxWriter::word(0));
    doc.set(10, "text", 5, doc.text(""));
    doc.set(10, "mute", 4, DmxWriter::flag(false));
    doc.set(10, "trackGroups", 15, DmxWriter::refs({17, 21}));
    doc.set(10, "displayScale", 3, DmxWriter::real(1.f));
    doc.set(10, "materialOverlay", 1, DmxWriter::word(-1));
    doc.set(10, "mapname", 5, doc.text(map));
    doc.set(10, "camera", 1, DmxWriter::word(-1));
    doc.set(10, "monitorCameras", 15, DmxWriter::refs({}));
    doc.set(10, "activeMonitor", 2, DmxWriter::word(-1));
    doc.set(10, "scene", 1, DmxWriter::word(-1));
    doc.set(10, "aviFile", 5, doc.text(""));
    doc.set(10, "fadeIn", 7, DmxWriter::word(0));
    doc.set(10, "fadeOut", 7, DmxWriter::word(0));
    doc.set(10, "inputs", 15, DmxWriter::refs({}));
    doc.set(10, "operators", 15, DmxWriter::refs({}));
    doc.set(10, "useAviFile", 4, DmxWriter::flag(false));
    doc.set(10, "animationSets", 15, DmxWriter::refs({}));
    doc.set(10, "bookmarkSets", 15, DmxWriter::refs({16}));
    doc.set(10, "activeBookmarkSet", 2, DmxWriter::word(0));
    doc.set(10, "subClipTrackGroup", 1, DmxWriter::word(11));
    doc.set(10, "volume", 3, DmxWriter::real(1.f));
    doc.set(10, "concommands", 19, DmxWriter::word(0));
    doc.set(10, "convars", 19, DmxWriter::word(0));
    doc.set(11, "tracks", 15, DmxWriter::refs({12}));
    doc.set(11, "visible", 4, DmxWriter::flag(true));
    doc.set(11, "mute", 4, DmxWriter::flag(false));
    doc.set(11, "displayScale", 3, DmxWriter::real(1.f));
    doc.set(11, "minimized", 4, DmxWriter::flag(false));
    doc.set(11, "volume", 3, DmxWriter::real(1.f));
    doc.set(11, "forcemultitrack", 4, DmxWriter::flag(false));
    doc.set(12, "children", 15, DmxWriter::refs({13}));
    doc.set(12, "collapsed", 4, DmxWriter::flag(false));
    doc.set(12, "mute", 4, DmxWriter::flag(false));
    doc.set(12, "synched", 4, DmxWriter::flag(true));
    doc.set(12, "clipType", 2, DmxWriter::word(3));
    doc.set(12, "volume", 3, DmxWriter::real(1.f));
    doc.set(12, "displayScale", 3, DmxWriter::real(1.f));
    doc.set(13, "timeFrame", 1, DmxWriter::word(15));
    doc.set(13, "color", 8, DmxWriter::word(0));
    doc.set(13, "text", 5, doc.text(""));
    doc.set(13, "mute", 4, DmxWriter::flag(false));
    doc.set(13, "displayScale", 3, DmxWriter::real(1.f));
    doc.set(13, "materialOverlay", 1, DmxWriter::word(-1));
    doc.set(13, "mapname", 5, doc.text(""));
    doc.set(13, "monitorCameras", 15, DmxWriter::refs({}));
    doc.set(13, "activeMonitor", 2, DmxWriter::word(-1));
    doc.set(13, "aviFile", 5, doc.text(""));
    doc.set(13, "fadeIn", 7, DmxWriter::word(0));
    doc.set(13, "fadeOut", 7, DmxWriter::word(0));
    doc.set(13, "inputs", 15, DmxWriter::refs({}));
    doc.set(13, "operators", 15, DmxWriter::refs({}));
    doc.set(13, "useAviFile", 4, DmxWriter::flag(false));
    doc.set(13, "bookmarkSets", 15, DmxWriter::refs({14}));
    doc.set(13, "activeBookmarkSet", 2, DmxWriter::word(0));
    doc.set(13, "subClipTrackGroup", 1, DmxWriter::word(-1));
    doc.set(13, "volume", 3, DmxWriter::real(1.f));
    doc.set(13, "concommands", 19, DmxWriter::word(0));
    doc.set(13, "convars", 19, DmxWriter::word(0));
    doc.set(14, "bookmarks", 15, DmxWriter::refs({}));
    doc.set(15, "start", 7, DmxWriter::word(0));
    doc.set(15, "duration", 7, DmxWriter::word(ticks));
    doc.set(15, "offset", 7, DmxWriter::word(0));
    doc.set(15, "scale", 3, DmxWriter::real(1.f));
    doc.set(16, "bookmarks", 15, DmxWriter::refs({}));
    doc.set(17, "tracks", 15, DmxWriter::refs({18, 19, 20}));
    doc.set(17, "visible", 4, DmxWriter::flag(true));
    doc.set(17, "mute", 4, DmxWriter::flag(false));
    doc.set(17, "displayScale", 3, DmxWriter::real(1.f));
    doc.set(17, "minimized", 4, DmxWriter::flag(false));
    doc.set(17, "volume", 3, DmxWriter::real(1.f));
    doc.set(17, "forcemultitrack", 4, DmxWriter::flag(false));
    for (int t : {18, 19, 20}) {
        doc.set(t, "children", 15, DmxWriter::refs({}));
        doc.set(t, "collapsed", 4, DmxWriter::flag(false));
        doc.set(t, "mute", 4, DmxWriter::flag(false));
        doc.set(t, "synched", 4, DmxWriter::flag(true));
        doc.set(t, "clipType", 2, DmxWriter::word(1));
        doc.set(t, "volume", 3, DmxWriter::real(1.f));
        doc.set(t, "displayScale", 3, DmxWriter::real(1.f));
    }
    doc.set(21, "tracks", 15, DmxWriter::refs({22}));
    doc.set(21, "visible", 4, DmxWriter::flag(true));
    doc.set(21, "mute", 4, DmxWriter::flag(false));
    doc.set(21, "displayScale", 3, DmxWriter::real(1.f));
    doc.set(21, "minimized", 4, DmxWriter::flag(false));
    doc.set(21, "volume", 3, DmxWriter::real(1.f));
    doc.set(21, "forcemultitrack", 4, DmxWriter::flag(false));
    doc.set(22, "children", 15, DmxWriter::refs({}));
    doc.set(22, "collapsed", 4, DmxWriter::flag(false));
    doc.set(22, "mute", 4, DmxWriter::flag(false));
    doc.set(22, "synched", 4, DmxWriter::flag(true));
    doc.set(22, "clipType", 2, DmxWriter::word(2));
    doc.set(22, "volume", 3, DmxWriter::real(1.f));
    doc.set(22, "displayScale", 3, DmxWriter::real(1.f));
    doc.set(23, "start", 7, DmxWriter::word(0));
    doc.set(23, "duration", 7, DmxWriter::word(ticks));
    doc.set(23, "offset", 7, DmxWriter::word(0));
    doc.set(23, "scale", 3, DmxWriter::real(1.f));

    writeDefaultCameraAndChannels(doc, 13, ticks, cam);
    return doc.encode();
}

static void isolateBladeKeys(DmxWriter &out, const dmx::Document &src, int source, int copy) {
    std::map<int, int> copies;
    auto clone = [&](int i) {
        if (i < 0) throw std::runtime_error("Cannot bake unresolved channels.");
        auto it = copies.find(i);
        if (it == copies.end()) it = copies.emplace(i, out.duplicateNode(i)).first;
        return it->second;
    };
    auto array = [&](int id, int target, const char *key) {
        const auto &refs = src[id].refs(key);
        std::vector<uint8_t> list = DmxWriter::word(int(refs.size()));
        for (int c : refs) DmxWriter::appendWord(list, clone(c));
        out.replaceFieldFrom(src, id, target, key, 15, list);
    };
    auto link = [&](int id, const char *key) {
        const int child = src[id].ref(key);
        if (child != -1) out.replaceFieldFrom(src, id, clone(id), key, 1, DmxWriter::word(clone(child)));
        return child;
    };
    array(source, copy, "channels");
    std::set<int> logs;
    for (int c : src[source].refs("channels")) {
        logs.insert(link(c, "log"));
        const int graph = link(c, "graphCurve");
        if (graph >= 0) logs.insert(link(graph, "editLog"));
    }
    for (int log : logs) {
        if (log >= 0) array(log, clone(log), "layers");
    }
}

std::vector<uint8_t> bladeClipsAtTicks(const std::vector<uint8_t> &before,
                                       const std::map<std::string, int> &cuts,
                                       bool bake,
                                       std::map<std::string, std::string> &created) {
    dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    TrackOwners owners(src);
    DmxWriter out;
    out.import(src, before.data(), before.size());
    std::map<int, int> filmCopies;
    created.clear();
    for (int t = 0; t < int(src.nodes.size()); ++t) {
        if (src[t].type != "DmeTrack") continue;
        const auto &children = src[t].refs("children");
        std::vector<int> extra;
        for (int id : children) {
            if (id < 0) continue;
            const std::string key = guidHex(src[id].guid.data());
            auto cutIt = cuts.find(key);
            if (cutIt == cuts.end()) continue;
            const int tf = src[id].ref("timeFrame");
            if (tf < 0 || src[tf].type != "DmeTimeFrame" || owners.timing[tf] != 1 ||
                owners.placements[id] != 1 || owners.placements[t] != 1 || created.count(key)) {
                throw std::runtime_error("Cannot blade a shared or missing clip clock or track.");
            }
            const int start = int(src.num(tf, "start"));
            const int length = int(src.num(tf, "duration"));
            const int cut = cutIt->second;
            const int64_t delta = int64_t(cut) - start;
            if (delta <= 0 || delta >= length) continue;
            const int64_t next = int64_t(src.num(tf, "offset")) + delta;
            if (next >= INT_MAX || next <= -INT_MAX || int64_t(start) + length >= INT_MAX) {
                throw std::runtime_error("The split exceeds the supported time range.");
            }
            const bool film = (src[id].type == "DmeFilmClip");
            int copy = -1, clock = -1;
            if (src[id].type == "DmeChannelsClip") {
                copy = out.duplicateNode(id);
                clock = out.duplicateNode(tf);
                out.replaceFieldFrom(src, id, copy, "timeFrame", 1, DmxWriter::word(clock));
                if (bake && next) isolateBladeKeys(out, src, id, copy);
            } else {
                std::string name(src[id].name.data(), src[id].name.size());
                std::set<int> sounds;
                if (film) {
                    if (!filmCopies.empty()) throw std::runtime_error("More than one picture crosses this cut.");
                    std::set<std::string> names;
                    for (int c : children) {
                        if (c >= 0) names.insert(toLowerAscii(std::string_view(src[c].name.data(), src[c].name.size())));
                    }
                    int n = 1;
                    do {
                        name = "shot" + std::to_string(n++);
                    } while (names.count(name));
                    for (int g : src[id].refs("trackGroups")) {
                        if (g < 0) continue;
                        for (int lane : src[g].refs("tracks")) {
                            if (lane < 0) continue;
                            for (int c : src[lane].refs("children")) {
                                if (c >= 0 && owners.placements[c] == 1 && src[c].type == "DmeSoundClip") {
                                    sounds.insert(c);
                                }
                            }
                        }
                    }
                }
                auto map = out.copyClip(src, id, t, name, sounds);
                auto cit = map.find(id);
                auto tfit = map.find(tf);
                copy = cit != map.end() ? cit->second : -1;
                clock = tfit != map.end() ? tfit->second : -1;
                if (copy < 0 || clock < 0) throw std::runtime_error("Incomplete clip copy.");
                if (film) {
                    filmCopies = map;
                    if (src.num(id, "fadeIn")) out.replaceFieldFrom(src, id, copy, "fadeIn", 7, DmxWriter::word(0));
                    if (src.num(id, "fadeOut")) out.replaceField(src, id, "fadeOut", 7, DmxWriter::word(0));
                }
            }
            out.replaceField(src, tf, "duration", 7, DmxWriter::word(int(delta)));
            out.replaceFieldFrom(src, tf, clock, "start", 7, DmxWriter::word(cut));
            out.replaceFieldFrom(src, tf, clock, "duration", 7, DmxWriter::word(length - int(delta)));
            out.replaceFieldFrom(src, tf, clock, "offset", 7, DmxWriter::word(int(next)));
            uint8_t guid[16]{};
            generateUuid16(guid);
            out.assignGuid(copy, guid);
            created[key] = bytesToHex(guid, 16);
            if (film) out.insertAfter(src, t, id, copy);
            else extra.push_back(copy);
        }
        if (!extra.empty()) {
            std::vector<uint8_t> list = DmxWriter::word(int(children.size() + extra.size()));
            for (int id : children) DmxWriter::appendWord(list, id);
            for (int id : extra) DmxWriter::appendWord(list, id);
            out.replaceField(src, t, "children", 15, list);
        }
    }
    return created.empty() ? before : out.encode();
}

std::vector<uint8_t> mergeClipsByGuid(const std::vector<uint8_t> &before,
                                      const std::vector<std::string> &clipGuids,
                                      std::vector<std::string> &removed) {
    removed.clear();
    if (clipGuids.size() < 2) return before;
    dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    const int film = src[0].ref("activeClip");
    if (film < 0 || src[film].type != "DmeFilmClip") throw std::runtime_error("Missing active movie.");
    TrackOwners owners(src);
    DmxWriter out;
    out.import(src, before.data(), before.size());
    std::set<std::string> selected(clipGuids.begin(), clipGuids.end());
    std::set<int> groups;
    for (int g : src[film].refs("trackGroups")) {
        if (g >= 0) groups.insert(g);
    }
    const int picture = src[film].ref("subClipTrackGroup");
    if (picture >= 0) groups.insert(picture);
    for (int g : groups) {
        for (int track : src[g].refs("tracks")) {
            if (track < 0) continue;
            const auto &children = src[track].refs("children");
            struct Item { int id, tf, start, end; };
            std::vector<Item> clips;
            for (int id : children) {
                if (id < 0 || !selected.count(guidHex(src[id].guid.data()))) continue;
                const int tf = src[id].ref("timeFrame");
                if (tf < 0 || src[tf].type != "DmeTimeFrame") throw std::runtime_error("Missing clip clock.");
                const int start = int(src.num(tf, "start"));
                const int duration = int(src.num(tf, "duration"));
                if (duration < 0 || int64_t(start) + duration >= INT_MAX) throw std::runtime_error("Invalid clip range.");
                if (duration) clips.push_back(Item{id, tf, start, start + duration});
            }
            if (clips.size() < 2) continue;
            std::stable_sort(clips.begin(), clips.end(), [](const Item &a, const Item &b) { return a.start < b.start; });
            std::set<int> discard, extended;
            for (int i = int(clips.size()) - 1; i > 0; --i) {
                const auto &right = clips[i];
                int found = -1;
                for (int j = i - 1; j >= 0; --j) {
                    const auto &left = clips[j];
                    if (left.end != right.start) continue;
                    if (src[right.id].type != "DmeFilmClip" && src[left.id].name != src[right.id].name) continue;
                    if (found >= 0) {
                        found = -1;
                        break;
                    }
                    found = j;
                }
                if (found < 0) continue;
                auto &left = clips[found];
                if (owners.placements[g] != 1 || owners.placements[track] != 1 ||
                    owners.placements[left.id] != 1 || owners.placements[right.id] != 1 ||
                    owners.timing[left.tf] != 1) {
                    throw std::runtime_error("Cannot merge a shared placement or clock.");
                }
                if (int64_t(right.end) - left.start >= INT_MAX) throw std::runtime_error("Merged duration is too long.");
                left.end = right.end;
                extended.insert(left.id);
                discard.insert(right.id);
                removed.push_back(guidHex(src[right.id].guid.data()));
            }
            if (discard.empty()) continue;
            for (const auto &c : clips) {
                if (extended.count(c.id) && !discard.count(c.id)) {
                    out.replaceField(src, c.tf, "duration", 7, DmxWriter::word(c.end - c.start));
                }
            }
            std::vector<uint8_t> list = DmxWriter::word(int(children.size() - discard.size()));
            for (int id : children) {
                if (!discard.count(id)) DmxWriter::appendWord(list, id);
            }
            out.replaceField(src, track, "children", 15, list);
        }
    }
    return removed.empty() ? before : out.encode();
}

std::vector<uint8_t> deleteClipsByGuid(const std::vector<uint8_t> &before,
                                       const std::vector<std::string> &clipGuids,
                                       bool closeGaps) {
    if (clipGuids.empty()) return before;
    dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    DmxWriter out;
    out.import(src, before.data(), before.size());
    std::set<std::string> targets(clipGuids.begin(), clipGuids.end());
    bool changed = false;
    for (int t = 0; t < int(src.nodes.size()); ++t) {
        if (src[t].type != "DmeTrack") continue;
        const auto &children = src[t].refs("children");
        std::vector<int> kept;
        kept.reserve(children.size());
        bool trackChanged = false;
        for (int id : children) {
            if (id >= 0 && targets.count(guidHex(src[id].guid.data()))) {
                trackChanged = true;
                changed = true;
            } else {
                kept.push_back(id);
            }
        }
        if (!trackChanged) continue;
        std::vector<uint8_t> list = DmxWriter::word(int(kept.size()));
        for (int id : kept) DmxWriter::appendWord(list, id);
        out.replaceField(src, t, "children", 15, list);
        if (closeGaps && src.num(t, "clipType") == 3) {
            int cursor = 0;
            for (int id : kept) {
                if (id < 0) continue;
                const int tf = src[id].ref("timeFrame");
                if (tf >= 0) {
                    const int dur = int(src.num(tf, "duration"));
                    out.replaceField(src, tf, "start", 7, DmxWriter::word(cursor));
                    cursor += dur;
                }
            }
        }
    }
    return changed ? out.encode() : before;
}

std::vector<uint8_t> retimeClipByGuid(const std::vector<uint8_t> &before,
                                      const std::string &clipGuid,
                                      float newScale,
                                      int anchor,
                                      bool scaleDuration,
                                      int offsetDeltaTicks) {
    dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    DmxWriter out;
    out.import(src, before.data(), before.size());
    for (int i = 0; i < int(src.nodes.size()); ++i) {
        if (guidHex(src[i].guid.data()) != clipGuid) continue;
        const int tf = src[i].ref("timeFrame");
        if (tf < 0 || src[tf].type != "DmeTimeFrame") throw std::runtime_error("Missing clip clock.");
        const auto *sa = src[tf].find("scale");
        const float prior = sa ? float(src.number(*sa)) : 1.f;
        const int oldStart = int(src.num(tf, "start"));
        const int oldDur = int(src.num(tf, "duration"));
        const int oldOff = int(src.num(tf, "offset"));
        int64_t newDur = oldDur, newOff = oldOff;
        if (newScale > 0.f && std::isfinite(newScale)) {
            const int64_t t = (anchor == 0) ? 0 : (anchor == 1 ? oldDur : oldDur / 2);
            const float ratio = prior / newScale;
            newOff = int64_t(std::floor(float(t + oldOff) * ratio + 0.5f)) - t;
            if (scaleDuration) newDur = std::max<int64_t>(1, int64_t(std::floor(float(oldDur) * ratio + 0.5f)));
            out.replaceField(src, tf, "scale", 3, DmxWriter::real(newScale));
        } else {
            newOff = oldOff + int64_t(std::floor(float(offsetDeltaTicks) / std::max(0.0001f, prior) + 0.5f));
        }
        if (int64_t(oldStart) + newDur >= INT_MAX) throw std::runtime_error("Clip exceeds time range.");
        out.replaceField(src, tf, "duration", 7, DmxWriter::word(int(newDur)));
        out.replaceField(src, tf, "offset", 7, DmxWriter::word(int(newOff)));
        return out.encode();
    }
    return before;
}

std::vector<uint8_t> setClipTimingByGuid(const std::vector<uint8_t> &before,
                                         const std::string &clipGuid,
                                         int start,
                                         int duration,
                                         int offset) {
    if (duration < 1) throw std::runtime_error("Clip duration must be positive.");
    dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    DmxWriter out;
    out.import(src, before.data(), before.size());
    for (int i = 0; i < int(src.nodes.size()); ++i) {
        if (guidHex(src[i].guid.data()) != clipGuid) continue;
        const int tf = src[i].ref("timeFrame");
        if (tf < 0 || src[tf].type != "DmeTimeFrame") throw std::runtime_error("Missing clip clock.");
        out.replaceField(src, tf, "start", 7, DmxWriter::word(start));
        out.replaceField(src, tf, "duration", 7, DmxWriter::word(duration));
        out.replaceField(src, tf, "offset", 7, DmxWriter::word(offset));
        return out.encode();
    }
    return before;
}

std::vector<uint8_t> setClipMutedByGuid(const std::vector<uint8_t> &before,
                                        const std::string &clipGuid,
                                        bool muted) {
    dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    DmxWriter out;
    out.import(src, before.data(), before.size());
    for (int i = 0; i < int(src.nodes.size()); ++i) {
        if (guidHex(src[i].guid.data()) != clipGuid) continue;
        out.replaceField(src, i, "mute", 4, DmxWriter::flag(muted));
        return out.encode();
    }
    return before;
}

std::vector<uint8_t> renameClipByGuid(const std::vector<uint8_t> &before,
                                      const std::string &clipGuid,
                                      const std::string &newName) {
    dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    DmxWriter out;
    out.import(src, before.data(), before.size());
    for (int i = 0; i < int(src.nodes.size()); ++i) {
        if (guidHex(src[i].guid.data()) != clipGuid) continue;
        out.rename(i, newName);
        return out.encode();
    }
    return before;
}

std::vector<uint8_t> insertShotAfter(const std::vector<uint8_t> &before,
                                     const std::string &afterShotGuid,
                                     const std::string &shotName,
                                     int durationTicks,
                                     const CameraPose &cam) {
    dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    const int film = src[0].ref("activeClip");
    if (film < 0) throw std::runtime_error("Missing active movie.");
    const int picture = src[film].ref("subClipTrackGroup");
    if (picture < 0) throw std::runtime_error("Missing subClipTrackGroup.");
    int filmTrack = -1;
    for (int t : src[picture].refs("tracks")) {
        if (t >= 0 && src.num(t, "clipType") == 3) {
            filmTrack = t;
            break;
        }
    }
    if (filmTrack < 0) throw std::runtime_error("Missing film track.");

    DmxWriter out;
    out.import(src, before.data(), before.size());
    const auto &children = src[filmTrack].refs("children");
    int insertPos = int(children.size());
    int startTick = 0;
    for (int i = 0; i < int(children.size()); ++i) {
        const int cid = children[i];
        if (cid < 0) continue;
        const int tf = src[cid].ref("timeFrame");
        const int end = tf >= 0 ? int(src.num(tf, "start")) + int(src.num(tf, "duration")) : 0;
        if (guidHex(src[cid].guid.data()) == afterShotGuid) {
            insertPos = i + 1;
            startTick = end;
            break;
        }
        startTick = std::max(startTick, end);
    }

    const int shot = out.add("DmeFilmClip", shotName);
    const int tf = out.add("DmeTimeFrame", "unnamed");
    const int bm = out.add("DmeBookmarkSet", "Default Set");
    out.set(bm, "bookmarks", 15, DmxWriter::refs({}));
    out.set(tf, "start", 7, DmxWriter::word(startTick));
    out.set(tf, "duration", 7, DmxWriter::word(std::max(1, durationTicks)));
    out.set(tf, "offset", 7, DmxWriter::word(0));
    out.set(tf, "scale", 3, DmxWriter::real(1.f));
    out.set(shot, "timeFrame", 1, DmxWriter::word(tf));
    out.set(shot, "color", 8, DmxWriter::word(0));
    out.set(shot, "text", 5, out.text(""));
    out.set(shot, "mute", 4, DmxWriter::flag(false));
    out.set(shot, "displayScale", 3, DmxWriter::real(1.f));
    out.set(shot, "materialOverlay", 1, DmxWriter::word(-1));
    out.set(shot, "mapname", 5, out.text(""));
    out.set(shot, "monitorCameras", 15, DmxWriter::refs({}));
    out.set(shot, "activeMonitor", 2, DmxWriter::word(-1));
    out.set(shot, "aviFile", 5, out.text(""));
    out.set(shot, "fadeIn", 7, DmxWriter::word(0));
    out.set(shot, "fadeOut", 7, DmxWriter::word(0));
    out.set(shot, "inputs", 15, DmxWriter::refs({}));
    out.set(shot, "operators", 15, DmxWriter::refs({}));
    out.set(shot, "useAviFile", 4, DmxWriter::flag(false));
    out.set(shot, "bookmarkSets", 15, DmxWriter::refs({bm}));
    out.set(shot, "activeBookmarkSet", 2, DmxWriter::word(0));
    out.set(shot, "subClipTrackGroup", 1, DmxWriter::word(-1));
    out.set(shot, "volume", 3, DmxWriter::real(1.f));
    out.set(shot, "concommands", 19, DmxWriter::word(0));
    out.set(shot, "convars", 19, DmxWriter::word(0));
    writeDefaultCameraAndChannels(out, shot, std::max(1, durationTicks), cam);

    // Shift subsequent shots forward by durationTicks.
    for (int i = insertPos; i < int(children.size()); ++i) {
        const int cid = children[i];
        if (cid < 0) continue;
        const int ctf = src[cid].ref("timeFrame");
        if (ctf >= 0) {
            out.replaceField(src, ctf, "start", 7,
                             DmxWriter::word(int(src.num(ctf, "start")) + std::max(1, durationTicks)));
        }
    }

    std::vector<uint8_t> list = DmxWriter::word(int(children.size()) + 1);
    for (int i = 0; i < int(children.size()); ++i) {
        if (i == insertPos) DmxWriter::appendWord(list, shot);
        DmxWriter::appendWord(list, children[i]);
    }
    if (insertPos == int(children.size())) DmxWriter::appendWord(list, shot);
    out.replaceField(src, filmTrack, "children", 15, list);

    const int movieTf = src[film].ref("timeFrame");
    if (movieTf >= 0) {
        const int total = int(src.num(movieTf, "duration")) + std::max(1, durationTicks);
        out.replaceField(src, movieTf, "duration", 7, DmxWriter::word(total));
    }
    return out.encode();
}

std::vector<uint8_t> compactPictureTrack(const std::vector<uint8_t> &before) {
    dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    const int film = src[0].ref("activeClip");
    if (film < 0) return before;
    const int picture = src[film].ref("subClipTrackGroup");
    if (picture < 0) return before;
    DmxWriter out;
    out.import(src, before.data(), before.size());
    bool changed = false;
    for (int t : src[picture].refs("tracks")) {
        if (t < 0 || src.num(t, "clipType") != 3) continue;
        int cursor = 0;
        for (int cid : src[t].refs("children")) {
            if (cid < 0) continue;
            const int tf = src[cid].ref("timeFrame");
            if (tf < 0) continue;
            const int start = int(src.num(tf, "start"));
            const int dur = int(src.num(tf, "duration"));
            if (start != cursor) {
                out.replaceField(src, tf, "start", 7, DmxWriter::word(cursor));
                changed = true;
            }
            cursor += dur;
        }
    }
    return changed ? out.encode() : before;
}

std::vector<uint8_t> setTrackGroupVisibility(const std::vector<uint8_t> &before,
                                             const std::string &groupGuid,
                                             bool visible,
                                             bool muted) {
    dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    DmxWriter out;
    out.import(src, before.data(), before.size());
    for (int i = 0; i < int(src.nodes.size()); ++i) {
        if (guidHex(src[i].guid.data()) != groupGuid) continue;
        out.replaceField(src, i, "visible", 4, DmxWriter::flag(visible));
        out.replaceField(src, i, "mute", 4, DmxWriter::flag(muted));
        return out.encode();
    }
    return before;
}

static std::string xmlEscape(const std::string &s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

std::string exportSoundXml(const std::vector<std::pair<std::string, std::string>> &entries) {
    std::ostringstream oss;
    oss << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<sounds>\n";
    for (const auto &kv : entries) {
        oss << "  <clip name=\"" << xmlEscape(kv.first) << "\" wave=\"" << xmlEscape(kv.second) << "\" />\n";
    }
    oss << "</sounds>\n";
    return oss.str();
}

} // namespace sfm_core
