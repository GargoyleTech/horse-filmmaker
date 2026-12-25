// Sprites share movie model visibility and the client leaf system, but they
// have no studio header or bone palette. The TF client computes billboard axes
// separately for each view and owns glow occlusion through the query handle.
struct MovieSprite final : CDefaultClientRenderable {
    DmElementHandle_t key;
    std::string path;
    const model_t *model;
    CBaseHandle handle;
    matrix3x4_t world;
    Vector origin,extent;
    QAngle angles;
    Color color;
    float scale=0,frame=0,radius=0;
    int mode=0,fx=0,query=0;
    bool seen=false;
    MovieSprite(CDmeGameSprite *s,const model_t *m):key(s->GetHandle()),path(s->GetModelName()),model(m){}
    ~MovieSprite(){
        if(RenderHandle()!=INVALID_CLIENT_RENDER_HANDLE || handle.IsValid())owner->RemoveClientRenderable(this);
    }
    void SetRefEHandle(const CBaseHandle &h) override {handle=h;}
    const CBaseHandle &GetRefEHandle()const override {return handle;}
    const Vector &GetRenderOrigin() override {return origin;}
    const QAngle &GetRenderAngles() override {return angles;}
    const matrix3x4_t &RenderableToWorldTransform() override {return world;}
    bool ShouldDraw() override {return true;}
    const model_t *GetModel()const override {return model;}
    void GetRenderBounds(Vector &a,Vector &b) override {a=-extent;b=extent;}
    void GetRenderBoundsWorldspace(Vector &a,Vector &b) override {a=origin-extent;b=origin+extent;}
    bool ShouldReceiveProjectedTextures(int) override {return false;}
    int DrawModel(int,const RenderableInstance_t &) override {
        return owner->DrawSprite(this,scale,frame,mode,fx,color,radius,&query)?1:0;
    }
    void sample(CDmeGameSprite *s){
        s->GetAbsTransform(world);MatrixAngles(world,angles,origin);
        frame=s->GetFrame();scale=s->GetScale();radius=s->GetProxyRadius();
        mode=s->GetRenderMode();fx=s->GetRenderFX();color=s->GetColor();
        if(mode<0 || mode>=kRenderNone || mode==kRenderEnvironmental || fx<0 || fx>kRenderFxMax ||
           !std::isfinite(scale) || !std::isfinite(radius) || !(frame>INT_MIN && frame<INT_MAX) ||
           !origin.IsValid() || !angles.IsValid())return;
        // Sprite models have zero bounds in the engine. Allow for an
        // off-centre origin and for the axes to rotate with the camera.
        float w=float(info->GetModelSpriteWidth(model)),h=float(info->GetModelSpriteHeight(model));
        float r=std::sqrt(w*w+h*h)*(scale>0?scale:1.f);
        if(!std::isfinite(r))return;
        r=MAX(1.f,MAX(r,radius));extent.Init(r,r,r);
        if(RenderHandle()==INVALID_CLIENT_RENDER_HANDLE)
            owner->AddClientRenderable(this,false,RENDERABLE_IS_TRANSLUCENT,RENDERABLE_MODEL_ENTITY);
        else owner->MarkClientRenderableDirty(this);
        seen=RenderHandle()!=INVALID_CLIENT_RENDER_HANDLE;
    }
};
std::vector<MovieSprite*> sprites;
static void SampleMovieSprites(const SfmMovieFrame &frame){
    for(auto p:sprites)p->seen=false;
    for(int i=0;i<frame.spriteCount;++i){
        auto s=frame.sprites[i];
        auto path=s?s->GetModelName():nullptr;
        if(!path || !*path)continue;
#ifdef SFM_QT_EDITOR
        if(!QtVisible(int(s->GetHandle())))continue;
#endif
        MovieSprite *p=nullptr;
        for(auto old:sprites)if(old->key==s->GetHandle() && old->path==path){p=old;break;}
        if(!p){
            auto ext=strrchr(path,'.');
            if(!ext || *path=='*' || (_stricmp(ext,".vmt") && _stricmp(ext,".spr") &&
               _stricmp(ext,".avi") && _stricmp(ext,".bik")))continue;
            auto model=info->FindOrLoadModel(path);
            if(!model || info->GetModelType(model)!=mod_sprite || !info->GetModelExtraData(model))continue;
            p=new MovieSprite(s,model);sprites.push_back(p);
        }
        p->sample(s);
    }
    sprites.erase(std::remove_if(sprites.begin(),sprites.end(),[](MovieSprite *p){
        if(p->seen)return false;
        delete p;return true;
    }),sprites.end());
}
