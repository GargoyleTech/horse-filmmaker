// Explicit groups must exist before handles and weights resolve their paths.
// Rig ownership is linked separately, once all rig IDs exist in the session.
static QString writeScriptGroups(QByteArray &after,const QVector<ScriptGroup> &groups,bool linkRigs){
    using namespace SessionFile;
    if(groups.isEmpty())return {};
    try{
        dmx::Document src(dmx::Bytes(after.begin(),after.end()));
        const int original=int(src.nodes.size());
        QMap<QString,int> ids;
        QMap<int,int> owner,parents;
        for(int i=0;i<original;++i){
            ids.insert(clipGuid(src[i].guid.data()),i);
            if(src[i].type!="DmeAnimationSet")continue;
            QList<int> todo;todo<<src[i].ref("rootControlGroup");
            QSet<int> seen;
            while(!todo.isEmpty()){
                int g=todo.takeLast();
                if(g<0 || seen.contains(g) || src[g].type!="DmeControlGroup")continue;
                seen<<g;
                owner[g]=owner.value(g,i)==i?i:-1;
                for(int child:src[g].refs("children"))if(child>=0){
                    todo<<child;
                    parents[child]=parents.contains(child)?-2:g;
                }
            }
        }

        DmxWriter doc;doc.import(src,after);
        QMap<int,QVector<int>> children,items,newLists;
        QMap<QPair<int,int>,int> lists;
        QSet<int> roots,created;
        QMap<int,QList<QByteArray>> hidden;
        for(const auto &g:groups){
            const bool addToRig=g.created && !g.rig.isEmpty();
            if(linkRigs && !addToRig && g.hiddenBy.isEmpty())continue;
            int set=ids.value(g.set,-1),id=ids.value(g.id,-1);
            if(set<0 || set>=original || src[set].type!="DmeAnimationSet")
                return QObject::tr("The control group's animation set is unavailable.");
            if(linkRigs){
                int rig=ids.value(addToRig?g.rig:g.hiddenBy,-1);
                if(rig<0 || src[rig].type!="DmeRig" || owner.value(id,-1)!=set)
                    return QObject::tr("The rig or its control group is unavailable.");
                auto key=qMakePair(rig,set);
                int list=lists.value(key,-1);
                if(list<0){
                    for(int i:src[rig].refs("animSetList"))if(i>=0 && src[i].ref("animationSet")==set){
                        if(list>=0 || src[i].type!="DmeRigAnimSetElements")
                            return QObject::tr("The rig has an ambiguous animation set entry.");
                        list=i;
                    }
                    if(list<0){
                        const auto &label=src[set].name;
                        list=doc.add("DmeRigAnimSetElements","rigElements_"+QByteArray(label.data(),int(label.size())));
                        doc.set(list,"animationSet",1,word(set));
                        newLists[rig]<<list;
                    }
                    lists[key]=list;
                }
                if(!g.hiddenBy.isEmpty()){
                    const auto &name=src[id].name;
                    hidden[list]<<QByteArray(name.data(),int(name.size()));
                }
                if(!addToRig)continue;
                bool linked=false;
                if(list<original)for(int entry:src[list].refs("elementList"))if(entry==id){linked=true;break;}
                if(!linked && !items[list].contains(id))items[list]<<id;
                continue;
            }

            if(g.created){
                auto guid=QByteArray::fromHex(g.id.toLatin1());
                if(id>=0 || guid.size()!=16 || guid.toHex()!=g.id.toLatin1() ||
                   g.name.isEmpty() || g.name.contains(QChar(0)) || g.name.contains(QChar(31)))
                    return QObject::tr("Invalid control group name or ID.");
                int parent=ids.value(g.parent,-1);
                if(g.parent.isEmpty()){
                    if(src[set].ref("rootControlGroup")!=-1 || roots.contains(set))
                        return QObject::tr("The animation set already has a root group.");
                    roots<<set;
                }else if(owner.value(parent,-1)!=set)
                    return QObject::tr("The parent group belongs to a different animation set.");
                id=doc.add("DmeControlGroup",g.name.toUtf8(),guid);
                ids.insert(g.id,id);owner[id]=set;created<<id;
                if(parent<0)doc.replaceField(src,set,"rootControlGroup",1,word(id));
                else {children[parent]<<id;parents[id]=parent;}
                doc.set(id,"controls",15,refs({}));
            }else if(id<0 || id>=original || owner.value(id,-1)!=set)
                return QObject::tr("The control group is missing or shared across animation sets.");

            // Apply only explicit edits on imported groups. Newly created
            // groups use CDmeControlGroup::OnConstruction's native defaults.
            auto field=[&](const char *name,int type,const QByteArray &value){
                if(g.created)doc.set(id,name,type,value);
                else doc.replaceField(src,id,name,type,value);
            };
            auto toggle=[&](const char *name,int state){
                if(g.created || state>=0)field(name,4,flag(state!=0));
            };
            toggle("visible",g.visible);
            toggle("selectable",g.selectable);
            toggle("snappable",g.snappable);
            auto color=[&](const char *name,const QByteArray &value){
                if(!value.isEmpty() && value.size()!=4)throw std::runtime_error("Expected an RGBA control group color.");
                if(g.created || !value.isEmpty())field(name,8,value.isEmpty()?QByteArray::fromHex("c8c8c8ff"):value);
            };
            color("groupColor",g.color);
            color("controlColor",g.controlColor);
        }
        // Every changed sibling list is a complete snapshot. Check that
        // each original child, including new groups, has exactly one final
        // parent in the same set. Untouched branches keep their original bytes.
        if(!linkRigs){
            QSet<int> before,afterMove,ordered;
            for(const auto &g:groups)if(g.ordered){
                const int id=ids.value(g.id,-1);
                auto checkOld=[&](int child){
                    if(child<0)return;
                    if(parents.value(child,-1)!=id)throw std::runtime_error("A moved group has multiple parents.");
                    before<<child;
                };
                if(id<original)for(int child:src[id].refs("children"))checkOld(child);
                for(int child:children.value(id))checkOld(child);
                QVector<int> order;
                for(const auto &guid:g.order){
                    if(guid.isEmpty()){order<<-1;continue;}
                    int child=ids.value(guid,-1);
                    if(child<0 || owner.value(child,-1)!=owner.value(id,-1) || afterMove.contains(child))
                        return QObject::tr("Control groups require unique children in the same animation set.");
                    afterMove<<child;order<<child;
                }
                ordered<<id;children[id]=order;
            }
            if(before!=afterMove)return QObject::tr("A control group move would lose or duplicate a child.");
            for(int id:ordered)for(int child:children.value(id))if(child>=0)parents[child]=id;
            for(int child:afterMove){
                int depth=0;
                for(int i=child;i>=0;i=parents.value(i,-1))
                    if(++depth>250 || parents.value(i,-1)==-2)
                        return QObject::tr("Cyclic, shared or excessively deep control groups.");
            }
            for(int g:created)doc.set(g,"children",15,indexList(children.value(g)));
            for(auto it=children.constBegin();it!=children.constEnd();++it)if(it.key()<original){
                if(ordered.contains(it.key()))doc.replaceField(src,it.key(),"children",15,indexList(it.value()));
                else doc.appendRefs(src,it.key(),"children",it.value());
            }
        }
        // CDmeRig tracks hidden groups by name. Binary 5 string arrays
        // store inline NUL-terminated strings, unlike scalar string fields.
        for(int list:lists){
            if(list<original && !hidden.contains(list))continue;
            QList<QByteArray> names;
            if(list<original)if(auto old=src[list].find("hiddenGroups")){
                if(old->kind!=19)return QObject::tr("Unsupported hidden group list.");
                for(const auto &name:old->strings)names<<QByteArray(name.data(),int(name.size()));
            }
            for(const auto &name:hidden.value(list))if(!names.contains(name))names<<name;
            QByteArray data=word(names.size());
            for(const auto &name:names)data+=name+'\0';
            if(list<original)doc.replaceField(src,list,"hiddenGroups",19,data);
            else {
                doc.set(list,"hiddenGroups",19,data);
                if(!items.contains(list))doc.set(list,"elementList",15,word(0));
            }
        }
        for(auto it=items.constBegin();it!=items.constEnd();++it){
            if(it.key()<original)doc.appendRefs(src,it.key(),"elementList",it.value());
            else doc.set(it.key(),"elementList",15,indexList(it.value()));
        }
        for(auto it=newLists.constBegin();it!=newLists.constEnd();++it)
            doc.appendRefs(src,it.key(),"animSetList",it.value());
        if(!linkRigs || !items.isEmpty() || !hidden.isEmpty())after=doc.encode();
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
