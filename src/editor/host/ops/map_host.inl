// Keep the game filesystem and engine interfaces on the host side.
#include "bspfile.h"
#include "tier1/lzmadecoder.h"
#include "tier1/keyvalues.h"
#include "interfaces/interfaces.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
static IEngineTool *qtMapEngine=nullptr;
const char *QtRequestedMap();
bool QtCacheSourceMap(const char *level);
void QtRestoreMap(const char *map);

static bool MovieMapName(const char *name){
    // ChangeToMap expands its argument inside a quoted map command.
    if(!name || !*name || *name=='/' || strlen(name)+10>MAX_PATH ||
       strstr(name,"..") || strpbrk(name,"\";:\\*?|<>"))return false;
    for(const char *p=name;*p;++p)if((unsigned char)*p<32)return false;
    return true;
}
bool QtValidMap(const char *name){
    return qtMapEngine && MovieMapName(name) && qtMapEngine->IsMapValid(name);
}
MapHeaderInfo QtReadMapHeader(const char *name){
    MapHeaderInfo result;
    if(!MovieMapName(name) || !g_pFullFileSystem)return result;
    auto fs=g_pFullFileSystem;
    const std::string path=std::string("maps/")+name+".bsp";
    auto file=fs->Open(path.c_str(),"rb","GAME");
    if(!file){result.status=MapHeaderInfo::Missing;return result;}
    auto done=[&](MapHeaderInfo::Status status){
        fs->Close(file);result.status=status;return result;
    };
    BSPHeader_t header={};
    const auto size=fs->Size(file);
    const bool complete=fs->Read(&header,sizeof header,file)==sizeof header;
    if(!complete || header.ident!=IDBSPHEADER)return done(MapHeaderInfo::BadHeader);
    result.version=header.m_nVersion;
    result.minimum=MINBSPVERSION;result.maximum=BSPVERSION;
    if(result.version<result.minimum || result.version>result.maximum)return done(MapHeaderInfo::UnsupportedVersion);
    for(int i=0;i<HEADER_LUMPS;++i){
        const auto &lump=header.lumps[i];
        result.lump=i;
        if(lump.filelen<0 || (lump.filelen>0 &&
           (lump.fileofs<int(sizeof header) || uint64_t(lump.fileofs)+lump.filelen>size)))
            return done(MapHeaderInfo::BadDirectory);
        int decoded=0;
        memcpy(&decoded,lump.fourCC,sizeof decoded);
        if(!lump.filelen || !decoded)continue;
        ++result.compressed;
        if(decoded<0 || lump.filelen<int(sizeof(lzma_header_t)))return done(MapHeaderInfo::BadCompression);
        lzma_header_t packed={};
        fs->Seek(file,lump.fileofs,FILESYSTEM_SEEK_HEAD);
        if(fs->Read(&packed,sizeof packed,file)!=sizeof packed || packed.id!=LZMA_ID ||
           packed.actualSize!=unsigned(decoded) || packed.lzmaSize<5 || packed.properties[0]>=225 ||
           packed.lzmaSize>lump.filelen-sizeof packed)return done(MapHeaderInfo::BadCompression);
    }
    result.hdr=header.lumps[LUMP_LIGHTING_HDR].filelen>0;
    result.ldr=header.lumps[LUMP_LIGHTING].filelen>0;
    return done(MapHeaderInfo::Ready);
}
void QtMountedMaps(void *ctx,void (*add)(void*,const char*)){
    if(!g_pFullFileSystem || !add)return;
    std::set<std::string> folders{""};
    while(!folders.empty()){
        std::string prefix=*folders.begin();folders.erase(folders.begin());
        std::string pattern="maps/"+prefix+"*";
        FileFindHandle_t h=FILESYSTEM_INVALID_FIND_HANDLE;
        for(auto file=g_pFullFileSystem->FindFirstEx(pattern.c_str(),"GAME",&h);file;file=g_pFullFileSystem->FindNext(h)){
            if(!*file || *file=='.' || strchr(file,'/'))continue;
            std::string name=prefix+file;
            if(g_pFullFileSystem->FindIsDirectory(h)){
                if(MovieMapName(name.c_str()) && std::count(prefix.begin(),prefix.end(),'/')<8)
                    folders.insert(name+"/");
            }else if(name.length()>4 && !stricmp(name.c_str()+name.length()-4,".bsp")){
                name.resize(name.length()-4);
                if(MovieMapName(name.c_str()))add(ctx,name.c_str());
            }
        }
        if(h!=FILESYSTEM_INVALID_FIND_HANDLE)g_pFullFileSystem->FindClose(h);
    }
}

// Read only lump zero. New Session needs the view before changing levels.
// The live world and the animation channels must remain untouched.
static bool MovieMapEntities(const char *map,std::vector<byte> &text){
    if(!MovieMapName(map) || !g_pFullFileSystem)return false;
    const std::string path=std::string("maps/")+map+".bsp";
    auto fs=g_pFullFileSystem;
    auto file=fs->Open(path.c_str(),"rb","GAME");
    if(!file)return false;
    struct {unsigned magic,version,offset,stored,entityVersion,decoded;} h={};
    const unsigned limit=16*1024*1024;
    if(fs->Read(&h,sizeof h,file)!=sizeof h || h.magic!=0x50534256 || h.offset>0x7fffffff ||
       !h.stored || h.stored>limit || h.decoded>limit || h.offset+h.stored>fs->Size(file)){
        fs->Close(file);return false;
    }
    fs->Seek(file,h.offset,FILESYSTEM_SEEK_HEAD);
    text.resize(h.stored+1);
    int got=fs->Read(text.data(),h.stored,file);
    fs->Close(file);
    if(got!=(int)h.stored)return false;
    if(!h.decoded)return true;
    if(h.stored<sizeof(lzma_header_t))return false;
    const auto &hdr=*reinterpret_cast<const lzma_header_t*>(text.data());
    if(hdr.id!=LZMA_ID || hdr.actualSize!=h.decoded || hdr.lzmaSize<5 ||
       hdr.lzmaSize>h.stored-sizeof(hdr) || hdr.properties[0]>=225)return false;
    std::vector<byte> raw(h.decoded+1);
    CLZMA lzma;
    if(lzma.Uncompress(text.data(),raw.data())!=h.decoded)return false;
    text.swap(raw);
    return true;
}
bool QtMapView(const char *map,CameraPose &view){
    std::vector<byte> text;
    if(!MovieMapEntities(map,text))return false;
    const char *cursor=(const char*)text.data();
    int best=0;
    // VBSP writes one quoted key/value per line. Prefer the map author's
    // welcome view, then another observer, then an enabled player start.
    while((cursor=strchr(cursor,'{'))!=nullptr){
        const char *end=strchr(++cursor,'}');
        if(!end)break;
        std::string entity(cursor,end);cursor=end+1;
        if(entity.find("info_observer_point")==std::string::npos &&
           entity.find("info_coop_spawn")==std::string::npos && entity.find("info_player_")==std::string::npos)continue;
        auto field=[&](const char *key){
            size_t i=entity.find(std::string("\"")+key+"\"");
            if(i==std::string::npos)return std::string();
            i=entity.find_first_not_of(" \t",i+strlen(key)+2);
            if(i==std::string::npos || entity[i]!='"')return std::string();
            size_t stop=entity.find('"',i+1);
            return entity.substr(i+1,stop-i-1);
        };
        std::string type=field("classname");
        bool observer=type=="info_observer_point";
        if(!observer && type!="info_player_teamspawn" && type!="info_player_start" &&
           type!="info_player_terrorist" && type!="info_player_counterterrorist" &&
           type!="info_coop_spawn")continue;
        int rank=observer?(field("defaultwelcome")=="1"?4:3):(field("StartDisabled")=="1"?1:2);
        if(rank<=best)continue;
        CameraPose point={0,0,0,0,0,0,75,256};
        if(sscanf_s(field("origin").c_str(),"%f %f %f",&point.x,&point.y,&point.z)!=3)continue;
        sscanf_s(field("angles").c_str(),"%f %f %f",&point.pitch,&point.yaw,&point.roll);
        if(!(fabs(point.x)<65536 && fabs(point.y)<65536 && fabs(point.z)<65536 &&
             fabs(point.pitch)<=3600 && fabs(point.yaw)<=3600 && fabs(point.roll)<=3600))continue;
        if(!observer)point.z+=56;
        float fov=0;
        if(observer && sscanf_s(field("fov").c_str(),"%f",&fov)==1 && fov>=10 && fov<=150)point.fov=fov;
        best=rank;view=point;
        if(best==4)break;
    }
    return best>0;
}

// CMovieDoc::GetMapLoadState (moviedoc.cpp:6987): 0 loaded, 1 no map, 2 loading,
// 3 a different level, -1 before the engine is bound. Retail compares V_FileBase
// results, which cut workshop names such as cp_x.ugc123 at the first dot. Compare
// the names without maps/ and .bsp, then the last path component.
int QtMapLoadState(const char *desired){
    if(!qtMapEngine)return -1;
    const bool inGame=qtMapEngine->IsInGame();
    if(!inGame && qtMapEngine->IsConnected())return 2;
    const char *actual=qtMapEngine->GetCurrentMap();
    if(!inGame || !actual || !*actual)return 1;
    if(desired && *desired){
        auto level=[](const char *name){
            std::string n(name);
            std::replace(n.begin(),n.end(),'\\','/');
            if(n.size()>5 && !_strnicmp(n.c_str(),"maps/",5))n.erase(0,5);
            if(n.size()>4 && !_stricmp(n.c_str()+n.size()-4,".bsp"))n.resize(n.size()-4);
            return n;
        };
        const std::string a=level(actual),d=level(desired);
        if(_stricmp(a.c_str(),d.c_str())){
            const size_t ai=a.find_last_of('/'),di=d.find_last_of('/');
            if(_stricmp(a.c_str()+(ai==std::string::npos?0:ai+1),d.c_str()+(di==std::string::npos?0:di+1)))return 3;
        }
    }
    return 0;
}

// CIFMTool::Init (init.cpp:245, DX support level), SetupSceneImageProcessing
// (0x2bdfa0, engine window size) and ClientLevelInitPostEntity (r3_hdrcheck.cpp, HDR type).
bool QtRenderHardware(int &dxLevel,int &hdrType,int &width,int &height){
    dxLevel=hdrType=-1;width=height=0;
    if(!qtMapEngine || !g_pMaterialSystemHardwareConfig)return false;
    dxLevel=g_pMaterialSystemHardwareConfig->GetDXSupportLevel();
    hdrType=int(g_pMaterialSystemHardwareConfig->GetHDRType());
    qtMapEngine->GetScreenSize(width,height);
    return true;
}

// CIFMTool::OnToolActivate (ontoolactivate.cpp:84-130): folders with assets beside
// usermod that its gameinfo.txt search paths leave out. Returns -1 for another mod.
// skipped receives the path of usermod/skipped_mods.dat; the editor reads and writes it.
int QtMissingMods(char *skipped,int capacity,void *ctx,void (*add)(void*,const char*)){
    if(skipped && capacity>0)*skipped=0;
    if(!g_pFullFileSystem || !add)return -1;
    char modPath[MAX_PATH]={};
    if(g_pFullFileSystem->GetSearchPath("MOD",false,modPath,sizeof modPath)<=0)return -1;
    if(char *next=strchr(modPath,';'))*next=0;
    std::string root(modPath);
    while(!root.empty() && (root.back()=='\\' || root.back()=='/'))root.pop_back();
    const size_t cut=root.find_last_of("\\/");
    if(cut==std::string::npos)return -1;
    const std::string modName=root.substr(cut+1);
    root.resize(cut);
    if(_stricmp(modName.c_str(),"usermod"))return -1;
    std::vector<std::string> paths;
    auto info=new KeyValues("GameInfo");
    const std::string gameInfo=root+"\\"+modName+"\\gameinfo.txt";
    bool parsed=false;
    if(info->LoadFromFile(g_pFullFileSystem,gameInfo.c_str())){
        auto fileSystem=info->FindKey("FileSystem");
        auto searchPaths=fileSystem?fileSystem->FindKey("SearchPaths"):nullptr;
        if(searchPaths){
            parsed=true;
            for(auto p=searchPaths->GetFirstValue();p;p=p->GetNextValue()){
                // x64 gameinfo files may prefix |gameinfo_path| or |all_source_engine_paths|.
                std::string value=p->GetString();
                if(!value.empty() && value[0]=='|'){
                    const size_t bar=value.find('|',1);
                    value=bar==std::string::npos?std::string():value.substr(bar+1);
                }
                while(!value.empty() && (value.back()=='\\' || value.back()=='/'))value.pop_back();
                paths.push_back(value);
            }
        }
    }
    info->deleteThis();
    if(!parsed)return -1;
    int count=0;
    FileFindHandle_t find=FILESYSTEM_INVALID_FIND_HANDLE;
    const std::string pattern=root+"\\*.*";
    for(auto name=g_pFullFileSystem->FindFirstEx(pattern.c_str(),nullptr,&find);name;name=g_pFullFileSystem->FindNext(find)){
        if(!g_pFullFileSystem->FindIsDirectory(find) || !_stricmp(name,".") || !_stricmp(name,"..") ||
           !_stricmp(name,modName.c_str()) || !_stricmp(name,"bin") || !_stricmp(name,"platform") || !_stricmp(name,"sdktools"))continue;
        if(std::any_of(paths.begin(),paths.end(),[name](const std::string &path){return !_stricmp(path.c_str(),name);}))continue;
        bool assets=false;
        for(const char *folder:{"maps","materials","models","particles","sound"})
            if(!assets && g_pFullFileSystem->IsDirectory((root+"\\"+name+"\\"+folder).c_str(),nullptr))assets=true;
        if(!assets)continue;
        Warning("Directory %s not found in search paths for usermod/gameinfo.txt\n",name);
        add(ctx,name);++count;
    }
    if(find!=FILESYSTEM_INVALID_FIND_HANDLE)g_pFullFileSystem->FindClose(find);
    if(skipped && capacity>0)V_snprintf(skipped,capacity,"%s\\%s\\skipped_mods.dat",root.c_str(),modName.c_str());
    return count;
}
#include "map_entities_host.inl"
