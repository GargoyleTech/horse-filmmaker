    int appliedGameMask=-1;
    std::vector<HTOOLHANDLE> newGameEntities;
    int DrawMask(bool game)const{
        auto render=RenderSettings(sample.root);
        const char *field=game?"drawGameRenderablesMask":"drawToolRenderablesMask";
        int fallback=game?0xd8:0xf;
        return render?render->GetValue<int>(field,fallback):fallback;
    }
    static bool DrawGameEntity(IClientTools *ct,HTOOLHANDLE handle,int mask){
        if(mask==255)return true;
        auto name=ct->GetClassname(handle);
        if(name){
            if(!_stricmp(name,"class C_RopeKeyframe"))return (mask&8)!=0;
            if(!_stricmp(name,"beam") || !_stricmp(name,"class C_LightGlow") ||
               !_stricmp(name,"class C_SpotlightEnd"))return (mask&16)!=0;
            if(!_stricmp(name,"class C_FuncReflectiveGlass"))return true;
        }
        bool npc=false;auto entity=ct->GetEntity(handle);
        for(int depth=0;entity && depth<32;++depth){
            if(ct->IsPlayer(entity))return (mask&1)!=0;
            if(ct->IsNPC(entity))npc=true;
            entity=ct->GetOwnerEntity(entity);
        }
        return (mask&(npc?2:4))!=0;
    }
    void UpdateGameVisibility(){
        int mask=liveGame?255:DrawMask(true)&255;
        if(appliedGameMask==mask && newGameEntities.empty())return;
        auto ct=client?static_cast<IClientTools*>(client(VCLIENTTOOLS_INTERFACE_VERSION,nullptr)):nullptr;
        if(!ct)return;
        std::vector<HTOOLHANDLE> pending;
        pending.swap(newGameEntities);
        if(appliedGameMask!=mask){
            for(auto name:{"r_drawopaqueworld","r_drawtranslucentworld","r_drawstaticprops"})
                if(auto cv=g_pCVar->FindVar(name))cv->SetValue((mask&(!strcmp(name,"r_drawstaticprops")?128:64))?1:0);
            ct->EnableParticleSystems((mask&32)!=0);
            pending.clear();
            for(auto e=ct->FirstEntity();e;e=ct->NextEntity(e))pending.push_back(ct->AttachToEntity(e));
            appliedGameMask=mask;
        }
        // A creation callback can run before class and owner information is
        // available. Resolve pending handles at the next movie frame instead.
        for(auto h:pending)if(h && ct->IsValidHandle(h) && ct->GetEntity(h))
            ct->SetEnabled(h,DrawGameEntity(ct,h,mask));
    }
    void FilterToolObjects(SfmMovieFrame &frame)const{
        if(liveGame)return;
        int mask=DrawMask(false);
        if(!(mask&1))frame.modelCount=frame.spriteCount=0;
        if(!(mask&2))frame.eventCount=0;
        if(!(mask&4))frame.particleCount=0;
        if(!qtRequest.lightingEnabled || !(mask&8))frame.lightCount=0;
    }
