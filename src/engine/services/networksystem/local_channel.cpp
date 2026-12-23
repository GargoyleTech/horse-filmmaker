// Offline SFM sign-on channel. Message codecs and handlers belong to the engine.
// Traffic stays inside the paired in-process sockets; no wire compatibility.
#include <vector>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "offline_abi.h"
#include "local_channel.h"
#include "inetmessage.h"
#include "inetmsghandler.h"
#ifdef _WIN64
#include "../../engine/demo.h"
#endif

namespace {
const unsigned kLocalMagic = 0x314D4653;  // SFM1
const int kCapacity = 1024*1024;
struct Header {
    unsigned magic;
    int seq, ack, choked, bits;
};
struct Frame {
    int number, bytes, choke;
    float time, interpolation;
    int groupBits[INetChannelInfo::TOTAL];
};
class LocalChannel : public INetChannel {
    INetworkSystem *system;
    INetChannelHandler *handler;
#ifdef _WIN64
    IDemoRecorder *recorder=nullptr; // owned by the engine
#endif
    int socket;
    netadr_t remote;
    char name[64], address[64];
    int seq, last, ack, choked, dropped;
    int rate, maxPayload, messageBits;
    float timeout, started, received, interpolation, frameTime, frameStd;
    bool closed, processing;
    bf_write streams[3];
    std::vector<unsigned> storage[3];
    INetMessage *messages[256];
    Frame frames[2][128];
    int packets[2], bytes[2];

    // ConnectionStart registers heap-owned engine messages. Release them
    // during channel shutdown, while the engine module is still present.
    // A handler may call Shutdown from within INetMessage::Process.
    void releaseMessages() {
        for(int i=0;i<256;++i) {
            INetMessage *msg=messages[i];
            messages[i]=NULL;
            delete msg;
        }
    }
    void finishPacket() {
        processing=false;
        if(closed) releaseMessages();
    }
    void note(const char *event,int a,int b) const {
        const char *log=getenv("SFM_CHANNEL_LOG");
        if (!log || !log[0]) return;
        FILE *f=fopen(log,"a");
        if(f) {
            fprintf(f,"%s[%d] %s %d %d\n",name,socket,event,a,b);
            fclose(f);
        }
    }
    const Frame *getFrame(int flow,int number) const {
        if ((unsigned)flow>1 || !packets[flow]) return NULL;
        const Frame *f=&frames[flow][number&127];
        return f->number==number ? f : NULL;
    }
    void track(int flow,int n,int len,int choke) {
        Frame &f=frames[flow][n&127];
        memset(&f,0,sizeof(f));
        f.number=n; f.bytes=len; f.choke=choke;
        f.time=GetTime(); f.interpolation=interpolation;
        packets[flow]++;
        bytes[flow]+=len;
    }
    bool parse(bf_read &reader) {
        while (!closed && !reader.IsOverflowed() && reader.GetNumBitsLeft()>=messageBits) {
            int type=reader.ReadUBitLong(messageBits);
            if (type==0) continue;
            if (type==1) {
                char reason[1024]={0};
                if (!reader.ReadString(reason,sizeof(reason))) return false;
                handler->ConnectionClosing(reason);
                return false;
            }
            INetMessage *msg=messages[type];
            int start=reader.GetNumBitsRead();
            if (!msg || !msg->ReadFromBuffer(reader) || reader.IsOverflowed()) {
                note("bad message",type,start);
                return false;
            }
            UpdateMessageStats(msg->GetGroup(),reader.GetNumBitsRead()-start);
            note("process",type,start);
            if (!msg->Process()) {
                note("rejected",type,start);
                return false;
            }
        }
        return !closed && !reader.IsOverflowed();
    }
    int dispatch(bf_write *data,bool reliableOnly) {
        if (closed) return 0;
        if (IsNull()) { Reset(); return seq++; }
        if (IsOverflowed() || (data && data->IsOverflowed())) return 0;
        bf_write *parts[]={&streams[0],reliableOnly ? NULL : data,
                          reliableOnly ? NULL : &streams[1],reliableOnly ? NULL : &streams[2]};
        int bits=0;
        for(int i=0;i<4;++i) {
            if(!parts[i]) continue;
            int n=parts[i]->GetNumBitsWritten();
            if(n<0 || n>kCapacity*8-bits) return 0;
            bits+=n;
        }
        int size=sizeof(Header)+BitByte(bits);
        std::vector<unsigned> packet((size+3)/4+1,0);
        Header hdr={kLocalMagic,seq,last,choked,bits};
        memcpy(&packet[0],&hdr,sizeof(hdr));
        bf_write payload((unsigned char*)&packet[0]+sizeof(Header),
                         int(packet.size()*4)-sizeof(Header));
        for(int i=0;i<4;++i) {
            bf_write *p=parts[i];
            if(p && p->GetNumBitsWritten() && !payload.WriteBits(p->GetData(),p->GetNumBitsWritten())) return 0;
        }
        note("send",seq,bits);
        if (system->SendPacket(this,socket,remote,(const unsigned char*)&packet[0],size,NULL,false,0)<=0) {
            note("undelivered",seq,size);
            return 0;
        }
        track(FLOW_OUTGOING,seq,size,choked);
        Reset();
        return seq++;
    }

public:
    LocalChannel(INetworkSystem *sys,int id,netadr_t *adr,const char *description,INetChannelHandler *h)
        : system(sys),handler(h),socket(id),seq(1),last(0),ack(0),choked(0),dropped(0),
          rate(30000),maxPayload(1200),messageBits(sys->GetNetMsgTypeBits()),
          timeout(65),started(float(sys->GetNetTime())),received(started),
          interpolation(0),frameTime(0),frameStd(0),closed(false),processing(false) {
        if (adr) remote=*adr;
        else {
            remote.type=NA_NULL;
            memset(remote.ip,0,sizeof(remote.ip));
            remote.port=0;
        }
        if (messageBits<1 || messageBits>8) messageBits=6;
        _snprintf_s(name,sizeof(name),_TRUNCATE,"%s",description ? description : "local");
        _snprintf_s(address,sizeof(address),_TRUNCATE,"%u.%u.%u.%u:%u",
                    remote.ip[0],remote.ip[1],remote.ip[2],remote.ip[3],
                    ((remote.port&255)<<8)|(remote.port>>8));
        if (remote.type==NA_LOOPBACK) strcpy_s(address,"loopback");
        memset(messages,0,sizeof(messages));
        memset(frames,0,sizeof(frames));
        memset(packets,0,sizeof(packets));
        memset(bytes,0,sizeof(bytes));
        for(int i=0;i<3;++i) SetMaxBufferSize(i,i==0 ? 96000 : 16000);
        note("start",messageBits,id);
    }
    ~LocalChannel() {
        releaseMessages();
    }
    const char *GetName() const { return name; }
    const char *GetAddress() const { return address; }
    float GetTime() const { return float(system->GetNetTime()); }
    float GetTimeConnected() const { return GetTime()-started; }
    int GetBufferSize() const { return 128; }
    int GetDataRate() const { return rate; }
    bool IsLoopback() const { return remote.type==NA_LOOPBACK; }
    bool IsTimingOut() const { return false; }
    float GetLatency(int) const { return 0; }
    float GetAvgLatency(int) const { return 0; }
    float GetAvgLoss(int) const { return 0; }
    float GetAvgChoke(int) const { return 0; }
    float GetAvgData(int flow) const { return GetTimeConnected()>0 ? GetTotalData(flow)/GetTimeConnected() : 0; }
    float GetAvgPackets(int flow) const { return GetTimeConnected()>0 ? GetTotalPackets(flow)/GetTimeConnected() : 0; }
    int GetTotalData(int flow) const { return (unsigned)flow<=1 ? bytes[flow] : 0; }
    int GetTotalPackets(int flow) const { return (unsigned)flow<=1 ? packets[flow] : 0; }
    int GetSequenceNr(int flow) const { return flow==FLOW_OUTGOING ? seq : last; }
    bool IsValidPacket(int flow,int n) const { return getFrame(flow,n)!=NULL; }
    float GetPacketTime(int flow,int n) const { const Frame *f=getFrame(flow,n); return f?f->time:0; }
    int GetPacketBytes(int flow,int n,int group) const {
        const Frame *f=getFrame(flow,n);
        if (!f) return 0;
        return (unsigned)group<TOTAL ? BitByte(f->groupBits[group]) : f->bytes;
    }
    bool GetStreamProgress(int,int *n,int *total) const {
        if(n)*n=0; if(total)*total=0; return false;
    }
    float GetTimeSinceLastReceived() const { return GetTime()-received; }
    float GetCommandInterpolationAmount(int flow,int n) const {
        const Frame *f=getFrame(flow,n); return f?f->interpolation:0;
    }
    void GetPacketResponseLatency(int flow,int n,int *ms,int *choke) const {
        const Frame *f=getFrame(flow,n); if(ms)*ms=0; if(choke)*choke=f?f->choke:0;
    }
    void GetRemoteFramerate(float *time,float *stddev) const {
        if(time)*time=frameTime; if(stddev)*stddev=frameStd;
    }
    float GetTimeoutSeconds() const { return timeout; }
    void SetDataRate(float value) { if(value>0) rate=int(value); }
    bool RegisterMessage(INetMessage *m) {
        if(closed || !m) return false;
        int type=m->GetType();
        if ((unsigned)type>=256 || messages[type]) return false;
        messages[type]=m; m->SetNetChannel(this);
        note("register",type,0);
        return true;
    }
    void SetTimeout(float seconds,bool) { timeout=seconds; }
    void SetDemoRecorder(IDemoRecorder *r) {
#ifdef _WIN64
        recorder=r;
#endif
    }
    void Reset() {
        for(int i=0;i<3;++i) streams[i].Reset();
        choked=0;
    }
    void Clear() { Reset(); dropped=0; }
    void Shutdown(const char *reason) {
        if(closed) return;
        Clear();
        if(reason && !IsNull()) {
            streams[1].WriteUBitLong(1,messageBits);
            streams[1].WriteString(reason);
            Transmit(false);
        }
        closed=true;
        note("shutdown",last,ack);
        INetChannelHandler *h=handler;
        handler=NULL;
        if(h)h->ConnectionClosing(reason);
        if(!processing) releaseMessages();
        system->RemoveNetChannel(this,!processing);
    }
    bool ProcessPlayback(netpacket_t *p) {
        if (!p || closed || processing) return false;
        processing=true;
        received=GetTime();
        track(FLOW_INCOMING,last,p->size,0);
        handler->PacketStart(last,ack);
        bool ok=!closed && parse(p->message);
        if(ok)handler->PacketEnd();
        finishPacket();
        return ok;
    }
    void ProcessPacket(netpacket_t *p,bool hasHeader) {
        if (!p || closed || processing) return;
        if(!hasHeader) { ProcessPlayback(p); return; }
        if(!p->data || p->size<int(sizeof(Header))) return;
        Header h;
        memcpy(&h,p->data,sizeof(h));
        if(h.magic!=kLocalMagic || h.bits<0 || h.bits>kCapacity*8 ||
           int(sizeof(h))+BitByte(h.bits)!=p->size || h.seq<=last) return;
        dropped=h.seq-last-1-h.choked;
        if(dropped<0)dropped=0;
        last=h.seq; ack=h.ack; received=GetTime();
        track(FLOW_INCOMING,last,p->size,h.choked);
        note("receive",last,h.bits);
        processing=true;
        handler->PacketStart(last,ack);
        bool ok=!closed;
        if(ok && h.bits) {
            bf_read payload(p->data+sizeof(h),BitByte(h.bits),h.bits);
#ifdef _WIN64
            // Preserve the start of the message stream, excluding the local header.
            bf_read copy=payload;
#endif
            ok=parse(payload);
#ifdef _WIN64
            if(ok && recorder) recorder->RecordMessages(copy,payload.GetNumBitsRead());
#endif
        }
        if(ok && !closed) handler->PacketEnd();
#ifdef _WIN64
        // Sign-on captures demoheader.tmp even before the user starts recording.
        if(ok && !closed && recorder) recorder->RecordPacket();
#endif
        finishPacket();
    }
    bool SendNetMsg(INetMessage &m,bool forceReliable,bool voice) {
        if (closed) return false;
        if (IsNull()) return true;
        int id=voice ? 2 : ((forceReliable || m.IsReliable()) ? 0 : 1);
        note("queue",m.GetType(),id);
        return m.WriteToBuffer(streams[id]);
    }
    bool SendData(bf_write &buf,bool reliable) {
        if(closed) return false;
        if(IsNull()) return true;
        if(buf.IsOverflowed()) return false;
        int bits=buf.GetNumBitsWritten();
        bf_write &out=streams[reliable ? 0 : 1];
        return bits==0 || (bits>0 && bits<=out.GetNumBitsLeft() && out.WriteBits(buf.GetData(),bits));
    }
    bool SendFile(const char*,unsigned int,bool) { return false; }
    void DenyFile(const char*,unsigned int,bool) {}
    void RequestFile_OLD(const char*,unsigned int) {}
    void SetChoked() { ++choked; ++seq; }
    int SendDatagram(bf_write *data) { return dispatch(data,false); }
    bool Transmit(bool reliableOnly) { return dispatch(NULL,reliableOnly)>0; }
    const netadr_t &GetRemoteAddress() const { return remote; }
    INetChannelHandler *GetMsgHandler() const { return handler; }
    int GetDropNumber() const { return dropped; }
    int GetSocket() const { return socket; }
    unsigned int GetChallengeNr() const { return 0; }
    void GetSequenceData(int &out,int &in,int &acked) { out=seq; in=last; acked=ack; }
    void SetSequenceData(int out,int in,int acked) { seq=out;last=in;ack=acked; }
    void UpdateMessageStats(int group,int bits) {
        if ((unsigned)group<TOTAL) frames[FLOW_INCOMING][last&127].groupBits[group]+=bits;
    }
    bool CanPacket() const { return !closed; }
    bool IsOverflowed() const { return streams[0].IsOverflowed(); }
    bool IsTimedOut() const { return timeout>0 && GetTimeSinceLastReceived()>timeout; }
    bool HasPendingReliableData() { return streams[0].GetNumBitsWritten()!=0; }
    void SetFileTransmissionMode(bool) {}
    void SetCompressionMode(bool) {}
    unsigned int RequestFile(const char*,bool) { return 0; }
    void SetMaxBufferSize(int i,int n) {
        if((unsigned)i>=3 || n<=0 || n>kCapacity) return;
        if(storage[i].size()*4>=unsigned(n)) return;
        int old=storage[i].empty()?0:streams[i].GetNumBitsWritten();
        storage[i].resize((n+3)/4);
        streams[i].StartWriting(&storage[i][0],int(storage[i].size()*4),old);
    }
    bool IsNull() const { return remote.type==NA_NULL; }
    void SetInterpolationAmount(float amount) { interpolation=amount; }
    void SetRemoteFramerate(float time,float stddev) { frameTime=time;frameStd=stddev; }
    void SetMaxRoutablePayloadSize(int n) { if(n>0) maxPayload=n; }
    int GetMaxRoutablePayloadSize() { return maxPayload; }
    bool SetActiveChannel(INetChannel *ch) { return !ch || ch==this; }
    void AttachSplitPlayer(int,INetChannel*) {}
    void DetachSplitPlayer(int) {}
    bool IsRemoteDisconnected() const { return closed; }
    int GetNumBitsWritten(int i) { return (unsigned)i<3 ? streams[i].GetNumBitsWritten() : 0; }
    void SetUnknown70(bool) {}
};
}

INetChannel *NewLocalChannel(INetworkSystem *system,int socket,netadr_t *adr,
                             const char *name,INetChannelHandler *handler) {
    if (!system || !handler) return NULL;
    LocalChannel *ch=new LocalChannel(system,socket,adr,name,handler);
    handler->ConnectionStart(ch);
    return ch;
}

// Only bitbuf.cpp's non-debug copy helper is needed from tier1/strtools.cpp.
void _V_memcpy(void *dst,const void *src,int count) {
    if(count>0) memcpy(dst,src,count);
}
