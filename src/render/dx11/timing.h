#pragma once
#include "common.h"
#include <map>
#include <string>

namespace dx11 {
// Optional GPU timing by pass (environment variable SFM_DX11_TIMING). A mark
// ends the span before it. One block of marks in eight is measured, because
// waiting for the results stalls the GPU.
class Timing {
    static constexpr UINT Block = 4096, Every = 8;
    struct Total { double seconds = 0; UINT64 spans = 0; };
    ID3D11Device *gpu;
    ID3D11DeviceContext *ctx;
    ComPtr<ID3D11Query> disjoint;
    std::vector<ComPtr<ID3D11Query>> marks;
    std::vector<int> keys;
    std::map<std::string,int> ids;
    std::vector<std::pair<std::string,Total>> totals;
    double measured = 0;
    UINT block = 0;
    bool open = false;
    int last = -1;
public:
    const bool shaders;
    Timing(ID3D11Device *device, ID3D11DeviceContext *context, bool perShader)
        : gpu(device), ctx(context), shaders(perShader) {}
    int id(const std::string &name) {
        auto it=ids.emplace(name,int(totals.size()));
        if (it.second) totals.push_back({name,{}});
        return it.first->second;
    }
    void mark(int key) {
        if (key==last) return;
        last=key;
        if (block%Every!=Every-1) {
            keys.push_back(key);
            if (keys.size()>=Block) { keys.clear(); ++block; }
            return;
        }
        if (!open) {
            if (!disjoint) {
                D3D11_QUERY_DESC d{D3D11_QUERY_TIMESTAMP_DISJOINT,0};
                gpu->CreateQuery(&d,&disjoint);
                d.Query=D3D11_QUERY_TIMESTAMP;
                marks.resize(Block);
                for (auto &m:marks) gpu->CreateQuery(&d,&m);
            }
            ctx->Begin(disjoint.Get());
            open=true;
        }
        ctx->End(marks[keys.size()].Get());
        keys.push_back(key);
        if (keys.size()<Block) return;
        ctx->End(disjoint.Get());
        ctx->Flush();
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT info{};
        while (ctx->GetData(disjoint.Get(),&info,sizeof(info),0)==S_FALSE) SwitchToThread();
        std::vector<UINT64> times(Block);
        for (UINT i=0;i<Block;++i)
            while (ctx->GetData(marks[i].Get(),&times[i],sizeof(UINT64),0)==S_FALSE) SwitchToThread();
        if (!info.Disjoint) {
            for (UINT i=0;i+1<Block;++i) {
                auto &t=totals[keys[i]].second;
                const double span=double(times[i+1]-times[i])/info.Frequency;
                t.seconds+=span;
                ++t.spans;
                measured+=span;
            }
        }
        keys.clear();
        open=false;
        ++block;
    }
    ~Timing() {
        auto rows=totals;
        std::sort(rows.begin(),rows.end(),[](auto &a, auto &b) { return a.second.seconds>b.second.seconds; });
        log("GPU timing: %.2f s measured",measured);
        for (auto &r:rows) if (r.second.spans)
            log("%6.2f%% %8.1f us x %-7llu %s",100*r.second.seconds/measured,
                1e6*r.second.seconds/r.second.spans,r.second.spans,r.first.c_str());
    }
};
} // namespace dx11
