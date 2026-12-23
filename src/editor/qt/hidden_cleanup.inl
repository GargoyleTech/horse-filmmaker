namespace SessionFile {
namespace HiddenCleanup {
// 0x17ec40 checks the target's ancestors first. The following scene
// pass (0x17ca00) treats a visible channel as potential future visibility.
class Edit {
    const dmx::Document &src;
    const QMap<QString,float> &edits;
    QByteArray bytes;
    FrustumDelete::Cuts cuts;
    TrackOwners owners;
    QSet<int> animated,removed;
    QMap<int,int> placements,sets,rigs;
    QString guid(int id)const{return clipGuid(src[id].guid.data());}
    static QByteArray text(dmx::View v){return QByteArray(v.data(),int(v.size()));}
    void unlink(int i,const char *key,const QSet<int> &drop,bool fast=false){
        auto a=src[i].find(key);
        if(a && !drop.isEmpty())cuts.remove(*a,drop,fast);
    }
    void clearRef(int i,const char *field){
        auto a=src[i].find(field);
        if(a && a->kind==1 && src[i].ref(field)>=0)bytes.replace(int(a->data),4,word(-1));
    }
    void shot(int film){
        int root=src[film].ref("scene");
        if(root<0 || placements[root]!=1 || owners.placements[film]>1)return;
        QString prefix=guid(film)+"/";
        auto visible=[&](int id){
            return src.num(id,"visible",1)!=0 && !edits.contains(prefix+guid(id)+"/@hidden");
        };
        QMap<int,int> parent;
        QList<int> queue{root};
        QSet<int> local{root};
        while(!queue.isEmpty()){
            int p=queue.takeLast();
            for(int c:src[p].refs("children"))if(c>0 && FrustumDelete::isDag(src[c].type) &&
                placements[c]==1 && !local.contains(c)){
                parent[c]=p;local.insert(c);queue<<c;
            }
        }
        QSet<int> hidden,dropSets,dropRigs,controlChannels;
        for(int set:src[film].refs("animationSets")){
            if(set==-1){dropSets.insert(-1);continue;}
            if(set<0 || src[set].type!="DmeAnimationSet" || sets[set]!=1)continue;
            int object=-1;
            for(auto name:{"camera","light","gameModel","particle system","particleSystem","dag"}){
                object=src[set].ref(name);if(object!=-1)break;
            }
            if(object==-1){dropSets.insert(set);continue;}
            if(!local.contains(object) || src[object].type=="DmeCamera")continue;
            for(int p=parent.value(object,-1);p>=0;p=parent.value(p,-1)){
                if(visible(p))continue;
                dropSets.insert(set);hidden.insert(object);
                int holder=parent.value(object,-1);
                if(holder>0 && holder!=root && src[holder].type=="DmeDag" &&
                   src[holder].name==src[object].name && src[holder].refs("children").size()==1)
                    hidden.insert(holder);
                for(int ctl:src[set].refs("controls"))if(ctl>=0)
                    for(const auto &attr:src[ctl].attrs)for(int ref:attr.refs)
                        if(ref>0 && src[ref].type=="DmeChannel")controlChannels.insert(ref);
                break;
            }
        }
        unlink(film,"animationSets",dropSets);
        for(int rig:src[film].refs("rigs"))if(rig>0 && rigs[rig]==1){
            QSet<int> drop;
            const auto &entries=src[rig].refs("animSetList");
            for(int entry:entries)if(entry>0 && src[entry].ref("animationSet")>0 &&
                dropSets.contains(src[entry].ref("animationSet")))drop.insert(entry);
            if(drop.isEmpty())continue;
            unlink(rig,"animSetList",drop);
            if(drop.size()==int(entries.size())){
                dropRigs.insert(rig);
                if(local.contains(rig))hidden.insert(rig);
            }
        }
        unlink(film,"rigs",dropRigs);
        // Record all removals per parent before changing its serialized array.
        QSet<int> walked;
        std::function<bool(int,bool)> visit=[&](int p,bool inherited){
            if(walked.contains(p))return false;
            walked.insert(p);
            int kept=0;
            for(int c:src[p].refs("children")){
                if(c<=0 || parent.value(c,-1)!=p || src[c].type=="DmeCamera"){++kept;continue;}
                bool on=inherited && (animated.contains(c) || visible(c));
                if(src[c].type=="DmeDag" && !visit(c,on)){++kept;continue;}
                if(!on)hidden.insert(c);
                if(!hidden.contains(c))++kept;
            }
            return !kept;
        };
        visit(root,true);
        QMap<int,QSet<int>> byParent;
        for(int id:hidden)if(parent.contains(id))byParent[parent.value(id)].insert(id);
        for(auto it=byParent.cbegin();it!=byParent.cend();++it)unlink(it.key(),"children",it.value(),true);
        removed.unite(hidden);removed.unite(dropSets);removed.unite(dropRigs);
        if(hidden.isEmpty() && controlChannels.isEmpty())return;
        QSet<int> targets=hidden;
        for(int obj:hidden){
            for(int bone:src[obj].refs("bones"))if(bone>=0)targets.insert(bone);
            for(int flex:src[obj].refs("globalFlexControllers"))if(flex>=0)targets.insert(flex);
            int tf=src[obj].ref("transform");if(tf>=0)targets.insert(tf);
        }
        for(int dag:local)if(targets.contains(src[dag].ref("overrideParent")))clearRef(dag,"overrideParent");
        // Keep unrelated channels in a mixed recording. A fully detached
        // channel clip leaves its track only if other clips still use it.
        for(int g:src[film].refs("trackGroups"))if(g>=0 && owners.placements[g]==1){
            QSet<int> tracks;
            for(int t:src[g].refs("tracks"))if(t>=0 && owners.placements[t]==1 && src.num(t,"clipType")==0){
                QSet<int> clips;
                for(int c:src[t].refs("children"))if(c>=0 && src[c].type=="DmeChannelsClip" && owners.placements[c]==1){
                    QSet<int> channels;
                    for(int ch:src[c].refs("channels"))if(ch>0){
                        bool owned=controlChannels.contains(ch) || targets.contains(src[ch].ref("toElement")) ||
                                   targets.contains(src[ch].ref("fromElement"));
                        for(auto key:{"animationset","animationSet"}){
                            int set=src[ch].ref(key);
                            if(set>=0 && dropSets.contains(set)){clearRef(ch,key);owned=true;}
                        }
                        if(owned)channels.insert(ch);
                    }
                    if(channels.isEmpty())continue;
                    if(channels.size()==int(src[c].refs("channels").size()))clips.insert(c);
                    else unlink(c,"channels",channels);
                }
                if(clips.isEmpty())continue;
                removed.unite(clips);unlink(t,"children",clips);
                if(clips.size()==int(src[t].refs("children").size()))tracks.insert(t);
            }
            removed.unite(tracks);unlink(g,"tracks",tracks);
        }
    }
public:
    Edit(const dmx::Document &doc,const QByteArray &before,const QMap<QString,float> &state)
        :src(doc),edits(state),bytes(before),cuts(bytes),owners(doc){
        for(const auto &e:src.nodes){
            if(e.type=="DmeChannel" && text(e.str("toAttribute")).toLower()=="visible")animated.insert(e.ref("toElement"));
            if(FrustumDelete::isDag(e.type))for(int c:e.refs("children"))++placements[c];
            if(e.type=="DmeFilmClip"){
                ++placements[e.ref("scene")];
                for(int c:e.refs("animationSets"))++sets[c];
                for(int c:e.refs("rigs"))++rigs[c];
            }
        }
    }
    QByteArray apply(const QStringList &ids,QStringList &out){
        QSet<QString> pending(ids.cbegin(),ids.cend());
        for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeFilmClip" && pending.remove(guid(i)))shot(i);
        if(!pending.isEmpty())throw std::runtime_error("A selected shot is no longer present.");
        out.clear();for(int i:removed)if(i>0)out<<guid(i);
        return cuts.apply();
    }
};
}
static QByteArray cleanHiddenObjects(const QByteArray &before,const QStringList &shots,
                                     const QMap<QString,float> &edits,QStringList &removed){
    const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    return HiddenCleanup::Edit(src,before,edits).apply(shots,removed);
}
}
