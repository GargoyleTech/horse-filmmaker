    QString reattachLightColor(const QString &id){
        pause();
        if(movie || take || openRequested || shown!=s.frame || !lights.contains(id) ||
           lights.value(id).shot!=s.uid(s.shotId))return tr("Wait for the light's shot to finish loading.");
        QByteArray before;int count=0;
        auto error=renderSession(before,count);
        if(!error.isEmpty())return error;
        QByteArray after=before;
        try{
            if(!ExistingSet::repairLightColor(after,s.uid(s.shotId),id)){
                statusBar()->showMessage(tr("All four light color controls are already connected."),5000);
                return {};
            }
        }catch(const std::exception &e){return utf(e.what());}
        ClipHistory::Change step;step.label=tr("Reattach Color Controls");
        step.from.frame=s.frame;step.from.object=step.to.object=id;
        step.from.selection=step.to.selection=s.uid(s.shotId);
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        return finishStructure(step,before,after,s.frame);
    }
    // Only combine independent normalized inputs of one projected light.
    // Keep the fourth slider intact even when editing all three RGB keys.
    QStringList lightChannels(const QString &owner){
        QStringList ids={"","","",""};
        if(owner.isEmpty() || !lights.contains(owner))return {};
        for(const Curve &c:std::as_const(curves)){
            if(c.shot!=s.shotId || c.lightOwner!=owner)continue;
            int i=c.attribute=="red"?0:c.attribute=="green"?1:c.attribute=="blue"?2:c.attribute=="alpha"?3:-1;
            if(i<0)continue;
            if(c.model!=-1 || (!c.setOwner.isEmpty() && c.setOwner!=owner))return {};
            if(!ids[i].isEmpty() || c.name.compare("color_"+c.attribute,Qt::CaseInsensitive))return {};
            ids[i]=c.id;
        }
        if(ids.contains(QString()))return {};
        return ids;
    }
    QColor lightSample(const QStringList &ids){
        if(ids.size()!=4)return {};
        int rgb[3];
        for(int i=0;i<3;++i){
            auto c=curveFor(ids[i]);if(!c || c->shot!=s.shotId)return {};
            float v=c->sample(c->time(s.frame));
            if(!qIsFinite(v))return {};
            rgb[i]=qRound(qBound(0.f,v,1.f)*255);
        }
        return QColor(rgb[0],rgb[1],rgb[2]);
    }
    static void showLightChip(QPushButton *button,QColor color){
        if(!color.isValid())return;
        QString text=color.name().toUpper();
        if(button->text()==text)return;
        button->setText(text);button->setIconSize(QSize(36,14));
        button->setIcon(ElementColors::sample(color));
    }
    struct LightChip {QStringList ids;QPointer<QPushButton> button;};
    QMap<QString,LightChip> lightChips;
    void editLightColor(QString owner){
        pause();
        const int mode=timeline->mode,frame=s.frame,shot=s.shotId;
        const auto ids=lightChannels(owner);
        auto old=lightSample(ids);
        if(!mode || !old.isValid())return;
        auto color=ElementColors::choose(old,this,tr("Light Color"),false);
        if(!color.isValid() || mode!=timeline->mode || frame!=s.frame || shot!=s.shotId ||
           ids!=lightChannels(owner) || old!=lightSample(ids))return;
        FacePose pose;pose.name=tr("Light Color");
        if(old.red()!=color.red())pose.targets[ids[0]]=color.red()/255.f;
        if(old.green()!=color.green())pose.targets[ids[1]]=color.green()/255.f;
        if(old.blue()!=color.blue())pose.targets[ids[2]]=color.blue()/255.f;
        if(pose.targets.isEmpty())return;
        FaceBlend change;change.begin(pose,10,timeline);
        if(change.targets.size()!=pose.targets.size()){
            statusBar()->showMessage(tr("Could not edit all selected light channels."),5000);return;
        }
        change.title=tr("Set Light Color");change.update(history,1);
        selectControl();timeline->update();
    }
    void addLightChip(const Curve &c,QVBoxLayout *stack){
        auto owner=c.lightOwner;
        if(owner.isEmpty() || lightChips.contains(owner) ||
           (c.attribute!="red" && c.attribute!="green" && c.attribute!="blue"))return;
        auto ids=lightChannels(owner);if(ids.isEmpty())return;
        auto button=new QPushButton;
        button->setAccessibleName(tr("Light Color"));
        stack->addWidget(button);
        lightChips[owner]={ids,button};
        connect(button,&QPushButton::clicked,this,[this,owner]{editLightColor(owner);});
    }
    void refreshLightChips(int mode){
        for(const auto &chip:std::as_const(lightChips))if(auto button=chip.button.data()){
            auto color=lightSample(chip.ids);
            button->setEnabled(mode && color.isValid());
            button->setToolTip(!mode?tr("Switch to Motion Editor or Graph Editor to edit light color."):
                mode==1?tr("Set light color across the time selection."):tr("Key light color at the playhead."));
            showLightChip(button,color);
        }
    }
