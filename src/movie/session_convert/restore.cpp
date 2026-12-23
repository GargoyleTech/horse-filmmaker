#include <stdio.h>
#include <windows.h>
#include "tier0/icommandline.h"
#include "filesystem.h"
#include "tier2/tier2.h"
#include "tier1/tier1.h"
#include "datamodel/dmelement.h"
#include "datamodel/idatamodel.h"
#include "datamodel/dmattributevar.h"


class Session20 final : public IDmFormatUpdater {
public:
    const char* GetName() const override { return "sfm_session"; }
    const char* GetDescription() const override { return "SFM session"; }
    const char* GetExtension() const override { return "dmx"; }
    int GetCurrentVersion() const override { return 20; }
    const char* GetDefaultEncoding() const override { return "binary"; }
    bool Update(CDmElement **root,int version) override { return root && *root && version==20; }
};
static Session20 session;
static CreateInterfaceFn fsFactory,vsFactory;
static void* factory(const char* name,int* rc) {
    void *p=vsFactory(name,rc);
    return p?p:fsFactory(name,rc);
}
static LONG WINAPI trace(EXCEPTION_POINTERS *ex) {
    auto ctx=*ex->ContextRecord;
    printf("exception %08lx at %p fault %p\n",ex->ExceptionRecord->ExceptionCode,ex->ExceptionRecord->ExceptionAddress,(void*)ex->ExceptionRecord->ExceptionInformation[1]);
    for(int i=0;i<24 && ctx.Rip;i++) {
        DWORD64 base=0;
        auto fn=RtlLookupFunctionEntry(ctx.Rip,&base,nullptr);
        char name[MAX_PATH]={};
        GetModuleFileNameA((HMODULE)base,name,sizeof(name));
        printf("%s + %llx\n",name,ctx.Rip-base);
        if(!fn) break;
        PVOID data;
        DWORD64 frame;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER,base,ctx.Rip,fn,&ctx,&data,&frame,nullptr);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}
int main(int argc,char**argv) {
    if(argc!=2) return 2;
    setvbuf(stdout,NULL,_IONBF,0);
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(trace);
    puts("commandline");
    CommandLine()->CreateCmdLine(argc,argv);


    puts("load");
    vsFactory=(CreateInterfaceFn)GetProcAddress(LoadLibraryA("vstdlib.dll"),"CreateInterface");
    fsFactory=(CreateInterfaceFn)GetProcAddress(LoadLibraryA("filesystem_stdio.dll"),"CreateInterface");
    if(!vsFactory || !fsFactory) {printf("missing factories (%lu)\n",GetLastError()); return 3;}
    auto* fs=(IFileSystem*)fsFactory(FILESYSTEM_INTERFACE_VERSION,nullptr);
    puts("filesystem");
    if(!fs || !fs->Connect(vsFactory) || fs->Init()!=INIT_OK) return 4;
    CreateInterfaceFn factories[]={vsFactory,fsFactory};
    ConnectTier1Libraries(factories,2);
    ConnectTier2Libraries(factories,2);
    printf("datamodel fs=%p expected=%p\n",g_pFullFileSystem,fs);
    if(g_pFullFileSystem!=fs) return 9;
    if(!g_pDataModel->Connect(factory) || g_pDataModel->Init()!=INIT_OK) return 5;
    if(!g_pDmElementFramework->Connect(factory) || g_pDmElementFramework->Init()!=INIT_OK) return 6;
    g_pDataModel->AddFormatUpdater(&session);
    g_pDataModel->OnlyCreateUntypedElements(true);
    CDmElement* root=nullptr;
    puts("restore");
    auto file=g_pDataModel->RestoreFromFile(argv[1],nullptr,nullptr,&root);
    if(file==DMFILEID_INVALID || !root) return 7;
    auto* film=root->GetValueElement<CDmElement>("activeClip");
    if(!film) return 8;
    printf("root=%s film=%s map=%s allocated=%d\n",root->GetName(),film->GetName(),film->GetValueString("mapname"),g_pDataModel->GetAllocatedElementCount());
    auto* group=film->GetValueElement<CDmElement>("subClipTrackGroup");
    if(!group) return 10;
    CDmrElementArrayConst<CDmElement> tracks(group,"tracks");
    if(tracks.Count()==0 || !tracks[0]) return 11;
    CDmrElementArrayConst<CDmElement> shots(tracks[0],"children");
    int cameraCount=0;
    for(int i=0;i<shots.Count();i++) {
        auto* shot=shots[i];
        if(!shot) return 12;
        auto* camera=shot->GetValueElement<CDmElement>("camera");
        if(!camera) continue;
        ++cameraCount;
        printf("shot=%s camera=%s fov=%f\n",shot->GetName(),camera->GetName(),camera->GetValue<float>("fieldOfView"));
    }
    int references=0;
    for(auto it=g_pDataModel->FirstAttributeReferencingElement(film->GetHandle());
        it!=DMATTRIBUTE_REFERENCE_ITERATOR_INVALID;it=g_pDataModel->NextAttributeReferencingElement(it)) {
        if(!g_pDataModel->GetAttribute(it)) return 13;
        ++references;
    }
    printf("shots=%d cameras=%d film references=%d\n",shots.Count(),cameraCount,references);
    if(!strcmp(film->GetName(),"mtt_heavy") && (shots.Count()!=13 || cameraCount!=5 || references<2 || g_pDataModel->GetAllocatedElementCount()!=65397)) return 14;
    g_pDataModel->RemoveFileId(file);
    puts("unloaded");
    g_pDmElementFramework->Shutdown();
    g_pDataModel->Shutdown();
    g_pDmElementFramework->Disconnect();
    g_pDataModel->Disconnect();
    DisconnectTier2Libraries();
    DisconnectTier1Libraries();
    fs->Shutdown();
    fs->Disconnect();
    return 0;
}






