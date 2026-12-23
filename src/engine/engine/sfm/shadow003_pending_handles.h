#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// Isolated model of the stock ShadowMgr003 pending-handle traversal. This is
// not the binary interface or an owning shadow manager. The caller owns all
// records, countdowns, cleanup, and synchronization.
namespace sfm_shadow_queue {
using Handle = std::uint16_t;

class PendingHandles {
public:
    // Stock slot 2 appends without filtering or deduplication.
    void append(Handle handle) { handles_.push_back(handle); }

    // Lookup returns nullptr for a shadow without a flashlight record, or a
    // pointer to that record's signed countdown. Release performs the owning
    // manager's cleanup. Callbacks must not mutate this queue; stock callback
    // reentrancy has not been established.
    template<class Lookup, class Release>
    void drain(Lookup lookup, Release release) {
        for (std::size_t i = handles_.size(); i != 0;) {
            --i;
            const Handle handle = handles_[i];
            std::int32_t* countdown = lookup(handle);
            bool ready = countdown == nullptr;
            if (countdown) {
                const std::int32_t previous = *countdown;
                // x86 decrement wraps as a 32-bit operation.
                const std::uint32_t bits = static_cast<std::uint32_t>(previous) - 1u;
                // Preserve the resulting bit pattern without signed overflow.
                if (bits <= 0x7fffffffu)
                    *countdown = static_cast<std::int32_t>(bits);
                else
                    *countdown = -1 - static_cast<std::int32_t>(~bits);
                ready = previous < 1;
            }
            if (ready) {
                release(handle);
                handles_.erase(handles_.begin() + i);
            }
        }
    }

    std::size_t size() const { return handles_.size(); }
    Handle operator[](std::size_t index) const { return handles_[index]; }

private:
    std::vector<Handle> handles_;
};
} // namespace sfm_shadow_queue
