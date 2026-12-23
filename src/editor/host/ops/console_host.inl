#include "icvar.h"
#include "filesystem.h"
#include "engine/ivmodelinfo.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "tier0/icommandline.h"
#include "tier1/interface.h"
#include "datamodel/dmattributevar.h"
#include "tier1/uniqueid.h"
#include <mutex>
#include <deque>
#include <string>
#include <set>
#include <vector>
#include <cctype>
#include <cstdlib>

static constexpr char startupSignature[]=
    u8"\u0F3A \u2550 \u2500 \u2500 \u2500 \u2500 \u2500 \u2500 \u2500 \u22B0  "
    u8"\U000131A9 \u2671 \U000131AA  gargoyles rule \U000131A9 \u2671 \U000131AA  "
    u8"\u22B1 \u2500 \u2500 \u2500 \u2500 \u2500 \u2500 \u2500 \u2550 \u0F3B    https://freeminecraft.zip/\n";
static_assert(startupSignature[0]!=0,"The startup signature must not start with a null byte.");
void QtBindConsoleFlush(void (*flush)());
void ResetMovieDebugVars(); // models.cpp: the debug draw ConVar cache

// Engine output can arrive from worker threads. No QObject or borrowed
// character pointer crosses the queue, including during a session switch.
class MovieConsole final:public IConsoleDisplayFunc {
    struct Line {std::string text;int r,g,b;};
    mutable std::mutex lock;
    std::deque<Line> pending;
    std::string recent;
    size_t bytes=0;
    ICvar *vars=nullptr;
    IEngineTool *engine=nullptr;
    bool signaturePrinted=false;
    void push(const char *message,int r,int g,int b){
        if(!message || !message[0])return;
        std::lock_guard<std::mutex> guard(lock);
        pending.push_back({message,r,g,b});
        const auto &text=pending.back().text;
        recent+=text;bytes+=text.size();
        if(recent.size()>1024*1024)recent.erase(0,recent.size()-768*1024);
        while(pending.size()>1 && (pending.size()>10000 || bytes>1024*1024)){
            bytes-=pending.front().text.size();pending.pop_front();
        }
    }
public:
    void Print(const char *message) override{push(message,212,212,212);}
    // Retail CQConsoleTextEdit::DPrint uses the QColor global initialised to (255,90,90) at 0xa718d0 (read at 0xb7b31).
    void DPrint(const char *message) override{push(message,255,90,90);}
    void ColorPrint(const Color &c,const char *message) override{push(message,c.r(),c.g(),c.b());}
    void GetConsoleText(char *dest,size_t size)const override{
        if(!dest || !size)return;
        std::lock_guard<std::mutex> guard(lock);
        size_t count=recent.size()<size?recent.size():size-1;
        memcpy(dest,recent.data()+recent.size()-count,count);dest[count]=0;
    }
    void clear(){
        std::lock_guard<std::mutex> guard(lock);
        pending.clear();recent.clear();bytes=0;
    }
    void drain(){
        std::deque<Line> batch;
        {
            std::lock_guard<std::mutex> guard(lock);
            if(pending.empty())return;
            batch.swap(pending);bytes=0;
        }
        // ICvar forwards bytes without an encoding tag. Retail
        // OnColorPrintInternally (0xb8430) decodes with QString::fromUtf8;
        // x64 keeps the local code page for bytes that are not valid UTF-8.
        for(const auto &entry:batch)
            QtConsoleLine(entry.text.c_str(),entry.r,entry.g,entry.b,entry.text==startupSignature || utf8Text(entry.text));
    }
    static bool utf8Text(const std::string &text){
        bool wide=false;
        for(size_t i=0;i<text.size();){
            const unsigned char c=static_cast<unsigned char>(text[i]);
            if(c<0x80){++i;continue;}
            int n=c>=0xC2 && c<=0xDF?1:c>=0xE0 && c<=0xEF?2:c>=0xF0 && c<=0xF4?3:-1;
            if(n<0 || i+n>=text.size())return false;
            const unsigned char d=static_cast<unsigned char>(text[i+1]);
            if((c==0xE0 && d<0xA0) || (c==0xED && d>0x9F) || (c==0xF0 && d<0x90) || (c==0xF4 && d>0x8F))return false;
            for(int k=1;k<=n;++k)if((static_cast<unsigned char>(text[i+k])&0xC0)!=0x80)return false;
            i+=n+1;wide=true;
        }
        return wide;
    }
    void printStartupSignature(){
        if(!vars || signaturePrinted)return;
        signaturePrinted=true;
        vars->ConsoleColorPrintf(Color(81,111,76,255),"%s",startupSignature);
    }
    void submit(const char *line){
        if(!engine || !vars || !line || !*line)return;
        std::string cmd=line;cmd+='\n';
        engine->Command(cmd.c_str());
        vars->ConsolePrintf("> %s\n",line);
    }
    void complete(const char *prefix,ConsoleResult send,void *context){
        if(!vars || !*prefix)return;
        size_t count=strlen(prefix);
        ICvar::Iterator it(vars);
        for(it.SetFirst();it.IsValid();it.Next()){
            auto entry=it.Get();if(!entry)continue;
            const char *name=entry->GetName();
            if(!name || _strnicmp(prefix,name,count) || entry->IsFlagSet(FCVAR_DEVELOPMENTONLY|FCVAR_HIDDEN|FCVAR_PROTECTED))continue;
            const char *value=nullptr;char numeric[48];
            if(!entry->IsCommand()){
                auto var=static_cast<ConVar*>(entry);
                if(entry->IsFlagSet(FCVAR_NEVER_AS_STRING)){
                    sprintf_s(numeric,"%.7g",var->GetFloat());value=numeric;
                }else value=var->GetString();
            }
            send(context,name,value,entry->GetHelpText());
        }
    }
    // MovieDoc::SetEngineFrameSync. Temporarily borrow both engine settings
    // while playing and put the user's previous console values back on pause.
    float savedRate=0,forcedRate=0;
    int savedSync=0;
    bool frameSync(float fps){
        if(!forcedRate && !fps)return true;
        auto rate=vars?vars->FindVar("host_framerate"):nullptr;
        auto sync=vars?vars->FindVar("host_syncfps"):nullptr;
        if(!rate || !sync)return false;
        if(fps>0){
            if(!forcedRate){savedRate=rate->GetFloat();savedSync=sync->GetInt();}
            rate->SetValue(fps);sync->SetValue(1);forcedRate=fps;
            if(sync->GetBool() && rate->GetFloat()==fps)return true;
            frameSync(0);return false;
        }
        if(sync->GetInt()==1)sync->SetValue(savedSync);
        if(rate->GetFloat()==forcedRate)rate->SetValue(savedRate);
        forcedRate=0;return true;
    }
    ConVar *orbitSpeed=nullptr,*panSpeed=nullptr,*moveSpeed=nullptr,*rotateSpeed=nullptr;
    ConVar *boneDisplay[8]={};
    ConVar *txformSensitivity=nullptr;
    ConCommand *flushSamples=nullptr;
    // Retail console variables and commands registered by the tool DLL.
    std::vector<ConCommandBase*> retailEntries;
    // CMovieDoc::RunConCommands (moviedoc.cpp:9474). Saved values are keyed by
    // name, so a closed session never leaves a dangling clip or ConVar pointer.
    std::vector<std::pair<std::string,std::string>> shotSaved;
    const void *appliedFilm=nullptr,*appliedShot=nullptr;
    bool levelDirty=true;
    void restoreShotVars(){
        if(vars)for(auto it=shotSaved.rbegin();it!=shotSaved.rend();++it)
            if(auto var=vars->FindVar(it->first.c_str()))var->SetValue(it->second.c_str());
        shotSaved.clear();
    }
    // FindConVar (moviedoc.cpp:9445): the name ends at the first white space.
    ConVar *shotConVar(const char *text,std::string &value){
        if(!text)return nullptr;
        const char *space=strpbrk(text," \n\t\v\r\f");
        if(!space){Warning("convar %s has no value - not set\n",text);return nullptr;}
        std::string name(text,space-text);
        while(*space && isspace(static_cast<unsigned char>(*space)))++space;
        value=space;
        auto var=vars->FindVar(name.c_str());
        if(!var)Warning("unknown convar %s\n",name.c_str());
        return var;
    }
    // Returns the number of commands queued.
    int runClipCommands(CDmeFilmClip *clip){
        int queued=0;
        for(int i=0,n=clip->GetConCommandCount();i<n;++i){
            const char *command=clip->GetConCommand(i);
            if(!command || !*command)continue;
            std::string line=command;line+='\n';
            engine->Command(line.c_str());++queued;
        }
        return queued;
    }
    void preloadModels(CDmeFilmClip *film);
    void shotChanged(CDmeFilmClip *film,CDmeFilmClip *shot);
    void levelChanged(){levelDirty=true;}
    void leaveShot(){restoreShotVars();appliedShot=nullptr;}
    bool filmPending(const void *film)const{return vars && engine && engine->IsInGame() && (levelDirty || film!=appliedFilm);}
    const char *mapName()const{return engine && engine->IsInGame()?engine->GetCurrentMap():nullptr;}
    void sessionClosed(){restoreShotVars();appliedFilm=appliedShot=nullptr;levelDirty=true;}
    void start(IEngineTool *owner);
    bool status(float &frameTime,float &gameTime)const{
        if(!engine)return false;
        frameTime=engine->GetRealFrameTime();
        gameTime=engine->ServerTime();
        return true;
    }
    void stop(){
        frameSync(0);
        sessionClosed();
        ResetMovieDebugVars();
        for(auto entry:retailEntries){
            if(vars)vars->UnregisterConCommand(entry);
            delete entry;
        }
        retailEntries.clear();
        if(vars)vars->RemoveConsoleDisplayFunc(this);
        for(auto var:{orbitSpeed,panSpeed,moveSpeed,rotateSpeed})if(var){
            if(vars)vars->UnregisterConCommand(var);
            delete var;
        }
        for(auto &var:boneDisplay)if(var){
            if(vars)vars->UnregisterConCommand(var);
            delete var;var=nullptr;
        }
        orbitSpeed=panSpeed=moveSpeed=rotateSpeed=nullptr;
        for(ConCommandBase *entry:{static_cast<ConCommandBase*>(txformSensitivity),static_cast<ConCommandBase*>(flushSamples)})if(entry){
            if(vars)vars->UnregisterConCommand(entry);
            delete entry;
        }
        txformSensitivity=nullptr;flushSamples=nullptr;
        vars=nullptr;engine=nullptr;clear();
        QtBindConsole({});QtBindConsoleFlush(nullptr);
    }
};
static MovieConsole movieConsole;
bool QtEngineStatus(float &frameTime,float &gameTime){return movieConsole.status(frameTime,gameTime);}
bool QtEngineFrameSync(float fps){return movieConsole.frameSync(fps);}
void QtOrbitSpeeds(float &orbit,float &pan){
    orbit=.333f;pan=.1f;
    if(!g_pCVar)return;
    if(auto v=g_pCVar->FindVar("sfm_orbitspeed"))orbit=v->GetFloat();
    if(auto v=g_pCVar->FindVar("sfm_panspeed"))pan=v->GetFloat();
}
void QtFlySpeeds(float &move,float &rotate){
    move=100.f;rotate=.1f;
    if(!g_pCVar)return;
    if(auto v=g_pCVar->FindVar("sfm_movespeed"))move=v->GetFloat();
    if(auto v=g_pCVar->FindVar("sfm_rotatespeed"))rotate=v->GetFloat();
}
// proxies/cvars_a69.cpp:43. A value outside 0..100 falls back to the default.
float QtTxformSensitivity(){
    float value=.25f;
    if(g_pCVar)if(auto v=g_pCVar->FindVar("sfm_txformsensitivity"))value=v->GetFloat();
    return value>=0.f && value<=100.f?value:.25f;
}
// audio/sfm_flushsoundsamplecache_21fcb0.cpp. The Qt sample cache lives in the editor.
void QtFlushSoundSampleCache();
static void FlushSoundSampleCacheCommand(const CCommand &){QtFlushSoundSampleCache();}
// Retail defaults in proxies/cvars_a69.cpp.
static const char *boneVars[]={
    "sfm_bone_display_right_color","sfm_bone_display_left_color","sfm_bone_display_center_color",
    "sfm_bone_display_misc_color","sfm_bone_display_highlight_color","sfm_bone_display_selection_color",
    "sfm_bone_display_radius","sfm_bone_display_solid"
};
void QtReadBoneStyle(QtBoneStyle &style){
    if(!g_pCVar)return;
    for(int i=0;i<6;++i)if(auto var=g_pCVar->FindVar(boneVars[i])){
        int rgba[4]={0,0,0,255};
        if(sscanf(var->GetString(),"%d %d %d %d",rgba,rgba+1,rgba+2,rgba+3)>=3)
            for(int j=0;j<4;++j)style.color[i][j]=rgba[j]<0?0:rgba[j]>255?255:rgba[j];
    }
    if(auto v=g_pCVar->FindVar(boneVars[6])){
        float r=v->GetFloat();if(r>0 && r<=64)style.radius=r;
    }
    if(auto v=g_pCVar->FindVar(boneVars[7]))style.solid=v->GetBool();
}
// sfm_drawstereofrustrum (moviedoc.cpp:13748) adds per-eye rays to Show Camera Frustum.
bool QtDrawStereoFrustum(){
    auto v=g_pCVar?g_pCVar->FindVar("sfm_drawstereofrustrum"):nullptr;
    return v && v->GetBool();
}
// 3dmovetransformtool.cpp:971: 1 shows the traced triangle, 2 every puppet's wireframe.
int QtPlotPointTriangle(){
    auto v=g_pCVar?g_pCVar->FindVar("sfm_showplotpointtriangle"):nullptr;
    return v?v->GetInt():0;
}
static int qtExportTargetMbOverride=-2;
void QtSetExportTargetMbOverride(int mb){qtExportTargetMbOverride=mb;}
bool QtGetConVarString(const char *name,char *out,int cap){
    if(out && cap>0)out[0]=0;
    if(!g_pCVar || !name || !*name || !out || cap<=1)return false;
    auto var=g_pCVar->FindVar(name);
    if(!var)return false;
    if(var->IsFlagSet(FCVAR_NEVER_AS_STRING))snprintf(out,size_t(cap),"%.7g",var->GetFloat());
    else{
        const char *val=var->GetString();
        snprintf(out,size_t(cap),"%s",val?val:"");
    }
    return true;
}
bool QtSetConVarString(const char *name,const char *value){
    if(!g_pCVar || !name || !*name || !value)return false;
    auto var=g_pCVar->FindVar(name);
    if(!var)return false;
    var->SetValue(value);
    return true;
}
bool QtGetConVarFloat(const char *name,float &out){
    if(!g_pCVar || !name || !*name)return false;
    auto var=g_pCVar->FindVar(name);
    if(!var)return false;
    out=var->GetFloat();
    return true;
}
bool QtSetConVarFloat(const char *name,float value){
    if(!g_pCVar || !name || !*name)return false;
    auto var=g_pCVar->FindVar(name);
    if(!var)return false;
    var->SetValue(value);
    return true;
}
bool QtGetConVarInt(const char *name,int &out){
    if(!g_pCVar || !name || !*name)return false;
    auto var=g_pCVar->FindVar(name);
    if(!var)return false;
    out=var->GetInt();
    return true;
}
bool QtSetConVarInt(const char *name,int value){
    if(!g_pCVar || !name || !*name)return false;
    auto var=g_pCVar->FindVar(name);
    if(!var)return false;
    var->SetValue(value);
    return true;
}
void QtApplyMaterialConVars(){
    auto factory=Sys_GetFactory("materialsystem.dll");
    auto system=factory?static_cast<IMaterialSystem*>(factory(MATERIAL_SYSTEM_INTERFACE_VERSION,nullptr)):nullptr;
    if(system)system->UpdateConfig(false);
}
// The film the Qt editor has open, or null on the home page.
void *QtSessionFilm();
// CMovieDoc::BuildModelList (moviedoc.cpp:16765): every game model and sprite in every shot scene.
static void CollectSessionModels(CDmeDag *dag,std::set<std::string> &seen,std::vector<std::string> &out,int depth=0){
    if(!dag || depth>256)return;
    if(dag->IsA("DmeGameModel") || dag->IsA("DmeGameSprite")){
        const char *name=dag->GetValueString("modelName");
        std::string path=name?name:"";
        for(auto &c:path)c=c=='/'?'\\':char(tolower(static_cast<unsigned char>(c)));
        if(!path.empty() && path[0]!='*' && seen.insert(path).second)out.push_back(path);
    }
    for(int i=0,n=dag->GetChildCount();i<n;++i)CollectSessionModels(dag->GetChild(i),seen,out,depth+1);
}
static void CollectSessionModels(CDmeFilmClip *clip,std::set<std::string> &seen,std::vector<std::string> &out,std::set<const void*> &visited){
    if(!clip || !visited.insert(clip).second)return;
    CollectSessionModels(clip->GetScene(),seen,out);
    auto track=clip->GetFilmTrack();
    for(int i=0,n=track?track->GetClipCount():0;i<n;++i)
        CollectSessionModels(CastElement<CDmeFilmClip>(track->GetClip(i)),seen,out,visited);
}
// CMovieDoc level init (moviedoc.cpp:7226): load .mdl files that only the session references.
void MovieConsole::preloadModels(CDmeFilmClip *film){
    auto option=vars->FindVar("sfm_preloadmodels");
    if(!film || !option || !option->GetBool())return;
    auto engineFactory=Sys_GetFactory("engine.dll");
    auto info=engineFactory?static_cast<IVModelInfoClient*>(engineFactory(VMODELINFO_CLIENT_INTERFACE_VERSION,nullptr)):nullptr;
    if(!info)return;
    DevMsg("ModelLoad:  preloading session .mdls\n");
    const double start=Plat_FloatTime();
    std::set<std::string> seen;std::vector<std::string> models;std::set<const void*> visited;
    auto track=film->GetFilmTrack();
    for(int i=0,n=track?track->GetClipCount():0;i<n;++i)
        CollectSessionModels(CastElement<CDmeFilmClip>(track->GetClip(i)),seen,models,visited);
    for(const auto &path:models)info->FindOrLoadModel(path.c_str());
    DevMsg("ModelLoad took %.3f msecs\n",1000.0*(Plat_FloatTime()-start));
}
// Sim_ChangeClip (moviedoc.cpp:7192) and level init (7188/7202). The movie's own
// commands run after a level or session change; shot convars are restored and
// replaced on every shot change. Commands are queued for the next engine frame
// because this runs inside the render callback, where retail's Execute() could
// start a level change mid-frame. New shots settle for three frames first.
void MovieConsole::shotChanged(CDmeFilmClip *film,CDmeFilmClip *shot){
    if(!vars || !engine || !engine->IsInGame())return;
    const bool reload=levelDirty || film!=appliedFilm;
    if(!reload && shot==appliedShot)return;
    restoreShotVars();
    if(reload && film){
        const int queued=runClipCommands(film);
        if(levelDirty)preloadModels(film);
        // Retail runs the film commands before the shot convars, so a shot
        // overrides a film setting and its saved values include the film's.
        // The film commands only run on the next engine frame: apply the
        // shot then (appliedShot stays null, so the next call does it).
        if(queued && shot && shot!=film){
            appliedFilm=film;appliedShot=nullptr;levelDirty=false;
            return;
        }
    }
    if(shot && shot!=film){
        std::string value;
        for(int i=0,n=shot->GetConVarCount();i<n;++i){
            auto var=shotConVar(shot->GetConVar(i),value);
            if(!var)continue;
            bool saved=false;
            for(const auto &entry:shotSaved)if(!V_stricmp(entry.first.c_str(),var->GetName())){saved=true;break;}
            if(!saved)shotSaved.emplace_back(var->GetName(),var->GetString());
            var->SetValue(value.c_str());
        }
        runClipCommands(shot);
    }
    appliedFilm=film;appliedShot=shot;levelDirty=false;
}
// DXLevelToString_9c580 (controller_qt/sfm_controller_r3.cpp).
static const char *DiagnosticDXLevel(int level){
    const char *shader=g_pMaterialSystemHardwareConfig?g_pMaterialSystemHardwareConfig->GetShaderDLLName():nullptr;
    const bool half=shader && V_stristr(shader,"nvfx");
    switch(level){
    case 60:return "6.0";
    case 70:return "7.0";
    case 80:return "8.0";
    case 81:return "8.1";
    case 82:return half?"8.1 with some 9.0 (half-precision)":"8.1 with some 9.0 (full-precision)";
    case 90:return half?"9.0 (half-precision)":"9.0 (full-precision)";
    case 92:return "9.0 Shader Model 2.0b";
    case 95:return "9.0 Shader Model 3.0";
    case 98:return "XBox 360";
    case 100:return "10.0 Shader Model 4.0";
    default:return "unknown";
    }
}
// sfm_diagnostics (controller_qt/sfm_controller_r8g.cpp). The x64 editor has no
// Steam controller, so the Steam block always reports no connection.
static void DiagnosticsCommand(const CCommand &){
    Msg("\n------\nDIAGNOSTICS Source Filmmaker [Alpha] Version %s\n\n",SfmVersionString());
    const char *exe=CommandLine()->GetParm(0);
    const char *line=CommandLine()->GetCmdLine();
    if(!exe)exe="";
    if(!line)line="";
    size_t skip=strlen(exe)+2;
    Msg("Executable  = %s\n",exe);
    Msg("Commandline = %s\n",strlen(line)>skip?line+skip:"");
    char mod[MAX_PATH]={},game[MAX_PATH]={},bin[MAX_PATH]={};
    if(g_pFullFileSystem && g_pFullFileSystem->GetSearchPath("MOD",false,mod,sizeof mod)>0){
        if(char *next=strchr(mod,';'))*next=0;
        size_t n=strlen(mod);
        while(n && (mod[n-1]=='\\' || mod[n-1]=='/'))mod[--n]=0;
    }
    V_strncpy(game,mod,sizeof game);
    if(char *cut=strrchr(game,'\\'))*cut=0;
    V_strncpy(bin,exe,sizeof bin);
    if(char *cut=strrchr(bin,'\\'))*cut=0;
    const char *modName=strrchr(mod,'\\')?strrchr(mod,'\\')+1:mod;
    auto env=[](const char *name,const char *fallback)->std::pair<const char*,const char*>{
        const char *value=getenv(name);
        return {value?"+":"-",value?value:fallback};
    };
    auto content=env("VCONTENT",""),vgame=env("VGAME",game),vmod=env("VMOD",modName),
         project=env("VPROJECT",mod),tools=env("VTOOLS","");
    Msg("VContent   %s= %s\n",content.first,content.second);
    Msg("VGame      %s= %s\n",vgame.first,vgame.second);
    Msg("VMod       %s= %s\n",vmod.first,vmod.second);
    Msg("VProject   %s= %s\n",project.first,project.second);
    Msg("VTools     %s= %s\n",tools.first,tools.second);
    Msg("VBin       %s= %s\n","-",bin);
    Msg("\n");
    const char *map=movieConsole.mapName();
    Msg("map: %s\n",map && *map?map:"<none>");
    Msg("\n");
    auto factory=Sys_GetFactory("materialsystem.dll");
    auto system=factory?static_cast<IMaterialSystem*>(factory(MATERIAL_SYSTEM_INTERFACE_VERSION,nullptr)):nullptr;
    if(system){
        MaterialAdapterInfo_t info={};
        system->GetDisplayAdapterInfo(system->GetCurrentAdapter(),info);
        Msg("GPU Info:\n");
        Msg("  description:    %s\n",info.m_pDriverName);
        Msg("  vendor ID:      %04x\n",info.m_VendorID);
        Msg("  device ID:      %04x\n",info.m_DeviceID);
        Msg("  subsys ID:      %d\n",info.m_SubSysID);
        Msg("  revision:       %d\n",info.m_Revision);
        Msg("  def DX level:   %s\n",DiagnosticDXLevel(info.m_nDXSupportLevel));
        Msg("  min DX level:   %s\n",DiagnosticDXLevel(info.m_nMinDXSupportLevel));
        Msg("  max DX level:   %s\n",DiagnosticDXLevel(info.m_nMaxDXSupportLevel));
        Msg("  driver version: %d.%d.%d.%d\n",info.m_nDriverVersionHigh>>16,info.m_nDriverVersionHigh&0xffff,
            info.m_nDriverVersionLow>>16,info.m_nDriverVersionLow&0xffff);
        Msg("\n");
    }
    if(auto hw=g_pMaterialSystemHardwareConfig){
        Msg("Configured DX level: %s\n",DiagnosticDXLevel(hw->GetDXSupportLevel()));
        Msg("Configured Max DX level: %s\n",DiagnosticDXLevel(hw->GetMaxDXSupportLevel()));
        Msg("HDR %s\n",hw->GetHDREnabled()?"enabled":"disabled");
        const int mode=int(hw->GetHDRType());
        Msg("HDR mode: %s\n",mode==0?"none":mode==1?"int":mode==2?"float":"unknown");
    }
    auto hdrLevel=g_pCVar?g_pCVar->FindVar("mat_hdr_level"):nullptr;
    Msg("mat_hdr_level: %d\n",hdrLevel?hdrLevel->GetInt():0);
    Msg("No Steam Connection.\n");
    Msg("------\n");
}
void QtGraphicsDiagnostics(char *dxLevel,int dxCap,char *hdrMode,int hdrCap,int &hdrLevel){
    if(dxLevel && dxCap>0)dxLevel[0]=0;
    if(hdrMode && hdrCap>0)hdrMode[0]=0;
    hdrLevel=0;
    if(auto hw=g_pMaterialSystemHardwareConfig){
        if(dxLevel && dxCap>1)snprintf(dxLevel,size_t(dxCap),"%s",DiagnosticDXLevel(hw->GetDXSupportLevel()));
        const int mode=int(hw->GetHDRType());
        const char *label=mode==0?"None":mode==1?"Integer (LDR/Int HDR)":mode==2?"Float (FP16/FP32)":"Unknown";
        if(hdrMode && hdrCap>1)snprintf(hdrMode,size_t(hdrCap),"%s",label);
    }
    if(auto var=g_pCVar?g_pCVar->FindVar("mat_hdr_level"):nullptr)hdrLevel=var->GetInt();
}
// GatherMovieDependencies_28b7f0 (document/r11_deps.cpp), first level only: the
// session's own references. Retail also opens each map, model, material and PCF
// to list the files those reference; x64 does not parse asset files here.
struct SessionDependencies {
    struct List {
        std::set<std::string> seen;std::vector<std::string> items;
        void add(std::string path){
            if(path.empty())return;
            std::string key=path;
            for(auto &c:key)c=c=='/'?'\\':char(tolower(static_cast<unsigned char>(c)));
            if(seen.insert(key).second)items.push_back(path);
        }
    } maps,particles,models,materials,textures,sounds,files;
    std::set<const void*> visited;
    static std::string asset(const char *name,const char *dir,const char *ext){
        if(!name || !*name)return {};
        std::string path=name;
        for(auto &c:path)if(c=='/')c='\\';
        const size_t dirLength=strlen(dir);
        if(_strnicmp(path.c_str(),dir,dirLength) || path.size()<=dirLength || path[dirLength]!='\\')path=std::string(dir)+"\\"+path;
        const size_t dot=path.find_last_of('.'),slash=path.find_last_of('\\');
        if(dot==std::string::npos || (slash!=std::string::npos && dot<slash))path+=std::string(".")+ext;
        return path;
    }
    void particleFiles(const CDmElement *owner){
        CDmrStringArrayConst list(owner,"particleFiles");
        for(int i=0,n=list.IsValid()?list.Count():0;i<n;++i)particles.add(asset(list[i],"particles","pcf"));
    }
    void dag(CDmeDag *node,int depth=0){
        if(!node || depth>256)return;
        if(node->IsA("DmeGameModel")){
            const char *name=node->GetValueString("modelName");
            if(name && *name && *name!='*')models.add(asset(name,"models","mdl"));
        }else if(node->IsA("DmeProjectedLight")){
            textures.add(asset(node->GetValueString("texture"),"materials","vtf"));
        }
        for(int i=0,n=node->GetChildCount();i<n;++i)dag(node->GetChild(i),depth+1);
    }
    void clip(CDmeClip *c){
        if(!c)return;
        if(c->IsA("DmeSoundClip")){
            auto sound=c->GetValueElement<CDmElement>("sound");
            const char *name=sound?sound->GetValueString("soundname"):nullptr;
            if(name && *name)sounds.add(std::string("sound\\")+name);
        }else if(c->IsA("DmeColorCorrectionFXClip")){
            const char *name=c->GetValueString("filename");
            if(name && *name)files.add(name);
        }else if(c->IsA("DmeEnginePostFXClip")){
            materials.add(asset("dev/noise_post","materials","vmt"));
            materials.add(asset("Effects/FilmScan256","materials","vmt"));
            const char *name=c->GetValueString("colorCorrectionTexture");
            if(name && *name)files.add(name);
        }else if(c->IsA("DmeHSLGrainFXClip")){
            materials.add(asset("Effects/FilmScan256","materials","vmt"));
        }else if(c->IsA("DmeMaterialOverlayFXClip")){
            materials.add(asset(c->GetValueString("material"),"materials","vmt"));
        }
    }
    void groups(CDmeClip *owner){
        for(int g=0,groupCount=owner->GetTrackGroupCount();g<groupCount;++g){
            auto group=owner->GetTrackGroup(g);
            for(int t=0,trackCount=group?group->GetTrackCount():0;t<trackCount;++t){
                auto track=group->GetTrack(t);
                for(int i=0,n=track?track->GetClipCount():0;i<n;++i)clip(track->GetClip(i));
            }
        }
    }
    void film(CDmeFilmClip *f,bool movie){
        if(!f || !visited.insert(f).second)return;
        const char *map=f->GetMapName();
        if(map && *map)maps.add(asset(map,"maps","bsp"));
        particleFiles(f);
        if(!movie){
            if(auto overlay=f->GetValueElement<CDmElement>("materialOverlay"))
                materials.add(asset(overlay->GetValueString("material"),"materials","vmt"));
        }
        groups(f);
        if(!movie)dag(f->GetScene());
        auto track=f->GetFilmTrack();
        for(int i=0,n=movie && track?track->GetClipCount():0;i<n;++i)film(CastElement<CDmeFilmClip>(track->GetClip(i)),false);
    }
};
static void PrintDependenciesCommand(const CCommand &){
    Msg("\n");
    auto film=static_cast<CDmeFilmClip*>(QtSessionFilm());
    if(film && g_pFullFileSystem){
        SessionDependencies deps;
        deps.film(film,true);
        auto print=[](const char *title,const SessionDependencies::List &list){
            Msg(title,int(list.items.size()));
            char full[MAX_PATH];
            for(const auto &item:list.items){
                full[0]=0;
                if(g_pFullFileSystem->RelativePathToFullPath(item.c_str(),"GAME",full,sizeof full) && *full)Msg("  %s\n",full);
                else Msg("  %s (not found)\n",item.c_str());
            }
        };
        print("\n# %d maps:\n",deps.maps);
        print("\n# %d particles:\n",deps.particles);
        print("\n# %d models:\n",deps.models);
        print("\n# %d materials:\n",deps.materials);
        print("\n# %d textures:\n",deps.textures);
        print("\n# %d sounds:\n",deps.sounds);
        print("\n# %d raw color correction lookups:\n",deps.files);
    }
    Msg("\n");
}
// sfm_export_image / sfm_export_image_to_clipboard (viewport/exportviewportimage_a7b50.cpp)
// call CQSFMController::ExportViewportImage_a1af0: the focused viewport's frame goes to
// a file picker or to the clipboard. The Qt editor queues the work on its own thread.
void QtConsoleExportImage(bool clipboard);
static void ExportImageCommand(const CCommand &){QtConsoleExportImage(false);}
static void ExportImageToClipboardCommand(const CCommand &){QtConsoleExportImage(true);}
// sfm_watchfile_add (controller_qt/sfm_controller_r7.cpp) starts a shell command
// whenever the file changes. x64 accepts it only from the Console window input
// line (console.h), never from configs, scripts, triggers or shot commands.
static void WatchFileCommand(const CCommand &){
    Warning("sfm_watchfile_add is accepted only when typed in the Console window.\n");
}
// sfm_watchfile_remove (shared/sfm_watchfile_remove.cpp:22-39) needs exactly
// one argument and drops the watch whose file name matches without case. It
// never starts anything, so configs and binds may use it too.
void QtConsoleWatchFileRemove(const char *file);
static void WatchFileRemoveCommand(const CCommand &args){
    if(args.ArgC()!=2)return;
    QtConsoleWatchFileRemove(args.Arg(1));
}
// Qt work for the stylesheet commands (cvars_a69.cpp:18-20, r4_stylesheet.cpp)
// and ifm_releasemousecapture (moviemaker.cpp:136): 0 reload, 1 small.qss, 2 remove.
void QtConsoleStyleSheet(int mode);
void QtConsoleReleaseMouseCapture();
static void ReloadStyleSheetCommand(const CCommand &){QtConsoleStyleSheet(0);}
static void SmallStyleSheetCommand(const CCommand &){QtConsoleStyleSheet(1);}
static void RemoveStyleSheetCommand(const CCommand &){QtConsoleStyleSheet(2);}
static void ReleaseMouseCaptureCommand(const CCommand &){QtConsoleReleaseMouseCapture();}
// moviemaker.cpp:179-198. Retail 0 turned off game input and 1 called
// PerformNew, a VGUI-era path that would replace the open session. The x64
// editor window stays visible; only the usage check is kept.
static void VisibleCommand(const CCommand &args){
    if(args.ArgC()!=2){DevMsg("Failed.  Use: sfm_visible <0 or 1>\n");return;}
    DevMsg("sfm_visible: the x64 editor window is always shown.\n");
}
// moviemaker.cpp:141-171: datamodel diagnostics. "sfm_memory shots" breaks
// the totals down by the shots of the open movie.
static void SymbolsCommand(const CCommand &){if(g_pDataModel)g_pDataModel->DumpSymbolTable();}
static void MemoryCommand(const CCommand &args){
    if(!g_pDataModel)return;
    if(args.ArgC()==2 && !_stricmp(args.Arg(1),"shots")){
        auto film=static_cast<CDmeFilmClip*>(QtSessionFilm());
        auto track=film?film->GetFilmTrack():nullptr;
        for(int i=0,n=track?track->GetClipCount():0;i<n;++i){
            auto shot=CastElement<CDmeFilmClip>(track->GetClip(i));
            if(!shot)continue;
            Msg("memory for shot %s\n",shot->GetName());
            g_pDataModel->DisplayMemoryStats(shot->GetHandle());
        }
        Msg("totals\n");
    }
    g_pDataModel->DisplayMemoryStats();
}
// moviedoc.cpp:164-342 debugging utilities, with the retail output layout.
static void PrintElementSummary(CDmElement *element){
    char id[64];
    UniqueIdToString(element->GetId(),id,sizeof(id));
    Msg("[%s] '%s' 0x%x {%s}\n",element->GetTypeString(),element->GetName(),unsigned(element->GetHandle()),id);
}
static void PrintElementAttribute(CDmAttribute *attr){
    Msg("  [%s] '%s': ",attr->GetTypeString(),attr->GetName());
    const DmAttributeType_t type=attr->GetType();
    if(type==AT_ELEMENT){
        if(auto element=attr->GetValueElement<CDmElement>())PrintElementSummary(element);
        else Msg("NULL\n");
    }else if(IsArrayType(type)){
        CDmrGenericArrayConst array(attr);
        Msg("(%d items)\n",array.Count());
    }else{
        char value[256]={};
        const char *text=attr->GetValueAsString(value,sizeof(value));
        Msg("%s\n",text?text:"");
    }
}
// GetElementFromUserString (moviedoc.cpp:218): 8 characters name a handle,
// anything else a GUID. Retail decoded the handle bytes in memory order, so
// the 0x%x it prints did not read back; x64 parses it as the printed hex
// number and also accepts a 0x prefix.
static CDmElement *ElementFromUserString(const char *text){
    if(!g_pDataModel || !text)return nullptr;
    const char *digits=text[0]=='0' && (text[1]=='x' || text[1]=='X')?text+2:text;
    const size_t length=strlen(digits);
    DmElementHandle_t handle=DMELEMENT_HANDLE_INVALID;
    if(length && length<=8 && (length==8 || digits!=text) && strspn(digits,"0123456789abcdefABCDEF")==length)
        handle=DmElementHandle_t(strtoul(digits,nullptr,16));
    else{
        DmObjectId_t id;
        if(UniqueIdFromString(&id,text))handle=g_pDataModel->FindElement(id);
    }
    return handle==DMELEMENT_HANDLE_INVALID?nullptr:g_pDataModel->GetElement(handle);
}
static CDmElement *ElementArgument(const CCommand &args){
    if(args.ArgC()!=2){Msg("Usage:  sfm_printElement <elementid or handle>\n");return nullptr;}
    auto element=ElementFromUserString(args.Arg(1));
    if(!element)Msg("element %s not found\n",args.Arg(1));
    return element;
}
static void PrintElementCommand(const CCommand &args){
    auto element=ElementArgument(args);
    if(!element)return;
    char id[64];
    Msg("[%s] 0x%x\n",element->GetTypeString(),unsigned(element->GetHandle()));
    UniqueIdToString(element->GetId(),id,sizeof(id));
    Msg("  id:  \t%s\n",id);
    for(auto attr=element->FirstAttribute();attr;attr=attr->NextAttribute())PrintElementAttribute(attr);
}
// Retail prints the sfm_printElement usage text here too.
static void FindReferersCommand(const CCommand &args){
    auto element=ElementArgument(args);
    if(!element)return;
    std::set<DmAttributeReferenceIterator_t> visited;
    for(auto it=g_pDataModel->FirstAttributeReferencingElement(element->GetHandle());
        it!=DMATTRIBUTE_REFERENCE_ITERATOR_INVALID;it=g_pDataModel->NextAttributeReferencingElement(it)){
        if(!visited.insert(it).second)break;
        auto attr=g_pDataModel->GetAttribute(it);
        auto owner=attr?attr->GetOwner():nullptr;
        if(!owner)continue;
        PrintElementSummary(owner);
        if(attr->GetType()==AT_ELEMENT_ARRAY){
            CDmrElementArrayConst<CDmElement> array(attr);
            const int index=array.Find(element->GetHandle());
            if(index>=0)Msg("  %s[%d]\n",attr->GetName(),index);
            else Msg("  %s[???]\n",attr->GetName());
        }else if(IsArrayType(attr->GetType()))Msg("  %s[???]\n",attr->GetName());
        else Msg("  %s\n",attr->GetName());
    }
}
// Retail prints the framework graph that its document code fills with
// SetOperators. x64 never calls SetOperators: shot evaluation sorts a local
// CDependencyGraph in x64_movieobjects/shot_operators.inl. The framework list
// is therefore normally empty, and the command says so rather than printing
// only the header.
static void OperatorOrderCommand(const CCommand &){
    if(!g_pDmElementFramework)return;
    const auto &operators=g_pDmElementFramework->GetSortedOperators();
    Msg("=====================================================================\n");
    Msg("Active operator ordering\n");
    Msg("=====================================================================\n");
    for(int i=0;i<operators.Count();++i)
        if(operators[i])Msg("Operator %03i: %s\n",i,operators[i]->GetOperatorName());
    if(!operators.Count())
        Msg("(the element framework operator list is empty: x64 sorts shot operators per frame outside the framework)\n");
}
void MovieConsole::start(IEngineTool *owner){
    if(vars || !g_pCVar || !owner)return;
    vars=g_pCVar;engine=owner;
    auto addSpeed=[&](const char *name,const char *value,const char *help)->ConVar*{
        if(vars->FindCommandBase(name))return nullptr;
        auto var=new ConVar(name,value,FCVAR_ARCHIVE|FCVAR_UNREGISTERED,help);
        if(!var->IsRegistered())vars->RegisterConCommand(var);
        return var;
    };
    // proxies/cvars_a69.cpp:34-41: retail default strings (column-aligned) and help text.
    static const char *defaults[]={"255  96  96 255","128 255 128 255","255 224 128 255","192  96 192 255","  0 192 255 255","255 255 255 255","2","1"};
    static const char *helps[]={
        "color for the right side of the sfm skeleton display","color for the left side of the sfm skeleton display",
        "color for the center of the sfm skeleton display","color for the misc bones of the sfm skeleton display",
        "color for highlighting of the sfm skeleton display","color for selection of the sfm skeleton display",
        "radius of the sfm skeleton display","display sfm skeleton with solid shapes (vs outlined)"
    };
    for(int i=0;i<8;++i)if(!vars->FindCommandBase(boneVars[i])){
        auto var=new ConVar(boneVars[i],defaults[i],FCVAR_UNREGISTERED,helps[i]);
        if(!var->IsRegistered())vars->RegisterConCommand(var);
        boneDisplay[i]=var;
    }
    moveSpeed=addSpeed("sfm_movespeed","100","Camera movement speed.");
    rotateSpeed=addSpeed("sfm_rotatespeed","0.1","Camera rotation scale.");
    orbitSpeed=addSpeed("sfm_orbitspeed","0.333","Camera orbit scale.");
    panSpeed=addSpeed("sfm_panspeed","0.1","Camera pan speed");
    // Retail registers both with no flags; neither is archived.
    if(!vars->FindCommandBase("sfm_txformsensitivity")){
        txformSensitivity=new ConVar("sfm_txformsensitivity",".25",FCVAR_UNREGISTERED,"Rotation manipulator mouse sensitivity scale.");
        if(!txformSensitivity->IsRegistered())vars->RegisterConCommand(txformSensitivity);
    }
    if(!vars->FindCommandBase("sfm_flushsoundsamplecache")){
        flushSamples=new ConCommand("sfm_flushsoundsamplecache",FlushSoundSampleCacheCommand,"Flushes sfm clip preview sample cache.",FCVAR_UNREGISTERED);
        if(!flushSamples->IsRegistered())vars->RegisterConCommand(flushSamples);
    }
    // Retail names, defaults, flags and help text. The engine sound prefetch
    // variables have no x64 consumer: the Qt preview decodes every clip
    // wave when the session opens. ifm_snapanimtime belonged to the VGUI clip timeline.
    auto addVar=[&](const char *name,const char *value,int flags,const char *help){
        if(vars->FindCommandBase(name))return;
        auto var=new ConVar(name,value,flags|FCVAR_UNREGISTERED,help);
        if(!var->IsRegistered())vars->RegisterConCommand(var);
        retailEntries.push_back(var);
    };
    auto addCommand=[&](const char *name,FnCommandCallback_t callback,const char *help){
        if(vars->FindCommandBase(name))return;
        auto command=new ConCommand(name,callback,help,FCVAR_UNREGISTERED);
        if(!command->IsRegistered())vars->RegisterConCommand(command);
        retailEntries.push_back(command);
    };
    addVar("sfm_drawstereofrustrum","0",0,"show left and right eye views when drawing camera frustrum");
    // Debug drawing (ifmtool/console_variables.cpp:42-52, :87). The runtime
    // reads the puppet and particle variables in models.cpp and capture.inl;
    // the viewport reads sfm_showplotpointtriangle while plotting.
    // sfm_drawpuppetblobbyshadows, sfm_axisdepthtest and
    // sfm_draw_particle_models_wireframe have no x64 consumer and are absent.
    addVar("sfm_draw_particlesystem_bbox","0",0,"");
    addVar("sfm_drawpuppetbbox","0",0,"");
    addVar("sfm_drawpuppetwireframe","0",0,"");
    addVar("sfm_drawpuppetbones","0",0,"");
    addVar("sfm_drawpuppetmodels","1",0,"");
    addVar("sfm_showplotpointtriangle","0",0,"Show hover triange when middle mouse plot point setting ( 2 == full wireframe ).");
    addVar("sfm_prefetchsounds","1",0,"Prefetch sounds when moving to new shot");
    addVar("sfm_preloadmodels","1",0,"After loading level, also load any .mdl files referenced only in the session data");
    addVar("sfm_soundpreloadtime","1",0,"Seconds in advance to preload each sound");
    addVar("ifm_snapanimtime","0.15",FCVAR_ARCHIVE,"How fast manipulated items snap to their new positions.");
    // proxies/cvars_a69.cpp:28. Its only readers in ifm.dll (0x101e9890,
    // 0x102e7780/0x102e7e60/0x102e97d0) are the VGUI overlay panel and
    // CModifyTimeSelectionOperation; the Qt Motion Editor (0x118xxx) keeps
    // its fixed 10 px edge test, so x64 registers it without a consumer.
    addVar("ifm_ts_handle_size","30",0,"Min size of the time selection handles.");
    addCommand("sfm_diagnostics",DiagnosticsCommand,"prints diagnostics about the sfm installation");
    addCommand("sfm_printDependencies",PrintDependenciesCommand,"prints asset dependencies for the session");
    addCommand("sfm_watchfile_add",WatchFileCommand,"unsupported");
    addCommand("sfm_export_image",ExportImageCommand,"unsupported");
    addCommand("sfm_export_image_to_clipboard",ExportImageToClipboardCommand,"unsupported");
    addCommand("sfm_watchfile_remove",WatchFileRemoveCommand,"unsupported");
    addCommand("sfm_flushsfmsoundsamplecache",FlushSoundSampleCacheCommand,"Flushes sfm clip preview sample cache.");
    // Puppet render variables (console_variables.cpp:42-46, dmepuppet.cpp). The
    // runtime reads them in models.cpp: root bone origin and bounds, flex
    // controller rescaling and the eye view target debug drawing.
    addVar("sfm_userootbonefororigin","1",0,"Use the root bone of a model as the origin for rendering, culling, shadows, etc.");
    addVar("sfm_norescale","0",0,"Turn off flex controller rescaling in DmePuppets (backward compat hack).");
    addVar("sfm_drawviewtarget","0",0,"Draw viewtarget for dmepuppets");
    // Retail registrations whose only readers are VGUI-era panels or ortho
    // views x64 does not reproduce: sfm_ensurefilmcliponframe has no reader in
    // the reconstructed sources, sfm_quatloglayers and sfm_debugpreviewchanges
    // belong to the VGUI timeline overlay, sfm_track_cameradist to
    // CMovieDoc::OrthoOverrideView. They are registered so configs still apply.
    addVar("sfm_ensurefilmcliponframe","1",0,"Ensure that interactive film clip operations always stay on frame");
    addVar("sfm_quatloglayers","0",0,"");
    addVar("sfm_track_cameradist","0",0,"");
    addVar("sfm_debugpreviewchanges","0",0,"Debug log preview change messages.");
    addCommand("sfm_printElement",PrintElementCommand,"prints element to console");
    addCommand("sfm_findReferers",FindReferersCommand,"prints element referers");
    addCommand("sfm_operatorOrder",OperatorOrderCommand,"prints the current operators in order of evaluation");
    addCommand("ifm_releasemousecapture",ReleaseMouseCaptureCommand,"This is a hack which releases any current mouse capture.");
    addCommand("sfm_symbols",SymbolsCommand,"Display datamodel symbol table");
    addCommand("sfm_memory",MemoryCommand,"Display memory used by the SFM, add shots to break down on per-shot basis");
    addCommand("sfm_reloadstylesheet",ReloadStyleSheetCommand,"Reloads the Qt Stylesheet");
    addCommand("sfm_smallstylesheet",SmallStyleSheetCommand,"Reloads the Qt Stylesheet small.qss");
    addCommand("sfm_removestylesheet",RemoveStyleSheetCommand,"Removes the Qt Stylesheet");
    addCommand("sfm_visible",VisibleCommand,"Show/hide SFM.");
    if(vars->GetConsoleDisplayFuncCount()>0){
        std::vector<char> buffer(1024*1024,0);
        vars->GetConsoleText(0,buffer.data(),buffer.size());
        buffer.back()=0;
        std::string text="Console:\n\n";
        text+=buffer.data();
        Print(text.c_str());
    }
    vars->InstallConsoleDisplayFunc(this);
    QtBindConsole({
        [](const char *line){movieConsole.submit(line);},
        [](const char *prefix,ConsoleResult send,void *ctx){movieConsole.complete(prefix,send,ctx);},
        [](){movieConsole.clear();}
    });
    QtBindConsoleFlush([](){movieConsole.drain();});
}
