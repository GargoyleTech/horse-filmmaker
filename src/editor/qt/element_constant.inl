    // Retail delegate 0x141a80, CMovieDoc::RemoveConstantValuedChannels
    // 0x283320. Channel arrays use FastRemove, track placements use Remove.
    QString removeConstantChannels(const QList<QByteArray> &clips){
        using namespace SessionFile;
        pause();
        if(!s.film || movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        QByteArray before,after;int privateCount=0;
        auto error=renderSession(before,privateCount);
        if(!error.isEmpty())return error;
        int removed=0,emptyCount=0,skipped=0;
        QSet<QString> detached;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            FrustumDelete::Cuts cuts(before);
            // The native log predicate tests every layer independently. It
            // treats >2 values as animated, and compares a pair using the
            // type's native threshold. Never let a packed array masquerade
            // as a zero-key layer or discard a pending edit invisible to IFM.
            auto constant=[&](int log)->int{
                const auto &e=src[log];
                auto layers=e.find("layers");
                FieldData live={};
                if(!layers || layers->kind!=15 || !layers->strings.empty() ||
                   !QtScriptValue(s.film,-1,e.guid.data(),"layers",-1,live) ||
                   live.type!=15 || live.handle!=int(layers->count))return -1;
                int index=0;
                for(int id:layers->refs){
                    if(id<0)return -1;
                    const auto &layer=src[id];
                    auto times=layer.find("times"),values=layer.find("values"),packed=layer.find("compressed");
                    if(!times || times->kind!=21 || !values || values->kind<16 || values->kind>28)return -1;
                    if(times->count>2)return 0;
                    if(values->count!=times->count || (packed && (packed->kind!=6 || !src.binary(*packed).empty())))return -1;
                    if(!QtScriptValue(s.film,-1,e.guid.data(),"layers",index++,live) ||
                       !live.id || memcmp(live.id,layer.guid.data(),16))return -1;
                    int handle=live.handle;
                    if(!QtScriptValue(s.film,handle,nullptr,"values",-1,live) ||
                       live.type!=values->kind || live.handle!=int(values->count))return -1;
                    constexpr int widths[]={0,0,4,4,1,0,0,4,4,8,12,16,12,16,64};
                    const int kind=values->base(),stride=widths[kind];
                    for(int k=0;k<int(values->count);++k){
                        if(!QtScriptValue(s.film,handle,nullptr,"values",k,live) || !live.value || live.type!=kind)return -1;
                        if(kind==5){
                            if(values->strings.at(k)!=static_cast<const char*>(live.value))return -1;
                        }else{
                            auto data=before.constData()+values->data+stride*k;
                            if(!stride || memcmp(data,live.value,stride))return -1;
                            if(kind==3 || kind>=9)for(int j=0;j<stride;j+=4){
                                float f;memcpy(&f,data+j,4);if(!qIsFinite(f))return -1;
                            }
                        }
                    }
                }
                return QtConstantChannelLog(s.film,e.guid.data());
            };
            QList<int> pending;
            for(const auto &guid:clips){
                int id=Transfer::find(src,clipGuid(guid.constData()));
                if(id<0)return tr("A selected clip is no longer available.");
                pending<<id;
            }
            QSet<int> visited,tracks,empty;
            QHash<int,int> tested;
            while(!pending.isEmpty()){
                int id=pending.takeLast();
                if(id<0 || visited.contains(id))continue;
                visited.insert(id);
                const auto &node=src[id];
                if(node.type=="DmeChannelsClip"){
                    auto channels=node.find("channels");
                    if(!channels || channels->kind!=15){++skipped;continue;}
                    QSet<int> drop;
                    for(int ch:channels->refs){
                        if(ch<0 || src[ch].type!="DmeChannel")continue;
                        int log=src[ch].ref("log");
                        if(log<0)continue;
                        if(!tested.contains(log))tested.insert(log,constant(log));
                        if(tested.value(log)>0)drop.insert(ch);
                        else if(tested.value(log)<0)++skipped;
                    }
                    int kept=cuts.remove(*channels,drop,true);
                    removed+=int(channels->count)-kept;
                    if(!kept)empty.insert(id);
                }
                // IsSubClipTypeAllowed(DMECLIP_CHANNEL) excludes the film
                // strip. Selecting the movie does not clean every shot.
                int picture=node.ref("subClipTrackGroup");
                for(int group:node.refs("trackGroups")){
                    if(group<0 || group==picture || src[group].type!="DmeTrackGroup")continue;
                    for(int track:src[group].refs("tracks")){
                        if(track<0 || tracks.contains(track) || src[track].type!="DmeTrack")continue;
                        tracks.insert(track);
                        for(int child:src[track].refs("children"))if(child>=0)pending<<child;
                    }
                }
            }
            // Only remove empty placements reached through a selected clip's
            // groups. Direct selection of a channels clip leaves it in place.
            for(int track:tracks){
                auto children=src[track].find("children");
                if(!children || children->kind!=15)continue;
                QSet<int> drop;
                for(int child:children->refs)if(empty.contains(child)){
                    drop.insert(child);detached.insert(clipGuid(src[child].guid.data()));
                }
                if(!drop.isEmpty())emptyCount+=int(children->count)-cuts.remove(*children,drop);
            }
            if(!removed && !emptyCount){
                statusBar()->showMessage(skipped?tr("No changes. Skipped %1 channels with unsupported or pending edits.").arg(skipped):
                    tr("No constant channels or empty channel clips found."),6000);return {};
            }
            after=cuts.apply();
        }catch(const std::exception &e){return utf(e.what());}
        ClipHistory::Change step;step.label=tr("Remove Constant Valued Channels");
        restoreLayerSelection(step,{});
        for(const auto &id:timeline->clipIds)if(!detached.contains(id))step.to.selectedClips<<id;
        step.to.explicitEmptyClips=step.to.selectedClips.isEmpty();
        error=finishStructure(step,before,after,s.frame);
        if(error.isEmpty()){
            QString summary=tr("Removed %1 channels and %2 empty channel clips.").arg(removed).arg(emptyCount);
            if(skipped)summary+=tr(" Skipped %1 unsupported or edited channels.").arg(skipped);
            statusBar()->showMessage(summary,6000);
        }
        return error;
    }
    void addConstantCommand(QMenu &menu,QTreeWidgetItem *item){
        if(!item || !s.film)return;
        auto rows=item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QList<QByteArray> clips;
        for(auto row:rows){
            auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            FieldData info={};
            if(id.size()==16 && !clips.contains(id) && QtScriptValue(s.film,-1,id.constData(),nullptr,-1,info) &&
               info.owner && QtLinkAccepts("DmeClip",info.owner))clips<<id;
        }
        // Retail 0x145c40 shows the action only when the clicked row is a clip.
        if(!clips.contains(QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1())))return;
        auto film=s.film;
        menu.addAction(tr("Remove Constant Valued Channels"),this,[this,clips,film]{
            if(!film || film!=s.film)return;
            auto error=removeConstantChannels(clips);
            if(!error.isEmpty())QMessageBox::warning(this,tr("Remove Constant Valued Channels"),error);
        });
    }
