namespace FrustumDelete {
using namespace SessionFile;

static bool isDag(dmx::View type){
    return type=="DmeDag" || type=="DmeJoint" || type=="DmeModel" || type=="DmeCamera" ||
           type=="DmeGameModel" || type=="DmeGameSprite" || type=="DmeGamePortal" ||
           type=="DmeGameTempEnt" || type=="DmeGameParticleSystem" || type=="DmeParticleSystem" ||
           type=="DmeLight" || type=="DmePointLight" || type=="DmeDirectionalLight" ||
           type=="DmeAmbientLight" || type=="DmeProjectedLight" || type=="DmeRig" || type=="DmeRigHandle";
}

class Cuts {
    struct Edit {
        std::vector<dmx::Id> refs;
        QByteArray data;
        int length;
    };
    const QByteArray &bytes;
    QMap<int,Edit> edits;
public:
    QSet<int> detached;
    explicit Cuts(const QByteArray &data):bytes(data){}

    const std::vector<dmx::Id> &refs(const dmx::Attr &attr)const{
        if(attr.kind!=15)return attr.refs;
        auto edit=edits.constFind(int(attr.data)-4);
        return edit!=edits.constEnd()?edit->refs:attr.refs;
    }
    int remove(const dmx::Attr &attr,const QSet<int> &removed,bool fast=false){
        if(attr.kind!=15)throw std::runtime_error("Invalid frustum scene or channel array.");
        if(removed.isEmpty())return int(attr.refs.size());
        std::vector<int> entries;
        QVector<int> offsets;
        entries.reserve(attr.refs.size());
        offsets.reserve(int(attr.refs.size())+1);
        int end=int(attr.data),external=0;
        for(int ref:attr.refs){
            entries.push_back(int(offsets.size()));
            offsets<<end;
            end+=4;
            if(ref==-2)end+=int(attr.strings.at(external++).size())+1;
        }
        offsets<<end;
        auto drop=[&](int index){
            int ref=attr.refs[index];
            if(!removed.contains(ref))return false;
            if(ref>=0)detached.insert(ref);
            return true;
        };
        if(fast){
            for(size_t i=0;i<entries.size();){
                if(drop(entries[i])){entries[i]=entries.back();entries.pop_back();}
                else ++i;
            }
        }else entries.erase(std::remove_if(entries.begin(),entries.end(),drop),entries.end());
        int count=int(entries.size());
        if(entries.size()!=attr.refs.size()){
            int start=int(attr.data)-4;
            Edit edit{{},word(count),end-start};
            edit.refs.reserve(entries.size());
            for(int i:entries){
                edit.refs.push_back(attr.refs[i]);
                edit.data.append(bytes.constData()+offsets[i],offsets[i+1]-offsets[i]);
            }
            edits.insert(start,std::move(edit));
        }
        return count;
    }
    QByteArray apply()const{
        QByteArray result=bytes;
        auto it=edits.constEnd();
        while(it!=edits.constBegin()){
            --it;
            result.replace(it.key(),it->length,it->data);
        }
        return result;
    }
};

// TD_DEEP follows scene attributes, including model bones and their
// transforms. Reference-only links restored with NEVERCOPY are excluded.
static QSet<int> sceneElements(const dmx::Document &src,const Cuts &cuts,int scene){
    QSet<int> seen;
    QList<int> work{scene};
    while(!work.isEmpty()){
        int i=work.takeLast();
        if(i<0 || seen.contains(i))continue;
        seen.insert(i);
        for(const auto &a:src[i].attrs){
            if(a.name=="overrideParent" || a.name=="particleSystemDefinition" ||
               (src[i].type=="DmeGlobalFlexControllerOperator" && a.name=="gameModel"))continue;
            for(int ref:cuts.refs(a))if(ref>=0)work<<ref;
        }
    }
    return seen;
}

struct ChannelPruner {
    const dmx::Document &src;
    const QVector<int> &owners;
    Cuts &cuts;
    QSet<int> visited;

    void clip(int id,const QSet<int> &scene,int camera,int cameraTransform){
        if(visited.contains(id))return;
        visited.insert(id);
        if(src[id].type=="DmeFilmClip"){
            // A nested film clip has its own scene and camera context.
            int root=src[id].ref("scene");
            if(root<0)return;
            auto local=sceneElements(src,cuts,root);
            int cam=src[id].ref("camera"),transform=cam<0?-1:src[cam].ref("transform");
            groups(id,local,cam,transform);
        }else groups(id,scene,camera,cameraTransform);
    }
    void groups(int id,const QSet<int> &scene,int camera,int cameraTransform){
        if(int group=src[id].ref("subClipTrackGroup");group>0)
            cleanGroup(group,scene,camera,cameraTransform);
        for(int group:src[id].refs("trackGroups"))
            if(group>0)cleanGroup(group,scene,camera,cameraTransform);
    }
    void cleanGroup(int group,const QSet<int> &scene,int camera,int cameraTransform){
        if(owners[group]!=1 || src[group].type!="DmeTrackGroup")return;
        auto tracks=src[group].find("tracks");
        if(!tracks || tracks->kind!=15)return;
        QSet<int> emptyTracks;
        for(int track:tracks->refs){
            if(track<=0 || owners[track]!=1 || src[track].type!="DmeTrack")continue;
            auto children=src[track].find("children");
            const bool channelTrack=src.num(track,"clipType",-1)==0;
            if(!children){
                if(channelTrack)emptyTracks.insert(track);
                continue;
            }
            if(children->kind!=15)continue;
            if(channelTrack){
                QSet<int> emptyClips;
                for(int item:children->refs){
                    if(item==-2)continue;
                    if(item<=0 || src[item].type!="DmeChannelsClip"){
                        emptyClips.insert(item);
                        continue;
                    }
                    if(owners[item]!=1)continue;
                    auto channels=src[item].find("channels");
                    if(!channels){emptyClips.insert(item);continue;}
                    if(channels->kind!=15)continue;
                    QSet<int> orphaned;
                    for(int channel:channels->refs){
                        if(channel<=0 || src[channel].type!="DmeChannel")continue;
                        int target=src[channel].ref("toElement");
                        if(target==-1 || (target>=0 && target!=camera && target!=cameraTransform &&
                           (src[target].type=="DmeTransform" || isDag(src[target].type)) && !scene.contains(target)))
                            orphaned.insert(channel);
                    }
                    if(cuts.remove(*channels,orphaned,true)==0)emptyClips.insert(item);
                }
                if(cuts.remove(*children,emptyClips)==0)emptyTracks.insert(track);
            }
            for(int item:cuts.refs(*children))if(item>0 && owners[item]==1)
                clip(item,scene,camera,cameraTransform);
        }
        cuts.remove(*tracks,emptyTracks);
    }
};

// The serializer writes an explicit element table. Reclaim only the graph
// detached by these edits, rescuing anything with a remaining outside use.
static QSet<int> detachedGraph(const dmx::Document &src,const Cuts &cuts){
    QSet<int> owned;
    QList<int> work=cuts.detached.values();
    while(!work.isEmpty()){
        int i=work.takeLast();
        if(i<=0 || owned.contains(i))continue;
        owned.insert(i);
        for(const auto &a:src[i].attrs)for(int ref:cuts.refs(a))if(ref>0)work<<ref;
    }
    for(int i=0;i<int(src.nodes.size());++i)if(!owned.contains(i))
        for(const auto &a:src[i].attrs)for(int ref:cuts.refs(a))if(owned.contains(ref))work<<ref;
    while(!work.isEmpty()){
        int i=work.takeLast();
        if(!owned.remove(i))continue;
        for(const auto &a:src[i].attrs)for(int ref:cuts.refs(a))if(owned.contains(ref))work<<ref;
    }
    return owned;
}
}

static QString deleteFrustumObjects(QByteArray &bytes,const QString &shot,const QSet<QString> &ids,QSet<QString> &removed){
    using namespace FrustumDelete;
    if(ids.isEmpty())return {};
    try{
        dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
        if(auto a=src[0].find(overlayName))if(a->kind!=6 || !src.binary(*a).empty())
            return QObject::tr("Cannot update the session's shot settings.");
        int film=-1;
        QVector<int> owners(int(src.nodes.size()),0),placements(owners.size(),0);
        QSet<int> selected;
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &node=src[i];
            if(node.type=="DmeFilmClip" && clipGuid(node.guid.data())==shot)film=i;
            bool dag=isDag(node.type);
            if(dag && ids.contains(clipGuid(node.guid.data())))selected.insert(i);
            for(const auto &a:node.attrs){
                const bool placesDag=(dag && a.name=="children") || (node.type=="DmeFilmClip" && a.name=="scene");
                for(int ref:a.refs)if(ref>=0){
                    ++owners[ref];
                    if(placesDag)++placements[ref];
                }
            }
        }
        if(film<=0)return QObject::tr("Could not locate the current shot.");
        int scene=src[film].ref("scene");
        if(scene<=0 || !isDag(src[scene].type))return {};

        Cuts cuts(bytes);
        QSet<int> visited;
        QList<int> work{scene};
        while(!work.isEmpty()){
            int parent=work.takeLast();
            if(visited.contains(parent) || placements[parent]!=1)continue;
            visited.insert(parent);
            auto children=src[parent].find("children");
            if(!children || children->kind!=15)continue;
            QSet<int> remove;
            for(int child:children->refs){
                if(child<=0 || child==scene || !isDag(src[child].type))continue;
                if(selected.contains(child))remove.insert(child);
                else work<<child;
            }
            cuts.remove(*children,remove);
        }
        if(cuts.detached.isEmpty())return {};

        for(int node:cuts.detached)removed.insert(clipGuid(src[node].guid.data()));
        int camera=src[film].ref("camera"),cameraTransform=camera<0?-1:src[camera].ref("transform");
        ChannelPruner pruner{src,owners,cuts,{film}};
        pruner.groups(film,sceneElements(src,cuts,scene),camera,cameraTransform);
        auto erased=detachedGraph(src,cuts);
        QByteArray next=cuts.apply();
        if(!erased.isEmpty()){
            dmx::Document changed(dmx::Bytes(next.begin(),next.end()));
            DmxWriter out;
            out.import(changed,next);
            out.eraseElements(changed,erased);
            next=out.encode();
        }
        bytes.swap(next);
        return {};
    }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
}
