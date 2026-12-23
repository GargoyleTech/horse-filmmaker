// CreateActions 0x175e70 names both commands without defining a file
// format. Write a playable session for film and a stereo mix for sound.
static QByteArray shotSession(const QByteArray &data,const QStringList &ids,const QString &name,
                              const QString &map,double fps){
    using namespace SessionFile;
    dmx::Document src(dmx::Bytes(data.begin(),data.end()));
    int film=src[0].ref("activeClip");
    bool leaf=src[film].ref("subClipTrackGroup")<0;
    QVector<int> shots;
    QSet<int> owned,clocks;
    qint64 duration=0;
    for(const auto &id:ids){
        int index=Transfer::find(src,id);
        if(index<=0 || src[index].type!="DmeFilmClip")throw std::runtime_error("Missing selected film clip.");
        int clock=src[index].ref("timeFrame");
        if(clock<0 || clocks.contains(clock))throw std::runtime_error("Missing or shared shot timing.");
        clocks.insert(clock);
        qint64 length=ClipPaste::tick(src,clock,"duration");
        if(length<=0 || duration+length>=INT_MAX)throw std::runtime_error("Invalid sequence duration.");
        duration+=length;shots<<index;
        if(leaf && index==film){
            // An active standalone shot needs a parent only in the transfer
            // snapshot. Its own channels and track groups belong to the shot.
            QList<int> pending{film};
            while(!pending.isEmpty()){
                int n=pending.takeLast();
                if(owned.contains(n))continue;
                if(n==0 || (n!=film && src[n].type=="DmeFilmClip"))
                    throw std::runtime_error("This shot references another movie or its session.");
                owned.insert(n);
                for(const auto &attr:src[n].attrs)for(int child:attr.refs)if(child>=0)pending<<child;
            }
        }else owned.unite(ClipPaste::graph(src,film,index));
    }
    if(shots.isEmpty())throw std::runtime_error("Select film clips first.");
    double scale=leaf?1.:src.num(src[film].ref("timeFrame"),"scale",1);
    double ticks=std::ceil(duration/scale);
    if(!(scale>0) || !qIsFinite(ticks) || ticks<1 || ticks>=INT_MAX)throw std::runtime_error("Invalid movie time scale.");
    auto blank=SessionFile::build(name,map,float(fps),1,CameraPose{});
    dmx::Document base(dmx::Bytes(blank.begin(),blank.end()));
    DmxWriter out;out.import(base,blank);
    int movie=base[0].ref("activeClip"),tf=base[movie].ref("timeFrame");
    int picture=base[base[movie].ref("subClipTrackGroup")].refs("tracks").at(0);
    out.setTick(base,tf,tf,"duration",int(ticks));
    out.replaceField(base,tf,"scale",3,real(float(scale)));
    auto copied=copyElements(out,src,data,owned);
    // Keep control GUIDs so the editor's override keys can be re-encoded.
    for(auto it=copied.cbegin();it!=copied.cend();++it)
        out.assignGuid(it.value(),ElementLinkCopy::bytes(src[it.key()].guid));
    QByteArray children=word(int(shots.size()));int at=0;
    for(int shot:shots){
        int clock=src[shot].ref("timeFrame");
        out.replaceFieldFrom(src,clock,copied.value(clock),"start",7,word(at));
        at+=int(ClipPaste::tick(src,clock,"duration"));
        children+=word(copied.value(shot));
    }
    out.replaceField(base,picture,"children",15,children);
    // Rebuild the symbol table and omit the template shot and its camera.
    auto assembled=out.encode();
    dmx::Document doc(dmx::Bytes(assembled.begin(),assembled.end()));
    DmxWriter compact;
    ElementLinkCopy::transferGraph(compact,doc,assembled,{0},true,{},nullptr);
    return compact.encode();
}
QString exportFilmSelection(const QString &path,const QStringList &ids){
    if(ids.isEmpty())return tr("Select film clips first.");
    try{
        QByteArray data;QMap<int,int> copies;
        auto error=renderBase(data,nullptr,copies);
        if(!error.isEmpty())return error;
        data=shotSession(data,ids,QFileInfo(path).completeBaseName(),s.map,s.fps);
        ClipDelete::OverrideScope restore;
        QSet<QString> selected(ids.cbegin(),ids.cend());
        for(auto it=s.edits.begin();it!=s.edits.end();){
            if(!selected.contains(it.key().section('/',0,0)))it=s.edits.erase(it);else ++it;
        }
        s.playIn=0;s.count=s.playEnd=ClipHistory::length(data);
        int count=0;
        error=SessionFile::encodeOverrides(data,count,{});
        return error.isEmpty()?SessionFile::writeNew(path,data):error;
    }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
}
QString exportSoundSelection(const QString &path,const QStringList &ids,QProgressDialog *progress){
    QSet<QString> chosen(ids.cbegin(),ids.cend());
    qint64 begin=LLONG_MAX,end=LLONG_MIN;
    for(const auto &clip:s.clips)if(clip.lane && chosen.contains(clip.id)){
        if(!loadWave(clip.lane,clip.wave))return tr("Cannot load sound/%1. No audio was exported.").arg(clip.wave);
        PreviewMix::Envelope bounds(clip.ref,clip.state);
        begin=qMin(begin,bounds.begin);end=qMax(end,bounds.end);
    }
    if(end<=begin)return tr("Select sound clips first.");
    return writeSoundSamples(path,begin,end,progress,&chosen);
}
void exportClipSelection(const QStringList &selection,bool sound){
    if(movie || openRequested || take || inGame || scriptRunning)return;
    pause();
    QSet<QString> chosen(selection.cbegin(),selection.cend());
    QList<int> order;
    for(int i=0;i<s.clips.size();++i)if(bool(s.clips[i].lane)==sound && chosen.contains(s.clips[i].id))order<<i;
    if(order.isEmpty())return;
    std::stable_sort(order.begin(),order.end(),[](int a,int b){return s.clips[a].state.start<s.clips[b].state.start;});
    QStringList ids;for(int i:order)ids<<s.clips[i].id;
    const auto title=sound?tr("Export Sound Clips to File"):tr("Export Film Clips to File");
    auto initial=QFileInfo(s.file).absolutePath()+"/"+QFileInfo(s.file).completeBaseName()+(sound?"_sounds.wav":"_shots.dmx");
    auto path=editorFilePicker(this,settings,title,initial,true,sound?"ExportSoundClipsToFile":"ExportFilmClipsToFile",
        sound?tr("Stereo WAV (*.wav)"):tr("SFM session (*.dmx)"),sound?"wav":"dmx",true);
    if(path.isEmpty() || movie || openRequested)return;
    // Only the WAV mix reports progress. A film export must not arm the
    // dialog's forced-show timer with the mixing label.
    std::optional<QProgressDialog> progress;
    if(sound){
        progress.emplace(tr("Mixing selected sound clips..."),tr("Cancel"),0,100,this);
        progress->setWindowModality(Qt::WindowModal);progress->setAutoReset(false);
    }
    auto error=sound?exportSoundSelection(path,ids,&*progress):exportFilmSelection(path,ids);
    bool canceled=progress && progress->wasCanceled();
    if(progress)progress->close();
    if(!error.isEmpty())QMessageBox::warning(this,title,error);
    else if(!canceled)statusBar()->showMessage(tr("Exported %1").arg(QDir::toNativeSeparators(path)),7500);
}

QString writeTimelinePart(const QString &path,QString id,int command){
    try{
        QByteArray data;
        if(command==ClipBindings::ExportSequence){
            QMap<int,int> copies;
            auto error=renderBase(data,nullptr,copies);
            if(error.isEmpty())error=writeExportSizes(data);
            if(!error.isEmpty())return error;
            dmx::Document src(dmx::Bytes(data.begin(),data.end()));
            int film=src[0].ref("activeClip"),settingsId=src[0].ref("settings");
            if(film<=0 || src[film].type!="DmeFilmClip")return tr("Missing active sequence.");
            // Only the sequence and settings determine what belongs to this export.
            QVector<int> roots{film};
            if(settingsId>=0)roots<<settingsId;
            // Stop at the session boundary before traversing any bins.
            QSet<int> visited;QVector<int> pending=roots;
            for(int n=0;n<pending.size();++n){
                int node=pending[n];if(visited.contains(node))continue;
                if(node==0)return tr("The sequence refers back to its session and cannot be exported separately.");
                visited.insert(node);
                for(const auto &attr:src[node].attrs)for(int ref:attr.refs)if(ref>=0)pending<<ref;
            }
            // Keep session metadata and bin membership for reachable objects.
            // Command triggers, for example, register their channel target in
            // miscBin. transferGraph reads references from this parsed table.
            for(auto &attr:src.nodes[0].attrs){
                if(attr.base()!=1)continue;
                if(attr.name=="clipBin" || attr.name=="miscBin" || attr.name=="cameraBin"){
                    if(attr.kind!=15)return tr("Invalid session bin.");
                    if(attr.name=="clipBin")attr.refs={film};
                    else attr.refs.erase(std::remove_if(attr.refs.begin(),attr.refs.end(),
                        [&](int ref){return !visited.contains(ref);}),attr.refs.end());
                    attr.count=attr.refs.size();
                }else{
                    // Preserve slot indices in custom reference arrays.
                    for(auto &ref:attr.refs)if(!visited.contains(ref))ref=-1;
                }
            }
            SessionFile::DmxWriter out;
            auto result=ElementLinkCopy::transferGraph(out,src,data,{0,film},true,{},nullptr);
            if(!src[0].find("clipBin"))out.set(0,"clipBin",15,SessionFile::refs({result[1]}));
            if(!src[0].find("miscBin"))out.set(0,"miscBin",15,SessionFile::refs({}));
            if(!src[0].find("cameraBin"))out.set(0,"cameraBin",15,SessionFile::refs({}));
            data=out.encode();
            dmx::Document compact(dmx::Bytes(data.begin(),data.end()));
            QSet<QString> films;
            for(const auto &node:compact.nodes)if(node.type=="DmeFilmClip")films.insert(clipGuid(node.guid.data()));
            ClipDelete::OverrideScope restore;
            for(auto it=s.edits.begin();it!=s.edits.end();){
                if(!films.contains(it.key().section('/',0,0)))it=s.edits.erase(it);else ++it;
            }
            int count=0;
            error=SessionFile::encodeOverrides(data,count,{});
            QString map;
            if(error.isEmpty())error=SessionFile::validate(data,map);
            return error.isEmpty()?SessionFile::writeNew(path,data):error;
        }
        if(command!=ClipBindings::ExportTrack && command!=ClipBindings::ExportGroup)
            return tr("Unknown timeline export.");
        int count=0;auto error=renderSession(data,count);
        if(!error.isEmpty())return error;
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        int index=-1;
        if(id.isEmpty() && command==ClipBindings::ExportTrack){
            int film=src[0].ref("activeClip");
            int group=film>=0?src[film].ref("subClipTrackGroup"):-1;
            if(group>=0)for(int track:src[group].refs("tracks"))if(track>=0 && src.num(track,"clipType")==3){index=track;break;}
        }else index=Transfer::find(src,id);
        const char *type=command==ClipBindings::ExportTrack?"DmeTrack":"DmeTrackGroup";
        if(index<0 || src[index].type!=type)return tr("The selected timeline element is missing.");
        auto guid=ElementLinkCopy::bytes(src[index].guid);
        data=ElementLinkCopy::capture(data,guid);
        return SessionFile::writeBytes(path,data);
    }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
}

void exportTimelinePart(QString id,int command){
    if(movie || openRequested || take || inGame || scriptRunning)return;
    if(command!=ClipBindings::ExportSequence && command!=ClipBindings::ExportTrack && command!=ClipBindings::ExportGroup)return;
    pause();
    const bool sequence=command==ClipBindings::ExportSequence;
    const auto title=sequence?tr("Export Sequence to File"):
        command==ClipBindings::ExportTrack?tr("Export Track to File"):tr("Export Track Group to File");
    const auto suffix=sequence?"_sequence.dmx":command==ClipBindings::ExportTrack?"_track.dmx":"_group.dmx";
    auto initial=QFileInfo(s.file).absolutePath()+"/"+QFileInfo(s.file).completeBaseName()+suffix;
    auto path=editorFilePicker(this,settings,title,initial,true,
        sequence?"ExportSequenceToFile":command==ClipBindings::ExportTrack?"ExportTrackToFile":"ExportTrackGroupToFile",
        sequence?tr("SFM session (*.dmx)"):tr("DMX element (*.dmx)"),"dmx",true);
    if(path.isEmpty() || movie || openRequested)return;
    auto error=writeTimelinePart(path,id,command);
    if(!error.isEmpty())QMessageBox::warning(this,title,error);
    else statusBar()->showMessage(tr("Exported %1").arg(QDir::toNativeSeparators(path)),7500);
}
