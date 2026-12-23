namespace SessionFile {
static int appendOverlayFx(DmxWriter &out,int start,int duration,QByteArray path,
                           QByteArray name="materialOverlay",QByteArray guid=QUuid::createUuid().toRfc4122()){
    const int clip=out.add("DmeMaterialOverlayFXClip",name,guid);
    const int time=out.add("DmeTimeFrame","unnamed");
    out.set(time,"start",7,word(start));
    out.set(time,"duration",7,word(duration));
    out.set(time,"offset",7,word(0));
    out.set(time,"scale",3,real(1));
    out.set(clip,"timeFrame",1,word(time));
    out.set(clip,"mute",4,flag(false));
    out.set(clip,"trackGroups",15,refs({}));
    out.set(clip,"displayScale",3,real(1));
    out.set(clip,"color",8,word(0));
    out.set(clip,"text",5,out.text(""));
    out.set(clip,"material",5,out.text(path));
    out.set(clip,"overlaycolor",8,QByteArray(4,char(255)));
    out.set(clip,"fullscreen",4,flag(true));
    out.set(clip,"useSubRect",4,flag(false));
    out.set(clip,"movementSpeed",3,real(0));
    out.set(clip,"width",2,word(1));
    out.set(clip,"height",2,word(1));
    return clip;
}

// SetOverlay changes only the material of an existing effect. Surplus
// materials divide the last selected shot without moving the following cut.
static QByteArray setShotOverlays(const QByteArray &before,const QStringList &ids,
                                   const QStringList &materials,int alpha,QStringList &created){
    created.clear();
    if(ids.isEmpty() || (alpha<0 && materials.isEmpty()))return before;
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    int film=src[0].ref("activeClip"),group=film<0?-1:src[film].ref("subClipTrackGroup"),track=-1;
    if(group>=0)for(int t:src[group].refs("tracks"))if(t>=0 && src.num(t,"clipType")==3){
        if(track>=0)throw std::runtime_error("Multiple picture tracks.");
        track=t;
    }
    TrackOwners owners(src);
    if(track<0 || owners.placements[group]!=1 || owners.placements[track]!=1)
        throw std::runtime_error("Missing or shared picture track.");
    auto list=src[track].find("children");
    if(!list || list->kind!=15 || !list->strings.empty())throw std::runtime_error("Unsupported picture track.");
    QMap<int,int> uses;
    for(const auto &node:src.nodes)if(node.type=="DmeFilmClip")++uses[node.ref("materialOverlay")];
    auto children=src[track].refs("children");
    // Retail GenerateUniqueName("shot",pTrack->GetClips()) sees only this
    // track, including each overflow clip it has already added.
    QStringList siblings;
    for(int child:children)if(child>=0)siblings<<QString::fromUtf8(src[child].name.data(),int(src[child].name.size()));
    QList<int> shots;
    for(int id:children)if(id>=0 && ids.contains(clipGuid(src[id].guid.data()))){
        if(src[id].type!="DmeFilmClip" || owners.placements[id]!=1 || src[id].ref("timeFrame")<0)
            throw std::runtime_error("Shared or invalid shot.");
        shots<<id;
    }
    if(shots.size()!=ids.size())throw std::runtime_error("Shot selection changed.");
    auto start=[&](int id){return int(src.num(src[id].ref("timeFrame"),"start"));};
    std::stable_sort(shots.begin(),shots.end(),[&](int a,int b){return start(a)<start(b);});
    DmxWriter out;out.import(src,before);
    int extras=alpha<0?qMax(0,int(materials.size()-ids.size())):0;
    bool changed=false;
    for(int i=0;i<shots.size();++i){
        int id=shots[i],fx=src[id].ref("materialOverlay"),tf=src[id].ref("timeFrame");
        auto attr=src[id].find("materialOverlay");
        if(attr && (attr->kind!=1 || !attr->strings.empty()))throw std::runtime_error("External overlay.");
        if(fx>=0 && (uses[fx]!=1 || owners.placements[fx] || src[fx].type!="DmeMaterialOverlayFXClip"))
            throw std::runtime_error("Shared or unsupported overlay.");
        if(alpha>=0){
            if(fx<0)continue;
            auto bytes=word(int(src.num(fx,"overlaycolor",-1)));
            if(uchar(bytes.at(3))==alpha)continue;
            bytes[3]=char(alpha);
            out.replaceField(src,fx,"overlaycolor",8,bytes);
            changed=true;
            continue;
        }
        int duration=int(src.num(tf,"duration")),count=id==shots.last()?extras+1:1;
        if(duration<count || qint64(start(id))+duration>=INT_MAX)
            throw std::runtime_error("Shot range cannot fit the selected overlays.");
        // OnMaterialAssetDropped_2ccfc0 gives each piece duration/(n+1),
        // rounded by DmeTime_t::operator/=, and the remainder to the final
        // new clip. Fall back to even cuts if that would leave it empty.
        const int piece=int(std::floor(float(duration)/float(count)+.5f));
        const bool retailCuts=piece>=1 && qint64(piece)*(count-1)<duration;
        auto cut=[&](int k){
            if(k>=count)return duration;
            return retailCuts?piece*k:int((qint64(duration)*k+count/2)/count);
        };
        auto path=materials[qMin(i,int(materials.size())-1)].toUtf8();
        if(fx>=0)out.replaceField(src,fx,"material",5,out.text(path));
        else out.replaceField(src,id,"materialOverlay",1,word(appendOverlayFx(out,0,cut(1),path)));
        changed=true;
        if(count==1)continue;
        if(owners.timing[tf]!=1)throw std::runtime_error("Cannot split a shared shot clock.");
        out.replaceField(src,tf,"duration",7,word(cut(1)));
        QByteArray refsList=word(int(children.size())+extras);
        for(int child:children){
            refsList+=word(child);
            if(child!=id)continue;
            for(int j=1;j<count;++j){
                const QString name=uniqueClipName(QStringLiteral("shot"),siblings);
                siblings<<name;
                auto guid=QUuid::createUuid().toRfc4122();
                refsList+=word(appendBlackSlug(out,start(id)+cut(j),cut(j+1)-cut(j),guid,name.toUtf8(),materials[i+j].toUtf8()));
                created<<clipGuid(guid.constData());
            }
        }
        out.replaceField(src,track,"children",15,refsList);
    }
    return changed?out.encode():before;
}
}
