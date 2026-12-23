#pragma once
#include "editor_types.h"
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace dmx {
class Document;
}

namespace sfm_core {

struct TrackOwners {
    std::vector<int> placements;
    std::vector<int> timing;
    explicit TrackOwners(const dmx::Document &src);
};

// Build a canonical binary-5 sfm_session 20 blank session matching default_session.inl.
std::vector<uint8_t> buildDefaultSession(const std::string &name,
                                         const std::string &map,
                                         float fps,
                                         int seconds,
                                         const CameraPose &cam);

// Pure C++17 timeline/clip DMX structural transforms (throw std::runtime_error on invalid edits).
std::vector<uint8_t> bladeClipsAtTicks(const std::vector<uint8_t> &before,
                                       const std::map<std::string, int> &cuts,
                                       bool bake,
                                       std::map<std::string, std::string> &created);

std::vector<uint8_t> mergeClipsByGuid(const std::vector<uint8_t> &before,
                                      const std::vector<std::string> &clipGuids,
                                      std::vector<std::string> &removed);

std::vector<uint8_t> deleteClipsByGuid(const std::vector<uint8_t> &before,
                                       const std::vector<std::string> &clipGuids,
                                       bool closeGaps);

std::vector<uint8_t> retimeClipByGuid(const std::vector<uint8_t> &before,
                                      const std::string &clipGuid,
                                      float newScale,
                                      int anchor,
                                      bool scaleDuration,
                                      int offsetDeltaTicks);

std::vector<uint8_t> setClipTimingByGuid(const std::vector<uint8_t> &before,
                                         const std::string &clipGuid,
                                         int start,
                                         int duration,
                                         int offset);

std::vector<uint8_t> setClipMutedByGuid(const std::vector<uint8_t> &before,
                                        const std::string &clipGuid,
                                        bool muted);

std::vector<uint8_t> renameClipByGuid(const std::vector<uint8_t> &before,
                                      const std::string &clipGuid,
                                      const std::string &newName);

std::vector<uint8_t> insertShotAfter(const std::vector<uint8_t> &before,
                                     const std::string &afterShotGuid,
                                     const std::string &shotName,
                                     int durationTicks,
                                     const CameraPose &cam);

std::vector<uint8_t> compactPictureTrack(const std::vector<uint8_t> &before);

std::vector<uint8_t> setTrackGroupVisibility(const std::vector<uint8_t> &before,
                                             const std::string &groupGuid,
                                             bool visible,
                                             bool muted);

std::string exportSoundXml(const std::vector<std::pair<std::string, std::string>> &entries);

} // namespace sfm_core
