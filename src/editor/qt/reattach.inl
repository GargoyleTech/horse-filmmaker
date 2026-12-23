#include "reattach_bones.inl"
#include "reattach_face.inl"
namespace SessionFile { namespace Reattach {
// Retain user folders and their colors. Only assign default group paths
// to controls that did not already belong to a group.
static void updateGroups(ChannelWriter &w,const dmx::Document &src,int set,const QSet<int> &removed){
    auto &out=w.d;
    int root=src[set].ref("rootControlGroup");
    QMap<int,QVector<int>> children,members;
    QMap<QString,int> paths;
    QSet<int> placed,seen;
    auto read=[&](auto &&self,int id,QString path,int depth)->void{
        if(depth>128 || seen.contains(id))throw std::runtime_error("Shared or cyclic control group.");
        seen.insert(id);paths[path]=id;
        for(int c:src[id].refs("controls"))if(!removed.contains(c)){members[id]<<c;placed.insert(c);}
        for(int g:src[id].refs("children"))if(g>=0){
            children[id]<<g;
            self(self,g,path+(path.isEmpty()?QString():QString(QChar(31)))+SceneTree::name(src[g]),depth+1);
        }
    };
    if(root>=0)read(read,root,{},0);
    else{
        root=out.add("DmeControlGroup","rootGroup");
        out.replaceField(src,set,"rootControlGroup",1,word(root));
        paths[QString()]=root;seen.insert(root);
    }
    QVector<int> controls;
    for(int c:src[set].refs("controls"))if(c>=0 && !removed.contains(c)){
        controls<<c;
        if(!placed.contains(c))w.folders[c]=resolveFolder(SceneTree::name(src[c]),src[c].type=="DmeTransformControl");
    }
    controls+=w.controls;
    QMultiMap<int,int> sorted;
    for(int c:controls)if(!placed.contains(c))sorted.insert(w.folders.value(c).order,c);
    for(int c:sorted){
        auto folder=w.folders.value(c);
        int parent=root;QString path;
        for(auto label:folder.path.split(QChar(31),Qt::SkipEmptyParts)){
            if(!path.isEmpty())path+=QChar(31);
            path+=label;
            if(!paths.contains(path)){
                int id=out.add("DmeControlGroup",label.toUtf8());
                unsigned color=folderColors.value(path,folder.color);
                QByteArray rgb;rgb+=char(color>>16);rgb+=char(color>>8);rgb+=char(color);rgb+=char(255);
                out.set(id,"groupColor",8,rgb);
                seen.insert(id);paths[path]=id;children[parent]<<id;
            }
            parent=paths[path];
        }
        members[parent]<<c;
    }
    for(int id:seen){
        if(id<int(src.nodes.size())){
            out.replaceField(src,id,"controls",15,indexList(members.value(id)));
            out.replaceField(src,id,"children",15,indexList(children.value(id)));
        }else{
            out.set(id,"controls",15,indexList(members.value(id)));
            out.set(id,"children",15,indexList(children.value(id)));
            for(auto field:{"visible","selectable","snappable"})out.set(id,field,4,flag(true));
        }
    }
    out.replaceField(src,set,"controls",15,indexList(controls));
}
struct Pass {
    const dmx::Document &src;
    DmxWriter &out;
    QStringList &report;
    QMap<int,QVector<int>> drivers,add;
    QMap<int,int> users,parents,controlUsers,setUsers;
    QSet<int> drop,visited;
    explicit Pass(const dmx::Document &s,DmxWriter &d,QStringList &r):src(s),out(d),report(r){
        for(const auto &node:src.nodes){
            for(auto field:{"children","tracks","trackGroups","scene","animationSets","rootControlGroup"})
                for(int i:node.refs(field))if(i>=0)++parents[i];
            if(node.type=="DmeAnimationSet"){
                int m=node.ref("gameModel");if(m>=0)++setUsers[m];
                for(int c:node.refs("controls"))if(c>=0)++controlUsers[c];
            }
            if(node.type=="DmeChannelsClip")for(int c:node.refs("channels"))if(c>=0){
                ++users[c];
                int target=src[c].ref("toElement");
                if(target>=0)drivers[target]<<c;
            }
        }
    }
    void joint(ChannelWriter &w,int t,const BonePose &b,const QSet<int> &local,const QSet<int> &controls){
        int ch[2]={-1,-1},ctrl=-1;
        for(int c:drivers.value(t)){
            auto attr=src[c].str("toAttribute");
            int i=attr=="orientation"?1:attr=="position"?0:-1;
            if(i<0)continue;
            if(ch[i]>=0 || !local.contains(c) || users.value(c)!=1)
                throw std::runtime_error("Overlapping or shared bone animation. Reattachment canceled.");
            ch[i]=c;
            int from=src[c].ref("fromElement");
            if(from>=0 && from!=t){
                if(!controls.contains(from) || src[from].type!="DmeTransformControl" || (ctrl>=0 && ctrl!=from))
                    throw std::runtime_error("A joint has an external transform driver. Reattachment canceled.");
                ctrl=from;
            }
        }
        QByteArray p=real(b.x)+real(b.y)+real(b.z),q=real(b.qx)+real(b.qy)+real(b.qz)+real(b.qw);
        QByteArray name(b.name);
        if(ctrl<0){
            ctrl=out.add("DmeTransformControl",name);w.controls<<ctrl;
            w.folders[ctrl]=resolveFolder(QString::fromUtf8(name),true);
            report<<QObject::tr("Attached joint control %1.").arg(QString::fromUtf8(name));
        }
        bool fresh=ctrl>=int(src.nodes.size());
        for(int i=0;i<2;++i){
            auto field=i?"orientation":"position",value=i?"valueOrientation":"valuePosition",
                 def=i?"defaultOrientation":"defaultPosition",link=i?"orientationChannel":"positionChannel";
            int kind=i?13:10;
            auto pose=i?q:p;
            if(fresh || !src[ctrl].find(def))out.set(ctrl,def,kind,pose);
            if(fresh || !src[ctrl].find(value))out.set(ctrl,value,kind,pose);
            int c=ch[i];
            if(c<0){
                c=out.add("DmeChannel",w.label+"_"+name+(i?"_rot_channel":"_pos_channel"));
                QByteArray type=i?"DmeQuaternionLog":"DmeVector3Log";
                int log=out.add(type,name),layer=out.add(type+"Layer",name);
                out.set(c,"toElement",1,word(t));out.set(c,"toAttribute",5,out.text(field));
                out.set(c,"fromElement",1,word(ctrl));out.set(c,"fromAttribute",5,out.text(value));
                out.set(c,"mode",2,word(3));out.set(c,"log",1,word(log));
                out.set(log,"layers",15,refs({layer}));out.set(log,"usedefaultvalue",4,flag(false));
                w.writeSamples(log,layer,name,kind+14,pose);w.channels<<c;
            }else if(src[c].ref("fromElement")!=ctrl || src[c].str("fromAttribute")!=value){
                out.replaceField(src,c,"fromElement",1,word(ctrl));
                out.replaceField(src,c,"fromAttribute",5,out.text(value));
            }
            if(fresh)out.set(ctrl,link,1,word(c));
            else if(src[ctrl].ref(link)!=c)out.replaceField(src,ctrl,link,1,word(c));
        }
    }
    void shot(int id,const QStringList &filter){
        QMap<int,int> sets;
        QVector<int> models,clips;
        QSet<int> local,unsafe;
        for(int set:src[id].refs("animationSets"))if(set>=0){
            int model=src[set].ref("gameModel");if(model<0)continue;
            if(sets.contains(model) || parents.value(set)>1)throw std::runtime_error("Shared model animation set.");
            sets[model]=set;models<<model;
        }
        QSet<int> scanned;
        auto descend=[&](auto &&self,int dag,bool shared,int depth)->void{
            if(dag<0)return;
            if(depth>256 || scanned.contains(dag))throw std::runtime_error("Shared or cyclic scene hierarchy.");
            scanned.insert(dag);shared|=parents.value(dag)>1;
            if(src[dag].type=="DmeGameModel"){
                if(shared)unsafe.insert(dag);
                if(!sets.contains(dag))models<<dag;
                return;
            }
            for(int child:src[dag].refs("children"))self(self,child,shared,depth+1);
        };
        descend(descend,src[id].ref("scene"),false,0);
        for(int g:src[id].refs("trackGroups"))if(g>=0)
            for(int t:src[g].refs("tracks"))if(t>=0)
                for(int clip:src[t].refs("children"))if(clip>=0 && src[clip].type=="DmeChannelsClip"){
                    clips<<clip;
                    if(parents.value(g)>1 || parents.value(t)>1 || parents.value(clip)>1)unsafe.insert(clip);
                    for(int c:src[clip].refs("channels"))if(c>=0)local.insert(c);
                }
        for(int model:models){
            if(!filter.isEmpty() && !filter.contains(SceneTree::guid(src,model)))continue;
            const auto &m=src[model];int set=sets.value(model,-1);
            QSet<int> targets{model};
            if(m.ref("transform")>=0)targets.insert(m.ref("transform"));
            for(auto field:{"bones","globalFlexControllers"})for(int t:m.refs(field))if(t>=0)targets.insert(t);
            int dest=-1;
            for(int clip:clips)for(int c:src[clip].refs("channels"))if(c>=0 && targets.contains(src[c].ref("toElement"))){
                if(unsafe.contains(clip) || users.value(c)>1)throw std::runtime_error("Shared model channel placement.");
                if(dest<0)dest=clip;
            }
            if(dest<0){
                // ReattachAnimationSetToGameModel (createsfmanimation.cpp:426).
                if(set>=0)report<<QObject::tr("Could not find channels clip associated with animation set %1!").arg(SceneTree::name(src[set]));
                continue;
            }
            if(visited.contains(model) || unsafe.contains(model) || parents.value(model)>1 ||
               setUsers.value(model)>(set>=0?1:0))
                throw std::runtime_error("Shared model across scene placements.");
            visited.insert(model);
            AddedModel spec;spec.name=SceneTree::name(m);spec.shot=SceneTree::guid(src,id);
            auto path=m.str("modelName");spec.path=QString::fromUtf8(path.data(),int(path.size())).replace('\\','/');
            if(!validModel(spec)){
                report<<QObject::tr("Skipped %1. Model unavailable or unsupported.").arg(spec.name);continue;
            }
            // Retail prints a header before each model's non-empty log:
            // "ReattachToModel '<set>' '<model>' ('<mdl>')" (createsfmanimation.cpp:458)
            // or, without a set, "ReattachToModel '<model>' ('<mdl>')" (moviedoc.cpp:3008).
            const int logStart=report.size();
            const QString header=set>=0?QStringLiteral("ReattachToModel '%1' '%2' ('%3')").arg(SceneTree::name(src[set]),spec.name,QString::fromUtf8(path.data(),int(path.size()))):
                QStringLiteral("ReattachToModel '%1' ('%2')").arg(spec.name,QString::fromUtf8(path.data(),int(path.size())));
            ChannelWriter w(out,spec.name.toUtf8());w.character=true;
            QSet<int> removeControls,removeChannels,controls;
            if(set>=0){
                if(parents.value(src[set].ref("rootControlGroup"))>1)
                    throw std::runtime_error("Two sets share their control tree.");
                for(int ctrl:src[set].refs("controls"))if(ctrl>=0){
                    if(controlUsers.value(ctrl)>1)throw std::runtime_error("A control belongs to multiple sets.");
                    controls.insert(ctrl);
                }
                reconcileFace(w,src,model,set,spec,removeChannels,removeControls,report);
            }
            auto bones=remapBones(out,src,model,spec,report);
            QSet<int> stale=bones.removed;
            for(int i=0;i<bones.targets.size();++i){
                int t=bones.targets.at(i);
                if(set<0)continue;
                if(spec.procedural.contains(i) && src.num(model,"evaluateProceduralBones",1))stale.insert(t);
                else joint(w,t,spec.bones.at(i),local,controls);
            }
            if(!bones.removed.isEmpty())for(int child=0;child<int(src.nodes.size());++child)
                if(bones.removed.contains(src[child].ref("transform")))stale.insert(child);
            for(int target:stale)for(int c:drivers.value(target)){
                removeChannels.insert(c);
                int ctrl=src[c].ref("fromElement");
                if(controls.contains(ctrl))removeControls.insert(ctrl);
            }
            for(int c:removeChannels)if(!local.contains(c) || users.value(c)!=1)
                throw std::runtime_error("A removed controller is used outside the selected shot.");
            for(int c:local)if(!removeChannels.contains(c) && removeControls.contains(src[c].ref("fromElement")))
                throw std::runtime_error("A removed control is still driving a retained channel.");
            drop.unite(removeChannels);add[dest]+=w.channels;
            if(set>=0)updateGroups(w,src,set,removeControls);
            if(report.size()>logStart)report.insert(logStart,header);
        }
    }
    void finish(){
        for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeChannelsClip"){
            QVector<int> channels;bool changed=add.contains(i) && !add.value(i).isEmpty();
            for(int c:src[i].refs("channels"))if(drop.contains(c))changed=true;else channels<<c;
            if(changed)out.replaceField(src,i,"channels",15,indexList(channels+add.value(i)));
        }
    }
};
}
static QByteArray reattachModels(const QByteArray &before,const QStringList &shots,QStringList &report,const QStringList &filter={}){
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    DmxWriter out;out.import(src,before);
    Reattach::Pass pass(src,out,report);
    for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeFilmClip" && shots.contains(SceneTree::guid(src,i)))pass.shot(i,filter);
    pass.finish();
    return out.encode();
}
}
