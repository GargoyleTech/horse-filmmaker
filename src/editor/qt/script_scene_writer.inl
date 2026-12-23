// A script can create a whole light kit before any of its DAGs, controls or
// operator endpoints exist in the session. Publish them as one structural edit.
static void writeScriptLightFields(SessionFile::DmxWriter &doc,int dag,QMap<QString,QVariant> fields){
    using namespace SessionFile;
    auto color=fields.contains("color")?fields.take("color").toByteArray():word(-1);
    if(color.size()!=4)throw std::runtime_error("Expected an RGBA light color.");
    doc.set(dag,"color",8,color);
    auto texture=fields.contains("texture")?fields.take("texture").toString().toUtf8():QByteArray("effects/gobo_radial");
    if(texture.contains('\0'))throw std::runtime_error("Invalid light texture.");
    doc.set(dag,"texture",5,doc.text(texture));
    for(const char *key:{"castsShadows","volumetric","uberlight","drawShadowFrustum"})
        doc.set(dag,key,4,flag(fields.contains(key)?fields.take(key).toBool():!strcmp(key,"castsShadows")));
    for(auto &p:lightParams)if(!p.component){
        bool ok=true;
        float value=fields.contains(p.name)?fields.take(p.name).toFloat(&ok):p.neutral;
        if(!ok || !qIsFinite(value))throw std::runtime_error("Invalid projected light parameter.");
        doc.set(dag,p.name,3,real(value));
    }
    if(!fields.isEmpty())throw std::runtime_error("Unsupported projected light parameter.");
}

static QString writeScriptScene(QByteArray &after,const QVector<ScriptSceneNode> &nodes){
    using namespace SessionFile;
    if(nodes.isEmpty())return {};
    try{
        DmxWriter doc;
        QMap<QString,int> ids;
        auto guid=[&](const QString &id){
            auto bytes=QByteArray::fromHex(id.toLatin1());
            if(bytes.size()!=16 || clipGuid(bytes.constData())!=id || ids.contains(id))
                throw std::runtime_error("Invalid or duplicate script scene ID.");
            ids.insert(id,-1);
            return bytes;
        };
        auto bind=[&](int index,const QString &id){
            if(id.isEmpty())return;
            doc.assignGuid(index,guid(id));ids[id]=index;
        };
        QMap<QString,int> transforms;
        QMap<QString,const ScriptSceneNode*> targets;
        QMap<QString,QVector<const ScriptSceneNode*>> members;
        int shot=-1,start=0,length=0;
        {
            dmx::Document src(dmx::Bytes(after.begin(),after.end()));
            const int count=int(src.nodes.size());
            for(int i=0;i<count;++i)ids[clipGuid(src[i].guid.data())]=i;
            shot=ids.value(nodes.first().shot,-1);
            if(shot<0 || src[shot].type!="DmeFilmClip")return QObject::tr("Missing script scene shot.");
            int scene=src[shot].ref("scene");
            if(scene<0)return QObject::tr("Missing script shot scene.");
            for(int i=0;i<count;++i)if(i!=shot && src[i].type=="DmeFilmClip" && src[i].ref("scene")==scene)
                return QObject::tr("Another shot shares the script scene.");
            QSet<int> inScene;
            QList<int> todo;todo<<scene;
            while(!todo.isEmpty()){
                int i=todo.takeLast();
                if(i<0 || inScene.contains(i))continue;
                inScene<<i;
                for(int child:src[i].refs("children"))if(child>=0)todo<<child;
            }
            doc.import(src,after);
            for(const auto &n:nodes){
                if(n.shot!=nodes.first().shot || n.name.isEmpty() || n.name.contains(QChar(0)))
                    return QObject::tr("Invalid script scene node.");
                for(float v:n.local)if(!qIsFinite(v))return QObject::tr("Invalid script transform.");
                for(float v:n.pivot)if(!qIsFinite(v))return QObject::tr("Invalid script pivot.");
                auto name=n.name.toUtf8();
                int dag=doc.add(n.light?"DmeProjectedLight":"DmeDag",name,guid(n.id));
                ids[n.id]=dag;
                int t=doc.add("DmeTransform",name);transforms[n.id]=t;
                doc.set(t,"position",10,QByteArray((const char*)n.local,12));
                doc.set(t,"orientation",13,QByteArray((const char*)(n.local+3),16));
                doc.set(dag,"transform",1,word(t));doc.set(dag,"shape",1,word(-1));
                auto fields=n.fields;
                doc.set(dag,"visible",4,flag(!fields.contains("visible") || fields.take("visible").toBool()));
                if(n.light)writeScriptLightFields(doc,dag,fields);
                else if(!fields.isEmpty())return QObject::tr("Unsupported script DAG property.");
                if(!n.set.isEmpty())members[n.set]<<&n;
                if(!n.setName.isEmpty()){
                    if(n.set.isEmpty() || targets.contains(n.set) || n.setName.contains(QChar(0)))
                        return QObject::tr("Invalid script animation set.");
                    targets[n.set]=&n;
                }
            }
            QMap<int,int> parents;
            QMap<int,QVector<int>> children;
            for(const auto &n:nodes){
                int dag=ids[n.id],parent=n.parent.isEmpty()?scene:ids.value(n.parent,-1);
                if(parent<count && !inScene.contains(parent))return QObject::tr("Script parent is outside the shot scene.");
                parents[dag]=parent;children[parent]<<dag;
                if(!n.set.isEmpty() && !targets.contains(n.set))return QObject::tr("Missing script animation set target.");
            }
            for(const auto &n:nodes){
                int dag=ids[n.id],depth=0;
                for(int p=dag;parents.contains(p);p=parents.value(p))
                    if(++depth>parents.size() || depth>250)return QObject::tr("Cyclic or excessively deep script hierarchy.");
                doc.set(dag,"children",15,indexList(children.value(dag)));
            }
            for(auto it=children.constBegin();it!=children.constEnd();++it)
                if(it.key()<count)doc.appendRefs(src,it.key(),"children",it.value());
            if(targets.isEmpty()){after=doc.encode();return {};}
            int tf=src[shot].ref("timeFrame");
            if(tf<0)return QObject::tr("Missing script shot timing.");
            double scale=src.num(tf,"scale",1),offset=src.num(tf,"offset"),duration=src.num(tf,"duration");
            double lo=(offset-50000)*scale,hi=(offset+duration+50000)*scale;
            if(!(duration>0 && scale>0 && lo>INT_MIN && hi<INT_MAX && hi-lo>1 && hi-lo<INT_MAX-1))
                return QObject::tr("Unsupported script shot timing.");
            start=qRound(lo);length=qRound(hi)-start;
        }

        // Supply the ASE picker with the just-authored light attributes. This
        // shares its rescaling (e.g. intensity 700), folders, pack and logs.
        auto sceneBytes=doc.encode();
        dmx::Document scene(dmx::Bytes(sceneBytes.begin(),sceneBytes.end()));
        sceneBytes.clear();
        QVector<int> sets,clips;
        for(const auto &n:nodes)if(!n.setName.isEmpty()){
            auto label=n.setName.toUtf8();
            int dag=ids[n.id],set=doc.add("DmeAnimationSet",label,guid(n.set));
            ids[n.set]=set;sets<<set;
            doc.set(set,n.light?"light":"dag",1,word(dag));
            ChannelWriter writer(doc,label);
            auto transform=[&](const ScriptSceneNode &node,const QByteArray &name){
                QByteArray pos((const char*)node.local,12),rot((const char*)(node.local+3),16);
                writer.transform(transforms[node.id],name,pos,rot);
                int control=writer.controls.last();bind(control,node.control);
                doc.set(control,"defaultPosition",10,pos);doc.set(control,"defaultOrientation",13,rot);
                doc.set(control,"pivotOffset",10,QByteArray((const char*)node.pivot,12));
            };
            transform(n,"transform");
            // CreateDag(animSet=lightKit) contributes a named handle to the
            // same set, without a second "transform" or a second root group.
            for(auto member:members.value(n.set))if(member!=&n){
                if(member->light)return QObject::tr("A projected light needs its own animation set.");
                transform(*member,member->name.toUtf8());
            }
            if(n.light){
                ExistingSet::light(writer,scene,dag);
                // Fresh lights have no preceding drivers. The final operator
                // is the pack and the last four scalar controls are RGBA.
                bind(writer.operators.last(),n.pack);
                for(int i=0;i<3;++i){
                    bind(writer.controls.at(writer.controls.size()-4+i),n.colorControls[i]);
                    bind(writer.channels.at(writer.channels.size()-4+i),n.colorChannels[i]);
                }
            }
            clips<<writer.finish(set,start,length,start);
            bind(writer.rootId,n.rootGroup);
        }
        doc.appendRefs(scene,shot,"animationSets",sets);
        doc.appendRefs(scene,shot,"trackGroups",QVector<int>()<<channelTrack(doc,clips));
        after=doc.encode();
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
