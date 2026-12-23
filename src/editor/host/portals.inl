// Recorded portals are DmeGamePortal children of a recorded DmeGameModel (both
// the legacy moviedoc and the Qt take writer use this layout). They go to the
// client's shared portal renderer, CPortalRender::HandlePortalPlaybackMessage in
// src/games/common, through the same "portals" tool message the legacy
// CMovieDoc::UpdateGamePortalState sends, so they render the same in every game.
// The message replaces the client's whole set of playback portals: an empty one
// removes them. Nothing is sent while no portal was ever shown.
// Included by models.cpp inside its anonymous namespace (needs MovieModel, active).
struct MoviePortal {
    CDmeGamePortal *portal;
    CDmeGameModel *model;
    IClientRenderable *renderable;
    matrix3x4_t toWorld;
};
std::vector<MoviePortal> moviePortals;
bool moviePortalsShown=false;
static void PostMoviePortals(IClientTools *client,const SfmMovieFrame &frame){
    moviePortals.clear();
    for(int i=0;i<frame.modelCount;++i){
        auto g=frame.models[i];
        int children=g?g->GetChildCount():0;
        if(!children)continue;
#ifdef SFM_QT_EDITOR
        if(!QtVisible(int(g->GetHandle())))continue;
#endif
        for(int c=0;c<children;++c){
            auto p=CastElement<CDmeGamePortal>(g->GetChild(c));
            if(!p || !p->IsVisible())continue;
            MoviePortal s{p,g,nullptr,{}};
            p->GetAbsTransform(s.toWorld);
            bool finite=true;
            for(int r=0;r<3;++r)for(int k=0;k<4;++k)finite=finite && std::isfinite(s.toWorld[r][k]);
            if(!finite)continue;
            // Material proxies (PortalStatic, PortalOpenAmount) find the
            // portal through the puppet that draws the recorded portal model.
            for(auto m:active)if(m->seen && m->key==g->GetHandle()){s.renderable=m;break;}
            moviePortals.push_back(s);
        }
    }
    if(moviePortals.empty() && !moviePortalsShown)return;
    KeyValues::AutoDelete msg(new KeyValues("portals"));
    for(auto &s:moviePortals){
        auto p=s.portal;
        // Recorded ids are client entity indices, which repeat across takes.
        // Key each portal by its element and resolve the link inside the
        // frame, preferring a portal recorded in the same take group.
        int linked=-1;
        const int want=p->m_nLinkedPortalId.Get();
        if(want>=0){
            for(auto &o:moviePortals){
                if(o.portal==p || o.portal->m_nPortalId.Get()!=want)continue;
                if(linked<0 || o.model->GetParent()==s.model->GetParent())linked=int(o.portal->GetHandle());
                if(o.model->GetParent()==s.model->GetParent())break;
            }
        }
        auto kv=msg->CreateNewKey();
        kv->SetFloat("openAmount",p->m_flOpenAmount.Get());
        kv->SetFloat("staticAmount",p->m_flStaticAmount.Get());
        kv->SetFloat("secondaryStaticAmount",p->m_flSecondaryStaticAmount.Get());
        kv->SetInt("portalId",int(p->GetHandle()));
        kv->SetInt("linkedPortalId",linked);
        kv->SetBool("isPortal2",p->m_bIsPortal2.Get());
        kv->SetPtr("portalToWorld",&s.toWorld);
        kv->SetPtr("clientRenderable",s.renderable);
        // Older recordings have no size or type; the client then uses the
        // Portal 2 size and look.
        if(p->HasAttribute("halfWidth",AT_FLOAT) && p->HasAttribute("halfHeight",AT_FLOAT)){
            float w=p->GetValue<float>("halfWidth"),h=p->GetValue<float>("halfHeight");
            if(std::isfinite(w) && std::isfinite(h) && w>0 && h>0){kv->SetFloat("halfWidth",w);kv->SetFloat("halfHeight",h);}
        }
        if(p->HasAttribute("portalType",AT_STRING)){
            const char *type=p->GetValueString("portalType");
            if(type && *type)kv->SetString("portalType",type);
        }
    }
    client->PostToolMessage(msg);
    moviePortalsShown=!moviePortals.empty();
}
static void ClearMoviePortals(IClientTools *client){
    moviePortals.clear();
    if(!moviePortalsShown || !client)return;
    KeyValues::AutoDelete msg(new KeyValues("portals"));
    client->PostToolMessage(msg);
    moviePortalsShown=false;
}
