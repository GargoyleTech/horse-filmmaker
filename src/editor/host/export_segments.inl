// The host's part of a movie export that several processes share
// (abi/export_team.h). Included by MovieTool.
std::unique_ptr<ExportTeam> exportTeam;
int segmentShown=0,decalsThrough=0;
// Next frame whose events are replayed, or -1 between segments.
int replayNext=-1,replayed=0;
bool replayJump=false;
const void *replayShot=nullptr;

// An unattended export starts its helpers before this process loads the map,
// so that they are ready at about the same time.
void StartExportHelpers(){
    auto value=[](const wchar_t *name){return ExportTeam::variable(name);};
    const auto movie=value(L"SFM_QT_MOVIE");
    const auto dot=movie.find_last_of(L'.');
    if(dot==std::wstring::npos || ExportTeam::helperIndex() || !value(L"SFM_QT_HDR_JOB").empty())return;
    const auto suffix=movie.substr(dot);
    if(_wcsicmp(suffix.c_str(),L".mp4") && _wcsicmp(suffix.c_str(),L".mov"))return;
    if(_wtoi(value(L"SFM_QT_COUNT").c_str())<ExportTeam::MinFrames || _wtoi(value(L"SFM_QT_STEREO").c_str()) ||
       _wtoi(value(L"SFM_QT_DEPTH").c_str()) || _wtoi(value(L"SFM_QT_POSTER").c_str()) ||
       _wtoi(value(L"SFM_QT_VIDEO_BITS").c_str())>8 || !value(L"SFM_QT_ADJUSTMENTS").empty())return;
    const int members=ExportTeam::size();
    if(members<2)return;
    exportTeam=std::make_unique<ExportTeam>();
    if(exportTeam->launch(members)){
        SetEnvironmentVariableW(L"SFM_EXPORT_BOARD",exportTeam->name.c_str());
        Log("[SFM export] started %d helper processes",members-1);
    }else exportTeam.reset();
}

// Console variables that decide how a frame looks. A helper starts from the
// same configuration, but not from what was typed into this session since.
static bool SharedVar(const char *name){
    for(const char *prefix:{"host_","fps_","snd_","volume","con_","sv_","net_","mat_focus_sleep","developer","engine_","mem_","dsp_","voice_","demo_"})
        if(!_strnicmp(name,prefix,strlen(prefix)))return false;
    return true;
}
static std::string VarText(ConVar *var){
    if(!var->IsFlagSet(FCVAR_NEVER_AS_STRING))return var->GetString();
    char number[48];
    sprintf_s(number,"%.9g",var->GetFloat());
    return number;
}
template<class F> static void EachSharedVar(F &&use){
    ICvar::Iterator it(g_pCVar);
    for(it.SetFirst();it.IsValid();it.Next()){
        auto entry=it.Get();
        if(entry && !entry->IsCommand() && !entry->IsFlagSet(FCVAR_USERINFO) && SharedVar(entry->GetName()))use(static_cast<ConVar*>(entry));
    }
}
// Name and value of every variable that is not at its default.
void SaveExportVars(char *out,int size){
    std::string text;
    EachSharedVar([&](ConVar *var){
        auto value=VarText(var);
        // The shot under the playhead may have settings of its own.
        for(const auto &saved:movieConsole.shotSaved)if(!V_stricmp(saved.first.c_str(),var->GetName()))value=saved.second;
        if(value==var->GetDefault() || value.find('\n')!=std::string::npos)return;
        const auto line=std::string(var->GetName())+"\n"+value+"\n";
        if(text.size()+line.size()<size_t(size))text+=line;
        else MovieWarning("[SFM export] no room for %s in the shared export",var->GetName());
    });
    memcpy(out,text.c_str(),text.size()+1);
}
void LoadExportVars(const char *text){
    std::map<std::string,std::string> settings;
    while(*text){
        const char *value=strchr(text,'\n');
        const char *end=value?strchr(value+1,'\n'):nullptr;
        if(!end)break;
        settings[std::string(text,value)]=std::string(value+1,end);
        text=end+1;
    }
    std::vector<std::pair<ConVar*,std::string>> changes;
    EachSharedVar([&](ConVar *var){
        const auto listed=settings.find(var->GetName());
        const std::string setting=listed!=settings.end()?listed->second:var->GetDefault();
        if(VarText(var)!=setting)changes.emplace_back(var,setting);
    });
    for(const auto &change:changes){
        Log("[SFM export] %s \"%s\", was \"%s\"",change.first->GetName(),change.second.c_str(),VarText(change.first).c_str());
        change.first->SetValue(change.second.c_str());
    }
    // The engine applies material settings later in its frame than this.
    if(!changes.empty() && materials)materials->UpdateConfig(false);
}

// Samples, cuts and events of every frame. Reading the film leaves the data
// model at the last frame, so the current one is evaluated again.
void PlanExport(){
    LARGE_INTEGER rate,began,ended;
    QueryPerformanceFrequency(&rate);QueryPerformanceCounter(&began);
    // The settings saved below include those of the film's own commands, which
    // run on the next engine frame. The plan is still wanted then.
    if(sample.film && movieConsole.filmPending(sample.film)){movieConsole.shotChanged(sample.film,sample.film);return;}
    // An unfinished view would keep this engine frame going.
    EndShutterGroup(true);refinement.reset();
    const int current=sample.frame;
    const void *shot=nullptr;
    FrameSampling sampling;
    for(int i=0;i<qtRequest.exportPlanCount;++i){
        SfmMovieFrame frame{};
        auto &plan=qtRequest.exportPlan[i];
        plan={};
        if(!SfmMovieEvaluate(qtRequest.exportPlanFirst+i,&frame))continue;
        if(IsBlackMovieFrame(frame))frame.camera=nullptr;
        sampling.begin(frame);
        plan.samples=frame.camera?sampling.total:0;
        // Like ApplyScene, which draws nothing without a camera.
        FilterToolObjects(frame);
        // Fitted to the shots of a few films. Animated models and channels are
        // evaluated for every sample.
        plan.cost=300+plan.samples*(60+2*frame.modelCount+frame.playChannels/20);
        plan.cut=frame.shot!=shot;
        plan.events=frame.camera && frame.eventCount>0?ExportFramePlan::Entities:0;
        if(plan.cut && frame.shot && static_cast<CDmeFilmClip*>(frame.shot)->GetConCommandCount()>0)plan.events|=ExportFramePlan::Commands;
        shot=frame.shot;
    }
    if(SfmMovieEvaluate(current,&sample) && IsBlackMovieFrame(sample))sample.camera=nullptr;
    presented=revision=-1;
    // The settings below include the lighting switch and what the session hides.
    // Either may just have changed, and every process has both applied before it
    // loads the settings.
    SetMovieFullbright(!qtRequest.lightingEnabled);
    UpdateGameVisibility();
    if(qtRequest.exportVars)SaveExportVars(qtRequest.exportVars,qtRequest.exportVarsSize);
    qtRequest.exportPlanned=true;
    QueryPerformanceCounter(&ended);
    Log("[SFM export] planned %d frames in %.0f ms",qtRequest.exportPlanCount,1000.*(ended.QuadPart-began.QuadPart)/rate.QuadPart);
}

// Segments begin at a cut. Decals of the shots before it are still on the
// level in a movie that is rendered in order, so their events are replayed.
// Console commands run on the next engine frame, and one like r_cleardecals
// must not see what comes after it. Returns false to continue on that frame.
bool StartSegment(){
    const int first=qtRequest.frame;
    if(replayNext<0){
        // The commands of the film itself come before everything else.
        if(sample.film && movieConsole.filmPending(sample.film)){
            movieConsole.shotChanged(sample.film,sample.film);
            return false;
        }
        const bool begin=!segmentShown,back=first<decalsThrough;
        EndShutterGroup(true);refinement.reset();canvas.reset();
        ClearScene();prepared=litShot=nullptr;settle=0;
        if(begin || back){
            // Every process starts without decals. The level of this one can
            // have some from the preview, or from later shots.
            if(auto clear=g_pCVar->FindCommand("r_cleardecals")){
                CCommand args;args.Tokenize("r_cleardecals");clear->Dispatch(args);
            }
            decalsThrough=qtRequest.exportFirst;
        }
        // Effects may continue across a cut, but not into a later shot.
        replayJump=back || first!=decalsThrough;
        // The settings of the last shot end before the commands of the next.
        if(replayJump)movieConsole.leaveShot();
        // Later shots can have changed more than their own settings.
        if(qtRequest.exportVars && (back || (begin && ExportTeam::helperIndex())))LoadExportVars(qtRequest.exportVars);
        replayNext=decalsThrough;replayed=0;replayShot=nullptr;
    }
    while(replayNext<first){
        const int f=replayNext++;
        const auto todo=qtRequest.exportEvents[f];
        if(!todo || !SfmMovieEvaluate(f,&sample))continue;
        // The effect of its commands lasts beyond a shot. That of its settings
        // ends at the next one, which also undoes a command for the same variable.
        movieConsole.shotChanged(sample.film,sample.shot);
        if(todo&ExportFramePlan::Entities){
            if(replayShot!=sample.shot)effects.clear();
            replayShot=sample.shot;
            if(EnsureTools() && effects.apply(client,tools,sample,true,true))++replayed;
        }
        if(todo&ExportFramePlan::Commands)return false;
    }
    replayNext=-1;
    segmentShown=qtRequest.exportSegment;
    // This process draws the segment itself, with everything that happens in it.
    decalsThrough=qtRequest.exportStop;
    if(replayed)ClearScene();
    if(replayJump && client)MovieEffects::keepDecalsOnly(client);
    presented=revision=-1;
    Log("[SFM export] process %d segment %d from frame %d, %d earlier event frames replayed",
        ExportTeam::helperIndex(),segmentShown,first,replayed);
    return true;
}
