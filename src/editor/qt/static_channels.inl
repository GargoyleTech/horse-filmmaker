    bool canAnimateStatic(const QString &id)const{
        auto t=transforms.constFind(id);
        if(t==transforms.constEnd() || t->shot!=s.shotId || t->bone< -1 || !t->ref.transform ||
           t->blocked[0] || t->blocked[1] || !t->drivers[0].isEmpty() || !t->drivers[1].isEmpty() ||
           currentLink(id).flags)return false;
        auto owner=s.uid(t->model);
        auto model=s.recorded.constFind(owner);
        return model!=s.recorded.constEnd() && model->shot==s.uid(s.shotId) && !Biped::known(owner);
    }
    void animateStaticTransforms(const QSet<QString> &ids){
        auto label=tr("Create Animation Channels");
        auto error=createTransformChannels(ids,label,{},{});
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    QString createTransformChannels(const QSet<QString> &ids,const QString &label,
                                    const QMap<QString,Samples> &samples,QVector<SequenceTrack> animated,bool holdRoot=false){
        using namespace SessionFile;
        if(movie || openRequested || shown!=s.frame || s.shotId<0 || ids.isEmpty())return tr("Wait for the current shot to finish loading.");
        for(const auto &id:ids)if(!canAnimateStatic(id))return tr("The selected controls have changed.");
        pause();
        QString error;
        try{
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                // Serialize edits to existing logs with the usual curve and mask writers.
                // Restore the live session before scheduling the single structural undo.
                QByteArray base=before;
                if(!animated.isEmpty()){
                    QUndoStack staged;
                    struct Rollback { QUndoStack &stack; ~Rollback(){stack.setIndex(0);} } rollback{staged};
                    for(auto &track:animated)track.commit(staged);
                    QMap<int,int> ignored;
                    error=renderBase(base,nullptr,ignored);
                    if(!error.isEmpty())return error;
                }
                dmx::Document src(dmx::Bytes(base.begin(),base.end()));
                int shot=-1;
                for(int i=0;i<int(src.nodes.size());++i)
                    if(src[i].type=="DmeFilmClip" && SceneTree::guid(src,i)==s.uid(s.shotId))shot=i;
                if(shot<0)throw std::runtime_error("Cannot locate the current shot.");
                int tf=src[shot].ref("timeFrame");
                if(tf<0)throw std::runtime_error("The shot has no time frame.");
                double scale=src.num(tf,"scale",1),offset=src.num(tf,"offset"),duration=src.num(tf,"duration");
                double lo=(offset-50000)*scale,hi=(offset+duration+50000)*scale;
                if(!(duration>0 && scale>0 && lo>INT_MIN && hi<INT_MAX &&
                     qRound64(hi)>qRound64(lo) && qRound64(hi)-qRound64(lo)<INT_MAX))
                    throw std::runtime_error("Unsupported shot timing.");
                int start=int(qRound64(lo)),length=int(qRound64(hi)-qRound64(lo));
                DmxWriter doc;doc.import(src,base);
                QSet<int> owned;
                ExistingSet::Binding binding(src,base,shot,owned);
                QVector<int> clips;
                QSet<QString> found;
                for(int set:src[shot].refs("animationSets"))if(set>=0){
                    int model=src[set].ref("gameModel");if(model<0)continue;
                    ChannelWriter writer(doc,SceneTree::name(src[set]).toUtf8());
                    writer.character=true;
                    QSet<QString> names;
                    for(int c:src[set].refs("controls"))if(c>=0)names.insert(SceneTree::name(src[c]).toCaseFolded());
                    auto add=[&](int t,int bone){
                        if(t<0)return;
                        auto id=SceneTree::guid(src,t);
                        if(!ids.contains(id))return;
                        auto &live=transforms[id];
                        if(found.contains(id) || live.bone!=bone || s.uid(live.model)!=SceneTree::guid(src,model) ||
                           binding.inputs.value(t).contains("position") || binding.inputs.value(t).contains("orientation"))
                            throw std::runtime_error("The transform is shared or already driven.");
                        found.insert(id);
                        QString name="rootTransform";
                        if(bone>=0){
                            name=SceneTree::name(src[t]);
                            int at=name.lastIndexOf("bone ",-1,Qt::CaseInsensitive);
                            if(at>=0)name=name.mid(at);
                            else if(name.isEmpty())name=QString("bone %1").arg(bone);
                            else name=QString("bone %1 (%2)").arg(bone).arg(name);
                        }
                        if(names.contains(name.toCaseFolded()))throw std::runtime_error("A control with that name already exists.");
                        names.insert(name.toCaseFolded());
                        for(int axis=0;axis<2;++axis){
                            auto keys=samples.constFind(staticId(id,axis));
                            if(keys==samples.constEnd())continue;
                            auto &layer=writer.samples[name.toUtf8()+(axis?"/orientation":"/position")];
                            layer.times=word(keys->size());layer.values=word(keys->size());
                            // Runtime quaternions can be normalized on load. Keep both
                            // boundary samples identical to the serialized pre-import pose.
                            auto original=src[t].find(axis?"orientation":"position");
                            int width=axis?16:12;
                            for(const auto &key:*keys){
                                if(key.tick<start || key.tick>=start+length)
                                    throw std::runtime_error("Sequence samples exceed the shot channel clip.");
                                layer.times+=word(key.tick);
                                if(original && original->kind==(axis?13:10) &&
                                   (key.tick==keys->first().tick || (!(bone==-1 && holdRoot) && key.tick==keys->last().tick)))
                                    layer.values+=base.mid(int(original->data),width);
                                else layer.values.append(reinterpret_cast<const char*>(key.v),width);
                            }
                        }
                        binding.transform(writer,t,name.toUtf8(),s.shotTicks);
                    };
                    add(src[model].ref("transform"),-1);
                    int bone=0;for(int t:src[model].refs("bones"))add(t,bone++);
                    if(writer.channels.isEmpty())continue;
                    Reattach::updateGroups(writer,src,set,{});
                    clips<<writer.channelClip(start,length,start);
                }
                if(found!=ids)throw std::runtime_error("A selected transform has no model animation set in this shot.");
                doc.appendRefs(src,shot,"trackGroups",QVector<int>()<<channelTrack(doc,clips));
                ClipHistory::Change step;step.label=label;
                restoreLayerSelection(step,{});
                step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
                error=finishTrackStructure(step,before,doc.encode(),copies,s.frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        return error;
    }
