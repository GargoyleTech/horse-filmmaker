namespace SessionFile {
// CDmeFilmClip::SetOverlay and CreateSlugClip (movieobjects/dmeclip.cpp).
static int appendBlackSlug(DmxWriter &out,int start,int duration,QByteArray guid,
    QByteArray name="slug",QByteArray material="vgui/black",QByteArray text={}){
    if(duration<=0 || qint64(start)+duration>=INT_MAX || guid.size()!=16)
        throw std::runtime_error("Invalid black clip range or identifier.");
    int shot=out.add("DmeFilmClip",name,guid);
    int fx=out.add("DmeMaterialOverlayFXClip","materialOverlay");
    int marks=out.add("DmeBookmarkSet","Default Set");
    for(int id:{shot,fx}){
        int time=out.add("DmeTimeFrame","timeframe");
        out.set(time,"start",7,word(id==shot?start:0));
        out.set(time,"duration",7,word(duration));
        out.set(time,"offset",7,word(0));
        out.set(time,"scale",3,real(1));
        out.set(id,"timeFrame",1,word(time));
        out.set(id,"trackGroups",15,refs({}));
        out.set(id,"color",8,word(id==shot && name=="slug"?INT_MIN:0));
        out.set(id,"text",5,out.text(id==shot?text:QByteArray()));
        out.set(id,"mute",4,flag(false));
        out.set(id,"displayScale",3,real(1));
    }
    out.set(shot,"materialOverlay",1,word(fx));
    out.set(shot,"camera",1,word(-1));
    out.set(shot,"scene",1,word(-1));
    out.set(shot,"subClipTrackGroup",1,word(-1));
    out.set(shot,"bookmarkSets",15,refs({marks}));
    out.set(shot,"activeBookmarkSet",2,word(0));
    out.set(shot,"volume",3,real(1));
    out.set(shot,"animationSets",15,refs({}));
    out.set(marks,"bookmarks",15,refs({}));
    out.set(fx,"material",5,out.text(material));
    out.set(fx,"overlaycolor",8,QByteArray(4,char(255)));
    out.set(fx,"fullscreen",4,flag(true));
    out.set(fx,"useSubRect",4,flag(false));
    out.set(fx,"movementSpeed",3,real(0));
    out.set(fx,"width",2,word(1));
    out.set(fx,"height",2,word(1));
    return shot;
}

// Gap commands use the film's child clock and exact neighbouring cut ticks.
enum GapOp { CloseGap, GapSlug, GapShot };
static QByteArray editFilmGap(const QByteArray &before,int elapsedTick,int op,QByteArray guid){
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    int film=src[0].ref("activeClip");
    if(film<0 || src[film].type!="DmeFilmClip")throw std::runtime_error("Missing movie.");
    int group=src[film].ref("subClipTrackGroup"),time=src[film].ref("timeFrame"),track=-1;
    if(group<0 || time<0)throw std::runtime_error("Missing picture track or movie clock.");
    for(int id:src[group].refs("tracks"))if(id>=0 && src.num(id,"clipType")==3){
        if(track>=0)throw std::runtime_error("Multiple picture tracks.");
        track=id;
    }
    TrackOwners owners(src);
    if(track<0 || owners.placements[group]!=1 || owners.placements[track]!=1)
        throw std::runtime_error("Missing or shared picture track.");
    auto children=src[track].find("children");
    if(!children || children->kind!=15 || !children->strings.empty())
        throw std::runtime_error("Unsupported picture track references.");
    float scale=float(src.num(time,"scale",1));
    auto media=[&](qint64 elapsed){
        double t=std::floor(float(elapsed+qint64(src.num(time,"offset")))*scale+.5f);
        if(!(scale>0 && t>-INT_MAX && t<INT_MAX))throw std::runtime_error("Invalid movie clock.");
        return qint64(t);
    };
    qint64 at=media(elapsedTick);
    qint64 left=media(0),right=media(qint64(src.num(time,"duration"))),last=INT_MIN;
    QVector<int> order;
    int insert=0;
    for(int id:children->refs){
        if(id<0 || src[id].type!="DmeFilmClip")throw std::runtime_error("Invalid picture clip.");
        int tf=src[id].ref("timeFrame");
        if(tf<0)throw std::runtime_error("Missing shot timing.");
        qint64 start=qint64(src.num(tf,"start")),end=start+qint64(src.num(tf,"duration"));
        if(start<last || end<=start || end>=INT_MAX)throw std::runtime_error("Resolve overlapping or unordered shots first.");
        if(at>=start && at<end)throw std::runtime_error("Choose an empty gap on the picture track.");
        if(end<=at){left=qMax(left,end);++insert;}else right=qMin(right,start);
        last=end;order<<id;
    }
    qint64 length=right-left;
    if(at<left || at>=right || length>=INT_MAX)throw std::runtime_error("Choose a gap within the movie.");
    DmxWriter out;out.import(src,before);
    if(op==CloseGap){
        // Retail RemoveEmptyGap shifts only later clips on this film track.
        if(insert>=order.size())throw std::runtime_error("No later shot to move.");
        for(int j=insert;j<order.size();++j){
            int id=order[j],tf=src[id].ref("timeFrame");
            if(owners.timing[tf]!=1 || owners.placements[id]!=1)
                throw std::runtime_error("A later shot has shared timing.");
            out.replaceField(src,tf,"start",7,word(int(qint64(src.num(tf,"start"))-length)));
        }
    }else{
        // AddNewFilmClip 0x17e9e0 names the clip after the previous shot,
        // or "shot1" when the gap opens the track; duplicates are allowed.
        QString name=insert>0?QString::fromUtf8(src[order[insert-1]].name.data(),int(src[order[insert-1]].name.size())):QStringLiteral("shot1");
        if(name.isEmpty())name=QStringLiteral("shot1");
        if(op!=GapSlug && name==QLatin1String("slug")){
            // x64 finds slugs by name (black frames, no Create Camera): a new
            // shot after a slug takes the first unused shotN instead.
            QSet<QString> names;
            for(int id:order)names.insert(QString::fromUtf8(src[id].name.data(),int(src[id].name.size())).toLower());
            int n=1;while(names.contains("shot"+QString::number(n)))++n;
            name="shot"+QString::number(n);
        }
        int id=op==GapSlug?appendBlackSlug(out,int(left),int(length),guid):
            appendBlankShot(out,name,int(left),int(length));
        order.insert(insert,id);
        QByteArray list=word(int(order.size()));for(int item:order)list+=word(item);
        out.replaceField(src,track,"children",15,list);
    }
    return out.encode();
}

// CQVMTPickerDialogHelper::AddOverlayToTrackWithDialogAccepted
// (dialogs_qt/vmthelper_add.cpp). Each material becomes a film clip named after
// its file, with the overlay and clip text set to the material path. The
// first starts at the shot under the head, or after the previous shot. Every
// clip calls CDmeTrack::InsertSpaceInFilmTrack, which moves the first
// intersecting shot and all later shots right by the overlap.
static QByteArray addOverlayClips(const QByteArray &before,int elapsedTick,int span,
                                  const QStringList &materials,QStringList &created){
    created.clear();
    if(span<=0 || materials.isEmpty())return before;
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    int film=src[0].ref("activeClip");
    if(film<0 || src[film].type!="DmeFilmClip")throw std::runtime_error("Missing movie.");
    int group=src[film].ref("subClipTrackGroup"),time=src[film].ref("timeFrame"),track=-1;
    if(group<0 || time<0)throw std::runtime_error("Missing picture track or movie clock.");
    for(int id:src[group].refs("tracks"))if(id>=0 && src.num(id,"clipType")==3){
        if(track>=0)throw std::runtime_error("Multiple picture tracks.");
        track=id;
    }
    TrackOwners owners(src);
    if(track<0 || owners.placements[group]!=1 || owners.placements[track]!=1)
        throw std::runtime_error("Missing or shared picture track.");
    auto children=src[track].find("children");
    if(!children || children->kind!=15 || !children->strings.empty())
        throw std::runtime_error("Unsupported picture track references.");
    float scale=float(src.num(time,"scale",1));
    auto media=[&](qint64 elapsed){
        double t=std::floor(float(elapsed+qint64(src.num(time,"offset")))*scale+.5f);
        if(!(scale>0 && t>-INT_MAX && t<INT_MAX))throw std::runtime_error("Invalid movie clock.");
        return qint64(t);
    };
    struct Item { qint64 start,end; int id,tf; };
    QVector<Item> items;
    qint64 at=media(elapsedTick),last=INT_MIN,start=media(0);
    bool inside=false;
    for(int id:children->refs){
        if(id<0 || src[id].type!="DmeFilmClip")throw std::runtime_error("Invalid picture clip.");
        int tf=src[id].ref("timeFrame");
        if(tf<0)throw std::runtime_error("Missing shot timing.");
        qint64 a=qint64(src.num(tf,"start")),b=a+qint64(src.num(tf,"duration"));
        if(a<last || b<=a || b>=INT_MAX)throw std::runtime_error("Resolve overlapping or unordered shots first.");
        items.push_back({a,b,id,tf});last=b;
    }
    // FindFilmClipAtTime, then FindAdjacentFilmClips for the previous end.
    for(const auto &item:items)if(at>=item.start && at<item.end){start=item.start;inside=true;break;}
    if(!inside)for(const auto &item:items)if(at>=item.end)start=item.end;
    DmxWriter out;out.import(src,before);
    for(const auto &material:materials){
        const auto path=material.toUtf8();
        if(path.isEmpty())continue;
        qint64 end=start+span;
        for(int i=0;i<items.size();++i){
            if(start<items[i].end && end>=items[i].start){
                qint64 dt=end-items[i].start;
                for(int j=i;j<items.size();++j){items[j].start+=dt;items[j].end+=dt;}
                break;
            }
            if(end<=items[i].start)break;
        }
        if(end>=INT_MAX || (!items.isEmpty() && items.last().end>=INT_MAX))
            throw std::runtime_error("The new clips exceed the session time limit.");
        const auto guid=QUuid::createUuid().toRfc4122();
        const auto base=QFileInfo(material).completeBaseName().toUtf8();
        int clip=appendBlackSlug(out,int(start),span,guid,base.isEmpty()?path:base,path,path);
        Item added{start,end,clip,-1};
        int slot=0;
        while(slot<items.size() && items[slot].start<start)++slot;
        items.insert(slot,added);
        created<<clipGuid(guid.constData());
        start=end;
    }
    if(created.isEmpty())return before;
    QByteArray list=word(int(items.size()));
    for(const auto &item:items){
        list+=word(item.id);
        if(item.tf<0)continue;
        if(item.start==qint64(src.num(item.tf,"start")))continue;
        if(owners.timing[item.tf]!=1 || owners.placements[item.id]!=1)
            throw std::runtime_error("A later shot has shared timing.");
        out.replaceField(src,item.tf,"start",7,word(int(item.start)));
    }
    out.replaceField(src,track,"children",15,list);
    // x64: extend an unscaled movie so the moved shots stay reachable, as the
    // ripple writer does. Retail leaves the movie duration unchanged.
    if(scale==1 && !items.isEmpty()){
        const qint64 offset=qint64(src.num(time,"offset")),length=qint64(src.num(time,"duration"));
        if(items.last().end-offset>length){
            const qint64 grown=items.last().end-offset;
            if(grown>=INT_MAX || qint64(src.num(time,"start"))+grown>=INT_MAX)
                throw std::runtime_error("The new clips exceed the session time limit.");
            out.replaceField(src,time,"duration",7,word(int(grown)));
        }
    }
    return out.encode();
}
}
