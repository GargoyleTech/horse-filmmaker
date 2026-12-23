#pragma once

// Non-owning, Win32 MSVC diagnostic view of the stock networksystem channel.
// The caller must bind only a verified live stock channel-info pointer and
// discard this view before shutdown/removal. The normal engine slot 73 path
// returns the stock primary receiver. This is not a replacement vtable
// or an adapter for the donor INetChannelInfo.
#if defined(_MSC_VER) && defined(_M_IX86)
namespace sfm {
class StockNetChannelInfoView {
public:
    explicit StockNetChannelInfoView(void* borrowed) : object_(borrowed) {}
    explicit operator bool() const { return object_ != nullptr; }

    const char* Name() const { return call0<const char*>(0x00); }
    int HistorySize() const { return call0<int>(0x10); }
    int DataRate() const { return call0<int>(0x14); }
    // Flow is 0 (outgoing) or 1 (incoming); reject other values before the
    // underlying table's unchecked flow-array indexing can occur.
    // The stock table has no IsPlayback entry here; these getters begin at
    // +0x20, one slot earlier than in both checked public source headers.
    float Latency(int flow) const { return valid_flow(flow) ? call1<float>(0x20, flow) : 0.0f; }
    float AverageLatency(int flow) const { return valid_flow(flow) ? call1<float>(0x24, flow) : 0.0f; }
    float AverageLoss(int flow) const { return valid_flow(flow) ? call1<float>(0x28, flow) : 0.0f; }
    float AverageChoke(int flow) const { return valid_flow(flow) ? call1<float>(0x2c, flow) : 0.0f; }
    float AverageData(int flow) const { return valid_flow(flow) ? call1<float>(0x30, flow) : 0.0f; }
    float AveragePackets(int flow) const { return valid_flow(flow) ? call1<float>(0x34, flow) : 0.0f; }
    int TotalData(int flow) const { return valid_flow(flow) ? call1<int>(0x38, flow) : 0; }
    int TotalPackets(int flow) const { return valid_flow(flow) ? call1<int>(0x3c, flow) : 0; }
    int SequenceNumber(int flow) const { return valid_flow(flow) ? call1<int>(0x40, flow) : 0; }
    void RemoteFramerate(float* frame_time, float* frame_time_deviation) const {
        typedef void (__thiscall *Fn)(void*, float*, float*);
        reinterpret_cast<Fn>(table()[0x60 / 4])(object_, frame_time, frame_time_deviation);
    }
private:
    static bool valid_flow(int flow) { return flow == 0 || flow == 1; }
    void** table() const { return *reinterpret_cast<void***>(object_); }
    template<class R> R call0(unsigned offset) const {
        typedef R (__thiscall *Fn)(void*);
        return reinterpret_cast<Fn>(table()[offset / 4])(object_);
    }
    template<class R> R call1(unsigned offset, int arg) const {
        typedef R (__thiscall *Fn)(void*, int);
        return reinterpret_cast<Fn>(table()[offset / 4])(object_, arg);
    }
    void* object_;
};
} // namespace sfm
#endif
