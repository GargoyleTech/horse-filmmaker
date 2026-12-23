#include <cmath>

static bool AuxMediaRange(void *ptr, int &start, int &end)
{
    auto *clip = static_cast<CDmeClip *>(ptr);
    if (!clip)
        return false;

    auto finiteTime = [](DmeTime_t time) {
        return time > DmeTime_t::MinTime() && time < DmeTime_t::MaxTime();
    };
    DmeTime_t first = DmeTime_t::MaxTime();
    DmeTime_t last = DmeTime_t::MinTime();
    auto includeRange = [&](DmeTime_t begin, DmeTime_t finish) {
        if (finiteTime(begin) && finiteTime(finish) && begin <= finish) {
            if (begin < first)
                first = begin;
            if (finish > last)
                last = finish;
        }
    };

    auto includeTrack = [&](CDmeTrack *track) {
        if (!track)
            return;
        for (int i = 0; i < track->GetClipCount(); ++i) {
            auto *child = track->GetClip(i);
            if (!child)
                continue;
            const auto begin = child->GetStartTime();
            const auto duration = child->GetDuration();
            const int64 finish = int64(begin.GetTenthsOfMS()) + duration.GetTenthsOfMS();
            if (duration.IsValid() && finish >= INT_MIN && finish <= INT_MAX)
                includeRange(begin, DmeTime_t(static_cast<int>(finish)));
        }
    };

    includeTrack(clip->GetFilmTrack());
    for (int i = 0; i < clip->GetTrackGroupCount(); ++i) {
        auto *group = clip->GetTrackGroup(i);
        if (!group)
            continue;
        for (int j = 0; j < group->GetTrackCount(); ++j)
            includeTrack(group->GetTrack(j));
    }

    if (auto *channels = CastElement<CDmeChannelsClip>(clip)) {
        for (int i = 0; i < channels->m_Channels.Count(); ++i) {
            CDmeChannel *channel = channels->m_Channels[i];
            // GetLog can create a log when the channel has none.
            const auto *log = channel ? channel->GetValueElement<CDmeLog>("log") : nullptr;
            if (!log)
                continue;
            for (int j = 0; j < log->GetNumLayers(); ++j) {
                const auto *layer = log->GetLayer(j);
                if (layer)
                    includeRange(layer->GetBeginTime(false), layer->GetEndTime(false));
            }
        }
    }

    const auto parentStart = clip->GetStartTime();
    const auto offset = clip->GetTimeOffset();
    const float scale = clip->GetTimeScale();
    if (first > last || !parentStart.IsValid() || !offset.IsValid() ||
        !std::isfinite(scale) || scale == 0.0f)
        return false;

    auto toParent = [&](DmeTime_t local, int &result) {
        // Match DmeTime_t division rounding and check each step before the engine converts it.
        const double scaled = std::floor(local.GetTenthsOfMS() / scale + 0.5f);
        if (scaled <= INT_MIN || scaled > INT_MAX)
            return false;
        const int64 relative = static_cast<int64>(scaled) - offset.GetTenthsOfMS();
        const int64 parent = relative + parentStart.GetTenthsOfMS();
        if (relative < INT_MIN || relative > INT_MAX || parent <= INT_MIN || parent > INT_MAX)
            return false;
        result = clip->FromChildMediaTime(local, false).GetTenthsOfMS();
        return true;
    };

    int firstParent, lastParent;
    if (!toParent(first, firstParent) || !toParent(last, lastParent))
        return false;

    start = (std::min)(firstParent, lastParent);
    end = (std::max)(firstParent, lastParent);
    return true;
}
