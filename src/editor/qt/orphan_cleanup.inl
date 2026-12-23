namespace SessionFile {
namespace OrphanCleanup {
struct Scene {
    QSet<int> elements;
    int camera=-1,cameraTransform=-1;
    bool canCheckMembership=true;
};

static bool sceneTarget(dmx::View type){
    return type=="DmeTransform" || FrustumDelete::isDag(type) || type=="DmeSpotLight" ||
           type=="DmeSkinnerJoint" || type=="DmeSkinner" || type=="DmeProceduralBone" ||
           type=="DmeMatSysRoot";
}

static bool otherClip(dmx::View type){
    return type=="DmeFilmClip" || type=="DmeSoundClip" || type=="DmeFXClip" ||
           type=="DmeMaterialOverlayFXClip";
}

class Cleanup {
    const dmx::Document &src;
    TrackOwners owners;
    QVector<int> parent;
    QSet<int> clipsVisited,groupsVisited;
    FrustumDelete::Cuts cuts;
    QStringList removed;

    const dmx::Attr *array(int id,const char *field)const{
        const auto *attr=src[id].find(field);
        if(attr && attr->kind!=15)
            throw std::runtime_error("A timeline reference list has an unsupported type.");
        return attr;
    }

    int reference(int id,const char *field)const{
        const auto *attr=src[id].find(field);
        if(attr && attr->kind!=1)
            throw std::runtime_error("A timeline element reference has an unsupported type.");
        return attr?attr->refs.front():-1;
    }

    void remember(int id){
        if(id>0)removed.append(clipGuid(src[id].guid.data()));
    }

    bool pruneChannels(int id,const Scene &scene){
        const auto *channels=array(id,"channels");
        if(!channels)return true;
        QSet<int> orphaned;
        for(int channel:channels->refs){
            if(channel<=0 || src[channel].type!="DmeChannel")continue;
            const int target=reference(channel,"toElement");
            if(target==-1 || (target>=0 && scene.canCheckMembership &&
                target!=scene.camera && target!=scene.cameraTransform &&
                sceneTarget(src[target].type) && !scene.elements.contains(target)))
                orphaned.insert(channel);
        }
        return cuts.remove(*channels,orphaned,true)==0;
    }

    bool pruneTrack(int track,const Scene &scene){
        const auto *clipType=src[track].find("clipType");
        if(clipType && clipType->kind!=2)
            throw std::runtime_error("A timeline track has an unsupported clip type.");
        const bool channel=!clipType || src.number(*clipType)==0;
        const auto *children=array(track,"children");
        if(!children)return channel;
        if(channel){
            QSet<int> empty;
            for(int item:children->refs){
                if(item==-1 || (item>0 && owners.placements[item]==1 &&
                   (otherClip(src[item].type) || (src[item].type=="DmeChannelsClip" && pruneChannels(item,scene))))){
                    empty.insert(item);
                    remember(item);
                }
            }
            if(cuts.remove(*children,empty)==0)return true;
        }
        for(int item:cuts.refs(*children))if(item>0 && owners.placements[item]==1)visit(item,scene);
        return false;
    }

    void group(int id,const Scene &scene){
        if(id<=0 || owners.placements[id]!=1 || src[id].type!="DmeTrackGroup" || groupsVisited.contains(id))return;
        groupsVisited.insert(id);
        const auto *tracks=array(id,"tracks");
        if(!tracks)return;
        QSet<int> empty;
        for(int track:tracks->refs){
            if(track<=0 || owners.placements[track]!=1 || src[track].type!="DmeTrack")continue;
            if(pruneTrack(track,scene)){
                empty.insert(track);
                remember(track);
            }
        }
        cuts.remove(*tracks,empty);
    }

    void visit(int clip,const Scene &inherited){
        if(clipsVisited.contains(clip))return;
        clipsVisited.insert(clip);
        Scene own;
        const bool film=src[clip].type=="DmeFilmClip";
        if(film){
            const int root=reference(clip,"scene");
            own.elements=FrustumDelete::sceneElements(src,cuts,root);
            own.camera=reference(clip,"camera");
            if(own.camera>0)own.cameraTransform=reference(own.camera,"transform");
            // An unresolved scene or camera could still own a local target.
            own.canCheckMembership=root!=-2 && own.camera!=-2 && own.cameraTransform!=-2;
            group(reference(clip,"subClipTrackGroup"),own);
        }
        if(const auto *groups=array(clip,"trackGroups"))
            for(int id:groups->refs)group(id,film?own:inherited);
    }

    bool privatePlacement(int id)const{
        QSet<int> seen;
        while(id>0){
            if(owners.placements[id]>1 || seen.contains(id))return false;
            seen.insert(id);
            id=parent[id];
        }
        return true;
    }

public:
    Cleanup(const dmx::Document &document,const QByteArray &bytes)
        :src(document),owners(src),parent(int(src.nodes.size()),-1),cuts(bytes){
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &node=src[i];
            if(node.type=="DmeTrack")for(int id:node.refs("children"))if(id>0)parent[id]=i;
            if(node.type=="DmeTrackGroup")for(int id:node.refs("tracks"))if(id>0)parent[id]=i;
            if(node.type=="DmeFilmClip"){
                const int picture=node.ref("subClipTrackGroup");
                if(picture>0)parent[picture]=i;
            }
            for(int id:node.refs("trackGroups"))if(id>0 && src[id].type=="DmeTrackGroup"){
                parent[id]=i;
                if(node.type!="DmeFilmClip")++owners.placements[id];
            }
        }
    }

    QByteArray apply(const QStringList &shots,QStringList &detached){
        QSet<QString> pending(shots.cbegin(),shots.cend());
        for(int id=1;id<int(src.nodes.size()) && !pending.isEmpty();++id){
            if(src[id].type!="DmeFilmClip" || !pending.remove(clipGuid(src[id].guid.data())))continue;
            if(privatePlacement(id))visit(id,Scene{});
        }
        if(!pending.isEmpty())throw std::runtime_error("Could not find a selected shot.");
        QByteArray after=cuts.apply();
        detached=removed;
        return after;
    }
};
}

static QByteArray cleanOrphanChannels(const QByteArray &before,const QStringList &shotIds,QStringList &removed){
    removed.clear();
    if(shotIds.isEmpty())return before;
    const dmx::Document doc(dmx::Bytes(before.begin(),before.end()));
    return OrphanCleanup::Cleanup(doc,before).apply(shotIds,removed);
}
}
