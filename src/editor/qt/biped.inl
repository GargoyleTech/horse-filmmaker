// rig_biped_simple names and hierarchy from platform/scripts/sfm/animset.
// Stable model GUIDs let the same command rebind after a generated model
// has been taken out of the native scene and restored by undo.
namespace Biped {
struct Tracks {Samples keys[4];};
struct State{
    QString model,shot;
    int handle=-1;
    QVector<BipedPart> parts;
    QVector<BipedBinding> bindings;
    QVector<Tracks> data;
    GeneratedSet live;
    QMap<QString,int> driven;
};
static QMap<QString,State> active;
static QString folder(const BipedPart &part){
    QByteArray key=part.name;
    if(key.endsWith("_R") || key.endsWith("_L")){
        bool arm=key.contains("hand") || key.contains("collar") || key.contains("elbow");
        // Stock script groups: RigArms/RightArm, RigLegs/LeftLeg and so on.
        return (arm?"RigArms":"RigLegs")+QString(QChar(31))+(key.endsWith("_R")?"Right":"Left")+(arm?"Arm":"Leg");
    }
    return "RigBody";
}
// SetGroupColor in rig_biped_simple.py: top level 0,128,255, right red, left green.
static unsigned folderColor(const QString &path){
    auto leaf=path.section(QChar(31),-1);
    if(leaf.startsWith("Right"))return 0xff0000;
    if(leaf.startsWith("Left"))return 0x00ff00;
    return 0x0080ff;
}
static QString layout(QString owner,const AddedModels &added,State &out){
    AddedModel m;
    if(added.contains(owner))m=added[owner];
    else{
        auto recorded=s.recorded.value(owner);
        m.name=recorded.name;m.shot=recorded.shot;m.path=recorded.path;m.handle=recorded.handle;
        if(!validModel(m))return QObject::tr("Select an animation set with an available studio skeleton.");
    }
    out.model=owner;out.shot=m.shot;out.handle=m.handle;
    QMap<QByteArray,int> index;
    for(int i=0;i<m.bones.size();++i){
        QByteArray key=QByteArray(m.bones[i].name).toLower();
        if(key.startsWith("valvebiped."))key.remove(0,11);
        index[key]=i;
    }
    QStringList missing;
    auto bone=[&](QByteArray name,QByteArray valve,QByteArray extra=QByteArray()){
        auto key="bip_"+name.toLower();
        for(auto alias:{key,"bip01_"+valve.toLower(),extra.toLower()})if(index.contains(alias))return index.value(alias);
        missing<<QString::fromLatin1(key);return -2;
    };
    auto add=[&](QByteArray name,int b,int parent,int role=BipedPart::Follow){
        BipedPart p;strcpy_s(p.name,("rig_"+name).constData());
        p.bone=b;p.parent=parent;p.role=role;out.parts.append(p);return out.parts.size()-1;
    };
    int root=add("root",-1,-1),pelvisBone=bone("pelvis","pelvis");
    int pelvis=add("pelvis",pelvisBone,root,BipedPart::Pivot);
    add("hips",pelvisBone,pelvis,BipedPart::Hips);
    int spine=add("spine_0",bone("spine_0","spine"),pelvis);
    spine=add("spine_1",bone("spine_1","spine1"),spine);
    spine=add("spine_2",bone("spine_2","spine2"),spine);
    int chest=add("chest",bone("spine_3","spine3","bip01_spine4"),spine);
    int neck=add("neck",index.contains("bip_neck_0")?index["bip_neck_0"]:bone("neck","neck","bip01_neck1"),chest);
    add("head",bone("head","head","bip01_head1"),neck);
    for(QByteArray side:{QByteArray("R"),QByteArray("L")}){
        auto suffix="_"+side;
        auto get=[&](QByteArray name,QByteArray alt){return bone(name+suffix,side+"_"+alt);};
        int collar=add("collar"+suffix,get("collar","clavicle"),chest);
        for(bool arm:{true,false}){
            int a=arm?get("upperarm","upperarm"):get("hip","thigh");
            int b=arm?get("lowerarm","forearm"):get("knee","calf");
            int c=arm?get("hand","hand"):get("foot","foot");
            if(a>=0 && b>=0 && c>=0 && (m.bones[c].parent!=b || m.bones[b].parent!=a))
                return QObject::tr("This skeleton needs a different IK chain.");
            int goal=add((arm?"hand":"foot")+suffix,c,root,BipedPart::Limb);
            int pole=add((arm?"elbow":"knee")+suffix,b,arm?collar:goal,BipedPart::Pole);
            out.parts[goal].start=a;out.parts[goal].mid=b;out.parts[goal].pole=pole;
            out.parts[pole].start=a;out.parts[pole].mid=c;
            if(!arm){
                int toe=get("toe","toe0");
                add("toe"+suffix,toe,goal);
                auto heel=m.heels.constFind("pvt_heel"+suffix.toLower());
                if(heel!=m.heels.constEnd() && heel->bone==c && toe>=0 && m.base[toe].parent==c){
                    auto &p=out.parts[goal];auto &t=m.base[toe];
                    strcpy_s(p.roll,("rig_footRoll"+suffix).constData());
                    memcpy(p.heel,heel->pos,sizeof p.heel);
                    p.toe[0]=t.x;p.toe[1]=t.y;p.toe[2]=t.z;
                }
            }
        }
    }
    return missing.isEmpty()?QString():QObject::tr("Missing biped bones: %1").arg(missing.join(", "));
}
static void remove(const QString &id){
    if(!active.contains(id))return;
    auto state=active.take(id);
    for(auto it=state.driven.constBegin();it!=state.driven.constEnd();++it){
        auto t=transforms.find(it.key());if(t==transforms.end())continue;
        for(int r=0;r<2;++r)if(it.value()&(1<<r)){
            t->blocked[r]=false;
            if(t->drivers[r].isEmpty()){
                auto m=t->part(r);if(m)m->publish(m->keys);
            }
        }
    }
    for(auto key:state.live.poses)boneFolders.remove(key);
    state.live.clear();
    QtDropBiped(state.parts.size(),state.live.channels,state.bindings.data());
    ++lockRevision;++s.revision;
}
static void emitSample(void *ptr,int i,int part,const PoseKey &key){
    auto &track=static_cast<State*>(ptr)->data[i].keys[part];
    auto k=key;
    if(part && !track.isEmpty()){
        float dot=0;for(int j=0;j<4;++j)dot+=k.v[j]*track.last().v[j];
        if(dot<0)for(float &v:k.v)v=-v;
    }
    track.append(k);
}
static void trimHolds(Samples &keys){
    if(keys.size()>2){
        // Keep both boundaries of each hold, including the exact
        // authored time where interpolation into motion resumes.
        Samples trimmed;trimmed.append(keys.first());
        for(int j=1;j+1<keys.size();++j){
            const auto &k=keys.at(j);
            if(memcmp(k.v,keys.at(j-1).v,sizeof k.v) || memcmp(k.v,keys.at(j+1).v,sizeof k.v))
                trimmed.append(k);
        }
        trimmed.append(keys.last());keys.swap(trimmed);
    }
}
static QString install(const QString &id){
    if(active.contains(id))return QObject::tr("This model already has a biped rig.");
    State state;auto error=layout(id,addedModels,state);if(!error.isEmpty())return error;
    auto &live=state.live;
    auto shot=cameraGroups.value(state.shot).shot;
    auto &clock=live.channels.clock;clock.film=s.film;clock.shot=modelHosts.value(state.shot).shot;clock.fps=s.fps;
    QMap<int,QString> ids;
    for(const auto &t:transforms)if(t.shot==shot && t.model==state.handle){
        if(t.bone==-3)return QObject::tr("This character already has rig handles.");
        ids[t.bone]=t.id;
    }
    auto drive=[&](int index,int flags){
        auto key=ids.value(index);if(key.isEmpty())return false;
        auto &t=transforms[key];if(!t.ref.dag || currentLink(key).flags)return false;
        for(int r=0;r<2;++r)if((flags&(1<<r)) && t.blocked[r])return false;
        state.driven[key]|=flags;return true;
    };
    for(const auto &part:state.parts){
        if(part.role==BipedPart::Pivot || part.role==BipedPart::Pole)continue;
        bool ok=part.role==BipedPart::Limb?
            drive(part.start,2) && drive(part.mid,2) && drive(part.bone,2):drive(part.bone,3);
        if(!ok)return QObject::tr("Cannot rig a missing, constrained or locked joint (%1).").arg(part.name);
    }
    int n=state.parts.size();state.bindings.resize(n);state.data.resize(n);
    if(!QtBuildBiped(state.handle,state.parts.constData(),n,live.channels,state.bindings.data(),&state,emitSample))
        return QObject::tr("Cannot construct a biped from these channels. Check the skeleton, locks, shot duration and overlapping transform clips.");
    // Intermediate RigArms/RigLegs groups take folderColors in controlGroup(); match the saved 0,128,255.
    for(auto top:{QStringLiteral("RigArms"),QStringLiteral("RigLegs")})if(!folderColors.contains(top))folderColors.insert(top,folderColor(top));
    for(int i=0;i<n;++i){
        auto &part=state.parts[i];auto &binding=state.bindings[i];
        auto &ref=binding.pose.ref;
        strcpy_s(ref.displayName,part.name);
        if(part.parent>=0)ref.displayParent=state.bindings.at(part.parent).pose.ref.transform;
        // A pole points at the driven middle joint, even when its control is hidden.
        if(part.role==BipedPart::Pole){
            auto joint=transforms.constFind(ids.value(part.bone));
            if(joint!=transforms.cend())ref.displayTarget=joint->ref.transform;
        }
        live.transform(id,shot,state.handle,-3,part.name,binding.pose);
        auto key=live.poses.last();
        boneFolders[key]={folder(part),folderColor(folder(part))};
        if(part.roll[0]){
            live.scalar(id,shot,-1,folder(part),part.roll,.5f,binding.roll,1300+i,.5f);
            auto &c=curves[live.scalars.last()];
            c.rigOwner=state.handle;c.path=folder(part);c.rgb=folderColor(c.path);
        }
        for(int k=0;k<4;++k){
            auto &keys=state.data[i].keys[k];if(keys.isEmpty())continue;
            bool fixed=true;
            for(auto &sample:keys)for(int j=0;j<4;++j)if(qAbs(sample.v[j]-keys.first().v[j])>.000001f)fixed=false;
            if(fixed)keys.resize(1);
            else trimHolds(keys);
            if(k<2){
                auto &motion=motions[transforms[key].drivers[k].first()];
                motion.apply(keys);motion.base=keys;keys.clear();
            }else{
                Motion m;m.animated=true;m.rotation=true;m.log=binding.offsets[k-2];m.publish(keys);
            }
        }
    }
    for(auto i=state.driven.constBegin();i!=state.driven.constEnd();++i)
        for(int r=0;r<2;++r)if(i.value()&(1<<r))transforms[i.key()].blocked[r]=true;
    active.insert(id,state);++lockRevision;++s.revision;return {};
}
class Add:public QUndoCommand{
    QString id;bool first=true;
public:
    explicit Add(QString model):id(model){setText(QObject::tr("Apply rig_biped_simple"));}
    void undo(){remove(id);}
    void redo(){if(!first)install(id);first=false;}
};
#include "saved_biped.inl"
// rig_biped_simple.py hides these default groups while the rig is attached
// and lists them in DmeRigAnimSetElements.hiddenGroups; detach shows them.
static bool hiddenGroup(const QString &name){
    for(auto group:{"Body","Arms","Legs","Unknown","Other","Root"})
        if(!name.compare(QLatin1String(group),Qt::CaseInsensitive))return true;
    return false;
}
// The live tree hides those groups while a native rig is installed or a
// saved one is attached. Only a rigged recording parses the session, and
// a rejected one (a script rig) is cached per loaded session.
static bool hidesGroups(const QString &id){
    if(active.contains(id))return true;
    auto saved=savedRigs.constFind(id);
    if(saved!=savedRigs.constEnd())return !saved->detached;
    auto record=s.recorded.constFind(id);
    if(record==s.recorded.constEnd())return false;
    bool rigged=false;
    for(const auto &t:transforms)if(t.bone==-3 && t.model==record->handle){rigged=true;break;}
    if(!rigged)return false;
    static QByteArray basis;static QSet<QString> rejected;
    if(basis!=s.fingerprint){basis=s.fingerprint;rejected.clear();}
    if(rejected.contains(id))return false;
    if(known(id))return true;
    rejected.insert(id);return false;
}
class Remove:public QUndoCommand{
    bool embedded=false;
    QString id;SetKeys saved;
public:
    explicit Remove(QString model):id(model){
        setText(QObject::tr("Remove Biped Rig and Restore Original Motion"));
        embedded=!active.contains(id);
        if(embedded)return;
        saved.capture(active[id].live);
    }
    void redo(){if(embedded)switchSaved(id,false);else remove(id);}
    void undo(){
        if(embedded){switchSaved(id,true);return;}
        if(!install(id).isEmpty())return;
        saved.restore();
    }
};
static QString bake(QString id,QUndoStack &history){
    if(!known(id))return QObject::tr("Select a character with a supported biped rig.");
    auto &rig=current(id);
    if(!freeHandles(rig))return QObject::tr("Unlock the controls attached to the rig before baking.");
    QVector<BipedOutput> outputs;
    QStringList layers;
    for(auto it=rig.driven.constBegin();it!=rig.driven.constEnd();++it){
        auto t=transforms.constFind(it.key());
        if(t==transforms.constEnd() || !t->ref.dag)return QObject::tr("Cannot find the driven skeleton.");
        for(int r=0;r<2;++r)if(it.value()&(1<<r)){
            if(t->drivers[r].size()>1)return QObject::tr("Baking requires a single destination channel per component.");
            auto layer=t->drivers[r].isEmpty()?staticId(it.key(),r):t->drivers[r].first();
            if(!motions.contains(layer))return QObject::tr("A bone channel is missing.");
            auto &m=motions[layer];
            outputs.append(BipedOutput{t->ref.dag,m.animated?m.log.clip:nullptr,bool(r)});
            layers<<layer;
        }
    }
    State result;result.data.resize(outputs.size());
    if(!QtBakeBiped(rig.live.channels,rig.bindings.constData(),rig.bindings.size(),outputs.constData(),outputs.size(),&result,emitSample))
        return QObject::tr("Cannot sample this rig. Check the joint locks, shot length and animation clip coverage.");
    QMap<QString,Samples> edits;
    SampleMasks masks;
    for(int i=0;i<outputs.size();++i){
        auto &layer=layers[i];auto &m=motions[layer];
        auto &keys=result.data[i].keys[m.rotation];if(keys.isEmpty())return QObject::tr("The rig has no motion to bake.");
        int write=1;
        for(int j=1;j<keys.size();++j){
            if(keys[j].tick>keys[write-1].tick){if(write!=j)keys[write]=keys[j];++write;continue;}
            for(int k=0;k<4;++k)if(qAbs(keys[j].v[k]-keys[write-1].v[k])>(m.rotation?.00001f:.0001f))
                return QObject::tr("The channel for %1 cannot hold the baked motion. The rig is still attached.").arg(transforms[m.target].name);
        }
        keys.resize(write);
        if(m.animated){
            int lo=keys.first().tick,hi=keys.last().tick;
            trimHolds(keys);
            // Preserve authored motion on both sides of a trimmed shot.
            int begin=m.index(lo),end=m.index(hi);
            if(end<m.keys.size() && m.keys[end].tick==hi)++end;
            if(begin || end<m.keys.size())keys=m.keys.mid(0,begin)+keys+m.keys.mid(end);
            for(int tick:generatedTicks.value(layer))if(tick<lo || tick>hi)masks[layer].insert(tick);
        }
        if(keys!=m.keys)edits.insert(layer,keys);
    }
    history.beginMacro(QObject::tr("Bake Motion and Remove Biped Rig"));
    history.push(new Remove(id));
    for(auto it=edits.constBegin();it!=edits.constEnd();++it)
        history.push(new TransformCommand(&motions[it.key()],it.value(),0,&masks[it.key()]));
    history.endMacro();
    return {};
}
} // namespace Biped
