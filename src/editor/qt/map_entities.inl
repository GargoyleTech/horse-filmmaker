    // Animation Set Editor > Create Animation Sets for Map Entities. Retail only
    // materializes a map's models by recording them in Game Mode; this adds the
    // missing ones at their spawn state through the new-model path, so they
    // save, edit and undo like inserted models.
    struct MapModels {
        struct Existing {QString id,path;float pos[3];bool used=false;};
        QVector<Existing> existing;
        QVector<MapModelEntity> entities;
    };
    void createMapEntitySets(){
        pause();
        const auto shot=s.uid(s.shotId);
        const auto host=modelHosts.value(shot);
        if(s.shotId==-1 || !host.shot || !host.mapModels || !viewport->available() || shown!=s.frame){
            statusBar()->showMessage(tr("Move to a shot with a scene and camera before adding map entities."),7000);return;
        }
        const auto map=SessionMaps::live().toLocal8Bit();   // the shot's level
        MapModels found;
        if(QtMapLoadState(map.constData())!=0 || !host.mapModels(host.shot,map.constData(),&found,
            [](void *context,const void *id,const char *path,const float *pos){
                MapModels::Existing e={clipGuid(id),utf(path),{pos[0],pos[1],pos[2]}};
                static_cast<MapModels*>(context)->existing<<e;
            },
            [](void *context,const MapModelEntity &entity){static_cast<MapModels*>(context)->entities<<entity;})){
            statusBar()->showMessage(tr("Load this session's map before adding its entities."),7000);return;
        }

        // An entity keeps one element id per shot and map, which survives save
        // and reload even after its model has been moved.
        QVector<QString> ids;
        for(const auto &e:found.entities){
            QByteArray key=shot.toUtf8()+'|'+SessionMaps::live().toLower().toUtf8()+'|';
            if(e.hammerId>0)key+=QByteArray::number(e.hammerId);
            else key+=QByteArray(e.path).toLower()+'|'+QByteArray::number(e.pose.x)+' '+
                      QByteArray::number(e.pose.y)+' '+QByteArray::number(e.pose.z);
            // Collapsed func_instances can repeat a hammerid. A shared id
            // would move the first model onto the second entity.
            auto id=QString::fromLatin1(QCryptographicHash::hash(key,QCryptographicHash::Md5).toHex());
            for(int n=1;ids.contains(id);++n)
                id=QString::fromLatin1(QCryptographicHash::hash(key+'|'+QByteArray::number(n),QCryptographicHash::Md5).toHex());
            ids<<id;
        }
        // Models from recordings or manual inserts count too: the same model
        // at the entity's origin. Each one stands for a single entity.
        auto claim=[&](const MapModelEntity &e){
            const auto path=utf(e.path);
            for(auto &m:found.existing){
                const float x=m.pos[0]-e.pose.x,y=m.pos[1]-e.pose.y,z=m.pos[2]-e.pose.z;
                if(m.used || x*x+y*y+z*z>16 || m.path.compare(path,Qt::CaseInsensitive))continue;
                m.used=true;return true;
            }
            return false;
        };
        QSet<QString> present;
        for(const auto &m:found.existing)present.insert(m.id);
        QVector<bool> skip(found.entities.size(),false);
        for(int i=0;i<skip.size();++i)
            if(addedModels.contains(ids[i]) || present.contains(ids[i])){claim(found.entities[i]);skip[i]=true;}
        for(int i=0;i<skip.size();++i)if(!skip[i])skip[i]=claim(found.entities[i]);

        QSet<QString> names;
        for(const auto &item:s.items)names.insert(item.name.toLower());
        for(const auto &m:addedModels)names.insert(m.name.toLower());
        QHash<QString,int> numbers;
        QHash<QString,AddedModel> studios; // one MDL read per model
        QSet<QString> broken;
        QVector<QPair<AddedModel,bool>> additions;
        QString problem;
        int failed=0,already=0,bindPose=0;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        for(int i=0;i<skip.size();++i){
            if(skip[i]){++already;continue;}
            const auto &e=found.entities[i];
            const auto path=utf(e.path);
            if(broken.contains(path.toLower())){++failed;continue;}
            if(!studios.contains(path.toLower())){
                AddedModel probe;probe.shot=shot;probe.path=path;probe.name="map";
                QString why;
                if(!validModel(probe,false,&why)){
                    broken.insert(path.toLower());++failed;
                    if(problem.isEmpty())problem=why;
                    editorWarning("sequence",tr("Map entity model '%1', shot '%2': %3").arg(path,s.shot,why));
                    continue;
                }
                studios.insert(path.toLower(),probe);
            }
            AddedModel m=studios.value(path.toLower());
            m.id=ids[i];m.shot=shot;m.path=path;m.pose=e.pose;m.scale=e.scale;m.cycle=e.cycle;
            // The engine draws an out of range choice as the first one.
            if(m.pose.skin<0 || m.pose.skin>=m.skins)m.pose.skin=0;
            qint64 combinations=1;for(int count:m.counts)combinations*=count;
            if(m.pose.body<0 || m.pose.body>=combinations)m.pose.body=0;
            const QString base=QFileInfo(path).completeBaseName();
            int &index=numbers[base.toLower()];
            do{m.name=base+QString::number(++index);}while(names.contains(m.name.toLower()));
            names.insert(m.name.toLower());
            m.eyes=m.hasEyeFlex();
            m.sequence=utf(e.animation);
            // Without a studio sequence the model keeps its bind pose.
            if(!poseSequence(m,m.sequence.isEmpty()?e.sequence:0))++bindPose;
            additions<<qMakePair(m,e.hidden);
        }
        int added=0,hidden=0;
        if(!additions.isEmpty()){
            filter->clear();showSets();
            history.beginMacro(tr("Create Animation Sets for Map Entities"));
            for(const auto &entry:additions){
                const auto &m=entry.first;
                history.push(new ModelChange(m));
                if(!addedModels.contains(m.id)){++failed;continue;}
                ++added;
                // The same edit as the tree's visibility column.
                if(entry.second){push(s.flex(addedModels.value(m.id).handle,"@hidden"),1);++hidden;}
            }
            history.endMacro();
        }
        QApplication::restoreOverrideCursor();
        QString report=added?tr("Added %n map entity animation set(s).",nullptr,added):
                             tr("No map entities were missing from this shot.");
        if(hidden)report+=" "+tr("%n start disabled or as templates and are hidden.",nullptr,hidden);
        if(already)report+=" "+tr("%n already present.",nullptr,already);
        if(failed)report+=" "+tr("%n could not be loaded.",nullptr,failed);
        statusBar()->showMessage(report,10000);
        qInfo("[SFM map entities] map '%s': %d with models, %d added (%d hidden, %d without a sequence), %d present, %d failed",
            map.constData(),int(found.entities.size()),added,hidden,bindPose,already,failed);
        if(failed && !added && !problem.isEmpty())QMessageBox::warning(this,tr("Map Entities"),problem);
    }
