// Materialize the submitted handle hierarchy before constraint serialization.
// Keep the native DAG and control IDs so later steps can resolve the same nodes.
static QString writeScriptRig(QByteArray &after,const ScriptRig &rig){
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(after.begin(),after.end()));
        const int count=int(src.nodes.size());
        QMap<QString,int> ids;
        for(int i=0;i<count;++i)ids[clipGuid(src[i].guid.data())]=i;
        auto name=[&](int i){return QString::fromUtf8(src[i].name.data(),int(src[i].name.size()));};
        auto contains=[&](int i,const char *key,int child){
            for(int v:src[i].refs(key))if(v==child)return true;
            return false;
        };
        int shot=ids.value(rig.shot,-1),set=ids.value(rig.set,-1);
        if(shot<0 || src[shot].type!="DmeFilmClip" || set<0 || src[set].type!="DmeAnimationSet" ||
           !contains(shot,"animationSets",set))return QObject::tr("The active rig animation set is missing from the shot.");
        int scene=src[shot].ref("scene");
        if(scene<0)return QObject::tr("A rig needs a shot scene.");
        int object=rig.id.isEmpty()?-1:ids.value(rig.id,-1);
        for(int i=0;i<count;++i)if(i!=shot && src[i].type=="DmeFilmClip" &&
            (src[i].ref("scene")==scene || contains(i,"animationSets",set) || (object>=0 && contains(i,"rigs",object))))
            return QObject::tr("Another shot shares the selected rig, scene or animation set.");

        DmxWriter doc;doc.import(src,after);
        auto add=[&](const char *type,const QString &label,const QString &id){
            auto guid=QByteArray::fromHex(id.toLatin1());
            if(guid.size()!=16 || clipGuid(guid.constData())!=id || ids.contains(id))
                throw std::runtime_error("Invalid or duplicate script element ID.");
            int i=doc.add(type,label.toUtf8(),guid);ids[id]=i;return i;
        };
        auto dag=[&](int i,const QString &label,QByteArray pos,QByteArray rot){
            int t=doc.add("DmeTransform",label.toUtf8());
            doc.set(t,"position",10,pos);doc.set(t,"orientation",13,rot);
            doc.set(i,"visible",4,flag(true));doc.set(i,"transform",1,word(t));
            doc.set(i,"shape",1,word(-1));
            return t;
        };
        auto append=[&](int i,const char *key,const QVector<int> &refsToAdd){
            if(i>=count)doc.set(i,key,15,indexList(refsToAdd));
            else if(!refsToAdd.isEmpty())doc.appendRefs(src,i,key,refsToAdd);
        };

        // BeginRig locates an existing rig in the shot scene. An append must
        // leave the original hierarchy and its other animation sets in place.
        QSet<int> inScene;
        QList<int> todo;todo<<scene;
        while(!todo.isEmpty()){
            int i=todo.takeLast();
            if(i<0 || inScene.contains(i))continue;
            inScene<<i;
            for(int j:src[i].refs("children"))if(j>=0)todo<<j;
        }
        QMap<int,QVector<int>> children,members;
        int elements=-1;
        if(!rig.id.isEmpty()){
            if(rig.name.isEmpty() || rig.name.contains(QChar(0)))return QObject::tr("The rig needs a name.");
            if(object>=0){
                if(src[object].type!="DmeRig" || !inScene.contains(object))
                    return QObject::tr("The existing rig is outside the active scene.");
                for(int i:src[object].refs("animSetList"))if(i>=0 && src[i].ref("animationSet")==set){
                    if(elements>=0 || src[i].type!="DmeRigAnimSetElements")return QObject::tr("Ambiguous rig ownership.");
                    elements=i;
                }
            }else{
                for(int i:inScene)if(name(i)==rig.name)return QObject::tr("A scene node already has that rig name.");
                object=add("DmeRig",rig.name,rig.id);
                QByteArray zero=real(0)+real(0)+real(0);
                dag(object,rig.name,zero,zero+real(1));
                children[scene]<<object;children[object];
            }
            if(!contains(shot,"rigs",object))append(shot,"rigs",QVector<int>()<<object);
            if(elements<0){
                elements=doc.add("DmeRigAnimSetElements","rigElements_"+name(set).toUtf8());
                doc.set(elements,"animationSet",1,word(set));
                doc.set(elements,"hiddenGroups",19,word(0));
                append(object,"animSetList",QVector<int>()<<elements);
            }
        }
        QVector<int> owned;
        int root=src[set].ref("rootControlGroup");
        auto makeGroup=[&](const QString &label){
            int group=doc.add("DmeControlGroup",label.toUtf8());
            for(auto key:{"visible","selectable","snappable"})doc.set(group,key,4,flag(true));
            children[group];members[group];return group;
        };
        QMap<int,QString> groupLabels;
        auto folder=[&](QString path){
            if(root<0){
                root=makeGroup("rootGroup");
                doc.replaceField(src,set,"rootControlGroup",1,word(root));
            }
            int parent=root;
            auto parts=path.replace('\\','/').split('/',Qt::SkipEmptyParts);
            if(parts.size()>62 || path.contains(QChar(0)))throw std::runtime_error("Invalid rig control group path.");
            for(const auto &part:parts){
                QSet<int> seen;
                QList<int> search;search<<parent;
                int next=-1;
                while(!search.isEmpty()){
                    int g=search.takeFirst();
                    if(seen.contains(g))continue;
                    seen<<g;
                    if(g<count)for(int child:src[g].refs("children"))if(child>=0){
                        if(!name(child).compare(part,Qt::CaseInsensitive)){next=child;break;}
                        search<<child;
                    }
                    if(next>=0)break;
                    for(int child:children.value(g)){
                        if(!groupLabels.value(child).compare(part,Qt::CaseInsensitive)){next=child;break;}
                        search<<child;
                    }
                    if(next>=0)break;
                }
                if(next<0){
                    next=makeGroup(part);groupLabels[next]=part;children[parent]<<next;owned<<next;
                }
                parent=next;
            }
            return parent;
        };

        // Allocate every handle first. Scripts may parent to a handle
        // created later in the same submission.
        QMap<int,int> parents;
        QSet<QString> used;
        for(int i:src[set].refs("controls"))if(i>=0)used<<name(i).toLower();
        for(const auto &h:rig.handles){
            if(h.name.isEmpty() || h.name.contains(QChar(0)) || h.parts<0 || h.parts>3)
                return QObject::tr("Invalid rig handle name or component mask.");
            if(used.contains(h.name.toLower()))return QObject::tr("Duplicate handle or control name: %1").arg(h.name);
            used<<h.name.toLower();
            int i=add(h.attachmentParent.isEmpty()?"DmeRigHandle":"DmeDag",h.name,h.id);owned<<i;children[i];
        }
        for(const auto &h:rig.handles){
            int i=ids[h.id];
            int parent=!h.attachmentParent.isEmpty()?ids.value(h.attachmentParent,-1):h.parent.isEmpty()?(object>=0?object:scene):ids.value(h.parent,-1);
            if(parent<0 || (parent<count && !inScene.contains(parent)))
                return QObject::tr("The rig handle parent is missing from the current scene.");
            parents[i]=parent;children[parent]<<i;
        }
        for(int i:parents.keys()){
            int depth=0;
            for(int p=i;parents.contains(p);p=parents.value(p))
                if(++depth>parents.size() || depth>250)return QObject::tr("Cyclic or excessively deep rig hierarchy.");
        }

        ChannelWriter writer(doc,name(set).toUtf8()+"_rig");
        for(const auto &h:rig.handles){
            for(float v:h.local)if(!std::isfinite(v))return QObject::tr("Invalid handle pose.");
            auto label=h.name.toUtf8();
            const QByteArray pos(reinterpret_cast<const char*>(h.local),12);
            const QByteArray rot(reinterpret_cast<const char*>(h.local+3),16);
            int transform=dag(ids[h.id],h.name,pos,rot);
            if(!h.parts)continue;
            int c=add("DmeTransformControl",h.name,h.control);
            writer.controls<<c;
            members[folder(h.group)]<<c;
            for(int axis=0;axis<2;++axis){
                QByteArray field=axis?"orientation":"position",input=axis?"valueOrientation":"valuePosition";
                auto initial=axis?rot:pos;
                doc.set(c,input,axis?13:10,initial);
                doc.set(c,axis?"defaultOrientation":"defaultPosition",axis?13:10,
                    h.hasDefault?QByteArray((const char*)(h.defaults+(axis?3:0)),initial.size()):initial);
                if(!(h.parts&(1<<axis)))continue;
                auto type=axis?QByteArray("DmeQuaternionLog"):QByteArray("DmeVector3Log");
                auto title=axis?QByteArray("quaternion log"):QByteArray("vector3 log");
                int ch=doc.add("DmeChannel",writer.label+"_"+label+(axis?"_rot_channel":"_pos_channel"));
                int log=doc.add(type,title),layer=doc.add(type+"Layer",title);
                writer.channels<<ch;
                doc.set(c,field+"Channel",1,word(ch));
                doc.set(ch,"fromElement",1,word(c));doc.set(ch,"fromAttribute",5,doc.text(input));
                doc.set(ch,"toElement",1,word(transform));doc.set(ch,"toAttribute",5,doc.text(field));
                doc.set(ch,"fromIndex",2,word(0));doc.set(ch,"toIndex",2,word(0));
                doc.set(ch,"mode",2,word(3));doc.set(ch,"log",1,word(log));
                doc.set(log,"layers",15,refs({layer}));doc.set(log,"curveinfo",1,word(-1));
                doc.set(log,"usedefaultvalue",4,flag(false));
                const auto &keys=h.samples[axis];
                if(!keys.isEmpty()){
                    auto &samples=writer.samples[field];
                    samples.times=samples.values=word(keys.size());
                    for(int j=0;j<keys.size();++j){
                        const auto &key=keys[j];
                        if(j && keys[j-1].tick>=key.tick)return QObject::tr("Rig samples must have increasing times.");
                        for(int k=0;k<(axis?4:3);++k)if(!std::isfinite(key.v[k]))return QObject::tr("Invalid handle sample.");
                        samples.times+=word(key.tick);
                        samples.values.append(reinterpret_cast<const char*>(key.v),initial.size());
                    }
                }
                writer.writeSamples(log,layer,field,axis?27:24,initial);
            }
        }
        for(int i:children.keys())append(i,"children",children[i]);
        for(int i:members.keys())append(i,"controls",members[i]);
        append(set,"controls",writer.controls);
        if(!writer.channels.isEmpty()){
            int tf=src[shot].ref("timeFrame");
            if(tf<0)return QObject::tr("Missing rig shot timing.");
            double scale=src.num(tf,"scale",1),offset=src.num(tf,"offset"),duration=src.num(tf,"duration");
            double lo=(offset-50000)*scale,hi=(offset+duration+50000)*scale;
            if(!(duration>0 && scale>0 && lo>INT_MIN && hi<INT_MAX && hi-lo>1 && hi-lo<INT_MAX-1))
                return QObject::tr("Unsupported rig channel timing.");
            int start=qRound(lo),clip=writer.channelClip(start,qRound(hi)-start,start);
            append(shot,"trackGroups",QVector<int>()<<channelTrack(doc,QVector<int>()<<clip));
        }
        if(elements>=0){
            owned+=writer.controls;owned+=writer.channels;
            append(elements,"elementList",owned);
        }
        after=doc.encode();
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
