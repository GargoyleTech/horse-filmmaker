#include "timeline.h"

// The VGUI editor runs without any Qt application. Nothing subscribes to
// controller notifications, and the head lock starts locked each session.
namespace sfm64 {
void notify(Event) {}
bool loadLock() { return true; }
void saveLock(bool) {}
}
