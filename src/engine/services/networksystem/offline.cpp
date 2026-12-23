// In-process game client and server. No external sockets.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <vector>
#include "offline_abi.h"
#include "local_queue.h"

void netadr_s::SetIP(uint address) {
    for (int i=0;i<4;++i) ip[i] = (unsigned char)(address >> (24-8*i));
}
void netadr_s::SetPort(unsigned short value) { port = (value >> 8) | (value << 8); }
void netadr_s::SetType(netadrtype_t value) { type=value; }

template <typename T> struct List {
    std::vector<T*> items;
    void add(T* p) {
        if (p && std::find(items.begin(),items.end(),p)==items.end()) items.push_back(p);
    }
    void remove(T* p) {
        items.erase(std::remove(items.begin(),items.end(),p),items.end());
    }
};

class Offline : public INetworkSystem {
    struct Socket { int port, peer; };
    std::vector<Socket> sockets;
    std::deque<LocalPacket> pending;
    unsigned queuedBytes,depth;
    void collect() {
        if (depth) return;
        std::vector<INetChannel*> dead;
        dead.swap(retired);
        for (size_t i=0;i<dead.size();++i) delete dead[i];
    }
    std::vector<INetChannel*> channels,retired;
    List<INetworkConfigChanged> config;
    List<INetworkPacketFilter> filters;
    List<INetworkFileDownloadFilter> downloads;
    netadr_t local;
    double time, previous;
    float scale;
    bool dedicated, multi;
    int bits, defaultPort;
    bool valid(int id) { return id >= 0 && size_t(id) < sockets.size(); }
public:
    Offline():queuedBytes(0),depth(0),local(0x7f000001,27015),time(0),previous(0),scale(1),dedicated(false),multi(false),bits(6),defaultPort(27015) {}
    bool Connect(CreateInterfaceFn factory) { return factory && factory("VFileSystem017",0); }
    void Disconnect() { Shutdown(); }
    void *QueryInterface(const char*) { return 0; }
    InitReturnVal_t Init() { time=previous=0; scale=1; return INIT_OK; }
    void Shutdown() {
        pending.clear(); queuedBytes=0;
        retired.insert(retired.end(),channels.begin(),channels.end());
        channels.clear();
        collect();
        sockets.clear();
        config.items.clear();
        filters.items.clear();
        downloads.items.clear();
        dedicated=multi=false;
    }
    AppSystemTier_t GetTier() { return APP_SYSTEM_TIER2; }
    void SetDedicated(bool value) { dedicated=value; }
    void SetMultiplayer(bool value) {
        if (multi==value) return;
        multi=value;
        const std::vector<INetworkConfigChanged*> listeners=config.items;
        for (size_t i=0;i<listeners.size();++i) listeners[i]->OnNetworkConfigChanged(value);
    }
    void SetNetMsgTypeBits(int n) { bits=n; }
    int CreateStartupSocket(int port,int fallback,bool,bool,bool,bool,const char*) {
        Socket socket={port>0?port:(fallback>0?fallback:defaultPort),-1};
        traceLocal("socket %u: port=%d fallback=%d",unsigned(sockets.size()),port,fallback);
        sockets.push_back(socket);
        return int(sockets.size()-1);
    }
    int Unknown12(int port,int fallback) { return CreateStartupSocket(port,fallback,false,false,false,false,NULL); }
    void RemoveAllExtraSockets() { if (sockets.size()>3) sockets.resize(3); }
    void SetMainSockets(int a,int b) {
        traceLocal("pair %d,%d",a,b);
        if (valid(a) && valid(b)) { sockets[a].peer=b; sockets[b].peer=a; }
    }
    void SetDefaultServerPort(int n) { defaultPort=n; local.SetPort((unsigned short)n); }
    void ProcessFrame(double t) { RunFrame(t); }
    void SendQueuedPackets() {}
    void SleepUntilMessages(int,int ms) { if(ms>0) Sleep(ms); }
    void Unknown19() {}
    void SetForkedChild(bool) {}
#include "local_dispatch.inc"
    int GetNetMsgTypeBits() { return bits; }
    // Retail 0x10009970, clamped to [0, 1] before time scaling.
    void RunFrame(double t) {
        collect();
        double dt = t-previous;
        previous=t;
        if (dt>1) dt=1;
        if (dt<0) dt=0;
        time += scale*dt;
    }
    void SetClockScale(float value) { scale=value; }
    double GetNetTime() { return time; }
    bool IsMultiplayer() { return multi; }
    bool IsDedicated() { return dedicated; }
    bool IsDedicatedForXbox() { return false; }
    void Unknown37(int) {}
    void Unknown38(int) {}
    bool BufferToBufferCompress(char*,unsigned int*,char*,unsigned int) { return false; }
    bool BufferToBufferDecompress(char*,unsigned int*,char*,unsigned int) { return false; }
    const netadr_t &GetPublicAddress() { return local; }
    const netadr_t &GetLocalAddress() { return local; }
    float GetFakeLag() { return 0; }
    unsigned short GetUDPPort(int id) { return valid(id)?(unsigned short)sockets[id].port:0; }
    int Unknown45(int) { return 0; }
    bool IsValidFileForTransfer(const char*) { return false; }
    bool ShouldRedownloadFile(const char*) { return false; }
    netadr_t InitiateSteamConnection(int,int,uint64,const char*,...) {
        netadr_t empty;
        empty.type=NA_NULL;
        return empty;
    }
    void TerminateSteamConnection(uint64) {}
    void Unknown50(int) {}
    int GetSteamCnxType() { return 0; }
    void SetSteamTime(float) {}
    void AddNetworkConfigChangedCallback(INetworkConfigChanged* p) { config.add(p); }
    void RemoveNetworkConfigChangedCallback(INetworkConfigChanged* p) { config.remove(p); }
    void AddPacketFilter(INetworkPacketFilter* p) { filters.add(p); }
    void RemovePacketFilter(INetworkPacketFilter* p) { filters.remove(p); }
    void AddFileDownloadFilter(INetworkFileDownloadFilter* p) { downloads.add(p); }
    void RemoveFileDownloadFilter(INetworkFileDownloadFilter* p) { downloads.remove(p); }
    void Unknown59(void*) {}
    void Unknown60(void*) {}
    void Unknown61(void*) {}
    void Unknown62(void*) {}
    void Unknown12() override {}
    void Unknown26() override {}
    void Unknown27() override {}
    void Unknown32() override {}
    void Unknown37() override {}
    void Unknown38() override {}
    void Unknown45() override {}
    void Unknown50() override {}
    void Unknown52() override {}
    void Unknown59() override {}
    void Unknown60() override {}
    void Unknown61() override {}
    void Unknown62() override {}
    virtual ~Offline() {}
};
static Offline systemInstance;
DLL_EXPORT void *CreateInterface(const char *name,int *code) {
    bool match=name && !strcmp(name,"NetworkSystemVersion001");
    if(code) *code=match?0:1;
    return match?&systemInstance:0;
}

