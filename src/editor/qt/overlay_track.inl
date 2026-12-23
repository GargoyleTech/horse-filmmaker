    void insertTimelineClip(int lane,int frame,QString filmId={},bool remove=false){
        using namespace SessionFile;
        if(movie || openRequested || frame<0 || frame>=s.count)return;
        const auto track=s.tracks.constFind(lane);
        const bool attached=!filmId.isEmpty();
        if(!attached && (track==s.tracks.cend() || (track->kind!=2 && track->kind!=0)))return;
        const bool trigger=!attached && track->kind==0;
        const auto &binding=attached?s.trackHost.prototype.base:track->binding.base;
        if(!binding.film || !binding.tick)return;
        if(auto shot=soundOwner(binding))
            if(frame<shot->begin || frame>=shot->end)return;
        const QString trackId=attached?QString():track->id,groupId=attached?QString():track->groupKey;
        const QString ownerId=attached?filmId:timeline->groupInfo(groupId).parent;
        const int start=attached?0:binding.tick(binding.film,qRound(frame*10000./s.fps));

        pause();
        // AddEffectClip 0x17cf60 names its undo "Create %s Clip" with the FX
        // clip type; the attached film overlay commands are x64 additions.
        QString label=trigger?tr("Add Command Trigger"):remove?tr("Remove Material Overlay"):
            attached?tr("Add Material Overlay Effect"):tr("Create %1 Clip").arg(QStringLiteral("DmeMaterialOverlayFXClip"));
        // AddEffectClip lists every registered FX clip type through the stock
        // list dialog 0x6d47d0 (title and settings group "Select Effect",
        // sorted, no filter, single selection). The material browser after
        // a Material Overlay pick is an x64 addition: retail leaves it blank.
        QByteArray fxType="DmeMaterialOverlayFXClip";
        if(!trigger && !remove && !attached){
            static const char *const types[][2]={
                {"DmeMaterialOverlayFXClip","Material Overlay Effect"},
                {"DmeColorCorrectionFXClip","Color Correction Effect"},
                {"DmeEnginePostFXClip","Engine Post Effect"},
                {"DmeHSLGrainFXClip","HSL Grain Effect"},
                {"DmeTextFXClip","Text Effect"},
                {"DmeViewportFXClip","Viewport Effect"}};
            const int typeCount=int(sizeof(types)/sizeof(types[0]));
            QStandardItemModel model(typeCount,1);
            for(int i=0;i<typeCount;++i){
                // The x64 runtime (overlays.cpp) renders every type, so the
                // labels match retail.
                auto item=new QStandardItem(tr(types[i][1]));
                item->setData(i,Qt::UserRole+1);item->setEditable(false);
                model.setItem(i,0,item);
            }
            QSortFilterProxyModel proxy;
            proxy.setSourceModel(&model);proxy.setSortCaseSensitivity(Qt::CaseInsensitive);proxy.sort(0);
            const QString pickTitle=tr("Select Effect");
            QDialog dialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
            dialog.setWindowTitle(pickTitle);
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
            settings.beginGroup(QStringLiteral("Select Effect"));dialog.restoreGeometry(settings.value("geometry").toByteArray());settings.endGroup();
            const int result=dialog.exec();
            settings.beginGroup(QStringLiteral("Select Effect"));settings.setValue("geometry",dialog.saveGeometry());settings.endGroup();
            const auto current=list->selectionModel()->currentIndex();
            if(result!=QDialog::Accepted || !current.isValid() || movie || openRequested)return;
            const int picked=current.data(Qt::UserRole+1).toInt();
            if(picked<0 || picked>=typeCount)return;
            fxType=types[picked][0];
            label=tr("Create %1 Clip").arg(QString::fromLatin1(fxType));
        }
        const bool overlayFx=fxType=="DmeMaterialOverlayFXClip";
        QString path;
        if(trigger){
            bool ok=false;
            // OnAddCommandTrigger 0x212790 / AddCommandTrigger 0x17d3f0 use
            // these window flags (title bar, no help or close buttons).
            path=QInputDialog::getText(this,tr("Edit Command"),tr("Enter command"),QLineEdit::Normal,{},&ok,
                Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
            if(!ok || path.trimmed().isEmpty() || path.contains(QChar::Null) || movie || openRequested)return;
        }else if(!remove && overlayFx){
            GoboPicker picker(this,{},true);
            if(picker.exec()!=QDialog::Accepted || movie || openRequested)return;
            path=picker.value();
        }
        constexpr int duration=10000;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            ClipHistory::Change step;
            step.label=label;
            step.from.frame=s.frame;
            step.from.trackFocus=step.to.trackFocus=trackId;
            step.from.selectedClips=timeline->clipIds;
            if(!step.from.selectedClips.isEmpty())step.from.selection=step.from.selectedClips.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;
            QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                if(!trigger && start>INT_MAX-duration)throw std::runtime_error("The effect clip exceeds the session time limit.");
                dmx::Document src(dmx::Bytes(before.begin(),before.end()));
                const int owner=Transfer::find(src,ownerId);
                int laneId=-1;
                if(attached){
                    if(src[owner].type!="DmeFilmClip")throw std::runtime_error("The overlay owner is no longer a movie or shot.");
                    const int existing=src[owner].ref("materialOverlay");
                    if(remove?(existing<0 || Transfer::guid(src,existing)!=s.attachedOverlays.value(filmId)):existing>=0)
                        throw std::runtime_error("The film overlay has changed.");
                }else{
                    const int group=Transfer::find(src,groupId);
                    laneId=Transfer::find(src,trackId);
                    if(owner<0 || group<0 || laneId<0 || src[owner].type!="DmeFilmClip" ||
                       src[group].type!="DmeTrackGroup" || src[laneId].type!="DmeTrack" || src.num(laneId,"clipType",0)!=(trigger?0:2))
                        throw std::runtime_error("Could not find the selected track.");
                    const auto groups=TrackGroupEdit::readList(src,owner,"trackGroups");
                    const auto tracks=TrackGroupEdit::readList(src,group,"tracks");
                    const TrackOwners owners(src);
                    if(std::find(groups.begin(),groups.end(),group)==groups.end() ||
                       std::find(tracks.begin(),tracks.end(),laneId)==tracks.end() ||
                       owners.placements[group]!=1 || owners.placements[laneId]!=1)
                        throw std::runtime_error("The selected track is shared or has moved.");

                }
                DmxWriter out;
                out.import(src,before);
                step.to.selectedClips=step.from.selectedClips;step.to.selection=step.from.selection;
                if(trigger){
                    const auto guid=QUuid::createUuid().toRfc4122();
                    SessionFile::addCommandTrigger(out,src,laneId,start,s.fps,path.toUtf8(),guid);
                    step.to.selection=clipGuid(guid.constData());
                    step.to.selectedClips=QStringList{step.to.selection};
                }else if(remove)out.replaceField(src,owner,"materialOverlay",1,word(-1));
                else{
                    const auto guid=QUuid::createUuid().toRfc4122();
                    int clip=-1;
                    if(overlayFx)clip=SessionFile::appendOverlayFx(out,start,duration,path.toUtf8(),tr("New Clip").toUtf8(),guid);
                    else{
                        // CreateClipOfType: base clip fields plus the defaults
                        // each FX clip's OnConstruction assigns.
                        clip=out.add(fxType,tr("New Clip").toUtf8(),guid);
                        const int time=out.add("DmeTimeFrame","unnamed");
                        out.set(time,"start",7,word(start));
                        out.set(time,"duration",7,word(duration));
                        out.set(time,"offset",7,word(0));
                        out.set(time,"scale",3,real(1));
                        out.set(clip,"timeFrame",1,word(time));
                        out.set(clip,"mute",4,flag(false));
                        out.set(clip,"trackGroups",15,refs({}));
                        out.set(clip,"displayScale",3,real(1));
                        out.set(clip,"color",8,word(0));
                        out.set(clip,"text",5,out.text(""));
                        if(fxType=="DmeColorCorrectionFXClip"){
                            out.set(clip,"filename",5,out.text(""));
                            out.set(clip,"weight",3,real(1));
                        }else if(fxType=="DmeHSLGrainFXClip"){
                            out.set(clip,"hue",3,real(0));
                            out.set(clip,"saturation",3,real(0));
                            out.set(clip,"lightness",3,real(.075f));
                        }else if(fxType=="DmeViewportFXClip"){
                            out.set(clip,"scalex",3,real(1));out.set(clip,"scaley",3,real(1));
                            out.set(clip,"offsetx",3,real(0));out.set(clip,"offsety",3,real(0));
                        }else if(fxType=="DmeTextFXClip"){
                            // OnConstruction 0x244890: alignment, offsets and
                            // speeds start at 0 (centered); the clip text stays
                            // empty until edited.
                            for(const char *name:{"horizontalAlignment","verticalAlignment","xOffset","yOffset","xSpeed","ySpeed"})
                                out.set(clip,name,2,word(0));
                            out.set(clip,"textColor",8,word(-1));
                            out.set(clip,"font",5,out.text("DefaultLarge"));
                        }else if(fxType=="DmeEnginePostFXClip"){
                            const struct{const char *name;bool on;}flags[]={{"bloom",false},{"vignette",true},{"noise",true},
                                {"localContrast",true},{"blurredVignette",false},{"TVGamma",false},{"Desaturation Enable",false}};
                            for(const auto &f:flags)out.set(clip,f.name,4,flag(f.on));
                            const struct{const char *name;float value;}values[]={{"bloomAmount",0.f},{"noiseScale",1.f},
                                {"localContrastScale",.5f},{"localContrastMidToneMask",0.f},{"localContrastVignetteStart",.7f},
                                {"localContrastVignetteEnd",1.f},{"localContrastEdgeScale",0.f},{"blurredVignetteScale",0.f},
                                {"colorCorrectionWeight",1.f},{"Desaturation",0.f}};
                            for(const auto &v:values)out.set(clip,v.name,3,real(v.value));
                        }
                    }
                    if(attached)out.replaceField(src,owner,"materialOverlay",1,word(clip));
                    else{
                        auto children=TrackGroupEdit::readList(src,laneId,"children");
                        children.push_back(clip);
                        TrackGroupEdit::writeList(out,src,laneId,"children",children);
                        step.to.selection=clipGuid(guid.constData());
                        step.to.selectedClips=QStringList{step.to.selection};
                    }
                }
                error=finishTrackStructure(step,before,out.encode(),copies,frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    // Add Overlay Clip (ImportOverlays, action 0x128) runs
    // CQVMTPickerDialogHelper::AddOverlayToTrack (dialogs_qt/vmthelper.cpp):
    // a duration prompt, then a material picker. Each material becomes a new
    // film clip at the head. See SessionFile::addOverlayClips.
    void importOverlayClips(int frame){
        if(movie || openRequested || frame<0 || frame>=s.count || !(s.fps>0))return;
        pause();
        const QString label=tr("Add Overlays");
        bool ok=false;
        // Retail allows 0 seconds. A film clip needs a positive duration here.
        const double seconds=QInputDialog::getDouble(this,tr("Enter clip duration"),tr("Duration (sec):"),
            5.0,0.001,99999.0,3,&ok,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
        if(!ok || movie || openRequested)return;
        const int span=int(std::floor(seconds*10000.+.5));
        if(span<=0)return;
        GoboPicker picker(this,{},true,1);
        picker.setWindowTitle(tr("Select overlay material(s)"));
        // GoboPicker's split hint and its "%n shot(s)" count describe Add Overlay
        // (one shot split by materials). Match the hint through GoboPicker's own
        // tr() so a translated UI matches too, then hide the count label that
        // precedes it in the same layout: here there is no shot to split.
        const QString splitHint=GoboPicker::tr("Extra materials split the last shot. If there are fewer materials than shots, the last material repeats.");
        std::function<QLayout*(QLayout*,QWidget*)> owner=[&](QLayout *l,QWidget *w)->QLayout*{
            if(!l)return nullptr;
            if(l->indexOf(w)>=0)return l;
            for(int i=0;i<l->count();++i)if(auto found=owner(l->itemAt(i)->layout(),w))return found;
            return nullptr;
        };
        for(auto hint:picker.findChildren<QLabel*>()){
            if(hint->text()!=splitHint)continue;
            hint->setText(tr("Each material becomes a new film clip, in this order."));
            if(auto l=owner(picker.layout(),hint)){
                const int at=l->indexOf(hint);
                if(at>0)if(auto count=qobject_cast<QLabel*>(l->itemAt(at-1)->widget()))count->hide();
            }
        }
        if(picker.exec()!=QDialog::Accepted || movie || openRequested || frame>=s.count)return;
        const auto materials=picker.overlayValues();
        if(materials.isEmpty())return;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            ClipHistory::Change step;step.label=label;step.from.frame=s.frame;
            step.from.selectedClips=timeline->clipIds;
            if(!step.from.selectedClips.isEmpty())step.from.selection=step.from.selectedClips.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                QStringList created;
                auto after=SessionFile::addOverlayClips(before,qRound(frame*10000./s.fps),span,materials,created);
                step.to.selectedClips=created;
                if(!created.isEmpty())step.to.selection=created.last();
                error=finishTrackStructure(step,before,after,copies,frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
