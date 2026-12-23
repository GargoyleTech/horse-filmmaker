// A recorded set owns more than the graph reachable from its controls.
// Skin, body and sequence logs in retail sessions can be referenced only
// by a channels clip. Keep their native clock and original track.
static QString duplicateSetData(QByteArray &data,const QString &shotId,const QString &setId,QMap<int,int> &copies){
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        auto guid=[&](int i){return i<0?QString():clipGuid(src[i].guid.data());};
        auto text=[](dmx::View v){return QByteArray(v.data(),int(v.size()));};
        auto name=[&](int i){return QString::fromUtf8(text(src[i].name));};
        int shot=-1,set=-1,model=-1;
        for(int i=0;i<int(src.nodes.size());++i)
            if(src[i].type=="DmeFilmClip" && guid(i)==shotId){shot=i;break;}
        if(shot<0 || setId.isEmpty())return QObject::tr("Select a model in the current shot.");
        QSet<QString> names;
        for(int a:src[shot].refs("animationSets"))if(a>=0){
            names.insert(name(a).toLower());
            int target=src[a].ref("gameModel");
            if(target<0 || guid(target)!=setId)continue;
            if(set>=0)return QObject::tr("Multiple animation sets control this model.");
            set=a;model=target;
        }
        int scene=src[shot].ref("scene");
        if(model<0 || scene<0 || src[model].type!="DmeGameModel" || src[set].type!="DmeAnimationSet")
            return QObject::tr("This model has no animation set in the shot.");
        QSet<int> dags,tracks,groups;
        QList<int> pending;pending<<scene;
        while(!pending.isEmpty()){
            int i=pending.takeLast();
            if(i<0 || dags.contains(i))continue;
            dags.insert(i);names.insert(name(i).toLower());
            for(int r:src[i].refs("children"))pending<<r;
        }
        if(!dags.contains(model))return QObject::tr("The model is outside this shot's scene.");
        for(int g:src[shot].refs("trackGroups"))if(g>=0){
            groups.insert(g);
            for(int t:src[g].refs("tracks"))if(t>=0 && src.num(t,"clipType")==0)tracks.insert(t);
        }
        QString base=name(set);
        if(base.isEmpty())base=name(model);
        if(base.isEmpty())base="model";
        // MakeElementNameUnique (datamodel/dmelement.cpp), as the pasted
        // copies in 0x725200 use: split a numeric suffix, then take one
        // past the highest index after that stem ("scout" -> "scout1").
        QString unique;
        {
            int end=base.size();
            while(end>0 && base.at(end-1).isDigit())--end;
            QString stem=base.left(end);
            bool ok=false;
            qint64 next=end<base.size()?base.mid(end).toLongLong(&ok):0;
            if(!ok)next=0;
            for(const auto &n:std::as_const(names)){
                if(!n.startsWith(stem,Qt::CaseInsensitive))continue;
                QString rest=n.mid(stem.size());
                qint64 index=0;
                if(!rest.isEmpty()){
                    index=rest.toLongLong(&ok);
                    if(!ok || index<0 || index>=INT_MAX)continue;
                }
                if(index>=next)next=index+1;
            }
            // An all-digit name too long to parse leaves no stem and no index:
            // count up from the whole name so every pass tries a new candidate.
            if(stem.isEmpty() && next==0){stem=base;next=1;}
            do{unique=next>0?stem+QString::number(next++):stem;}
            while(names.contains(unique.toLower()) && next<INT_MAX);
        }

        QSet<int> owned,rigs;
        QMap<int,QVector<int>> channels;
        pending<<set;
        for(int rig:src[shot].refs("rigs"))if(rig>=0){
            auto &entries=src[rig].refs("animSetList");
            for(int entry:entries)if(entry>=0 && src[entry].ref("animationSet")==set){
                if(entries.size()!=1)return QObject::tr("Remove the shared rig before duplicating this set.");
                rigs.insert(rig);pending<<rig;
            }
        }
        // Override parents are links into the scene. Preserve outside locks,
        // remap internal ones and never pull a second model into the copy.
        auto collect=[&](){
            while(!pending.isEmpty()){
                int i=pending.takeLast();
                if(i<0 || owned.contains(i))continue;
                const auto &node=src[i];
                auto t=node.type;
                if(i==0 || i==scene || t=="DmeTrack" || t=="DmeTrackGroup" || t=="DmeFilmClip" ||
                   t=="DmeSoundClip" || t=="DmeCamera" || t=="DmeProjectedLight" || t=="DmeGameParticleSystem" ||
                   (t=="DmeAnimationSet" && i!=set) || (t=="DmeGameModel" && i!=model) ||
                   (t=="DmeRig" && !rigs.contains(i)) || (t=="DmeChannelsClip" && !channels.contains(i)))
                    throw std::runtime_error("The model depends on another animation set, clip or scene.");
                owned.insert(i);
                for(auto &a:node.attrs){
                    if(t=="DmeChannelsClip" && a.name=="channels"){
                        for(int ch:channels[i])pending<<ch;
                        continue;
                    }
                    for(int r:a.refs){
                        if(r==-2)throw std::runtime_error("External file reference in the animation set.");
                        if(r<0)continue;
                        if(a.name=="overrideParent"){
                            if(!dags.contains(r))throw std::runtime_error("Control lock outside the current scene.");
                        }else pending<<r;
                    }
                }
            }
        };
        collect();
        for(int t:tracks)for(int clip:src[t].refs("children")){
            if(clip<0 || src[clip].type!="DmeChannelsClip")continue;
            QVector<int> members;
            for(int ch:src[clip].refs("channels"))if(ch>=0){
                int target=src[ch].ref("toElement"),from=src[ch].ref("fromElement");
                if(!owned.contains(ch) && !owned.contains(target))continue;
                if((target>=0 && !owned.contains(target)) || (from>=0 && !owned.contains(from)))
                    return QObject::tr("An animation channel connects this set to a separate driver.");
                members<<ch;
            }
            if(members.isEmpty())continue;
            channels[clip]=members;pending<<clip;
        }
        collect();

        // Only these original containers need new siblings. Reject unknown
        // inbound links instead of leaving half of a constraint connected.
        QMap<int,QSet<QByteArray>> insertions;
        QVector<int> container(int(src.nodes.size()),-1);
        QSet<int> parents,clipOwners;
        for(int i=0;i<int(src.nodes.size());++i){
            if(owned.contains(i))continue;
            const auto &e=src[i];
            for(auto &a:e.attrs)for(int r:a.refs){
                if(r<0)continue;
                if((dags.contains(r) && (a.name=="children" || a.name=="scene")) ||
                   (groups.contains(r) && a.name=="trackGroups") || (tracks.contains(r) && a.name=="tracks"))
                    container[r]=container[r]==-1?i:-2;
                if(!owned.contains(r))continue;
                if(a.name=="overrideParent" || (a.name=="presetGroups" && src[r].type=="DmePresetGroup"))continue;
                if(i==shot && ((a.name=="animationSets" && r==set) || (a.name=="rigs" && rigs.contains(r)) ||
                               a.name=="operators" || a.name=="inputs")){
                    insertions[i].insert(text(a.name));continue;
                }
                if(a.name=="children" && dags.contains(i) && e.type=="DmeDag" &&
                   (r==model || src[r].type=="DmeRigHandle" || src[r].type=="DmeDag")){
                    if(parents.contains(r))return QObject::tr("An object in the set has multiple scene parents.");
                    parents.insert(r);insertions[i].insert("children");continue;
                }
                if(a.name=="children" && tracks.contains(i) && channels.contains(r)){
                    if(clipOwners.contains(r))return QObject::tr("An animation clip is on multiple tracks.");
                    clipOwners.insert(r);insertions[i].insert("children");continue;
                }
                return QObject::tr("Cannot independently duplicate %1. Another element references %2 through %3.")
                       .arg(base,name(r),QString::fromUtf8(text(a.name)));
            }
        }
        if(!parents.contains(model) || clipOwners.size()!=channels.size())
            return QObject::tr("The animation set is missing a scene or track owner.");
        // Even a unique model can sit inside a folder used by several
        // shots. Validate only the ancestor paths that will be modified.
        for(int start:insertions.keys()){
            QSet<int> walked;
            for(int i=start;i!=shot;i=container.at(i)){
                if(i<0 || walked.contains(i))
                    return QObject::tr("A scene group or animation track has no unique parent in this shot.");
                walked.insert(i);
            }
        }

        DmxWriter out;out.import(src,data);
        QMap<int,int> remap;
        for(int i:owned){
            QByteArray label=text(src[i].name);
            if(i==set || i==model || src[i].type=="DmeRigAnimSetElements" ||
               (channels.contains(i) && name(i)==base))label=unique.toUtf8();
            remap[i]=out.add(text(src[i].type),label);
        }
        for(auto it=remap.constBegin();it!=remap.constEnd();++it){
            int i=it.key();
            const auto &node=src[i];
            for(auto &a:node.attrs){
                QByteArray value;
                if(channels.contains(i) && a.name=="channels"){
                    QVector<int> refs;
                    for(int ch:channels[i])refs<<remap.value(ch);
                    value=indexList(refs);
                }else if(a.base()==1){
                    if(a.kind==15)value+=word(int(a.count));
                    for(int ref:a.refs)value+=word(remap.value(ref,ref));
                }else if(a.kind==5)value=out.text(text(a.strings.at(0)));
                else{
                    auto next=&a+1;
                    int end=next==node.attrs.data()+node.attrs.size()?int(node.end):
                            int(next->data)-5-(next->kind>14?4:0);
                    int start=int(a.data)-(a.kind>14?4:0);
                    value=data.mid(start,end-start);
                }
                out.set(it.value(),text(a.name),a.kind,value);
            }
        }
        for(auto it=insertions.constBegin();it!=insertions.constEnd();++it)for(auto attr:it.value()){
            QVector<int> entries;
            for(int r:src[it.key()].refs(attr.constData())){
                entries<<r;
                if(owned.contains(r))entries<<remap.value(r);
            }
            out.replaceField(src,it.key(),attr.constData(),15,indexList(entries));
        }
        auto result=out.encode();
        data.swap(result);copies.swap(remap);
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
