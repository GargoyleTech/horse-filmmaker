// RebuildBitmaps (0x1842d0) invalidates selected film shots. Keep the old
// still until the requested scene-camera image has been written successfully.
QSet<QString> thumbnailPending;
QStringList thumbnailQueue;
QString thumbnailTarget;
int thumbnailFrame=-1,thumbnailTotal=0,thumbnailWritten=0;
QElapsedTimer thumbnailTimer;
QDialog *thumbnailDialog=nullptr;
QLabel *thumbnailLabel=nullptr;
QProgressBar *thumbnailProgress=nullptr;
bool thumbnailScene=false;
void thumbnailMenu(QMenu &menu,const QStringList &ids){
    const bool enabled=!ids.isEmpty() && !movie && !take && !inGame && !openRequested &&
        !thumbnailDialog && !s.modPath.isEmpty();
    auto add=[&](QString name,bool now){
        auto action=menu.addAction(name);
        // Retail registers "Rebuld Thumbnails" (sic) as RebuildThumbnails
        // (createactions_175e70, 0x11a). The Now variant is an x64 extension.
        // The ClipBindings::RebuildThumbnails shortcut triggers this action by name.
        action->setObjectName(now?QStringLiteral("x64RebuildThumbnailsNow"):QStringLiteral("RebuildThumbnails"));
        action->setEnabled(enabled);
        action->setStatusTip(now?tr("Render the current frame of the active shot and the first frame of other selected shots."):
            tr("Replace each selected thumbnail when its shot is viewed through the scene camera."));
        connect(action,&QAction::triggered,this,[this,ids,now]{startThumbnails(ids,now);});
    };
    add(tr("Re-create Thumbnail"),false);
    add(tr("Re-create Thumbnails Now"),true);
}
void startThumbnails(const QStringList &ids,bool now){
    if(movie || take || inGame || openRequested || thumbnailDialog || !browser || s.modPath.isEmpty())return;
    QSet<QString> wanted(ids.cbegin(),ids.cend());
    QStringList shots;
    for(const auto &c:s.clips)if(!c.lane && wanted.remove(c.id) && c.ref.clip &&
        c.state.duration>0 && !ClipThumbnail::path(s.modPath,c.id).isEmpty())shots<<c.id;
    if(shots.isEmpty()){statusBar()->showMessage(tr("No film shots to capture."),4000);return;}
    if(!now){
        for(const auto &id:shots)thumbnailPending.insert(id);
        ++s.revision;
        statusBar()->showMessage(tr("Waiting for %1 shot camera preview(s).").arg(thumbnailPending.size()),4000);
        return;
    }
    pause();
    thumbnailQueue=shots;thumbnailTotal=shots.size();thumbnailWritten=0;
    // Non-blocking modality keeps QtPump running and prevents editing the
    // scene while the native preview evaluator holds another shot's pose.
    thumbnailDialog=new QDialog(this);
    thumbnailDialog->setWindowTitle(tr("Re-create Thumbnails"));
    thumbnailDialog->setWindowModality(Qt::ApplicationModal);
    auto layout=new QVBoxLayout(thumbnailDialog);
    thumbnailLabel=new QLabel(thumbnailDialog);thumbnailLabel->setTextFormat(Qt::PlainText);
    thumbnailLabel->setMinimumWidth(310);layout->addWidget(thumbnailLabel);
    thumbnailProgress=new QProgressBar(thumbnailDialog);thumbnailProgress->setRange(0,thumbnailTotal);
    layout->addWidget(thumbnailProgress);
    auto buttons=new QDialogButtonBox(QDialogButtonBox::Cancel,thumbnailDialog);
    layout->addWidget(buttons);
    connect(buttons,&QDialogButtonBox::rejected,thumbnailDialog,&QDialog::reject);
    connect(thumbnailDialog,&QDialog::rejected,this,[this]{finishThumbnails(tr("Cancelled."));});
    thumbnailDialog->show();
    ++s.revision;
}
void finishThumbnails(QString reason={}){
    auto dialog=thumbnailDialog;
    thumbnailDialog=nullptr;thumbnailQueue.clear();thumbnailTarget.clear();thumbnailTimer.invalidate();
    if(dialog){
        dialog->hide();dialog->deleteLater();
        thumbnailLabel=nullptr;thumbnailProgress=nullptr;
        reason=tr("Saved %1 of %2 thumbnails. ").arg(thumbnailWritten).arg(thumbnailTotal)+reason;
    }
    if(!reason.isEmpty())statusBar()->showMessage(reason,7000);
    ++s.revision;
}
void thumbnailResult(const QImage &image,QString error={}){
    const auto id=thumbnailTarget;
    if(id.isEmpty())return;
    thumbnailTarget.clear();thumbnailTimer.invalidate();
    if(error.isEmpty())error=browser->storePreview(id,image);
    if(!error.isEmpty()){
        if(!thumbnailDialog)thumbnailPending.remove(id);
        finishThumbnails(tr("Thumbnail failed. %1").arg(error));return;
    }
    thumbnailPending.remove(id);
    if(thumbnailDialog){
        thumbnailQueue.removeFirst();thumbnailProgress->setValue(++thumbnailWritten);
        if(thumbnailQueue.isEmpty())finishThumbnails();
    }else statusBar()->showMessage(tr("Thumbnail saved. %1 pending.").arg(thumbnailPending.size()),4000);
}
void captureVisitedShot(const QImage &image,const ViewFraming &framing,int frame){
    if(thumbnailPending.isEmpty() || !thumbnailScene || frame!=s.frame || movie || take ||
       inGame || openRequested || thumbnailDialog || s.shotId<0)return;
    auto id=s.uid(s.shotId);
    if(!thumbnailPending.contains(id))return;
    thumbnailTarget=id;thumbnailResult(Viewport::cameraPicture(image,framing));
}
QString requestThumbnail(EditorRequest &r,bool idle){
    if(!thumbnailDialog && thumbnailPending.isEmpty())return {};
    if(!idle || openRequested || r.edgeClip || frustumQuery || s.count<=0){
        if(thumbnailDialog)finishThumbnails(tr("Rendering interrupted."));
        else thumbnailTarget.clear();
        return {};
    }
    // Regular presentation handles the deferred path. With a work camera
    // or light active, render a private shot-camera view while paused.
    if(!thumbnailDialog && (shown!=s.frame || s.shotId<0 || (!viewport->overrideView() && !r.stereoFlip) ||
       QApplication::mouseButtons()!=Qt::NoButton || QApplication::activeModalWidget())){
        thumbnailTarget.clear();return {};
    }
    const auto id=thumbnailDialog?thumbnailQueue.first():s.uid(s.shotId);
    if(!thumbnailDialog && !thumbnailPending.contains(id)){thumbnailTarget.clear();return {};}
    const int i=timeline->clipIndexOf(id);
    if(i<0){thumbnailPending.remove(id);finishThumbnails(tr("Shot no longer exists."));return {};}
    const auto &c=s.clips.at(i);
    // Only shots of the loaded level can be rendered (shot_levels.inl).
    if(gOptions.autoLoadShotMaps && !SessionMaps::same(SessionMaps::levelFor(c),SessionMaps::live())){
        if(thumbnailDialog){
            thumbnailQueue.removeFirst();
            if(thumbnailQueue.isEmpty())finishThumbnails(tr("Shots on other levels were skipped."));
        }
        thumbnailTarget.clear();return {};
    }
    int tick=c.state.start;
    if(s.frame>=c.begin && s.frame<c.end)tick=qBound(c.state.start,c.filmTime(s.frame),c.state.end()-1);
    const double media=std::floor(float(qint64(tick)-c.state.start+c.state.offset)*c.ref.scale+.5f);
    if(c.lane || !c.ref.clip || !c.ref.global || !(c.ref.scale>0) || !qIsFinite(media) ||
       media<=-INT_MAX || media>=INT_MAX){
        thumbnailPending.remove(id);finishThumbnails(tr("Invalid shot clock for %1.").arg(c.name));return {};
    }
    if(thumbnailTarget!=id){
        thumbnailTarget=id;thumbnailTimer.start();
        if(thumbnailDialog)thumbnailLabel->setText(thumbnailLabel->fontMetrics().elidedText(c.name,Qt::ElideMiddle,310));
    }else if(thumbnailTimer.elapsed()>30000){
        thumbnailResult({},tr("No frame received for %1.").arg(c.name));return {};
    }
    r.edgeClip=c.ref.clip;r.edgeGlobal=c.ref.global(c.ref.film,tick);r.edgeMedia=int(media);
    thumbnailFrame=r.frame=int(qBound(qint64(0),qRound64(r.edgeGlobal*s.fps/10000.),qint64(s.count-1)));
    r.rebuildingThumbnail=true;
    return id;
}
