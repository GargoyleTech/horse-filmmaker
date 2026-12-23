#pragma once
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <type_traits>
#include <utility>
#include <immintrin.h>
#pragma comment(lib, "synchronization.lib")

namespace dx11 {
struct Renderer;

// Commands for the render thread. One producer, the thread that owns the
// Source device interface, and one consumer. Positions only ever grow. Memory
// is a ring, and a command never straddles its end.
//
// A locked buffer hands out stream memory, and the command that consumes it is
// recorded later, at the unlock. Retain keeps those bytes from being reused
// while the consumer is between the two. The ring fits in the L3 cache.
//
// The consumer can hold a range of commands and run it twice. Its memory stays
// taken until the second run. The producer has to end the range before it waits
// for anything, and gives up on a range that would fill the ring.
class Stream {
public:
    static constexpr uint64_t Capacity = 16u << 20, Retain = 4u << 20;
    static constexpr size_t LargePayload = 1u << 20;

    struct Command {
        void (*execute)(Renderer &, Command *, bool again);     // null skips a gap
        uint64_t size;
    };

private:
    static constexpr uint64_t Eager = 64u << 10, LongestRange = 8u << 20, None = ~uint64_t(0);
    uint8_t *ring = nullptr;
    uint64_t head = 0, announced = 0, opened = None;    // producer only
    uint32_t ranges = 0;
    alignas(64) std::atomic<uint64_t> written{0};
    std::atomic<uint32_t> sleeping{0};
    alignas(64) std::atomic<uint64_t> executed{0};
    std::atomic<uint32_t> waiting{0};
    uint64_t cursor = 0, next = 0, held = None;     // consumer only
    bool rehearsal = false;
    alignas(64) std::atomic<uint32_t> asked{0};

    static uint64_t round(uint64_t n) { return (n + 15) & ~uint64_t(15); }

    uint8_t *reserve(uint64_t bytes) {
        if (opened != None && head + bytes - opened > LongestRange) breakRange();
        const uint64_t offset = head & (Capacity - 1);
        if (offset + bytes > Capacity) {
            const uint64_t gap = Capacity - offset;
            makeRoom(gap);
            *reinterpret_cast<Command *>(ring + offset) = {nullptr, gap};
            head += gap;
        }
        makeRoom(bytes);
        auto p = ring + (head & (Capacity - 1));
        head += bytes;
        return p;
    }
    void makeRoom(uint64_t bytes) {
        if (head + bytes - executed.load(std::memory_order_acquire) <= Capacity - Retain) return;
        flush();
        waitUntil(head + bytes - (Capacity - Retain));
    }

public:
    // Runs commands on the calling thread when there is no render thread.
    void (*serial)(void *) = nullptr;
    void *context = nullptr;

    // Records the command that ends an open range early.
    void (*abandon)(Stream &) = nullptr;
    void openRange() { opened = head; ++ranges; }
    // The number of the open range, or 0.
    uint32_t range() const { return opened != None ? ranges : 0; }
    // False when the range had to be given up.
    bool closeRange() { return std::exchange(opened, None) != None; }
    void breakRange() { if (closeRange()) abandon(*this); }

    bool init() {
        ring = static_cast<uint8_t *>(VirtualAlloc(nullptr, Capacity, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        return ring != nullptr;
    }
    ~Stream() { if (ring) VirtualFree(ring, 0, MEM_RELEASE); }

    // Producer. F runs later as f(renderer, data), where data are the bytes
    // the caller fills in before recording anything else.
    template<class F> uint8_t *record(size_t bytes, F &&f) {
        using Fn = std::decay_t<F>;
        struct Item : Command { Fn fn; };
        static_assert(alignof(Item) <= 16);
        static constexpr size_t start = (sizeof(Item) + 15) & ~size_t(15);
        const uint64_t size = start + round(bytes);
        auto item = reinterpret_cast<Item *>(reserve(size));
        item->size = size;
        new (&item->fn) Fn(std::forward<F>(f));
        item->execute = [](Renderer &r, Command *c, bool again) {
            auto self = static_cast<Item *>(c);
            self->fn(r, reinterpret_cast<uint8_t *>(self) + start);
            if constexpr (!std::is_trivially_destructible_v<Fn>) if (!again) self->fn.~Fn();
        };
        return reinterpret_cast<uint8_t *>(item) + start;
    }
    // Bytes that a later command will use, at most Retain behind it.
    uint8_t *payload(size_t bytes, uint64_t *position) {
        const uint64_t size = 16 + round(bytes);
        auto gap = reinterpret_cast<Command *>(reserve(size));
        *gap = {nullptr, size};
        *position = head - size;
        return reinterpret_cast<uint8_t *>(gap) + 16;
    }
    bool retained(uint64_t position) const { return head - position < Retain - LargePayload; }

    void flush() {
        if (announced == head) return;
        announced = head;
        written.store(head, std::memory_order_seq_cst);
        if (serial) serial(context);
        else if (sleeping.load(std::memory_order_seq_cst)) WakeByAddressSingle(&written);
    }
    // Somebody needs the result of earlier work now. Repeat until it is there.
    void ask() {
        breakRange();
        flush();
        if (serial) { serial(context); return; }
        asked.store(1, std::memory_order_seq_cst);
        if (sleeping.load(std::memory_order_seq_cst)) WakeByAddressSingle(&written);
    }
    // Hand work over in blocks, so the consumer starts early without a shared
    // cache line bouncing on every draw.
    void nudge() { if (head - announced > Eager) flush(); }

    uint64_t position() const { return head; }
    bool reached(uint64_t position) const { return executed.load(std::memory_order_acquire) >= position; }
    void waitUntil(uint64_t position) {
        for (int i = 0; i < 2000; ++i) {
            if (reached(position)) return;
            _mm_pause();
        }
        for (;;) {
            waiting.store(1, std::memory_order_seq_cst);
            uint64_t seen = executed.load(std::memory_order_seq_cst);
            if (seen >= position) break;
            WaitOnAddress(&executed, &seen, sizeof(seen), 50);
        }
        waiting.store(0, std::memory_order_relaxed);
    }
    void sync() {
        breakRange();
        flush();
        waitUntil(head);
    }

    // Consumer.
    uint64_t available() const { return written.load(std::memory_order_acquire); }
    uint64_t done() const { return cursor; }
    // Called by a command: keep everything after it for a second run, and
    // start that run.
    void hold() { held = next; rehearsal = true; }
    void rewind() { next = std::exchange(held, None); rehearsal = false; }
    // Run up to one block, then publish the progress.
    void consume(Renderer &r, uint64_t end, uint64_t block) {
        for (uint64_t ran = 0; cursor < end && ran < block;) {
            auto c = reinterpret_cast<Command *>(ring + (cursor & (Capacity - 1)));
            const uint64_t size = c->size;
            next = cursor + size;
            if (c->execute) c->execute(r, c, rehearsal);
            cursor = next;
            ran += size;
        }
        const uint64_t at = std::min(cursor, held);
        if (at == executed.load(std::memory_order_relaxed)) return;
        executed.store(at, std::memory_order_seq_cst);
        if (waiting.load(std::memory_order_seq_cst)) WakeByAddressAll(&executed);
    }
    bool takeAsked() { return asked.load(std::memory_order_relaxed) && asked.exchange(0, std::memory_order_seq_cst); }
    void sleep(uint64_t seen, DWORD milliseconds) {
        sleeping.store(1, std::memory_order_seq_cst);
        if (written.load(std::memory_order_seq_cst) == seen && !asked.load(std::memory_order_seq_cst)) WaitOnAddress(&written, &seen, sizeof(seen), milliseconds);
        sleeping.store(0, std::memory_order_relaxed);
    }
    void wake() { WakeByAddressAll(&written); }
};
} // namespace dx11
