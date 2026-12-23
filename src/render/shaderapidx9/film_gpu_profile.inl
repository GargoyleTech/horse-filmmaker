// Render-thread only. No blocking reads or flushes. Each sample has a
// frequency and disjoint query so invalid intervals can be discarded.
namespace SfmGpuProfile {
struct Slot {
    IDirect3DQuery9 *q[6]; // disjoint, frequency, start, AO, color, resolve
    bool create(IDirect3DDevice9 *device){
        for(int i=0;i<6;++i){
            auto kind=i==0?D3DQUERYTYPE_TIMESTAMPDISJOINT:i==1?D3DQUERYTYPE_TIMESTAMPFREQ:D3DQUERYTYPE_TIMESTAMP;
            if(!q[i] && FAILED(device->CreateQuery(kind,&q[i])))return false;
        }
        return true;
    }
    bool end(int i){return SUCCEEDED(q[i]->Issue(D3DISSUE_END));}
    int read(double *seconds){
        BOOL disjoint=FALSE;
        UINT64 ticks[5]={};
        for(int i=0;i<6;++i){
            HRESULT hr=i?q[i]->GetData(&ticks[i-1],sizeof(UINT64),0):
                         q[0]->GetData(&disjoint,sizeof(disjoint),0);
            if(hr==S_FALSE)return 0;
            if(hr!=S_OK)return -1;
        }
        if(disjoint || !ticks[0])return -1;
        for(int i=0;i<3;++i){
            if(ticks[i+2]<ticks[i+1])return -1;
            seconds[i]=double(ticks[i+2]-ticks[i+1])/double(ticks[0]);
        }
        return 1;
    }
};
static const unsigned Capacity=16;
static Slot slots[Capacity]={};
static unsigned head=0,count=0;
static bool recording=false;
}
// 0 begin, 1..3 boundary, 4 poll oldest, 5 release. Return 0 for busy,
// -1 for invalid results/unavailable hardware and 1 for success.
extern "C" __declspec(dllexport) int SFMFilmGpuTimer(unsigned action,double *seconds){
    using namespace SfmGpuProfile;
    auto &slot=slots[(head+count)%Capacity];
    if(action==5){
        if(recording)slot.end(0);
        for(auto &s:slots)for(auto &q:s.q)if(q){q->Release();q=nullptr;}
        recording=false;head=count=0;
        return 1;
    }
    if(action==4){
        if(!count)return 0;
        int rc=slots[head].read(seconds);
        if(rc){head=(head+1)%Capacity;--count;}
        return rc;
    }
    if(!action){
        if(recording || count==Capacity)return 0;
        auto device=Dx9Device();
        if(!device || !slot.create(device) || FAILED(slot.q[0]->Issue(D3DISSUE_BEGIN)))return -1;
        if(!slot.end(1) || !slot.end(2)){slot.end(0);return -1;}
        recording=true;
        return 1;
    }
    if(!recording || action>3)return -1;
    bool ok=slot.end(2+action);
    if(action==3 || !ok){
        recording=false;
        if(!slot.end(0) || !ok)return -1;
        ++count;
    }
    return 1;
}
