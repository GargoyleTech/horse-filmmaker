#include "cdll_int.h"
#include "demofile/demoformat.h"

static IVEngineClient *qtDemoClient=nullptr;

// StartPlayback disconnects the current level even when opening the file
// fails. Check the header while we can still return to the active movie.
const char *QtCheckDemo(const char *path,GameRecordSettings &out){
    if(!qtDemoClient || !g_pFullFileSystem)return "Demo playback is unavailable.";
    if(qtDemoClient->IsPlayingDemo() || qtDemoClient->IsRecordingDemo())
        return "Stop the active demo before starting another one.";
    if(!path || strlen(path)<5 || strlen(path)>=sizeof out.demo ||
       _stricmp(path+strlen(path)-4,".dem") || strpbrk(path,"\";*?|<>") || strstr(path,".."))
        return "Choose a valid .dem filename.";
    for(auto p=path;*p;++p)if((unsigned char)*p<32)return "Invalid demo path.";
    auto file=g_pFullFileSystem->Open(path,"rb");
    if(!file)return "Could not open the demo file.";
    demoheader_t header{};
    auto size=g_pFullFileSystem->Size(file);
    int bytes=g_pFullFileSystem->Read(&header,sizeof header,file);
    g_pFullFileSystem->Close(file);
    if(bytes!=sizeof header || size<=sizeof header || memcmp(header.demofilestamp,DEMO_HEADER_ID,8) ||
       !memchr(header.mapname,0,sizeof header.mapname) || !memchr(header.clientname,0,sizeof header.clientname) ||
       !memchr(header.servername,0,sizeof header.servername) || !memchr(header.gamedirectory,0,sizeof header.gamedirectory))
        return "Invalid Source demo header.";
    const int network=int(qtDemoClient->GetEngineBuildNumber());
    if(header.demoprotocol<2 || header.demoprotocol>DEMO_PROTOCOL || header.networkprotocol!=network){
        static char message[200];
        sprintf_s(message,"Unsupported demo/network protocol %d/%d. This build expects 2-%d/%d.",
            header.demoprotocol,header.networkprotocol,DEMO_PROTOCOL,network);
        return message;
    }
    if(header.signonlength<=0 || (unsigned)header.signonlength>=size-sizeof header || header.playback_ticks<=0)
        return "The demo is empty or unfinished.";
    if(!QtValidMap(header.mapname)){
        static char message[256];
        _snprintf_s(message,_TRUNCATE,"Demo map '%s' must be installed before recording it.",header.mapname);
        return message;
    }
    strcpy_s(out.demo,path);
    strcpy_s(out.demoMap,header.mapname);
    return nullptr;
}
