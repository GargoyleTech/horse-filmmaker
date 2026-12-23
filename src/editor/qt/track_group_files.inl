// Clip Editor bindings without a retail menu entry (CQTimelineEditor::CreateActions
// 0x175e70): Change Camera (m_pAction1dc, ChangeCamera_17e050 in
// timeline_qt/changecamera_r9.cpp) and Move Track Groups to New File, Unload
// Track Groups and Load Track Groups (m_pAction1e0/1e4/1e8,
// timeline/timeline_actions.cpp -> CMovieDoc::MoveTrackGroupsToNewFile and
// CMovieDoc::LoadTrackGroups in document/moviedoc.cpp:3916-4056).
//
// Retail moves a film clip's track groups into a separate datamodel file
// (dummyroot.children, format sfm_trackgroup) so the session only keeps
// references to them, then unloads or restores that file. The x64 session
// stays self-contained: Move writes the file, Unload writes it and detaches
// the groups from the clip in one undo step, and Load re-attaches the groups
// stored in the file, reusing any element the session still holds.
QStringList selectedFilmIds()const{
    QStringList ids;
    for(const auto &c:s.clips)if(!c.lane && timeline->hasClip(c.id))ids<<c.id;
    return ids;
}
// CreateTrackGroupsFilename: <session without extension>/<session base>_<clip>.dmx.
// x64 replaces characters Windows refuses in file names.
QString trackGroupsFileName(const QString &clipName,QString *dir=nullptr)const{
    const QFileInfo info(s.file);
    const QString folder=info.absolutePath()+"/"+info.completeBaseName();
    if(dir)*dir=folder;
    QString name=clipName;
    for(QChar &ch:name)if(QStringLiteral("\\/:*?\"<>|").contains(ch) || ch.unicode()<32)ch=QLatin1Char('_');
    return folder+"/"+info.completeBaseName()+"_"+name+".dmx";
}
// CMovieDoc::MoveTrackGroupsToNewFile(CDmeFilmClip*): a "dummyroot" whose
// "children" are the clip's track groups, saved with their element IDs.
QString writeTrackGroupsFile(const QByteArray &session,const dmx::Document &src,int film){
    using namespace SessionFile;
    auto raw=src[film].name;
    QString dir;
    const QString path=trackGroupsFileName(QString::fromUtf8(raw.data(),qsizetype(raw.size())),&dir);
    const QFileInfo folder(dir);
    if(folder.exists() && !folder.isDir())
        return tr("Unable to create directory %1 since a file of that name already exists!").arg(QDir::toNativeSeparators(dir));
    if(!folder.exists() && !QDir().mkpath(dir))return tr("Cannot create %1.").arg(QDir::toNativeSeparators(dir));
    QVector<int> groups;
    for(int group:TrackGroupEdit::readList(src,film,"trackGroups"))if(group>=0)groups<<group;
    DmxWriter out;
    const int root=out.add("DmElement","dummyroot");
    QByteArray children=word(int(groups.size()));
    if(!groups.isEmpty())for(int copy:ElementLinkCopy::transferGraph(out,src,session,groups,true,{},nullptr))children+=word(copy);
    out.set(root,"children",15,children);
    const auto data=out.encode("sfm_trackgroup 18");
    QSaveFile file(path);
    if(!file.open(QIODevice::WriteOnly) || file.write(data)!=data.size() || !file.commit())
        return tr("Cannot write %1. %2").arg(QDir::toNativeSeparators(path),file.errorString());
    return {};
}
// An earlier Unload leaves its groups only in the clip's file. Refuse to
// overwrite a file that holds a group the clip does not have attached.
QString checkTrackGroupsFile(const dmx::Document &src,int film)const{
    auto raw=src[film].name;
    const QString path=trackGroupsFileName(QString::fromUtf8(raw.data(),qsizetype(raw.size())));
    QFile file(path);
    if(!file.exists())return {};
    const QString keep=tr("%1 holds track groups that are not loaded on this clip. Load them first, or move that file aside.")
        .arg(QDir::toNativeSeparators(path));
    if(!file.open(QIODevice::ReadOnly) || file.size()>INT_MAX)return tr("Cannot read %1.").arg(QDir::toNativeSeparators(path));
    const QByteArray payload=file.readAll();
    if(payload.isEmpty())return {};
    try{
        dmx::Document stored(dmx::Bytes(payload.begin(),payload.end()));
        if(stored.nodes.empty())return {};
        QSet<QByteArray> attached;
        for(int group:TrackGroupEdit::readList(src,film,"trackGroups"))
            if(group>=0)attached.insert(ElementLinkCopy::bytes(src[group].guid));
        for(int child:stored[0].refs("children"))
            if(child>=0 && !attached.contains(ElementLinkCopy::bytes(stored[child].guid)))return keep;
    }catch(...){return keep;}
    return {};
}
// LoadTrackGroups(bLoad=true): append the stored groups to the clip. A group
// the clip already holds means the file is loaded, as in retail.
static QByteArray attachTrackGroupsFile(const QByteArray &before,int film,const QByteArray &payload){
    using namespace SessionFile;
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    dmx::Document file(dmx::Bytes(payload.begin(),payload.end()));
    if(file.nodes.empty())throw std::runtime_error("The track group file is empty.");
    QHash<QByteArray,int> present;
    for(int i=0;i<int(src.nodes.size());++i)present.insert(ElementLinkCopy::bytes(src[i].guid),i);
    auto groups=TrackGroupEdit::readList(src,film,"trackGroups");
    // Groups another film clip already holds are never shared by a reload.
    QSet<int> owned;
    for(int i=0;i<int(src.nodes.size());++i){
        if(i==film || src[i].type!="DmeFilmClip")continue;
        for(int g:TrackGroupEdit::readList(src,i,"trackGroups"))if(g>=0)owned.insert(g);
        if(src[i].find("subClipTrackGroup")){const int g=src[i].ref("subClipTrackGroup");if(g>=0)owned.insert(g);}
    }
    QVector<int> roots,reattach;
    for(int child:file[0].refs("children")){
        if(child<0)continue;
        if(file[child].type!="DmeTrackGroup")throw std::runtime_error("The track group file holds an element that is not a track group.");
        const auto id=ElementLinkCopy::bytes(file[child].guid);
        auto it=present.constFind(id);
        if(it==present.cend()){roots<<child;continue;}
        if(src[it.value()].type!="DmeTrackGroup")throw std::runtime_error("A stored track group ID is used by another element.");
        if(std::find(groups.begin(),groups.end(),it.value())!=groups.end())return before;
        if(owned.contains(it.value()))throw std::runtime_error("A stored track group belongs to another film clip.");
        reattach<<it.value();
    }
    if(roots.isEmpty() && reattach.isEmpty())return before;
    // Elements still in the session (controls, models, shared sounds) keep
    // their identity; the rest come back with their stored IDs.
    QHash<QByteArray,int> reuse;
    for(const auto &node:file.nodes){
        const auto id=ElementLinkCopy::bytes(node.guid);
        auto it=present.constFind(id);
        if(it==present.cend())continue;
        if(src[it.value()].type!=node.type)throw std::runtime_error("A stored element ID is used by another element type.");
        reuse.insert(id,it.value());
    }
    DmxWriter out;out.import(src,before);
    QVector<int> added=reattach;
    if(!roots.isEmpty())added+=ElementLinkCopy::transferGraph(out,file,payload,roots,true,reuse,nullptr);
    out.appendRefs(src,film,"trackGroups",added);
    return out.encode();
}
void trackGroupFiles(int command){
    using namespace SessionFile;
    if(movie || openRequested || take || inGame || scriptRunning || !s.trackHost.filmId)return;
    const auto title=command==ClipBindings::MoveTrackGroupsToNewFile?tr("Move Track Groups to New File"):
        command==ClipBindings::UnloadTrackGroups?tr("Unload Track Groups"):tr("Load Track Groups");
    const auto ids=selectedFilmIds();
    if(ids.isEmpty()){statusBar()->showMessage(tr("Select film clips first."),4000);return;}
    if(s.file.isEmpty()){QMessageBox::warning(this,title,tr("Save the session before moving track groups to a file."));return;}
    pause();
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QString error;
    int done=0;
    try{
        if(command!=ClipBindings::LoadTrackGroups){
            // Write the fully encoded groups, as a session save would.
            QByteArray saved;int count=0;
            error=renderSession(saved,count);
            if(error.isEmpty()){
                dmx::Document src(dmx::Bytes(saved.begin(),saved.end()));
                QSet<QString> paths;
                for(const auto &id:ids){
                    const int film=Transfer::find(src,id);
                    if(film<0 || src[film].type!="DmeFilmClip")throw std::runtime_error("Missing selected film clip.");
                    if(TrackGroupEdit::readList(src,film,"trackGroups").empty())continue;
                    // One file per clip name: two clips sharing it would overwrite each other.
                    auto raw=src[film].name;
                    const auto path=trackGroupsFileName(QString::fromUtf8(raw.data(),qsizetype(raw.size()))).toLower();
                    if(paths.contains(path)){error=tr("Two selected film clips share the name \"%1\". Rename one first.").arg(QString::fromUtf8(raw.data(),qsizetype(raw.size())));break;}
                    paths.insert(path);
                    error=checkTrackGroupsFile(src,film);
                    if(!error.isEmpty())break;
                    error=writeTrackGroupsFile(saved,src,film);
                    if(!error.isEmpty())break;
                    ++done;
                }
            }
        }
        if(error.isEmpty() && command!=ClipBindings::MoveTrackGroupsToNewFile){
            ClipHistory::Change step;
            step.label=title;step.from.frame=s.frame;
            step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            QByteArray after=before;
            QSet<QString> detached,loaded;
            if(error.isEmpty())for(const auto &id:ids){
                dmx::Document src(dmx::Bytes(after.begin(),after.end()));
                const int film=Transfer::find(src,id);
                if(film<0 || src[film].type!="DmeFilmClip")throw std::runtime_error("Missing selected film clip.");
                auto raw=src[film].name;
                if(command==ClipBindings::UnloadTrackGroups){
                    auto groups=TrackGroupEdit::readList(src,film,"trackGroups");
                    if(groups.empty())continue;
                    for(int group:groups)if(group>=0)detached.insert(Transfer::guid(src,group));
                    DmxWriter out;out.import(src,after);
                    TrackGroupEdit::writeList(out,src,film,"trackGroups",{});
                    after=out.encode();
                }else{
                    QFile file(trackGroupsFileName(QString::fromUtf8(raw.data(),qsizetype(raw.size()))));
                    if(!file.exists())continue;
                    if(loaded.contains(file.fileName().toLower())){error=tr("Two selected film clips share the name \"%1\". Rename one first.").arg(QString::fromUtf8(raw.data(),qsizetype(raw.size())));break;}
                    loaded.insert(file.fileName().toLower());
                    if(!file.open(QIODevice::ReadOnly) || file.size()>INT_MAX)
                        throw std::runtime_error(QString("Cannot read %1.").arg(QDir::toNativeSeparators(file.fileName())).toLocal8Bit().constData());
                    const auto payload=file.readAll();
                    const auto next=attachTrackGroupsFile(after,film,payload);
                    if(next!=after){after=next;++done;}
                }
            }
            if(error.isEmpty() && !detached.isEmpty()){
                // Drop the selection of clips that leave with their groups.
                for(const auto &c:s.clips)if(c.lane && detached.contains(s.tracks.value(c.lane).groupKey))
                    step.to.selectedClips.removeAll(c.id);
                for(const auto &t:s.tracks)if(detached.contains(t.groupKey))
                    for(const auto &c:t.elements)step.to.selectedClips.removeAll(c.id);
            }
            if(!step.from.selectedClips.isEmpty())step.from.selection=step.from.selectedClips.last();
            if(!step.to.selectedClips.isEmpty())step.to.selection=step.to.selectedClips.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            if(error.isEmpty())error=finishTrackStructure(step,before,after,copies,s.frame);
            if(error.isEmpty() && after==before && command==ClipBindings::LoadTrackGroups)
                statusBar()->showMessage(tr("No unloaded track group files were found for the selected clips."),5000);
        }
    }catch(const std::exception &e){error=QString::fromLocal8Bit(e.what());}
    QApplication::restoreOverrideCursor();
    if(!error.isEmpty())QMessageBox::warning(this,title,error);
    else if(command==ClipBindings::MoveTrackGroupsToNewFile)
        statusBar()->showMessage(done?tr("Wrote %1 track group file(s).").arg(done):tr("The selected clips have no track groups."),5000);
}
// ChangeCamera_17e050: pick a camera of the session camera bin for the film
// clip, recorded as "Change Camera". The picker follows the stock list
// dialog 0x6d47d0 (sorted, no filter, single selection, geometry kept under
// "Change Camera").
void changeClipCamera(){
    using namespace SessionFile;
    if(movie || openRequested || take || inGame || scriptRunning || !s.trackHost.filmId)return;
    const auto ids=selectedFilmIds();
    if(ids.size()!=1){statusBar()->showMessage(tr("Select a single film clip to change its camera."),4000);return;}
    pause();
    const auto label=tr("Change Camera");
    QString error;
    bool waiting=false;
    try{
        QByteArray before;QMap<int,int> copies;
        error=renderBase(before,nullptr,copies);
        if(!error.isEmpty()){QMessageBox::warning(this,label,error);return;}
        dmx::Document src(dmx::Bytes(before.begin(),before.end()));
        const int film=Transfer::find(src,ids.first());
        if(film<0 || src[film].type!="DmeFilmClip")return;
        QVector<int> bin;
        const auto *binAttr=src[0].find("cameraBin");
        if(binAttr && binAttr->kind==15 && binAttr->strings.empty())for(int cam:binAttr->refs)bin<<cam;
        if(bin.isEmpty()){
            QMessageBox::warning(this,tr("Select Camera"),tr("No cameras found in camera bin..."),QMessageBox::Ok);
            return;
        }
        QStandardItemModel model(int(bin.size()),1);
        for(int i=0;i<bin.size();++i){
            const int cam=bin[i];
            QString name=QStringLiteral("INVALID");
            if(cam>=0 && src[cam].type=="DmeCamera"){
                auto raw=src[cam].name;name=QString::fromUtf8(raw.data(),qsizetype(raw.size()));
            }
            auto item=new QStandardItem(name);
            item->setData(i,Qt::UserRole+1);item->setEditable(false);
            model.setItem(i,0,item);
        }
        QSortFilterProxyModel proxy;
        proxy.setSourceModel(&model);proxy.setSortCaseSensitivity(Qt::CaseInsensitive);proxy.sort(0);
        QDialog dialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
        dialog.setWindowTitle(label);
        auto layout=new QGridLayout(&dialog);
        auto list=new QListView(&dialog);
        list->setSelectionMode(QAbstractItemView::SingleSelection);
        list->setEditTriggers(QAbstractItemView::NoEditTriggers);
        list->setModel(&proxy);
        connect(list,&QListView::doubleClicked,&dialog,&QDialog::accept);
        layout->addWidget(list,0,0);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,Qt::Horizontal,&dialog);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        layout->addWidget(buttons,1,0);
        settings.beginGroup(label);dialog.restoreGeometry(settings.value("geometry").toByteArray());settings.endGroup();
        const int result=dialog.exec();
        settings.beginGroup(label);settings.setValue("geometry",dialog.saveGeometry());settings.endGroup();
        const auto current=list->selectionModel()->currentIndex();
        if(result!=QDialog::Accepted || !current.isValid())return;
        const int cam=bin.value(current.data(Qt::UserRole+1).toInt(),-1);
        if(cam<0 || src[cam].type!="DmeCamera")return;
        if(movie || openRequested || take || inGame || scriptRunning || selectedFilmIds()!=ids)return;
        const auto *field=src[film].find("camera");
        if(field && (field->kind!=1 || !field->strings.empty()))throw std::runtime_error("Invalid or external camera.");
        DmxWriter out;out.import(src,before);
        out.replaceField(src,film,"camera",1,word(cam));
        ClipHistory::Change step;
        step.label=label;step.from.frame=s.frame;
        step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
        if(!step.from.selectedClips.isEmpty())step.from.selection=step.to.selection=step.from.selectedClips.last();
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        waiting=true;
        error=finishTrackStructure(step,before,out.encode(),copies,s.frame);
        waiting=false;
        QApplication::restoreOverrideCursor();
    }catch(const std::exception &e){
        if(waiting)QApplication::restoreOverrideCursor();
        error=QString::fromLocal8Bit(e.what());
    }
    if(!error.isEmpty())QMessageBox::warning(this,label,error);
}
void runClipFileCommand(int command){
    if(command==ClipBindings::ChangeCamera)changeClipCamera();
    else trackGroupFiles(command);
}
