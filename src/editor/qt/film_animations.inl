    QMap<QString,QString> filmAnimationPaths;
    QString saveFilmAnimationPaths(QByteArray &bytes){
        if(filmAnimationPaths.isEmpty())return {};
        try{
            dmx::Document doc(dmx::Bytes(bytes.begin(),bytes.end()));
            SessionFile::DmxWriter out;
            bool changed=false;
            for(int i=0;i<int(doc.nodes.size());++i){
                if(doc[i].type!="DmeAnimationSet")continue;
                auto path=filmAnimationPaths.value(SceneTree::guid(doc,i));
                if(path.isEmpty())continue;
                auto value=path.toUtf8();
                if(doc[i].str("lastImportedFilename")==dmx::View(value.constData(),value.size()))continue;
                if(!changed){out.import(doc,bytes);changed=true;}
                out.replaceField(doc,i,"lastImportedFilename",5,out.text(value));
            }
            if(changed)bytes=out.encode();
            return {};
        }catch(const std::exception &e){return utf(e.what());}
    }
    struct FilmAnimationRow {
        QString shot,name,path,status,key,setId,takeName;
        bool checked=false;
        int first=0,last=0;
        AnimationFile::Rig rig;
        AnimationFile::Take take;
        QMap<int,int> matches;
    };
#include "film_animation_dialog.inl"
    // Resolve every set against its owning shot. The current tree selection
    // and the playhead can both be outside the selected film clips.
    bool bindFilmSet(FilmAnimationRow &row,const dmx::Document &doc,int set,const Clip &clip,bool &locked,bool fromTree){
        const auto &node=doc[set];
        int shot=s.ids.key(clip.id,-1);
        int target=-1;
        for(auto field:{"gameModel","camera","light","dag","particleSystem"})
            if((target=node.ref(field))>=0)break;
        if(shot==-1 || target<0)return false;
        QString id=SceneTree::guid(doc,target);
        auto &rig=row.rig;
        rig.name=row.name;
        row.key=clip.id+"/"+id;
        if(node.ref("gameModel")>=0){
            int model=addedModels.contains(id)?addedModels[id].handle:s.ids.key(id,-1);
            if(model==-1)return false;
            for(const auto &t:transforms)if(t.shot==shot && t.model==model &&
                (currentLink(t.id).flags || (fromTree && (t.blocked[0] || t.blocked[1])))){
                locked=true;return false;
            }
            if(!animationRig(rig,model,false,shot,row.name))return false;
        }else{
            rig.camera=node.ref("camera")>=0;
            auto transform=SceneTree::guid(doc,doc[target].ref("transform"));
            if(rig.camera && cameraGroups.contains(clip.id)){
                const auto &g=cameraGroups[clip.id];
                if(g.cameras.contains(id))transform=g.cameras.value(id).transform;
            }
            // Generated sets receive fresh transform GUIDs when renderBase
            // serializes them. Resolve the live tracks by owner instead.
            auto light=lights.constFind(id);
            if(light!=lights.cend() && light->added && !light->live.poses.isEmpty())
                transform=light->live.poses.first();
            QMap<int,QString> points;
            if(node.ref("particleSystem")>=0)points=particlePoints.value(id);
            if(!points.contains(-1))points.insert(-1,transform);
            QSet<QString> visited;
            for(auto it=points.cbegin();it!=points.cend();++it){
                if(visited.contains(it.value()))continue;
                visited.insert(it.value());
                auto t=transforms.constFind(it.value());
                if(t==transforms.cend() || t->shot!=shot)continue;
                if(currentLink(t->id).flags){locked=true;return false;}
                auto part=t.value();
                // Named auxiliary DAGs get independent targets in a take.
                part.bone=it.key()<0?-1:-3;
                if(it.key()>=0)part.name=QString::fromLatin1(pointName(it.key()));
                rig.transform(part,true);
            }
            for(const auto &c:curves)if(c.shot==shot){
                if(rig.camera && c.camera==id){
                    for(auto field:lensFields)if(c.attribute==QString::fromLatin1(field).toLower()){
                        float base=0,scale=1;
                        if(!lensScaleFor(c,base,scale))continue;
                        QString key;
                        QString prefix=clip.id+"/";
                        if(cameraGroups.value(clip.id).base!=id)prefix+=id+"/";
                        if(!strcmp(field,"fieldOfView"))key=prefix+"fov";
                        if(!strcmp(field,"toneMapScale"))key=prefix+"tone";
                        rig.scalar(c,row.name,field,tr("Lens"),key,base,scale);
                    }
                }else if(!rig.camera && (c.setOwner==id ||
                        (light!=lights.cend() && light->added && light->live.scalars.contains(c.id))))
                    rig.scalar(c,c.name,"value",tr("Controls"),{});
            }
        }
        // Movie-level drivers use a different clock and can affect other shots.
        rig.bindings.erase(std::remove_if(rig.bindings.begin(),rig.bindings.end(),
            [](const AnimationFile::Binding &b){return b.clock().movieLevel;}),rig.bindings.end());
        return !rig.bindings.isEmpty();
    }
    void exportFacialAnimation(int handle){
        if(movie || openRequested || s.shotId==-1)return;
        pause();
        auto shot=QByteArray::fromHex(s.uid(s.shotId).toLatin1());
        auto model=QByteArray::fromHex(s.uid(handle).toLatin1());
        auto title=tr("Export Facial Animation");
        QByteArray data;
        if(shot.size()!=16 || model.size()!=16 || !QtFacialExport(s.film,shot.constData(),model.constData(),&data,
                [](void *out,const void *ptr,int n){static_cast<QByteArray*>(out)->append(static_cast<const char*>(ptr),n);}) || data.isEmpty()){
            QMessageBox::warning(this,title,tr("Could not export the model's facial animation. Newly created sets may need to be saved and reopened."));return;
        }
        QString dir=QDir::fromNativeSeparators(s.modPath);
        dir.replace("/game/","/content/",Qt::CaseInsensitive);
        dir=settings.value("FacialAnimation/Directory",QDir(dir).filePath("scenes")).toString();
        QFileDialog dialog(this,title,dir,tr("Facial Animation Files (*.dmx);;All Files (*.*)"));
        dialog.setAcceptMode(QFileDialog::AcceptSave);dialog.setDefaultSuffix("dmx");
        if(!dialog.exec() || dialog.selectedFiles().isEmpty())return;
        auto path=dialog.selectedFiles().first();
        if(QFileInfo(path)==QFileInfo(s.file) || (!s.basePath.isEmpty() && QFileInfo(path)==QFileInfo(s.basePath))){
            QMessageBox::warning(this,title,tr("Cannot overwrite the open session."));return;
        }
        QSaveFile out(path);
        if(!out.open(QIODevice::WriteOnly) || out.write(data)!=data.size() || !out.commit()){
            QMessageBox::warning(this,title,out.errorString());return;
        }
        settings.setValue("FacialAnimation/Directory",QFileInfo(path).absolutePath());
        statusBar()->showMessage(tr("Exported facial animation to %1").arg(path),6000);
    }
    void filmAnimations(const QStringList &ids,bool exporting,const QStringList &onlyObjects={},const AnimationSelection *selection=nullptr){
        if(ids.isEmpty() || openRequested || movie)return;
        pause();
        QVector<FilmAnimationRow> rows;
        int locked=0,unsupported=0;
        QStringList skipped;
        auto skipSet=[&](const FilmAnimationRow &row,const QString &why,bool lock=false){
            if(lock)++locked;else ++unsupported;
            skipped<<tr("%1 / %2 — %3").arg(row.shot,row.name,why);
        };
        const auto title=exporting?tr("Export Animations"):tr("Import Animations");
        try{
            QByteArray bytes;QMap<int,int> copies;
            auto error=renderBase(bytes,nullptr,copies);
            if(!error.isEmpty()){QMessageBox::warning(this,title,error);return;}
            dmx::Document doc(dmx::Bytes(bytes.begin(),bytes.end()));
            QMap<QString,int> shots;
            for(int i=0;i<int(doc.nodes.size());++i)if(doc[i].type=="DmeFilmClip")shots[SceneTree::guid(doc,i)]=i;
            for(const auto &clip:s.clips)if(!clip.lane && ids.contains(clip.id)){
                int index=shots.value(clip.id,-1);if(index<0)continue;
                for(int set:doc[index].refs("animationSets"))if(set>=0){
                    if(!onlyObjects.isEmpty()){
                        bool selected=false;
                        for(auto key:{"gameModel","camera","light","dag","particleSystem"})
                            if(onlyObjects.contains(SceneTree::guid(doc,doc[set].ref(key)))){selected=true;break;}
                        if(!selected)continue;
                    }
                    FilmAnimationRow row;row.shot=clip.name;row.name=SceneTree::name(doc[set]);
                    row.setId=SceneTree::guid(doc,set);
                    bool skip=false;
                    if(!bindFilmSet(row,doc,set,clip,skip,!onlyObjects.isEmpty())){
                        skipSet(row,skip?tr("Locked or unavailable transform"):tr("No supported animation channels"),skip);
                        continue;
                    }
                    if(selection){
                        selection->restrictRig(row.rig,row.key.mid(clip.id.size()+1));
                        if(row.rig.bindings.isEmpty()){skipSet(row,tr("No editable channels in the selection"));continue;}
                    }
                    double start=double(clip.state.offset)*clip.ref.scale;
                    double end=(double(clip.state.offset)+clip.state.duration)*clip.ref.scale;
                    if(!(start>INT_MIN && end<INT_MAX && end>=start)){skipSet(row,tr("Unsupported shot timing"));continue;}
                    row.first=qRound(start);row.last=qRound(end);
                    {
                        auto &tags=row.rig.tags;
                        tags.enabled=true;tags.session=s.file;tags.map=s.map;tags.clip=clip.name;tags.clipText=clip.note;
                        tags.mdl=doc[set].ref("gameModel")>=0?row.rig.model.path:QString();tags.vproject=s.modPath;tags.fps=s.fps;
                    }
                    auto saved=doc[set].str("lastImportedFilename");
                    row.path=lastTake.value(row.key,QString::fromUtf8(saved.data(),int(saved.size())));
                    row.path=QDir::fromNativeSeparators(row.path);
                    for(QString token:{QString("/content/"),QString("/game/")}){
                        int pos=row.path.indexOf(token,0,Qt::CaseInsensitive);
                        if(pos>=0 && QDir::isAbsolutePath(row.path) && !s.modPath.isEmpty()){
                            auto relative="../.."+row.path.mid(pos);
                            if(!QFileInfo::exists(row.path) || QFileInfo(row.path)==QFileInfo(QDir(s.modPath).absoluteFilePath(relative)))
                                row.path=relative;
                            break;
                        }
                    }
                    rows.append(std::move(row));
                }
            }
        }catch(const std::exception &e){QMessageBox::warning(this,title,utf(e.what()));return;}
        if(rows.isEmpty()){
            QMessageBox notice(QMessageBox::Warning,tr("No animation set available"),
                tr("No selected animationset found without locked transform controls.\nLocked sets: %1\nUnsupported or empty sets: %2").arg(locked).arg(unsupported),QMessageBox::Ok,this);
            if(!skipped.isEmpty())notice.setDetailedText(skipped.join("\n"));
            notice.exec();return;
        }
        bool trim=false,ascii=false;
        auto film=s.film;
        if(!onlyObjects.isEmpty() && rows.size()==1)rows.first().checked=true;
        bool partial=selection && selection->whole.size()<selection->owners.size();
        if(!chooseFilmAnimations(rows,exporting,locked,unsupported,skipped,s.modPath.isEmpty()?QDir("usermod").absolutePath():s.modPath,trim,ascii,partial)
           || movie || openRequested || film!=s.film)return;
        int done=0;QStringList problems;
        bool started=false;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        for(auto &row:rows)if(row.checked){
            auto &rig=row.rig;
            QString error;
            int count=0;
            try{
                if(exporting){
                    QList<int> indices;
                    for(int i=0;i<rig.bindings.size();++i)indices<<i;
                    if(QFileInfo(row.path)==QFileInfo(s.file) || (!s.basePath.isEmpty() && QFileInfo(row.path)==QFileInfo(s.basePath)))
                        error=tr("Cannot overwrite the open session.");
                    else error=rig.write(row.path,indices,ascii,trim,row.first,row.last,true);
                    count=indices.size();
                }else{
                    error=row.status;
                    count=row.matches.size();
                    if(error.isEmpty())error=rig.apply(history,row.take,row.matches,false,&started);
                    row.take={};
                }
            }catch(const std::exception &e){error=utf(e.what());}
            if(error.isEmpty()){
                ++done;filmAnimationPaths[row.setId]=row.path;lastTake[row.key]=row.path;lastAnimationPath=QFileInfo(row.path).absolutePath();
                row.status=tr("%1 of %2 channels imported").arg(count).arg(rig.bindings.size());
                if(!row.takeName.isEmpty())row.status+=tr(" — %1").arg(row.takeName);
            }else{
                row.status=error;
                problems<<tr("%1 / %2 — %3").arg(row.shot,row.name,error);
            }
        }
        if(started){history.endMacro();selectControl();timeline->update();}
        QApplication::restoreOverrideCursor();
        if(!exporting)filmAnimationStatus(rows);
        else if(!problems.isEmpty())QMessageBox::warning(this,title,problems.join("\n"));
        statusBar()->showMessage(done==1?(exporting?tr("1 animation file exported"):tr("1 animation file imported")):
            (exporting?tr("%1 animation files exported"):tr("%1 animation files imported")).arg(done),6000);
    }
