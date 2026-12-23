// Legacy channel information view. The engine retains ownership of the channel.
class SfmNetChannelInfo013
{
    INetChannelInfo *channel() const { return s_VEngineClient.GetNetChannelInfo(); }
public:
    virtual const char *GetName() const { return channel()->GetName(); }
    virtual const char *GetAddress() const { return channel()->GetAddress(); }
    virtual float GetTime() const { return channel()->GetTime(); }
    virtual float GetTimeConnected() const { return channel()->GetTimeConnected(); }
    virtual int GetBufferSize() const { return channel()->GetBufferSize(); }
    virtual int GetDataRate() const { return channel()->GetDataRate(); }
    virtual bool IsLoopback() const { return channel()->IsLoopback(); }
    virtual bool IsTimingOut() const { return channel()->IsTimingOut(); }
    virtual float GetLatency(int flow) const { return channel()->GetLatency(flow); }
    virtual float GetAvgLatency(int flow) const { return channel()->GetAvgLatency(flow); }
    virtual float GetAvgLoss(int flow) const { return channel()->GetAvgLoss(flow); }
    virtual float GetAvgChoke(int flow) const { return channel()->GetAvgChoke(flow); }
    virtual float GetAvgData(int flow) const { return channel()->GetAvgData(flow); }
    virtual float GetAvgPackets(int flow) const { return channel()->GetAvgPackets(flow); }
    virtual int GetTotalData(int flow) const { return channel()->GetTotalData(flow); }
    virtual int GetTotalPackets(int flow) const { return channel()->GetTotalPackets(flow); }
    virtual int GetSequenceNr(int flow) const { return channel()->GetSequenceNr(flow); }
    virtual bool IsValidPacket(int flow, int frame) const { return channel()->IsValidPacket(flow, frame); }
    virtual float GetPacketTime(int flow, int frame) const { return channel()->GetPacketTime(flow, frame); }
    virtual int GetPacketBytes(int flow, int frame, int group) const { return channel()->GetPacketBytes(flow, frame, group); }
    virtual bool GetStreamProgress(int flow, int *received, int *total) const { return channel()->GetStreamProgress(flow, received, total); }
    virtual float GetTimeSinceLastReceived() const { return channel()->GetTimeSinceLastReceived(); }
    virtual float GetCommandInterpolationAmount(int flow, int frame) const { return channel()->GetCommandInterpolationAmount(flow, frame); }
    virtual void GetPacketResponseLatency(int flow, int frame, int *latency, int *choke) const { channel()->GetPacketResponseLatency(flow, frame, latency, choke); }
    virtual void GetRemoteFramerate(float *frame, float *deviation) const {
        float ignored;
        channel()->GetRemoteFramerate(frame, deviation, &ignored);
    }
    virtual float GetTimeoutSeconds() const { return channel()->GetTimeoutSeconds(); }
};
static SfmNetChannelInfo013 s_SfmNetChannelInfo013;
