// Session-owned rigs keep their native identity across edits and undo.
// Only detach a self-contained rig whose channels have separate ownership
// from its original skeleton. A shared control must never be pruned.
struct Saved {
    State rig;
    QString rigGuid;
    void *owner=nullptr;
    QSet<int> owned;
    QMap<QString,TransformData> handles;
    QMap<QString,Motion> tracks;
    QMap<QString,Curve> scalars;
    QMap<QString,ControlFolder> folders;
    SampleMasks masks;
    bool detached=false;
};
static QMap<QString,Saved> savedRigs;
static QStringList detachedIds(){
    QStringList result;
    for(auto i=savedRigs.constBegin();i!=savedRigs.constEnd();++i)if(i->detached)result<<i.key();
    return result;
}
static QString prune(QByteArray &data,const QString &omitBiped){
    QSet<int> gone;
    for(auto it=savedRigs.cbegin();it!=savedRigs.cend();++it)
        if(it->detached || (!omitBiped.isEmpty() && it.key()==omitBiped))gone.unite(it->owned);
    if(gone.isEmpty())return {};
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        SessionFile::DmxWriter out;out.import(src,data);out.eraseElements(src,gone);
        data=out.encode();return {};
    }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
}
static bool bindSaved(const QString &id,Saved &entry,const dmx::Document &doc){
    auto &r=entry.rig;
    if(!layout(id,addedModels,r).isEmpty())return false;
    auto guid=[&](int i){return i<0?QString():clipGuid(doc[i].guid.data());};
    int shot=-1,model=-1;
    for(int i=0;i<int(doc.nodes.size());++i){
        if(doc[i].type=="DmeFilmClip" && guid(i)==r.shot)shot=i;
        if(doc[i].type=="DmeGameModel" && guid(i)==id)model=i;
    }
    if(shot<0 || model<0)return false;
    int set=-1,rig=-1,list=-1;
    for(int i:doc[shot].refs("animationSets"))if(i>=0 && doc[i].ref("gameModel")==model)set=i;
    if(set<0)return false;
    for(int i:doc[shot].refs("rigs"))if(i>=0 && doc[i].type=="DmeRig" && doc[i].name=="rig_biped_simple"){
        auto &entries=doc[i].refs("animSetList");
        if(entries.size()!=1 || entries[0]<0 || doc[entries[0]].ref("animationSet")!=set)continue;
        if(rig>=0)return false;
        rig=i;list=entries[0];
    }
    if(rig<0)return false;
    entry.rigGuid=guid(rig);
    auto &own=entry.owned;own<<rig<<list;
    QSet<int> channels,controls,operators,handles,groups;
    QMap<QByteArray,int> byName;
    QMap<int,int> goals,iks,rotations;
    QMap<QByteArray,int> helpers,rolls;
    QSet<int> expressions,values;
    for(int i:doc[list].refs("elementList")){
        if(i<0 || own.contains(i))return false;
        const auto &e=doc[i];own<<i;
        if(e.type=="DmeChannel")channels<<i;
        else if(e.type=="DmeTransformControl")controls<<i;
        else if(e.type=="DmeControlGroup")groups<<i;
        else if(e.type=="DmeDag"){
            if(e.ref("transform")<0)return false;
            helpers[QByteArray(e.name.data(),int(e.name.size()))]=i;own<<e.ref("transform");
        }else if(e.type=="DmElement"){
            if(e.ref("channel")>=0){
                controls<<i;rolls[QByteArray(e.name.data(),int(e.name.size()))]=i;
            }else if(e.ref("gameModel")==model)values<<i;
            else return false;
        }else if(e.type=="DmeExpressionOperator")expressions<<i;
        else if(e.type=="DmeRigRotationConstraintOperator"){
            int slave=e.ref("slave");if(slave<0)return false;
            operators<<i;own<<slave;rotations[doc[slave].ref("target")]=i;
        }else if(e.type=="DmeRigHandle"){
            if(e.ref("transform")<0)return false;
            handles<<i;own<<e.ref("transform");
            byName[QByteArray(e.name.data(),int(e.name.size()))]=i;
        }else if(e.type=="DmeRigParentConstraintOperator" || e.type=="DmeRigOrientConstraintOperator" ||
                 e.type=="DmeRigIKConstraintOperator"){
            operators<<i;
            int target=e.ref("targets");
            if(target<0 || e.refs("targets").size()!=1 || e.ref("slave")<0)return false;
            own<<target<<e.ref("slave");
            int h=doc[target].ref("target");
            if(e.type=="DmeRigIKConstraintOperator"){
                iks[h]=i;
                for(auto field:{"startJoint","midJoint","endJoint"}){
                    if(e.ref(field)<0)return false;
                    own<<e.ref(field);
                }
            }else goals[h]=i;
        }else return false;
    }
    int n=r.parts.size();
    if(byName.size()!=n || handles.size()!=n || controls.size()!=n+rolls.size() || iks.size()!=4 ||
       helpers.size()!=4*rolls.size() || rotations.size()!=2*rolls.size() ||
       expressions.size()!=rotations.size() || values.size()!=rolls.size() ||
       goals.size()+iks.size()+rotations.size()!=operators.size())return false;
    for(int c:channels){
        auto &e=doc[c];int log=e.ref("log"),from=e.ref("fromElement");
        if(log<0 && doc.num(c,"mode")==1 && own.contains(from) && own.contains(e.ref("toElement")))continue;
        if(log<0 || from<0 || doc[log].refs("layers").size()!=1 || doc[log].ref("layers")<0)return false;
        own<<log<<doc[log].ref("layers");
        if(!controls.contains(from)){
            if(doc[from].type!="DmElement" || !operators.contains(e.ref("toElement")))return false;
            own<<from;
        }
    }
    int group=-1;
    for(int g:doc[shot].refs("trackGroups"))if(g>=0 && doc[g].refs("tracks").size()==1){
        int t=doc[g].ref("tracks");if(t<0 || doc[t].refs("children").size()!=1)continue;
        int c=doc[t].ref("children");if(c<0 || doc[c].type!="DmeChannelsClip")continue;
        auto &all=doc[c].refs("channels");if(int(all.size())!=channels.size())continue;
        bool match=true;for(int ch:all)if(!channels.contains(ch))match=false;
        if(!match)continue;
        if(group>=0 || doc[c].ref("timeFrame")<0 || doc.num(g,"mute") || doc.num(t,"mute"))return false;
        group=g;own<<g<<t<<c<<doc[c].ref("timeFrame");
    }
    if(group<0)return false;
    int scene=doc[shot].ref("scene"),root=doc[set].ref("rootControlGroup");
    // Every incoming link must be a registration in a known collection.
    for(int i=0;i<int(doc.nodes.size());++i)if(!own.contains(i))
        for(const auto &a:doc[i].attrs)for(int v:a.refs)if(own.contains(v)){
            if(a.kind==15 && ((i==shot && ((a.name=="trackGroups" && v==group) || (a.name=="rigs" && v==rig))) ||
               (i==scene && a.name=="children" && v==byName.value("rig_root",-1)) ||
               (i==root && a.name=="children" && groups.contains(v)) ||
               (i==set && ((a.name=="controls" && controls.contains(v)) || (a.name=="operators" && operators.contains(v))))))continue;
            return false;
        }
    QMap<int,QString> bones;
    for(const auto &t:transforms)if(t.model==r.handle && t.shot==cameraGroups.value(r.shot).shot)
        bones[t.bone]=t.id;
    auto drive=[&](int index,int flags){
        auto key=bones.value(index);if(key.isEmpty())return false;
        auto &t=transforms[key];if(!t.ref.dag)return false;
        for(int k=0;k<2;++k)if(flags&(1<<k)){
            if(!t.blocked[k] || t.drivers[k].size()>1)return false;
        }
        r.driven[key]|=flags;return true;
    };
    r.bindings.resize(n);QByteArray ids(n*64,0);auto &clock=r.live.channels.clock;
    for(int i=0;i<n;++i){
        auto &p=r.parts[i];int h=byName.value(p.name,-1);if(h<0)return false;
        auto key=guid(doc[h].ref("transform"));auto t=transforms.constFind(key);
        if(t==transforms.constEnd() || t->bone!=-3 || t->model!=r.handle || !t->ref.dag)return false;
        r.live.poses<<key;r.bindings[i].pose.ref=t->ref;
        for(int j=0;j<2;++j){
            if(t->drivers[j].size()!=1 || t->blocked[j])return false;
            auto layer=t->drivers[j].first();auto &m=motions[layer];
            if(!m.log.clip || (clock.clip && clock.clip!=m.log.clip))return false;
            clock=m.log;
            auto control=doc[h].ref("transform");bool found=false;
            for(int c:channels)if(doc[c].ref("toElement")==control &&
                guid(doc[doc[c].ref("log")].ref("layers"))==layer)found=true;
            if(!found)return false;
        }
        if(p.role==BipedPart::Pivot || p.role==BipedPart::Pole)continue;
        // Rigs exported before optional foot controls only have the visible handles.
        if(p.roll[0] && !rolls.contains(p.roll))p.roll[0]=0;
        if(p.roll[0]){
            int control=rolls[p.roll],ch=doc[control].ref("channel");
            if(!channels.contains(ch) || doc[ch].ref("fromElement")!=control || doc[ch].ref("log")<0)return false;
            int input=doc[ch].ref("toElement");if(!values.contains(input))return false;
            auto layer=guid(doc[doc[ch].ref("log")].ref("layers"));
            auto curve=curveFor(layer);
            if(!curve || curve->b.clip!=clock.clip || curve->rigOwner!=r.handle)return false;
            r.live.scalars<<layer;r.bindings[i].roll=curve->b;
            auto pass=[&](int source,const char *field,const char *dest,int target){
                for(int c:channels)if(doc[c].ref("fromElement")==source && doc[c].ref("toElement")==target &&
                    doc.num(c,"mode")==1 && doc[c].str("fromAttribute")==field && doc[c].str("toAttribute")==dest)return true;
                return false;
            };
            for(int k=0;k<2;++k){
                auto helper=helpers.value(QByteArray(p.helper(k*2))+QByteArray(p.roll).right(2),-1);
                int turn=rotations.value(helper,-1);if(turn<0)return false;
                bool matched=false;
                for(int expr:expressions)if(doc[expr].str("expr")==p.expression(k) &&
                    pass(input,"value","footRoll",expr) && pass(expr,"result","rotations",turn))matched=true;
                if(!matched)return false;
                ids.replace(i*64+32+k*16,16,doc[turn].guid.data(),16);
            }
            h=helpers.value(QByteArray(p.helper(3))+QByteArray(p.roll).right(2),-1);
        }
        if(!goals.contains(h))return false;
        ids.replace(i*64,16,doc[goals[h]].guid.data(),16);
        if(p.role==BipedPart::Limb){
            if(!iks.contains(h) || !drive(p.start,2) || !drive(p.mid,2) || !drive(p.bone,2))return false;
            ids.replace(i*64+16,16,doc[iks[h]].guid.data(),16);
        }else if(!drive(p.bone,3))return false;
    }
    return r.live.scalars.size()==rolls.size() && goals.size()==n-5 && QtBindSavedBiped(r.handle,r.parts.constData(),n,r.live.channels,
        r.bindings.data(),ids.constData(),&entry.owner);
}
static bool known(const QString &id){
    if(active.contains(id))return true;
    if(savedRigs.contains(id))return !savedRigs[id].detached;
    auto record=s.recorded.constFind(id);
    if(record==s.recorded.constEnd())return false;
    bool has=false;
    for(const auto &t:transforms)if(t.bone==-3 && t.model==record->handle){has=true;break;}
    if(!has)return false;
    try{
        dmx::Document doc(dmx::Bytes(s.basis.begin(),s.basis.end()));
        Saved entry;if(!bindSaved(id,entry,doc))return false;
        savedRigs.insert(id,entry);return true;
    }catch(const std::exception &){return false;}
}
static State &current(const QString &id){
    return active.contains(id)?active[id]:savedRigs[id].rig;
}
static bool freeHandles(const State &r){
    if(!canDetach(r.live.poses))return false;
    for(const auto &t:transforms)if(t.ref.dag && r.live.poses.contains(currentLink(t.id).parent))return false;
    for(auto key:r.live.poses)if(currentLink(key).flags)return false;
    return true;
}
static void switchSaved(QString id,bool attach){
    auto &saved=savedRigs[id];if(attach!=saved.detached)return;
    auto &r=saved.rig;
    disconnectGraphs();
    QtSwitchSavedBiped(saved.owner,r.live.channels,r.bindings.constData(),r.bindings.size(),attach);
    for(auto layer:r.live.scalars){
        if(attach){
            curves[layer]=saved.scalars.take(layer);
            if(saved.masks.contains(layer))setMask(layer,saved.masks.take(layer));
        }else{
            saved.scalars[layer]=curves.take(layer);
            if(generatedTicks.contains(layer))saved.masks[layer]=generatedTicks.take(layer);
        }
    }
    for(auto key:r.live.poses){
        if(attach){
            transforms[key]=saved.handles.take(key);
            handleIds[transforms[key].ref.transform]=key;
            if(saved.folders.contains(key))boneFolders[key]=saved.folders.take(key);
        }else{
            saved.handles[key]=transforms.take(key);
            handleIds.remove(saved.handles[key].ref.transform);
            if(boneFolders.contains(key))saved.folders[key]=boneFolders.take(key);
        }
        const auto &t=attach?transforms[key]:saved.handles[key];
        for(int j=0;j<2;++j){
            auto layers=t.drivers[j];layers<<staticId(key,j);
            for(auto layer:layers){
                if(attach){
                    motions[layer]=saved.tracks.take(layer);
                    for(const auto &mask:graphMaskIds(layer))
                        if(saved.masks.contains(mask))setMask(mask,saved.masks.take(mask));
                }else{
                    saved.tracks[layer]=motions.take(layer);
                    for(const auto &mask:graphMaskIds(layer))
                        if(generatedTicks.contains(mask))saved.masks[mask]=generatedTicks.take(mask);
                }
            }
        }
    }
    for(auto i=r.driven.constBegin();i!=r.driven.constEnd();++i){
        auto &t=transforms[i.key()];
        for(int j=0;j<2;++j)if(i.value()&(1<<j)){
            t.blocked[j]=attach;
            if(!attach && t.drivers[j].isEmpty()){
                auto &m=motions[staticId(t.id,j)];m.publish(m.keys);
            }
        }
    }
    saved.detached=!attach;++s.revision;++lockRevision;
}
