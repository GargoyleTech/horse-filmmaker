#pragma once
namespace sfm64 {
enum Event { HeadLockChanged, TimelineChanged, GraphChanged, FilmChanged, RangeChanged };
void notify(Event);
bool loadLock();
void saveLock(bool);
void setTimelineRange(float start, float end, int pixelWidth, int margin);
void setSnapOptions(bool snapping, bool frameSnapping, bool filmOverride);
void setHeadLockOverride(bool);
void clearSelectedControls();
void selectControl(unsigned int element, int flags);
}
