// Sampling CPU profiler for the export benchmark. Reads another process, needs
// no elevation and uses the PDBs the build leaves beside each DLL.
//   sampler <pid|name.exe> <seconds> <report.txt> [interval_ms] [delay_seconds]
#define NOMINMAX
#include <windows.h>
#include <dbghelp.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <mmsystem.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#pragma comment(lib,"dbghelp.lib")
#pragma comment(lib,"winmm.lib")
#pragma comment(lib,"psapi.lib")

using Stack=std::vector<DWORD64>;
struct Thread {
    HANDLE handle=nullptr;
    uint64_t busy=0;            // 100 ns units at the last tick
    unsigned samples=0,active=0;
    std::vector<Stack> stacks;
    std::wstring name;
};
static uint64_t cpu(HANDLE h){
    FILETIME a,b,k,u;
    if(!GetThreadTimes(h,&a,&b,&k,&u))return 0;
    return (uint64_t(k.dwHighDateTime)<<32|k.dwLowDateTime)+(uint64_t(u.dwHighDateTime)<<32|u.dwLowDateTime);
}
static DWORD findProcess(const char *name){
    if(DWORD id=strtoul(name,nullptr,10))return id;
    DWORD id=0;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    PROCESSENTRY32 p{sizeof p};
    for(BOOL ok=Process32First(snap,&p);ok;ok=Process32Next(snap,&p))
        if(!_stricmp(p.szExeFile,name))id=p.th32ProcessID;
    CloseHandle(snap);
    return id;
}
int main(int argc,char **argv){
    if(argc<4){puts("sampler <pid|exe> <seconds> <report> [interval_ms] [delay]");return 2;}
    const DWORD pid=findProcess(argv[1]);
    const double seconds=atof(argv[2]);
    const int interval=argc>4?atoi(argv[4]):2;
    if(argc>5)Sleep(DWORD(atof(argv[5])*1000));
    HANDLE process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,pid);
    if(!process){fprintf(stderr,"cannot open process %lu\n",pid);return 1;}
    SymSetOptions(SYMOPT_DEFERRED_LOADS|SYMOPT_UNDNAME|SYMOPT_FAIL_CRITICAL_ERRORS);
    // The images only name their PDB, so search each module's own folder.
    std::set<std::string> folders;
    std::string search;
    {
        HMODULE modules[1024];
        DWORD bytes=0;
        EnumProcessModules(process,modules,sizeof modules,&bytes);
        for(DWORD i=0;i<bytes/sizeof(HMODULE) && i<1024;++i){
            char file[MAX_PATH]={};
            if(!GetModuleFileNameExA(process,modules[i],file,MAX_PATH))continue;
            std::string folder(file);
            folder.resize(folder.find_last_of('\\'));
            std::string lower=folder;
            for(auto &c:lower)c=char(tolower(c));
            if(lower.find("\\windows\\")==std::string::npos && folders.insert(lower).second)search+=folder+";";
        }
    }
    if(!SymInitialize(process,search.c_str(),TRUE)){fprintf(stderr,"SymInitialize failed %lu\n",GetLastError());return 1;}
    timeBeginPeriod(1);
    std::map<DWORD,Thread> threads;
    auto scan=[&]{
        HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);
        THREADENTRY32 t{sizeof t};
        for(BOOL ok=Thread32First(snap,&t);ok;ok=Thread32Next(snap,&t)){
            if(t.th32OwnerProcessID!=pid || threads.count(t.th32ThreadID))continue;
            Thread item;
            item.handle=OpenThread(THREAD_GET_CONTEXT|THREAD_SUSPEND_RESUME|THREAD_QUERY_INFORMATION,FALSE,t.th32ThreadID);
            if(!item.handle)continue;
            item.busy=cpu(item.handle);
            PWSTR text=nullptr;
            if(SUCCEEDED(GetThreadDescription(item.handle,&text)) && text){item.name=text;LocalFree(text);}
            threads[t.th32ThreadID]=item;
        }
        CloseHandle(snap);
    };
    scan();
    std::map<DWORD,uint64_t> first;
    for(auto &t:threads)first[t.first]=t.second.busy;
    LARGE_INTEGER freq,begin,now;
    QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&begin);
    unsigned ticks=0;
    double elapsed=0;
    std::vector<unsigned char> stackCopy;
    for(;;){
        QueryPerformanceCounter(&now);
        elapsed=double(now.QuadPart-begin.QuadPart)/freq.QuadPart;
        if(elapsed>=seconds || WaitForSingleObject(process,0)==WAIT_OBJECT_0)break;
        if(++ticks%500==0)scan();
        for(auto &entry:threads){
            auto &t=entry.second;
            // A sleeping thread's CPU time does not move. Skip it cheaply, but
            // sample the busiest threads every tick so waits show as well.
            const uint64_t busy=cpu(t.handle);
            const bool ran=busy!=t.busy;
            t.busy=busy;
            ++t.samples;
            if(!ran && t.active*4<t.samples)continue;
            ++t.active;
            CONTEXT c{};
            c.ContextFlags=CONTEXT_CONTROL|CONTEXT_INTEGER;
            if(SuspendThread(t.handle)==DWORD(-1))continue;
            Stack stack;
            if(GetThreadContext(t.handle,&c)){
                STACKFRAME64 f{};
                f.AddrPC.Offset=c.Rip;f.AddrPC.Mode=AddrModeFlat;
                f.AddrFrame.Offset=c.Rbp;f.AddrFrame.Mode=AddrModeFlat;
                f.AddrStack.Offset=c.Rsp;f.AddrStack.Mode=AddrModeFlat;
                for(int depth=0;depth<64;++depth){
                    if(!StackWalk64(IMAGE_FILE_MACHINE_AMD64,process,t.handle,&f,&c,nullptr,
                        SymFunctionTableAccess64,SymGetModuleBase64,nullptr) || !f.AddrPC.Offset)break;
                    stack.push_back(f.AddrPC.Offset);
                }
            }
            ResumeThread(t.handle);
            if(!stack.empty())t.stacks.push_back(std::move(stack));
        }
        Sleep(interval);
    }
    // Resolve afterwards. Return addresses point past the call, so step back.
    std::unordered_map<DWORD64,std::string> names;
    auto symbol=[&](DWORD64 address)->const std::string &{
        auto found=names.find(address);
        if(found!=names.end())return found->second;
        alignas(SYMBOL_INFO) char storage[sizeof(SYMBOL_INFO)+512]{};
        auto info=reinterpret_cast<SYMBOL_INFO*>(storage);
        info->SizeOfStruct=sizeof *info;info->MaxNameLen=511;
        IMAGEHLP_MODULE64 module{sizeof module};
        std::string text;
        if(SymGetModuleInfo64(process,address,&module))text=std::string(module.ModuleName)+"!";
        DWORD64 offset=0;
        if(SymFromAddr(process,address,&offset,info))text+=info->Name;
        else{char hex[32];sprintf_s(hex,"%llx",address);text+=hex;}
        return names[address]=text;
    };
    FILE *out=nullptr;
    fopen_s(&out,argv[3],"w");
    if(!out)return 1;
    fprintf(out,"%.2f seconds, %u ticks\n",elapsed,ticks);
    std::vector<std::pair<DWORD,Thread*>> order;
    for(auto &t:threads)order.push_back({t.first,&t.second});
    std::sort(order.begin(),order.end(),[](auto &a,auto &b){return a.second->stacks.size()>b.second->stacks.size();});
    for(auto &item:order){
        const auto &t=*item.second;
        if(t.stacks.empty())continue;
        fprintf(out,"thread %lu %ls cpu %.1f%% sampled %zu/%u\n",item.first,t.name.c_str(),
            100*(double(t.busy-first[item.first])/1e7)/elapsed,t.stacks.size(),t.samples);
    }
    int shown=0;
    for(auto &item:order){
        const auto &t=*item.second;
        if(t.stacks.size()<ticks/50u || ++shown>8)break;
        std::unordered_map<std::string,unsigned> self,total,modules,edges;
        for(auto &stack:t.stacks){
            std::set<std::string> seen;
            std::string child;
            for(size_t i=0;i<stack.size();++i){
                const auto &name=symbol(stack[i]-(i?1:0));
                if(!i){++self[name];++modules[name.substr(0,name.find('!'))];}
                if(seen.insert(name).second){
                    ++total[name];
                    if(i)++edges[name+" -> "+child];
                }
                child=name;
            }
        }
        auto print=[&](const char *title,const std::unordered_map<std::string,unsigned> &rows,size_t limit){
            std::vector<std::pair<std::string,unsigned>> sorted(rows.begin(),rows.end());
            std::sort(sorted.begin(),sorted.end(),[](auto &a,auto &b){return a.second>b.second;});
            fprintf(out,"\n== thread %lu %s\n",item.first,title);
            for(size_t i=0;i<sorted.size() && i<limit;++i)
                fprintf(out,"%6.2f%%  %s\n",100.*sorted[i].second/t.stacks.size(),sorted[i].first.c_str());
        };
        print("self by module",modules,16);
        print("self",self,70);
        print("inclusive",total,170);
        print("caller -> callee",edges,220);
        // SAMPLER_FOCUS=name|name: what runs below each of these functions,
        // as a share of all samples.
        if(const char *focus=getenv("SAMPLER_FOCUS")){
            std::string list=focus;
            for(size_t at=0;at<=list.size();){
                const size_t bar=std::min(list.find('|',at),list.size());
                const std::string wanted=list.substr(at,bar-at);
                at=bar+1;
                if(wanted.empty())continue;
                std::unordered_map<std::string,unsigned> below;
                for(auto &stack:t.stacks){
                    size_t top=stack.size();
                    for(size_t i=0;i<stack.size();++i)if(symbol(stack[i]-(i?1:0)).find(wanted)!=std::string::npos){top=i;break;}
                    if(top==stack.size())continue;
                    std::set<std::string> seen;
                    for(size_t i=0;i<=top;++i)seen.insert(symbol(stack[i]-(i?1:0)));
                    for(auto &n:seen)++below[n];
                }
                print(("below "+wanted).c_str(),below,120);
            }
        }
    }
    fclose(out);
    return 0;
}
