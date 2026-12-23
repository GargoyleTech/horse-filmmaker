namespace SessionFile::Reattach {
struct Bones {
    QVector<int> targets;
    QSet<int> removed,created;
};

static QByteArray boneNameBytes(dmx::View view){
    return QByteArray(view.data(),qsizetype(view.size()));
}

static QByteArray studioBoneName(const BonePose &bone){
    const auto *end=static_cast<const char *>(memchr(bone.name,0,sizeof bone.name));
    if(!end || end==bone.name)throw std::runtime_error("The model has an invalid bone name.");
    return QByteArray(bone.name,end-bone.name);
}

// A retail bone label ends in " index (studio name)". Split at the
// index delimiter so spaces in either the prefix or the bone name survive.
static QByteArray boneNameFromLabel(const QByteArray &label){
    const auto open=label.indexOf(" (");
    if(open<0 || !label.endsWith(')'))return label;
    const auto index=label.lastIndexOf(' ',open-1);
    if(index<0)return label;
    bool numeric=false;
    label.mid(index+1,open-index-1).toInt(&numeric);
    return numeric?label.mid(open+2,label.size()-open-3):label;
}

static Bones remapBones(DmxWriter &out,const dmx::Document &src,int model,const AddedModel &spec,
                        QStringList &report){
    if(model<0 || size_t(model)>=src.nodes.size() || src[model].type!="DmeGameModel")
        throw std::runtime_error("Could not find the game model's bone hierarchy.");
    const auto *oldBones=src[model].find("bones");
    if(oldBones && (oldBones->kind!=15 || !oldBones->strings.empty()))
        throw std::runtime_error("The model has unsupported bone references.");
    const auto &old=src[model].refs("bones");
    const auto &bind=spec.base.isEmpty()?spec.bones:spec.base;
    if(bind.size()!=spec.bones.size())
        throw std::runtime_error("The model has inconsistent bind pose data.");

    QMap<QByteArray,int> newIndices;
    QVector<QByteArray> names;
    for(int i=0;i<spec.bones.size();++i){
        const auto &bone=spec.bones[i];
        const auto name=studioBoneName(bone),key=name.toLower();
        if(newIndices.contains(key) || bone.parent< -1 || bone.parent>=i ||
           bind[i].parent!=bone.parent || studioBoneName(bind[i])!=name)
            throw std::runtime_error("The new model has an ambiguous or invalid bone hierarchy.");
        newIndices.insert(key,i);
        names.append(name);
    }

    QMap<int,int> oldIndices,dagByTransform,parentByDag;
    for(int i=0;i<int(old.size());++i){
        const int tf=old[i];
        if(tf==-1)continue;
        if(tf<0 || src[tf].type!="DmeTransform" || oldIndices.contains(tf))
            throw std::runtime_error("The model has an invalid or repeated bone transform.");
        oldIndices.insert(tf,i);
    }

    for(int id=0;id<int(src.nodes.size());++id){
        const auto &node=src[id];
        const int tf=node.ref("transform");
        if(oldIndices.contains(tf)){
            const auto *attr=node.find("transform");
            if(attr->kind!=1 || (node.type!="DmeDag" && node.type!="DmeJoint") || dagByTransform.contains(tf))
                throw std::runtime_error("A bone transform is shared or has an unsupported DAG.");
            dagByTransform.insert(tf,id);
        }
        if(id!=model && node.type=="DmeGameModel")
            for(int bone:node.refs("bones"))if(oldIndices.contains(bone))
                throw std::runtime_error("A bone transform is shared by more than one model.");
    }
    if(dagByTransform.size()!=oldIndices.size())
        throw std::runtime_error("A bone transform is missing its DAG.");

    QSet<int> oldDags;
    for(int dag:dagByTransform)oldDags.insert(dag);
    for(int id=0;id<int(src.nodes.size());++id){
        const auto *children=src[id].find("children");
        if(!children)continue;
        for(int child:children->refs)if(oldDags.contains(child)){
            if(children->kind!=15 || parentByDag.contains(child) || (id!=model && !oldDags.contains(id)))
                throw std::runtime_error("A bone DAG is shared or placed outside its model hierarchy.");
            parentByDag.insert(child,id);
        }
    }
    for(int dag:oldDags){
        int ancestor=dag;
        QSet<int> visited;
        while(ancestor!=model){
            if(visited.contains(ancestor) || !parentByDag.contains(ancestor))
                throw std::runtime_error("The existing model has a detached or cyclic bone DAG.");
            visited.insert(ancestor);
            ancestor=parentByDag.value(ancestor);
        }
    }

    Bones result;
    result.targets.fill(-1,names.size());
    QVector<int> dags(names.size(),-1);
    QSet<int> dropDags;
    for(int tf:old){
        if(tf<0)continue;
        const int dag=dagByTransform.value(tf);
        const auto label=boneNameBytes(src[tf].name);
        const int target=newIndices.value(boneNameFromLabel(label).toLower(),-1);
        if(target<0){
            result.removed.insert(tf);
            dropDags.insert(dag);
            // ReattachJointControls (createsfmanimation.cpp) log wording.
            report.append(QStringLiteral("Transform %1 removed").arg(QString::fromUtf8(label)));
            continue;
        }
        if(result.targets[target]>=0)
            throw std::runtime_error("More than one existing bone matches a new bone name.");
        result.targets[target]=tf;
        dags[target]=dag;
    }
    for(int i=0;i<dags.size();++i)if(dags[i]>=0){
        const int parent=spec.bones[i].parent;
        const int expected=parent<0?model:dags[parent];
        if(parentByDag.value(dags[i],-1)!=expected)
            throw std::runtime_error("The new model reparents an existing bone. Its animation cannot be kept in the old local space.");
    }
    for(int dag:dropDags){
        for(int child:src[dag].refs("children"))if(child!=-1 && !dropDags.contains(child))
            throw std::runtime_error("Removing a bone would detach another scene object.");
    }
    for(const auto &node:src.nodes){
        if(oldDags.contains(node.ref("scene")))
            throw std::runtime_error("A bone DAG is shared as the root of a scene.");
        if(dropDags.contains(node.ref("overrideParent")) || result.removed.contains(node.ref("overrideParent")))
            throw std::runtime_error("A removed bone is still an override parent.");
    }

    QMap<int,QVector<int>> childrenToAdd;
    QMap<int,QByteArray> renamed;
    for(int i=0;i<result.targets.size();++i){
        const auto label=spec.boneLabel(i);
        if(result.targets[i]>=0){
            const int tf=result.targets[i],dag=dags[i];
            // Stock recordings may prefix the index with a model name.
            // Update just the numeric portion, preserving names used by scripts.
            auto previous=boneNameBytes(src[tf].name);
            auto open=previous.indexOf(" (");
            if(open>0 && boneNameFromLabel(previous)!=previous){
                auto start=previous.lastIndexOf(' ',open-1)+1;
                auto updated=previous.left(start)+QByteArray::number(i)+previous.mid(open);
                if(previous!=updated){
                    out.rename(tf,updated);
                    if(boneNameBytes(src[dag].name)==previous)out.rename(dag,updated);
                    renamed.insert(tf,updated);
                    report.append(QStringLiteral("Transform %1 renamed to %2")
                                  .arg(QString::fromUtf8(previous),QString::fromUtf8(updated)));
                }
            }
            continue;
        }

        const auto &pose=bind[i];
        for(float value:{pose.x,pose.y,pose.z,pose.qx,pose.qy,pose.qz,pose.qw})
            if(!qIsFinite(value))throw std::runtime_error("The new model has an invalid bind pose.");
        const int dag=out.add("DmeDag",label),tf=out.add("DmeTransform",label);
        out.set(dag,"transform",1,word(tf));
        out.set(dag,"visible",4,flag(true));
        out.set(dag,"shape",1,word(-1));
        out.set(tf,"position",10,real(pose.x)+real(pose.y)+real(pose.z));
        out.set(tf,"orientation",13,real(pose.qx)+real(pose.qy)+real(pose.qz)+real(pose.qw));
        const int parent=pose.parent<0?model:dags[pose.parent];
        childrenToAdd[parent].append(dag);
        dags[i]=dag;
        result.targets[i]=tf;
        result.created.insert(tf);
        report.append(QStringLiteral("Adding bone %1").arg(QString::fromUtf8(names[i])));
    }

    QVector<int> oldParents{model};
    for(int tf:old)if(tf>=0 && !result.removed.contains(tf))oldParents.append(dagByTransform.value(tf));
    for(int parent:oldParents){
        const auto &children=src[parent].refs("children");
        QVector<int> kept;
        for(int child:children)if(!dropDags.contains(child))kept.append(child);
        const auto added=childrenToAdd.take(parent);
        if(size_t(kept.size())!=children.size() || !added.isEmpty()){
            const auto *field=src[parent].find("children");
            if(field && (field->kind!=15 || !field->strings.empty()))
                throw std::runtime_error("The bone hierarchy has unsupported child references.");
            kept.append(added);
            out.replaceField(src,parent,"children",15,indexList(kept));
        }
    }
    for(int dag:dags)if(!oldDags.contains(dag))
        out.set(dag,"children",15,indexList(childrenToAdd.value(dag)));
    if(old.size()!=size_t(result.targets.size()) ||
       !std::equal(old.begin(),old.end(),result.targets.cbegin()))
        out.replaceField(src,model,"bones",15,indexList(result.targets));

    for(int id=0;id<int(src.nodes.size());++id){
        const auto &node=src[id];
        if(node.type!="DmeChannel")continue;
        const int tf=node.ref("toElement");
        auto target=renamed.constFind(tf);
        if(target==renamed.cend())continue;
        const auto previous=boneNameBytes(src[tf].name),label=target.value();
        auto channel=boneNameBytes(node.name);
        const auto embedded=channel.indexOf(previous);
        if(!previous.isEmpty() && embedded>=0){
            channel.replace(embedded,previous.size(),label);
            out.rename(id,channel);
            continue;
        }
        const auto space=channel.lastIndexOf(' ');
        bool numeric=false;
        const int index=space<0?-1:channel.mid(space+1).toInt(&numeric);
        int newIndex=int(result.targets.indexOf(tf));
        if(numeric && index==oldIndices.value(tf) && index!=newIndex)
            out.rename(id,channel.left(space+1)+QByteArray::number(newIndex));
    }
    return result;
}
}
