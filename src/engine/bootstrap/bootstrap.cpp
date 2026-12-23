// Native launcher bootstrap. The launcher builds its own command line from
// GetCommandLineA so preserve the caller's arguments and pass lpCmdLine as well.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <cstdio>

// Optional local diagnostics. Capture the original context before the
// engine's minidump writer reuses the thread stack. Never consume faults.
static LONG WINAPI TraceFault(EXCEPTION_POINTERS *ep) {
    if(ep->ExceptionRecord->ExceptionCode!=EXCEPTION_ACCESS_VIOLATION)
        return EXCEPTION_CONTINUE_SEARCH;
    static LONG writing;
    if(InterlockedExchange(&writing,1))return EXCEPTION_CONTINUE_SEARCH;
    DWORD saved=GetLastError();
    HANDLE out=CreateFileW(L"sfm-fault.log",FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
        nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(out!=INVALID_HANDLE_VALUE) {
        __try {
            CONTEXT ctx=*ep->ContextRecord;
            char line[1024];DWORD wrote;
            int n=sprintf_s(line,"pid=%lu tid=%lu op=%llu addr=%llx ax=%llx cx=%llx dx=%llx bx=%llx si=%llx di=%llx r8=%llx r9=%llx\r\n",
                GetCurrentProcessId(),GetCurrentThreadId(),ep->ExceptionRecord->ExceptionInformation[0],
                ep->ExceptionRecord->ExceptionInformation[1],ctx.Rax,ctx.Rcx,ctx.Rdx,ctx.Rbx,ctx.Rsi,ctx.Rdi,ctx.R8,ctx.R9);
            WriteFile(out,line,n,&wrote,nullptr);
            for(int i=0;i<36 && ctx.Rip;++i) {
                MEMORY_BASIC_INFORMATION mem={};
                char name[MAX_PATH]={};
                if(VirtualQuery((void*)ctx.Rip,&mem,sizeof mem) && mem.Type==MEM_IMAGE)
                    GetModuleFileNameA((HMODULE)mem.AllocationBase,name,sizeof name-1);
                const char *leaf=strrchr(name,'\\');
                n=sprintf_s(line,"%s+%llx\r\n",leaf?leaf+1:name,ctx.Rip-(*name?(DWORD64)mem.AllocationBase:0));
                WriteFile(out,line,n,&wrote,nullptr);
                DWORD64 image=0,establisher=0;
                auto entry=RtlLookupFunctionEntry(ctx.Rip,&image,nullptr);
                if(!entry) {
                    ctx.Rip=*(DWORD64*)ctx.Rsp;
                    ctx.Rsp+=8;
                } else {
                    void *data=nullptr;
                    RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,ctx.Rip,entry,&ctx,&data,&establisher,nullptr);
                }
            }
        } __except(EXCEPTION_EXECUTE_HANDLER) {}
        CloseHandle(out);
    }
    SetLastError(saved);
    InterlockedExchange(&writing,0);
    return EXCEPTION_CONTINUE_SEARCH;
}

static int Failed(const char *stage, DWORD code) {
    char line[256];
    sprintf_s(line, "sfm.exe: %s failed with Win32 error %lu\n", stage, code);
    OutputDebugStringA(line);
    if (FILE *f = fopen("sfm-launcher.log", "at")) {
        fputs(line, f);
        fclose(f);
    }
    return code ? static_cast<int>(code) : 1;
}

// This executable uses /MT so it can explain a missing /MD runtime even
// when Windows cannot load the Qt launcher, Python or the editor itself.
static bool ImportsWidgets(const wchar_t *file) {
    // The same game directory can be staged for non-Qt tools. Check the
    // selected IFM image without running DllMain or resolving its imports.
    HMODULE image=LoadLibraryExW(file,nullptr,LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if(!image)return false;
    bool found=false;
    __try {
        const BYTE *base=reinterpret_cast<const BYTE *>(reinterpret_cast<ULONG_PTR>(image)&~ULONG_PTR(3));
        const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
        const auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64 *>(base+dos->e_lfanew);
        const auto &table=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        const auto entries=reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR *>(base+table.VirtualAddress);
        for(DWORD i=0;i<table.Size/sizeof(*entries) && entries[i].Name;++i){
            if(!_stricmp(reinterpret_cast<const char *>(base+entries[i].Name),"sfm_widgets.dll")){
                found=true;
                break;
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        found=false; // Let the engine diagnose an unreadable tool image.
    }
    FreeLibrary(image);
    return found;
}

static int CheckRuntime(bool sdk) {
    struct Runtime {const wchar_t *file;bool python;};
    const Runtime required[]={
        {L"vcruntime140.dll",false},{L"vcruntime140_1.dll",false},
        {L"msvcp140.dll",false},{L"msvcp140_1.dll",false},{L"msvcp140_2.dll",false}
    };
    std::wstring issues;
    bool legacy=false,modern=false;
    for(const auto &item:required){
        if(sdk && item.python)continue;
        HMODULE module=LoadLibraryW(item.file);
        if(module){FreeLibrary(module);continue;}
        DWORD code=GetLastError();
        if(item.python)legacy=true;
        else modern=true;
        issues+=L"\r\n  ";
        issues+=item.file;
        issues+=L" (Windows error "+std::to_wstring(code)+L")";
        if(code==ERROR_BAD_EXE_FORMAT)issues+=L" - invalid or wrong architecture";
        if(code==ERROR_MOD_NOT_FOUND)issues+=L" - file or dependency missing";
    }
    if(issues.empty())return 0;
    std::wstring message=L"Windows could not load these Microsoft Visual C++ runtime files for ";
    message+=sdk?L"the SDK launcher":L"the SFM editor";
    message+=L".\r\n"+issues+L"\r\n\r\nInstall or repair the following x64 packages from Microsoft.\r\n";
    if(legacy)message+=L"\r\n  Visual C++ 2010 SP1 Redistributable (x64) for Python";
    if(modern)message+=L"\r\n  Latest Visual C++ v14 Redistributable (x64) for Qt";
    message+=L"\r\n\r\nFor a portable build, restore the matching x64 runtime files in the bin folder. Then restart SFM.";
    OutputDebugStringW(message.c_str());
    if(FILE *log=fopen("sfm-launcher.log","ab")){
        fprintf(log,"\r\n%ls\r\n",message.c_str());
        fclose(log);
    }
    if(!GetEnvironmentVariableW(L"SFM_QT_MOVIE",nullptr,0))
        MessageBoxW(nullptr,message.c_str(),L"Source Filmmaker - Microsoft runtime unavailable",MB_OK|MB_ICONERROR);
    return ERROR_DLL_NOT_FOUND;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR args, int show) {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX | SEM_NOGPFAULTERRORBOX);
    if(GetEnvironmentVariableA("SFM_TRACE_FAULTS",nullptr,0)) AddVectoredExceptionHandler(1,TraceFault);
    wchar_t path[32768];
    DWORD length = GetModuleFileNameW(nullptr, path, _countof(path));
    if (!length || length >= _countof(path)) return Failed("GetModuleFileName", GetLastError());
    std::wstring root(path, length);
    root.resize(root.find_last_of(L"\\/"));
    if (!SetCurrentDirectoryW(root.c_str())) return Failed("SetCurrentDirectory", GetLastError());
    std::wstring bin = root + L"\\bin";
    if (!SetDllDirectoryW(bin.c_str())) return Failed("SetDllDirectory", GetLastError());
    if(!strcmp(args,"-sfm_check_sdk_runtime"))return CheckRuntime(true);
    if(!strstr(args,"-sfm_vgui") && ImportsWidgets((bin+L"\\tools\\ifm.dll").c_str())){
        int error=CheckRuntime(false);
        if(error)return error;
    }
    HMODULE launcher = LoadLibraryW((bin + L"\\launcher.dll").c_str());
    if (!launcher) return Failed("load bin/launcher.dll", GetLastError());
    using Entry = int(__cdecl *)(HINSTANCE, HINSTANCE, LPSTR, int);
    auto mainEntry = reinterpret_cast<Entry>(GetProcAddress(launcher, "LauncherMain"));
    if (!mainEntry) return Failed("LauncherMain export", GetLastError());
    // The display driver's worker threads can still return into D3D9
    // after the last renderer module is unloaded. Retain the system DLL
    // until process termination, after Windows stops the remaining threads.
    if(!LoadLibraryExW(L"d3d9.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32))
        return Failed("load system d3d9.dll",GetLastError());
    return mainEntry(instance, nullptr, args, show);
}
