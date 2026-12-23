// Render targets and image layout of the interactive viewports. Included after
// film_resolve.inl. Exports use ExportCanvas instead.
//
// Each image is rendered at its size on screen in private targets, which can
// be resized without a device reset. A frontend that does not ask for that
// (VGUI), the CPU resolve and a failed allocation use the backbuffer size.
struct ViewPass {
    bool second=false;      // Presented to the secondary viewport.
    bool work=false;        // Shows the work camera or a light.
    ViewFraming framing;
    FilmResolve *film=nullptr;  // Null for the backbuffer-sized set.
};
struct ViewTargets {
    ViewPass passes[2];
    int count=0;
    const ViewPass *current=nullptr;

    // Forget the plan too, so the next request always makes a new one.
    void release(){
        for(auto &set:slots)set.release();
        still.release();
        count=0;current=nullptr;planned=false;
    }
    // The scene camera is the only view with progressive samples.
    bool showsScene()const{
        for(int i=0;i<count;++i)if(!passes[i].work)return true;
        return false;
    }
    // True once the viewports no longer match their images, or have no plan.
    // A drag changes the size on every tick, so follow it at a rate the scene
    // can keep up with. The frontend scales the previous image in between.
    bool stale(const EditorRequest &request)const{
        if(!request.fitViews)return false;
        if(!planned)return true;
        if(request.still!=facts.still)return true;
        if(request.surfaces[0]==facts.surfaces[0] && request.surfaces[1]==facts.surfaces[1])return false;
        return GetTickCount64()-plannedAt>=100;
    }
    // An export draws one scene view. Its canvas chooses the targets.
    void planExport(int width,int height){
        release();
        passes[0]=ViewPass();
        passes[0].framing=CameraFraming(width,height,float(width)/height);
        count=1;
    }
    void plan(IMaterialSystem *system,const EditorRequest &request,bool camera){
        int width=0,height=0;
        system->GetBackBufferDimensions(width,height);
        width=MAX(width,1);height=MAX(height,1);
        // Exports frame the camera with this aspect, whatever their size.
        const float aspect=float(width)/height;
        facts.still=request.still;
        facts.surfaces[0]=request.surfaces[0];facts.surfaces[1]=request.surfaces[1];
        planned=true;plannedAt=GetTickCount64();
        current=nullptr;
        // A saved thumbnail is a small picture of the camera frame alone.
        if(request.fitViews && !request.rebuildingThumbnail && supported(system)){
            layout(request,camera,aspect);
            if(allocate(system,camera))return;
        }
        const auto whole=CameraFraming(width,height,aspect);
        count=0;
        if(request.still){
            add(request.stillSecondary,request.stillSecondary?request.secondaryWork:request.useWork,whole);
            passes[0].framing.still=true;
            return;
        }
        add(false,request.useWork,whole);
        if(!request.showSecondary)return;
        if(request.distinctViews && (camera || !request.fitViews))add(true,request.secondaryWork,whole);
        else{
            passes[0].work=sharedWork(request);
            passes[0].framing.shared=true;
        }
    }
private:
    FilmResolve slots[2],still;
    struct Facts{
        ViewSurface surfaces[2];
        int still=0;
    } facts;
    bool planned=false;
    ULONGLONG plannedAt=0,retryAt=0;

    // Two cameras share an image only when the film has none to show. Its
    // overlays then belong in both views unless neither shows the film.
    static bool sharedWork(const EditorRequest &request){
        return request.useWork && (!request.distinctViews || request.secondaryWork);
    }
    static int64_t area(const ViewFraming &f){return int64_t(f.width)*f.height;}
    void add(bool second,bool work,const ViewFraming &framing){
        auto &pass=passes[count++];
        pass=ViewPass();
        pass.second=second;pass.work=work;pass.framing=framing;
    }
    bool supported(IMaterialSystem *system)const{
        static const bool disabled=CommandLine()->FindParm("-sfm_backbuffer_views")!=0;
        // Target creation takes effect at once, ahead of any queued commands.
        return !disabled && filmResolve.ready && GetTickCount64()>=retryAt &&
            system->GetThreadMode()==MATERIAL_SINGLE_THREADED;
    }
    void layout(const EditorRequest &request,bool camera,float aspect){
        count=0;
        if(request.still){
            auto framing=CameraFraming(request.stillWidth,request.stillHeight,aspect);
            framing.still=true;
            add(request.stillSecondary,request.stillSecondary?request.secondaryWork:request.useWork,framing);
            return;
        }
        // The timeline, clip browser and handles still need a current frame
        // when a viewport is hidden behind another panel.
        auto fit=[&](const ViewSurface &surface){
            return surface.visible()?FitCameraGate(surface.width,surface.height,aspect,surface.fill):
                                     FitCameraGate(320,320,aspect,false);
        };
        const auto &a=request.surfaces[0],&b=request.surfaces[1];
        const auto primary=fit(a);
        if(!request.showSecondary){add(false,request.useWork,primary);return;}
        const auto secondary=fit(b);
        // Without a camera both views show the film's overlays on black.
        if(request.distinctViews && camera){
            add(false,request.useWork,primary);
            add(true,request.secondaryWork,secondary);
            return;
        }
        const auto joined=!b.visible()?primary:!a.visible()?secondary:JoinFraming(primary,secondary);
        // A tall and a wide filled viewport have little picture in common.
        // Draw the camera twice when one image would cost more than both.
        if(a.visible() && b.visible() && area(joined)>area(primary)+area(secondary)){
            add(false,request.useWork,primary);
            add(true,request.useWork,secondary);
            return;
        }
        add(false,sharedWork(request),joined);
        passes[0].framing.shared=true;
    }
    bool allocate(IMaterialSystem *system,bool camera){
        if(!camera)return true; // Composited on the CPU.
        bool ok=true;
        if(passes[0].framing.still){
            passes[0].film=&still;
            ok=still.fit(system,"Still",passes[0].framing.width,passes[0].framing.height);
        }else{
            still.release();
            if(count<2)slots[1].release();
            static const char *const names[]={"View0","View1"};
            for(int i=0;i<count && ok;++i){
                passes[i].film=&slots[i];
                ok=slots[i].fit(system,names[i],passes[i].framing.width,passes[i].framing.height);
            }
        }
        if(ok)return true;
        const auto &f=passes[count-1].framing;
        // Leave time for memory to be freed instead of trying on every redraw.
        // A still falls back on its own and leaves the viewports alone.
        if(!passes[0].framing.still){
            slots[0].release();slots[1].release();
            retryAt=GetTickCount64()+5000;
        }
        still.release();
        if(auto log=fopen("sfm-movie.log","a")){
            fprintf(log,"[SFM view] no targets for %dx%d, using the backbuffer size\n",f.width,f.height);
            fclose(log);
        }
        return false;
    }
};
static ViewTargets views;
