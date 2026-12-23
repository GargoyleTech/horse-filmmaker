// Write into a complete scene so newly inserted models and recordings
// have identical paths through the rig builder. Keep generated transform
// IDs available to writeLinks for locks that cross animation sets.
static QByteArray finishScene(SessionFile::DmxWriter &first,const dmx::Document &original,const QString &omitBiped){
    using namespace SessionFile;
    if(Biped::active.isEmpty()){writeLinks(first,original);return first.encode();}
    auto bytes=first.encode();
    dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
    DmxWriter doc;doc.import(src,bytes);doc.dags=first.dags;doc.transformIds=first.transformIds;
    QMap<QString,int> models,shots;
    QMap<int,int> dags;
    for(int i=0;i<int(src.nodes.size());++i){
        auto &e=src[i];
        if(e.type=="DmeGameModel")models[clipGuid(e.guid.data())]=i;
        if(e.type=="DmeFilmClip")shots[clipGuid(e.guid.data())]=i;
        if(e.ref("transform")>=0)dags[e.ref("transform")]=i;
    }
    QMap<int,QVector<int>> roots,tracks,rigs,sets;
    for(auto &rig:Biped::active){
        if(rig.model==omitBiped)continue;
        auto model=models.value(rig.model,-1),shot=shots.value(rig.shot,-1);
        if(model<0 || shot<0)throw std::runtime_error("Biped model or shot missing.");
        int set=-1,scene=src[shot].ref("scene");
        for(int i:src[shot].refs("animationSets"))if(i>=0 && src[i].ref("gameModel")==model){set=i;break;}
        bool newSet=set<0;
        QByteArray label(src[model].name.data(),int(src[model].name.size()));
        if(newSet){
            set=doc.add("DmeAnimationSet",label);doc.set(set,"gameModel",1,word(model));sets[shot]<<set;
        }
        auto joint=[&](int i){
            if(i==-1)return model;
            auto &bones=src[model].refs("bones");
            int dag=i>=0 && i<int(bones.size())?dags.value(bones[i],-1):-1;
            if(dag<0)throw std::runtime_error("Missing biped joint.");
            return dag;
        };
        auto vec=real(0)+real(0)+real(0),quat=vec+real(1);
        QVector<int> handles,operators,items,groups;
        QMap<int,QVector<int>> kids,members;
        QMap<QString,int> folders;
        int root=newSet?-1:src[set].ref("rootControlGroup");
        if(root<0){
            root=doc.add("DmeControlGroup","rootGroup");
            if(newSet)doc.set(set,"rootControlGroup",1,word(root));
            else doc.replaceField(src,set,"rootControlGroup",1,word(root));
            doc.set(root,"controls",15,refs({}));doc.set(root,"visible",4,flag(true));
        }
        ChannelWriter writer(doc,label+"_rig");rig.live.write(writer);
        QMap<int,int> goals,toeParents,inputs;
        QMap<int,QVector<int>> pivots;
        QVector<int> helpers;
        for(int i=0;i<rig.parts.size();++i){
            auto &part=rig.parts[i];
            int h=doc.add("DmeRigHandle",part.name);
            auto key=rig.live.poses[i];auto &t=transforms[key];
            int transform=doc.add("DmeTransform",part.name,QByteArray::fromHex(key.toLatin1()));
            handles<<h;items<<h;
            auto data=[&](int r){
                auto &k=motions[t.drivers[r].first()].keys.first();
                return QByteArray((const char*)k.v,r?16:12);
            };
            doc.set(h,"visible",4,flag(true));doc.set(h,"transform",1,word(transform));doc.set(h,"shape",1,word(-1));
            doc.set(transform,"position",10,data(0));doc.set(transform,"orientation",13,data(1));
            if(part.parent<0)roots[scene]<<h;
            else{
                int node=handles[part.parent];
                if(part.role==BipedPart::Follow)node=toeParents.value(part.parent,node);
                kids[node]<<h;
            }
            writer.transform(transform,part.name,data(0),data(1));
            QString path;int parent=-1;
            for(auto name:Biped::folder(part).split(QChar(31))){
                path+=QChar(31)+name;
                if(!folders.contains(path)){
                    int child=doc.add("DmeControlGroup",name.toUtf8());items<<child;folders[path]=child;
                    if(parent<0)groups<<child;else kids[parent]<<child;
                }
                parent=folders[path];
            }
            members[parent]<<writer.controls.last();
            if(!part.roll[0])continue;
            int input=doc.add("DmElement",part.roll);
            items<<input;inputs[i]=input;
            doc.set(input,"value",3,real(.5f));doc.set(input,"gameModel",1,word(model));
            writer.scalar(input,"value",part.roll,.5f,.5f);
            members[parent]<<writer.controls.last();
            int node=h;
            for(int j=0;j<4;++j){
                auto name=QByteArray(part.helper(j))+QByteArray(part.roll).right(2);
                int child=doc.add("DmeDag",name),t=doc.add("DmeTransform",name);
                kids[node]<<child;node=child;items<<child;helpers<<child;
                doc.set(child,"transform",1,word(t));doc.set(child,"visible",4,flag(true));
                doc.set(t,"position",10,real(part.offset(j,0))+real(part.offset(j,1))+real(part.offset(j,2)));
                doc.set(t,"orientation",13,quat);
                if(j==1)toeParents[i]=node;
                if(!(j&1))pivots[i]<<node;
            }
            goals[i]=node;
        }
        for(int h:handles+helpers)doc.set(h,"children",15,indexList(kids.value(h)));
        for(auto it=folders.constBegin();it!=folders.constEnd();++it){
            int f=it.value();unsigned color=Biped::folderColor(it.key());
            doc.set(f,"controls",15,indexList(members.value(f)));doc.set(f,"children",15,indexList(kids.value(f)));
            QByteArray rgba;rgba+=char(color>>16);rgba+=char(color>>8);rgba+=char(color);rgba+=char(255);
            doc.set(f,"groupColor",8,rgba);
            for(auto attr:{"visible","selectable","snappable"})doc.set(f,attr,4,flag(true));
        }
        // The stock script moves RigBody, RigLegs then RigArms to the bottom.
        std::stable_sort(groups.begin(),groups.end(),[&](int a,int b){
            auto rank=[&](int g){
                auto path=folders.key(g);
                return path==QString(QChar(31))+"RigBody"?0:path==QString(QChar(31))+"RigLegs"?1:2;
            };
            return rank(a)<rank(b);
        });
        if(root>=int(src.nodes.size()))doc.set(root,"children",15,indexList(groups));else doc.appendRefs(src,root,"children",groups);
        auto slave=[&](int dag){
            int id=doc.add("DmeConstraintSlave","slave");
            doc.set(id,"target",1,word(dag));
            int t=dag<0 || dag>=int(src.nodes.size())?-1:src[dag].ref("transform");
            auto get=[&](const char *key,int kind,QByteArray fallback){
                auto a=t<0?nullptr:src[t].find(key);
                return a && a->kind==kind?bytes.mid(int(a->data),fallback.size()):fallback;
            };
            doc.set(id,"position",10,get("position",10,vec));doc.set(id,"orientation",13,get("orientation",13,quat));
            return id;
        };
        auto constraint=[&](const char *type,int i,int bone){
            auto name=rig.parts[i].name;
            int id=doc.add(type,name),target=doc.add("DmeConstraintTarget",name);
            doc.set(target,"target",1,word(goals.value(i,handles[i])));doc.set(target,"targetWeight",3,real(1));
            doc.set(target,"vecOffset",10,vec);doc.set(target,"oOffset",13,quat);
            doc.set(id,"targets",15,refs({target}));doc.set(id,"slave",1,word(slave(bone)));
            operators<<id;items<<id;
            return id;
        };
        for(int i=0;i<rig.parts.size();++i){
            auto &p=rig.parts[i];
            if(p.role==BipedPart::Pivot || p.role==BipedPart::Pole)continue;
            if(p.role!=BipedPart::Limb){constraint("DmeRigParentConstraintOperator",i,joint(p.bone));continue;}
            if(p.roll[0])for(int j=0;j<2;++j){
                auto name=QByteArray(p.helper(2*j))+QByteArray(p.roll).right(2);
                int turn=doc.add("DmeRigRotationConstraintOperator",name);
                int expr=doc.add("DmeExpressionOperator",name);
                operators<<turn;items<<turn<<expr;
                doc.set(turn,"slave",1,word(slave(pivots[i][j])));
                doc.set(turn,"axies",24,word(1)+real(1)+real(0)+real(0));
                doc.set(turn,"rotations",17,word(1)+real(0));
                doc.set(expr,"expr",5,doc.text(p.expression(j)));
                doc.set(expr,"footRoll",3,real(.5f));doc.set(expr,"result",3,real(0));
                auto pass=[&](int from,const char *srcAttr,int to,const char *destAttr){
                    int ch=doc.add("DmeChannel",name);writer.channels<<ch;
                    doc.set(ch,"fromElement",1,word(from));doc.set(ch,"fromAttribute",5,doc.text(srcAttr));
                    doc.set(ch,"toElement",1,word(to));doc.set(ch,"toAttribute",5,doc.text(destAttr));
                    doc.set(ch,"fromIndex",2,word(0));doc.set(ch,"toIndex",2,word(0));doc.set(ch,"mode",2,word(1));
                };
                pass(inputs[i],"value",expr,"footRoll");pass(expr,"result",turn,"rotations");
            }
            constraint("DmeRigOrientConstraintOperator",i,joint(p.bone));
            int ik=constraint("DmeRigIKConstraintOperator",i,-1);
            doc.set(ik,"startJoint",1,word(slave(joint(p.start))));
            doc.set(ik,"midJoint",1,word(slave(joint(p.mid))));
            doc.set(ik,"endJoint",1,word(slave(joint(p.bone))));
            doc.set(ik,"pvTarget",1,word(handles[p.pole]));
            doc.set(ik,"poleVector",10,real(0)+real(0)+real(1));
            for(int j=0;j<2;++j){
                auto &keys=rig.data[i].keys[2+j];
                QByteArray field=j?"midOffset":"startOffset",title=QByteArray(p.name)+"_"+field;
                QByteArray initial((const char*)keys.first().v,16);
                doc.set(ik,field,13,initial);
                if(keys.size()==1)continue;
                int ch=doc.add("DmeChannel",title),source=doc.add("DmElement",title);
                int log=doc.add("DmeQuaternionLog",title),layer=doc.add("DmeQuaternionLogLayer",title);
                doc.set(source,"value",13,initial);
                doc.set(ch,"fromElement",1,word(source));doc.set(ch,"fromAttribute",5,doc.text("value"));
                doc.set(ch,"toElement",1,word(ik));doc.set(ch,"toAttribute",5,doc.text(field));
                doc.set(ch,"fromIndex",2,word(0));doc.set(ch,"toIndex",2,word(0));
                doc.set(ch,"mode",2,word(3));doc.set(ch,"log",1,word(log));
                doc.set(log,"layers",15,refs({layer}));doc.set(log,"usedefaultvalue",4,flag(false));
                auto &data=writer.samples[title];data.times=data.values=word(keys.size());
                for(auto &k:keys){data.times+=word(k.tick);data.values.append((const char*)k.v,16);}
                writer.writeSamples(log,layer,title,27,initial);writer.channels<<ch;
            }
        }
        auto &span=rig.live.channels;int clip=writer.channelClip(span.start,span.duration,span.start);
        tracks[shot]<<channelTrack(doc,QVector<int>()<<clip);
        if(newSet){
            doc.set(set,"controls",15,indexList(writer.controls));doc.set(set,"operators",15,indexList(operators));
        }else{
            doc.appendRefs(src,set,"controls",writer.controls);doc.appendRefs(src,set,"operators",operators);
        }
        items+=writer.controls;items+=writer.channels;
        int object=doc.add("DmeRig","rig_biped_simple"),elements=doc.add("DmeRigAnimSetElements",label);
        doc.set(elements,"animationSet",1,word(set));doc.set(elements,"elementList",15,indexList(items));
        // CDmeRig::m_HiddenGroups is a string array (AT_STRING_ARRAY), not an element list.
        // The native rig leaves the list empty: the live tree hides the
        // default groups (populateTransforms, Biped::hidesGroups), and the
        // native removal path never restores group visible flags, so a
        // listed name would let Rebuild Control Groups hide it for good.
        doc.set(elements,"hiddenGroups",19,word(0));doc.set(object,"animSetList",15,refs({elements}));
        rigs[shot]<<object;
    }
    for(int scene:roots.keys())doc.appendRefs(src,scene,"children",roots[scene]);
    for(int shot:sets.keys())doc.appendRefs(src,shot,"animationSets",sets[shot]);
    for(int shot:tracks.keys()){
        doc.appendRefs(src,shot,"trackGroups",tracks[shot]);
        doc.appendRefs(src,shot,"rigs",rigs[shot]);
    }
    writeLinks(doc,src);return doc.encode();
}
