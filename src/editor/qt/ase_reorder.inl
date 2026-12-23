    // CQAnimationSetControlTree 0x84110, top and bottom drop zones. In the
    // flat list it calls ReorderAnimationSets_92d10 ("Reorder Animationsets"):
    // the selected sets move as one block and keep their array order. In the
    // scene hierarchy view it calls ReparentAnimationSets_92f20 with the
    // parent and insert-before DAG that AnimationTree::reorderTarget chose.
    void dropSetOrder(const QString &target,bool below){
        QString error;
        if(sceneHierarchy->isChecked()){
            auto tree=static_cast<AnimationTree*>(sets);
            error=reparentSets(tree->dropParent,tree->dropBefore,tree->dropAfter);
        }else error=reorderSets(target,below);
        if(!error.isEmpty())statusBar()->showMessage(error,7000);
    }
    // The selected object rows. A selected branch carries its selected
    // descendants with it.
    QStringList movingSets(){
        QStringList moving;
        for(QTreeWidgetItemIterator it(sets,QTreeWidgetItemIterator::Selected);*it;++it){
            auto id=objectId(*it);
            if(id.isEmpty() || moving.contains(id))continue;
            bool inner=false;
            for(auto p=(*it)->parent();p && !inner;p=p->parent())inner=p->isSelected() && !objectId(p).isEmpty();
            if(!inner)moving<<id;
        }
        return moving;
    }
    // CQAnimationSetEditorController::ReparentAnimationSets (0x92f20). The
    // new parent is explicit (a drop into a group), the parent of the
    // insert-before DAG, the parent of the row the drop followed, or the
    // scene. Each DAG that changes parent keeps its world transform at the
    // playhead: SetDagTransforms (0x727d00) rebases the local transform,
    // every position/orientation log layer key and the transform control
    // values by inverse(new parent world) * old parent world. A model,
    // camera, light or particle system is first wrapped in a new DmeDag
    // named after its animation set and the wrapper takes the change.
    // x64: a drop within the same parent only reorders and never wraps,
    // unlike retail, which wraps non-DmeDag sets on every hierarchy drop.
    QString reparentSets(QString parent,const QString &beforeId,const QString &afterId){
        pause();
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || s.shotId==-1 || !s.film)
            return tr("Wait for the current frame to finish loading.");
        const auto shotId=s.uid(s.shotId);
        const auto moving=movingSets();
        if(moving.isEmpty() || moving.contains(beforeId) || moving.contains(afterId))return {};
        if(!beforeId.isEmpty())parent=hierarchy.nodes.value(beforeId).parent;
        else if(!afterId.isEmpty())parent=hierarchy.nodes.value(afterId).parent;
        else if(parent.isEmpty())parent=hierarchy.root;
        if(parent.isEmpty())return tr("This row cannot be reparented.");
        if(moving.contains(parent))return {};
        QByteArray before,after;int privateCount=0;
        auto error=renderSession(before,privateCount);
        if(!error.isEmpty())return error;
        bool reparented=false;
        try{
            using namespace SessionFile;
            using Local=StaticBake::Local;
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            auto isDag=[&](int i){
                return i>=0 && QtLinkAccepts("DmeDag",QByteArray(src[i].type.data(),int(src[i].type.size())).constData());
            };
            const int shot=Transfer::find(src,shotId);
            if(shot<0)return tr("The current shot is no longer available.");
            const int dest=Transfer::find(src,parent);
            if(!isDag(dest))return tr("The scene parent is no longer available.");
            QHash<int,QVector<int>> parents;
            QHash<int,int> users;
            for(int i=0;i<int(src.nodes.size());++i){
                if(isDag(i))for(int c:src[i].refs("children"))if(c>=0)parents[c]<<i;
                for(const auto &a:src[i].attrs)if(a.name=="transform" || a.name=="log" || a.name=="layers")
                    for(int r:a.refs)if(r>=0)++users[r];
            }
            struct Move {int element=-1,old=-1;QByteArray wrap;};
            QVector<Move> moves;
            QSet<int> movedIds;
            for(const auto &id:moving){
                int m=Transfer::find(src,id);
                if(m<0)return tr("The selected scene element is no longer available.");
                const auto owners=parents.value(m);
                // 0x92f20 skips a DAG without a parent (the shot camera
                // outside the scene).
                if(owners.isEmpty())continue;
                if(owners.size()!=1)
                    return tr("'%1' has more than one parent DAG.").arg(SceneTree::name(src[m]));
                Move move;move.element=m;move.old=owners.first();
                // A locked DAG takes its world transform from the override
                // parent, so rebasing it under a new parent would move it.
                if(move.old!=dest && src[m].ref("overrideParent")>=0)
                    return tr("'%1' is locked to another DAG. Unlock it before moving it under a different parent.").arg(SceneTree::name(src[m]));
                if(move.old!=dest && src[m].type!="DmeDag"){
                    // FindAnimationSetForDag: no set, no move.
                    for(int a:src[shot].refs("animationSets"))if(a>=0 && move.wrap.isEmpty())
                        for(auto attr:{"gameModel","light","camera","particleSystem","dag"})if(src[a].ref(attr)==m){
                            move.wrap=QByteArray(src[a].name.data(),int(src[a].name.size()));
                            if(move.wrap.isEmpty())move.wrap="group";
                            break;
                        }
                    if(move.wrap.isEmpty())continue;
                }
                moves<<move;movedIds.insert(m);
            }
            if(moves.isEmpty())return {};
            for(int p=dest,depth=0;p>=0 && depth<256;++depth){
                if(movedIds.contains(p))return tr("Cannot move a DAG under itself or one of its children.");
                const auto up=parents.value(p);
                p=up.isEmpty()?-1:up.first();
            }
            auto read=[](const float *v){
                Local result{{v[0],v[1],v[2]},QQuaternion(v[6],v[3],v[4],v[5])};
                if(!qIsFinite(result.p.lengthSquared()) || !qIsFinite(result.q.lengthSquared()) ||
                   qAbs(result.q.lengthSquared()-1.f)>.02f)throw std::runtime_error("Invalid transform.");
                result.q.normalize();return result;
            };
            auto encode=[](const Local &v,bool rotation){
                if(!qIsFinite(v.p.lengthSquared()) || !qIsFinite(v.q.lengthSquared()))
                    throw std::runtime_error("Invalid reparented transform.");
                return rotation?real(v.q.x())+real(v.q.y())+real(v.q.z())+real(v.q.scalar()):
                                real(v.p.x())+real(v.p.y())+real(v.p.z());
            };
            // A DAG only in the rendered session: an unsaved Group Selected
            // Dags group, or the Lights group writeLights adds for new lights.
            // Both have identity transforms, which this checks.
            auto passThrough=[&](int id){
                const auto key=clipGuid(src[id].guid.data());
                if(hierarchy.nodes.value(key).created)return true;
                if(hierarchy.nodes.contains(key) || src[id].type!="DmeDag")return false;
                const int t=src[id].ref("transform");
                if(t<0)return true;
                if(src[t].type!="DmeTransform")return false;
                auto p=src[t].find("position"),q=src[t].find("orientation");
                if((p && p->kind!=10) || (q && q->kind!=13))return false;
                for(int k=0;k<3 && p;++k)if(qAbs(src.number(*p,0,k))>1e-5)return false;
                const double ident[4]={0,0,0,1};
                for(int k=0;k<4 && q;++k)if(qAbs(src.number(*q,0,k)-ident[k])>1e-5)return false;
                return src[id].ref("overrideParent")<0;
            };
            // CDmeDag::GetParentAbsTransforms at the playhead.
            // A group made by Group Selected Dags is only in the rendered
            // session until the film reloads. Its transform is identity, so
            // it has the world transform of its nearest loaded ancestor.
            auto world=[&](int id){
                float p[7];void *ptr=nullptr;const int asked=id;
                for(int depth=0;id>=0 && depth<256;++depth){
                    ptr=QtScriptDagById(s.film,src[id].guid.data());
                    if(ptr || !passThrough(id))break;
                    const auto up=parents.value(id);
                    id=up.size()==1?up.first():-1;
                }
                if(!ptr || !QtDagPose(ptr,p))
                    throw std::runtime_error(("Cannot evaluate the world transform of '"+SceneTree::name(src[asked]).toStdString()+
                        "'. Check for locks, scale or shared parents.").c_str());
                return read(p);
            };
            // The nearest DAG above id that is not a pass-through group.
            auto anchor=[&](int id){
                for(int depth=0;id>=0 && depth<256 && passThrough(id);++depth){
                    const auto up=parents.value(id);
                    id=up.size()==1?up.first():-1;
                }
                return id;
            };
            Local fromWorld;
            bool haveDest=false;
            QHash<int,Local> deltas;
            for(const auto &move:moves)if(move.old!=dest && !deltas.contains(move.old)){
                // Unsaved groups are identity, so a move between parents
                // that share their nearest loaded DAG keeps its local values.
                if(anchor(dest)>=0 && anchor(dest)==anchor(move.old)){deltas.insert(move.old,Local{});continue;}
                if(!haveDest){
                    Local base=world(dest);
                    QQuaternion inverse=base.q.conjugated();
                    fromWorld={inverse.rotatedVector(-base.p),inverse};haveDest=true;
                }
                deltas.insert(move.old,fromWorld.compose(world(move.old)));
            }
            DmxWriter out;out.import(src,before);
            QMap<int,QVector<int>> lists;
            auto list=[&](int id)->QVector<int>&{
                if(!lists.contains(id)){
                    auto a=src[id].find("children");
                    if(a && (a->kind!=15 || !a->strings.empty()))
                        throw std::runtime_error("Cannot change external DAG child references.");
                    QVector<int> items;
                    for(int c:src[id].refs("children"))items<<c;
                    lists.insert(id,items);
                }
                return lists[id];
            };
            for(const auto &move:moves)list(move.old).removeAll(move.element);
            auto &target=list(dest);
            int pos=target.size();
            if(!beforeId.isEmpty()){
                int b=Transfer::find(src,beforeId);
                int at=b<0?-1:target.indexOf(b);
                if(at>=0)pos=at;
            }
            QSet<QString> writtenControls;
            QSet<int> rebasedLogs;
            // SetDagTransforms (0x727d00) on an existing DmeDag.
            auto rebase=[&](int dag,const Local &delta){
                int t=src[dag].ref("transform");
                if(t<0 || src[t].type!="DmeTransform")return;
                if(users.value(t)!=1)throw std::runtime_error("A moved DAG shares its transform.");
                auto p=src[t].find("position"),q=src[t].find("orientation");
                if((p && p->kind!=10) || (q && q->kind!=13))throw std::runtime_error("Invalid DAG transform.");
                float v[]={0.f,0.f,0.f,0.f,0.f,0.f,1.f};
                for(int k=0;k<3 && p;++k)v[k]=float(src.number(*p,0,k));
                for(int k=0;k<4 && q;++k)v[3+k]=float(src.number(*q,0,k));
                const Local local=delta.compose(read(v));
                out.replaceField(src,t,"position",10,encode(local,false));
                out.replaceField(src,t,"orientation",13,encode(local,true));
                for(int i=0;i<int(src.nodes.size());++i){
                    const auto &e=src[i];
                    if(e.type!="DmeChannel" || e.ref("toElement")!=t)continue;
                    auto raw=e.str("toAttribute");
                    auto field=QByteArray(raw.data(),int(raw.size())).toLower();
                    if(field!="position" && field!="orientation")continue;
                    const bool rot=field=="orientation";
                    int control=e.ref("fromElement");
                    auto from=e.str("fromAttribute");
                    auto attr=QByteArray(from.data(),int(from.size()));
                    if(control>=0 && src[control].type=="DmeTransformControl" &&
                       !writtenControls.contains(QString::number(control)+attr)){
                        auto a=src[control].find(attr.constData());
                        if(a && a->kind==(rot?13:10)){
                            writtenControls.insert(QString::number(control)+attr);
                            out.replaceField(src,control,attr.constData(),rot?13:10,encode(local,rot));
                        }
                    }
                    int log=e.ref("log");
                    if(log<0 || rebasedLogs.contains(log))continue;
                    if(users.value(log)!=1 || src[log].type!=(rot?"DmeQuaternionLog":"DmeVector3Log"))
                        throw std::runtime_error("A moved DAG has a shared or unsupported transform log.");
                    rebasedLogs.insert(log);
                    for(int id:src[log].refs("layers")){
                        if(id<0)continue;
                        if(users.value(id)!=1 || src[id].type!=(rot?"DmeQuaternionLogLayer":"DmeVector3LogLayer"))
                            throw std::runtime_error("A moved DAG has a shared or unsupported log layer.");
                        const auto &node=src[id];
                        auto times=node.find("times"),values=node.find("values"),packed=node.find("compressed");
                        if(!times || !times->count)continue;
                        const int type=rot?13:10,width=rot?16:12;
                        if(times->kind!=21 || times->count>INT_MAX/width)throw std::runtime_error("Invalid key times.");
                        const int n=int(times->count);
                        QByteArray data;
                        if(packed && !src.binary(*packed).empty()){
                            HandleTrim::Samples samples;
                            if(!QtReadBakeLayer(node.guid.data(),&samples,HandleTrim::Samples::send) ||
                               samples.count!=n || samples.width!=width || samples.times!=before.mid(times->data,n*4))
                                throw std::runtime_error("Cannot unpack a moved DAG's animation.");
                            data=samples.values;
                            out.replaceField(src,id,"compressed",6,word(0));
                        }else{
                            if(!values || values->kind!=type+14 || values->count!=times->count)
                                throw std::runtime_error("Invalid transform keys.");
                            data=before.mid(values->data,n*width);
                        }
                        if(data.size()!=n*width)throw std::runtime_error("Incomplete transform keys.");
                        QByteArray result=word(n);
                        result.reserve(4+data.size());
                        for(int j=0;j<n;++j){
                            float key[]={0.f,0.f,0.f,0.f,0.f,0.f,1.f};
                            memcpy(key+(rot?3:0),data.constData()+j*width,width);
                            result+=encode(delta.compose(read(key)),rot);
                        }
                        out.replaceField(src,id,"values",type+14,result);
                    }
                }
            };
            QVector<int> inserted;
            for(const auto &move:moves){
                int item=move.element;
                if(move.old!=dest){
                    reparented=true;
                    const Local delta=deltas.value(move.old);
                    if(!move.wrap.isEmpty()){
                        item=out.add("DmeDag",move.wrap);
                        int tf=out.add("DmeTransform",move.wrap);
                        out.set(item,"transform",1,word(tf));out.set(item,"visible",4,flag(true));
                        out.set(item,"shape",1,word(-1));
                        out.set(item,"children",15,indexList({move.element}));
                        out.set(tf,"position",10,encode(delta,false));
                        out.set(tf,"orientation",13,encode(delta,true));
                    }else if(!delta.identity())rebase(move.element,delta);
                }
                inserted<<item;
            }
            for(int j=0;j<inserted.size();++j)target.insert(pos+j,inserted[j]);
            bool changed=reparented;
            for(auto it=lists.constBegin();it!=lists.constEnd();++it){
                QVector<int> old;
                for(int c:src[it.key()].refs("children"))old<<c;
                if(old==it.value())continue;
                changed=true;
                out.replaceField(src,it.key(),"children",15,indexList(it.value()));
            }
            if(!changed)return {};
            after=out.encode();
        }catch(const std::exception &e){return utf(e.what());}
        ClipHistory::Change step;
        step.label=tr("Reparent Animationsets");
        step.from.selection=step.to.selection=shotId;
        step.from.object=step.to.object=moving.first();
        for(const auto &id:moving)step.from.selectedControls<<"set/"+id;
        step.to.selectedControls=step.from.selectedControls;
        step.from.frame=s.frame;
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        return finishStructure(step,before,after,s.frame);
    }
    QString reorderSets(const QString &target,bool below){
        pause();
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || s.shotId==-1 || !s.film)
            return tr("Wait for the current frame to finish loading.");
        const bool nested=sceneHierarchy->isChecked();
        const auto shotId=s.uid(s.shotId);
        // A selected branch carries its selected descendants with it.
        QStringList moving;
        for(QTreeWidgetItemIterator it(sets,QTreeWidgetItemIterator::Selected);*it;++it){
            auto id=objectId(*it);
            if(id.isEmpty() || moving.contains(id))continue;
            bool inner=false;
            for(auto p=(*it)->parent();p && !inner;p=p->parent())inner=p->isSelected() && !objectId(p).isEmpty();
            if(!inner)moving<<id;
        }
        if(moving.isEmpty() || moving.contains(target))return {};
        QString parent;
        if(nested){
            parent=target.isEmpty()?hierarchy.root:hierarchy.nodes.value(target).parent;
            if(parent.isEmpty())return tr("This row cannot be reordered.");
            for(const auto &id:moving)if(hierarchy.nodes.value(id).parent!=parent)
                return tr("Moving animation sets under another DAG is not supported here. Drop beside a sibling to reorder.");
        }
        QByteArray before,after;int privateCount=0;
        auto error=renderSession(before,privateCount);
        if(!error.isEmpty())return error;
        try{
            using namespace SessionFile;
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            const int shot=Transfer::find(src,shotId);
            if(shot<0)return tr("The current shot is no longer available.");
            const int owner=nested?Transfer::find(src,parent):shot;
            const char *field=nested?"children":"animationSets";
            if(owner<0)return tr("The scene parent is no longer available.");
            auto a=src[owner].find(field);
            if(!a || a->kind!=15 || !a->strings.empty())return tr("Cannot reorder external element references.");
            // Flat rows are keyed by the set's target, as in TreeGroups::read.
            auto key=[&](int i)->QString{
                if(i<0)return {};
                if(nested)return SceneTree::guid(src,i);
                for(auto name:{"gameModel","light","camera","particleSystem","dag"}){
                    int t=src[i].ref(name);
                    if(t>=0)return SceneTree::guid(src,t);
                }
                return {};
            };
            const auto &list=src[owner].refs(field);
            QVector<int> old,keep,moved;
            for(int i:list){
                old<<i;
                auto id=key(i);
                if(!id.isEmpty() && moving.contains(id))moved<<i;else keep<<i;
            }
            if(moved.size()!=moving.size())
                return nested?tr("Select sibling rows under one scene parent."):tr("Select whole animation sets in the current shot.");
            int pos=keep.size();
            if(!target.isEmpty()){
                pos=-1;
                for(int j=0;j<keep.size();++j)if(key(keep[j])==target){pos=j+(below?1:0);break;}
                if(pos<0)return tr("The drop target is not in the same list.");
            }
            QVector<int> order=keep;
            for(int j=0;j<moved.size();++j)order.insert(pos+j,moved[j]);
            if(order==old)return {};
            DmxWriter out;out.import(src,before);
            out.replaceField(src,owner,field,15,indexList(order));
            after=out.encode();
        }catch(const std::exception &e){return utf(e.what());}
        ClipHistory::Change step;
        step.label=nested?tr("Reparent Animationsets"):tr("Reorder Animationsets");
        step.from.selection=step.to.selection=shotId;
        step.from.object=step.to.object=moving.first();
        for(const auto &id:moving)step.from.selectedControls<<"set/"+id;
        step.to.selectedControls=step.from.selectedControls;
        step.from.frame=s.frame;
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        return finishStructure(step,before,after,s.frame);
    }
