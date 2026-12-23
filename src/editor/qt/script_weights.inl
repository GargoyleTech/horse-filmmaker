// Match CSFMAnimSetScriptContext::AddConstraint and CreateWeightChannels.
// The control belongs to the constrained set, even when its target is a
// different model, light or camera. Its log drives targetWeight directly.
static QString writeScriptWeights(SessionFile::DmxWriter &doc,const dmx::Document &src,int shot,int owner,
        int control,const ScriptConstraint &spec,const QVector<int> &dags,const QVector<int> &targets,QVector<int> &members){
    using namespace SessionFile;
    auto name=[&](int i){return QByteArray(src[i].name.data(),int(src[i].name.size()));};
    int root=src[owner].ref("rootControlGroup");
    int original=int(src.nodes.size());
    auto group=[&](QByteArray label){
        int id=doc.add("DmeControlGroup",label);
        for(auto key:{"visible","snappable","selectable"})doc.set(id,key,4,flag(true));
        return id;
    };
    if(root<0){
        root=group("rootGroup");
        doc.replaceField(src,owner,"rootControlGroup",1,word(root));
    }
    // The default path follows the transform control's referring group.
    // Explicit paths can include arbitrarily nested existing groups.
    auto search=[&](int parent,const QByteArray &label,int member){
        if(parent<0 || parent>=original)return -1;
        QSet<int> seen;QList<int> todo;todo<<parent;
        while(!todo.isEmpty()){
            int g=todo.takeFirst();
            if(g<0 || seen.contains(g))continue;
            seen<<g;
            if(member==-2){
                if(clipGuid(src[g].guid.data())==spec.groupId)return g;
            }else if(member>=0){
                for(int c:src[g].refs("controls"))if(c==member)return g;
            }else if(g!=parent && name(g).toLower()==label.toLower())return g;
            for(int c:src[g].refs("children"))if(c>=0)todo<<c;
        }
        return -1;
    };
    int inherited=-1;
    QString path=spec.group;
    if(!spec.groupId.isEmpty())path.clear();
    else if(!path.isEmpty())path+="/"+QString::fromUtf8(spec.name);
    else{
        inherited=control>=0?search(root,{},control):-1;
        if(inherited<0)path=QString::fromUtf8(spec.name);
    }
    auto parts=path.replace('\\','/').split('/',Qt::SkipEmptyParts);
    if(parts.size()>62)return QObject::tr("Constraint group path is too deep.");
    int folder=inherited>=0?inherited:spec.groupId.isEmpty()?root:search(root,{},-2);
    if(folder<0)return QObject::tr("The weight group belongs to a different animation set.");
    for(const auto &part:parts){
        auto label=part.toUtf8();
        int next=search(folder,label,-1);
        if(next<0){
            next=group(label);
            if(folder<original)doc.appendRefs(src,folder,"children",QVector<int>()<<next);
            else{
                doc.set(folder,"children",15,refs({next}));
                doc.set(folder,"controls",15,refs({}));
            }
        }
        folder=next;
    }

    QSet<int> existing;
    QSet<QByteArray> names;
    for(int c:src[owner].refs("controls"))if(c>=0){existing<<c;names<<name(c).toLower();}
    ChannelWriter writer(doc,name(owner));
    for(int i=0;i<targets.size();++i){
        auto prefix=spec.name+" - "+name(dags[i]);
        auto label=(prefix+" weight").left(255);
        if(names.contains(label.toLower()))
            return QObject::tr("Duplicate constraint weight name. Specify a distinct constraint name.");
        names<<label.toLower();
        writer.scalar(targets[i],"targetWeight",label,spec.weight,spec.weight);
        doc.rename(writer.channels.last(),(prefix+" targetWeight").left(255));
    }
    members+=writer.controls;members+=writer.channels;
    doc.appendRefs(src,owner,"controls",writer.controls);
    if(folder<original)doc.appendRefs(src,folder,"controls",writer.controls);
    else{
        doc.set(folder,"children",15,refs({}));
        doc.set(folder,"controls",15,indexList(writer.controls));
    }

    // Prefer the channels clip containing the slave's transform controls.
    // Never add channels to an animation clip shared with a different shot.
    QSet<int> shared;
    for(int i=0;i<original;++i)if(i!=shot && src[i].type=="DmeFilmClip"){
        for(int g:src[i].refs("trackGroups"))if(g>=0)
            for(int t:src[g].refs("tracks"))if(t>=0)
                for(int clip:src[t].refs("children"))if(clip>=0)shared<<clip;
    }
    int dest=-1,score=0;
    for(int g:src[shot].refs("trackGroups"))if(g>=0 && !src.num(g,"mute"))
        for(int t:src[g].refs("tracks"))if(t>=0 && !src.num(t,"mute"))
            for(int clip:src[t].refs("children"))if(clip>=0 && src[clip].type=="DmeChannelsClip" &&
                                                     !shared.contains(clip) && !src.num(clip,"mute")){
                for(int ch:src[clip].refs("channels"))if(ch>=0){
                    int c=src[ch].ref("fromElement");
                    int rank=c>=0 && c==control?2:existing.contains(c)?1:0;
                    if(rank>score){score=rank;dest=clip;}
                }
            }
    if(dest>=0)doc.appendRefs(src,dest,"channels",writer.channels);
    else{
        int tf=src[shot].ref("timeFrame");
        if(tf<0)return QObject::tr("Missing shot time frame.");
        double scale=src.num(tf,"scale",1),offset=src.num(tf,"offset"),duration=src.num(tf,"duration");
        double lo=(offset-50000)*scale,hi=(offset+duration+50000)*scale;
        if(!(duration>0 && scale>0 && lo>INT_MIN && hi<INT_MAX && hi-lo>1 && hi-lo<INT_MAX-1))
            return QObject::tr("Unsupported constraint shot timing.");
        int first=qRound(lo),clip=writer.channelClip(first,qRound(hi)-first,first);
        doc.appendRefs(src,shot,"trackGroups",QVector<int>()<<channelTrack(doc,QVector<int>()<<clip));
    }
    return {};
}
