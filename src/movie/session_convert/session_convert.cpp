// Run the retail format updater in an isolated, untyped datamodel.
// The live movie host already has typed elements and may have the same IDs.
#include <windows.h>
#include <cstdio>
#include "tier0/icommandline.h"
#include "filesystem.h"
#include "mathlib/mathlib.h"
#include "tier1/tier1.h"
#include "tier2/tier2.h"
#include "datamodel/dmelement.h"
#include "datamodel/idatamodel.h"
#include "dmserializers/idmserializers.h"

static CreateInterfaceFn fsFactory,vsFactory;
static void *factory(const char *name,int *rc){
    auto p=vsFactory(name,rc);
    return p?p:fsFactory(name,rc);
}
static int fail(int status,const char *message){
    fprintf(stderr,"%s\n",message);return status;
}
int main(int argc,char **argv){
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    const bool pcf=argc==4 && !strcmp(argv[1],"--pcf");
    if((!pcf && argc!=3) || GetFileAttributesA(argv[argc-1])!=INVALID_FILE_ATTRIBUTES)
        return fail(2,"Expected [--pcf] input and unused output paths.");
    const char *input=argv[argc-2], *output=argv[argc-1];
    CommandLine()->CreateCmdLine(argc,argv);
    MathLib_Init(1,1,1,0,false,true,true,true);
    vsFactory=(CreateInterfaceFn)GetProcAddress(LoadLibraryA("vstdlib.dll"),"CreateInterface");
    fsFactory=(CreateInterfaceFn)GetProcAddress(LoadLibraryA("filesystem_stdio.dll"),"CreateInterface");
    if(!vsFactory || !fsFactory)return fail(3,"Missing Source filesystem or vstdlib.");
    auto fs=(IFileSystem*)fsFactory(FILESYSTEM_INTERFACE_VERSION,nullptr);
    if(!fs || !fs->Connect(vsFactory) || fs->Init()!=INIT_OK)return fail(4,"Filesystem startup failed.");
    CreateInterfaceFn factories[]={vsFactory,fsFactory};
    ConnectTier1Libraries(factories,2);
    ConnectTier2Libraries(factories,2);
    if(g_pFullFileSystem!=fs || !g_pDataModel->Connect(factory) || g_pDataModel->Init()!=INIT_OK)
        return fail(5,"Datamodel startup failed.");
    g_pDataModel->OnlyCreateUntypedElements(true);
    if(!g_pDmElementFramework->Connect(factory) || g_pDmElementFramework->Init()!=INIT_OK)
        return fail(6,"Element framework startup failed.");
    if(!g_pDmSerializers->Connect(factory) || g_pDmSerializers->Init()!=INIT_OK)
        return fail(7,"DMX serializer startup failed.");
    // InstallDmElementFactories installs the typed DmElement factory as
    // the fallback. The generic factory retains the incoming type symbols,
    // which the migration functions inspect before typed creation.
    g_pDataModel->SetDefaultElementFactory(nullptr);
    const char *format=pcf?"pcf":"sfm_session";
    auto updater=g_pDataModel->FindFormatUpdater(format);
    if(!updater || updater->GetCurrentVersion()!=(pcf?2:20))
        return fail(8,pcf?"Missing PCF 2 updater.":"Missing SFM session 20 updater.");
    CDmElement *root=nullptr;
    auto file=g_pDataModel->RestoreFromFile(input,nullptr,nullptr,&root);
    if(pcf){
        if(file==DMFILEID_INVALID || !root || !root->HasAttribute("particleSystemDefinitions",AT_ELEMENT_ARRAY))
            return fail(9,"Could not decode or upgrade this particle system library.");
    }else{
        auto film=root?root->GetValueElement<CDmElement>("activeClip"):nullptr;
        if(file==DMFILEID_INVALID || !film || strcmp(film->GetTypeString(),"DmeFilmClip"))
            return fail(9,"Could not decode or upgrade this SFM session.");
    }
    if(!g_pDataModel->SaveToFile(output,nullptr,"binary",format,root))
        return fail(10,pcf?"Could not serialize the upgraded PCF.":"Could not serialize the upgraded session.");
    g_pDataModel->RemoveFileId(file);
    g_pDmSerializers->Shutdown();
    g_pDmSerializers->Disconnect();
    g_pDmElementFramework->Shutdown();
    g_pDmElementFramework->Disconnect();
    g_pDataModel->Shutdown();
    g_pDataModel->Disconnect();
    DisconnectTier2Libraries();
    DisconnectTier1Libraries();
    fs->Shutdown();fs->Disconnect();
    return 0;
}
