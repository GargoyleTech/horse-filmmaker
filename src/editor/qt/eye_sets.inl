// A recorded character can receive a view target without copying or
// replacing any of the existing model's controls.
static int eyeRevision=0;
static QString eyeKey(const QString &id){return "eye/"+id;}
static bool eyeCandidate(const QString &id){
    auto it=s.recorded.constFind(id);
    if(it==s.recorded.constEnd() || !it->canInstall)return false;
    AddedModel m;m.name="character";m.path=it->path;m.shot=it->shot;
    return validModel(m) && m.hasEyeFlex();
}
static bool installEyes(const QString &id,bool on){
    auto it=s.recorded.constFind(id);
    if(it==s.recorded.constEnd() || attachedEyes.contains(id)==on)return false;
    auto host=modelHosts.value(it->shot);if(!host.shot)return false;
    LiveEyes eyes={};
    if(on){
        GeneratedSet live;live.channels.clock.film=s.film;live.channels.clock.fps=s.fps;
        if(!QtInstallEyes(host.shot,it->handle,true,live.channels,eyes))return false;
        registerEyes(live,eyeKey(id),cameraGroups.value(it->shot).shot,it->handle,it->name,eyes);
        attachedEyes[id]=live;
    }else{
        auto live=attachedEyes.take(id);live.clear();
        QtInstallEyes(host.shot,it->handle,false,live.channels,eyes);
    }
    auto guid=QByteArray::fromHex(id.toLatin1());
    for(auto name:{"localviewtargetfactor","eyes_convergence"}){
        if(on)drivenFields[guid].insert(name);
        else drivenFields[guid].remove(name);
    }
    ++eyeRevision;++s.revision;return true;
}
class AddViewTarget:public QUndoCommand {
    QString id;
public:
    AddViewTarget(const QString &model):id(model){setText(QObject::tr("Create View Target"));}
    void redo(){installEyes(id,true);}
    void undo(){if(attachedEyes.contains(id))installEyes(id,false);}
};
// CDmeControlGroup::FindChildByName(name,true): immediate children first,
// then each child's subtree in order, comparing names with V_stricmp.
static int findEyeGroup(const dmx::Document &src,int group,int depth){
    if(group<0 || depth>64)return -1;
    for(int c:src[group].refs("children"))if(c>=0 && src[c].type=="DmeControlGroup" &&
        !QString::fromUtf8(src[c].name.data(),int(src[c].name.size())).compare(QLatin1String("Eyes"),Qt::CaseInsensitive))
        return c;
    for(int c:src[group].refs("children"))if(c>=0 && src[c].type=="DmeControlGroup"){
        int found=findEyeGroup(src,c,depth+1);
        if(found>=0)return found;
    }
    return -1;
}
static void writeAttachedEyes(SessionFile::DmxWriter &doc,const dmx::Document &src,const QMap<QString,int> &shots,
    QMap<int,QVector<int>> &sets,QMap<int,QVector<int>> &clips){
    if(attachedEyes.isEmpty())return;
    using namespace SessionFile;
    QMap<QString,int> owners;
    for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeGameModel")owners[clipGuid(src[i].guid.data())]=i;
    for(auto it=attachedEyes.constBegin();it!=attachedEyes.constEnd();++it){
        auto entry=s.recorded.value(it.key());
        int model=owners.value(it.key(),-1),shot=shots.value(entry.shot,-1);
        if(model<0 || shot<0)throw std::runtime_error("Missing model or shot for eye controls.");
        auto name=entry.name.toUtf8();
        int set=-1;
        if(auto refs=src[shot].find("animationSets"))for(int j:refs->refs)
            if(j>=0 && src[j].ref("gameModel")==model){set=j;break;}
        ChannelWriter writer(doc,name);it->write(writer);
        int view=writer.eyes(model);
        // CreateAnimationSet in animset/createanimationlogs.cpp adds
        // localViewTargetFactor, then eyes_convergence, then viewTarget.
        auto &eyeOrder=writer.eyeControls;
        if(eyeOrder.size()==3){
            const int n=int(writer.controls.size());
            const bool tail=n>=3 && writer.controls.mid(n-3)==eyeOrder;
            std::rotate(eyeOrder.begin(),eyeOrder.begin()+1,eyeOrder.end());
            if(tail)for(int k=0;k<3;++k)writer.controls[n-3+k]=eyeOrder[k];
        }
        doc.appendRefs(src,model,"children",QVector<int>()<<view);
        auto &span=it->channels;
        auto &list=sets[shot];
        if(set<0){
            set=doc.add("DmeAnimationSet",name);list.append(set);
            doc.set(set,"gameModel",1,word(model));
            clips[shot]<<writer.finish(set,span.start,span.duration,span.start);
        }else{
            doc.appendRefs(src,set,"controls",writer.controls);
            doc.appendRefs(src,set,"operators",writer.operators);
            int root=src[set].ref("rootControlGroup");
            // FindOrAddControlGroup(NULL,"Eyes") reuses an existing group
            // anywhere below the root, such as the default Face > Eyes,
            // matching names case-insensitively (CDmeControlGroup::FindChildByName).
            int eyesGroup=root>=0 && src[root].type=="DmeControlGroup"?findEyeGroup(src,root,0):-1;
            if(eyesGroup>=0)doc.appendRefs(src,eyesGroup,"controls",writer.eyeControls);
            else if(root>=0)doc.appendRefs(src,root,"children",QVector<int>()<<writer.eyeGroup());
            else{
                // Older sets have just a flat controls list.
                int group=doc.add("DmeControlGroup","rootGroup");
                QVector<int> previous;
                if(auto attr=src[set].find("controls"))for(int c:attr->refs)previous<<c;
                doc.set(group,"controls",15,indexList(previous));
                doc.set(group,"children",15,refs({writer.eyeGroup()}));
                for(auto k:{"visible","selectable","snappable"})doc.set(group,k,4,flag(true));
                doc.replaceField(src,set,"rootControlGroup",1,word(group));
            }
            clips[shot]<<writer.channelClip(span.start,span.duration,span.start);
        }
    }
}
