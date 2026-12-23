namespace SessionFile {
// 0x17ddc0 removes muted children. 0x17ed30 also removes muted audio
// tracks. A shot additionally owns its groups (0x181ef0).
static QByteArray cleanMutedSounds(const QByteArray &before,const QStringList &targets,QStringList &removed){
    removed.clear();
    const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    TrackOwners owners(src);
    FrustumDelete::Cuts cuts(before);
    QSet<QString> wanted(targets.cbegin(),targets.cend());
    auto remember=[&](int id){removed<<clipGuid(src[id].guid.data());};
    auto detach=[&](int id,const char *name,const QSet<int> &drop){
        if(drop.isEmpty())return;
        if(owners.placements[id]>1)throw std::runtime_error("Cannot clean a shared track or group.");
        auto a=src[id].find(name);
        if(!a || a->kind!=15)throw std::runtime_error("Unsupported timeline list.");
        cuts.remove(*a,drop);
    };
    // A shared parent group only blocks the edit when a clip would be removed.
    auto cleanTrack=[&](int t,bool sharedGroup=false){
        QSet<int> drop;
        for(int c:src[t].refs("children"))if(c>=0 && src[c].type=="DmeSoundClip" && src.num(c,"mute")){
            drop.insert(c);remember(c);
        }
        if(sharedGroup && !drop.isEmpty())throw std::runtime_error("Cannot clean a shared group.");
        detach(t,"children",drop);
    };
    auto cleanGroup=[&](int g,bool whole){
        QSet<int> drop;
        bool onlySound=true;
        for(int t:src[g].refs("tracks")){
            if(t==-1)continue;
            if(t<0 || src[t].type!="DmeTrack" || src.num(t,"clipType")!=1){onlySound=false;continue;}
            if(whole || src.num(t,"mute")){
                drop.insert(t);remember(t);
                for(int c:src[t].refs("children"))if(c>=0)remember(c);
            }else cleanTrack(t,owners.placements[g]>1);
        }
        // Protect animation and FX if an audio group also has other tracks.
        // 0x181ef0 drops every muted group, so an empty one goes as well.
        if(whole && onlySound){remember(g);return true;}
        detach(g,"tracks",drop);return false;
    };
    for(int i=0;i<int(src.nodes.size());++i){
        const auto &e=src[i];
        if(e.type!="DmeFilmClip" && e.type!="DmeTrackGroup" && e.type!="DmeTrack")continue;
        if(!wanted.remove(clipGuid(e.guid.data())))continue;
        if(e.type=="DmeTrack"){
            if(src.num(i,"clipType")!=1)throw std::runtime_error("Expected a sound track.");
            cleanTrack(i);
        }else if(e.type=="DmeTrackGroup")cleanGroup(i,false);
        else{
            QSet<int> drop;
            for(int g:e.refs("trackGroups"))if(g>=0 && g!=e.ref("subClipTrackGroup") &&
                cleanGroup(g,src.num(g,"mute")!=0))drop.insert(g);
            detach(i,"trackGroups",drop);
        }
    }
    if(!wanted.isEmpty())throw std::runtime_error("The selected audio cleanup target is missing.");
    return cuts.apply();
}
}
