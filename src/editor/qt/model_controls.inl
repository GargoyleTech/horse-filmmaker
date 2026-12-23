    QScrollArea *poseBox;
    QAction *transformDetails;
    QWidget *poseDetails;
    QDoubleSpinBox *coords[6];
    QToolButton *axisKeys[6]={};
    static bool axisKeyed(const Motion *m,int axis){
        if(!m || !m->animated)return false;
        int tick=m->tick(),at=m->index(tick);
        return at<m->keys.size() && m->keys.at(at).tick==tick && !graphAxisMask(m->id,axis).contains(tick);
    }
    void updateAxisKeys(){
        if(!axisKeys[0] || currentTransform.isEmpty())return;
        auto t=transforms.constFind(currentTransform);
        if(t==transforms.cend())return;
        QStringList desc;
        bool animated=false,canRemove=false;
        for(int turn=0;turn<2;++turn){
            auto m=t->part(turn);
            const bool available=m && shown==s.frame;
            int selected=0,keys=0;
            for(int axis=0;axis<3;++axis){
                const int i=3*turn+axis;
                auto b=axisKeys[i];
                bool keyed=axisKeyed(m,axis);
                b->setChecked(keyed);
                bool active=available && m->animated && coords[i]->isEnabledTo(poseDetails);
                b->setEnabled(active);
                if(active){++selected;if(keyed)++keys;}
                QString name=coords[i]->prefix().trimmed();
                auto hint=!m || !m->animated?tr("%1 has no active animation channel").arg(name):
                    keyed?tr("Remove %1 key and keep the sampled pose").arg(name):tr("Set %1 key at the playhead").arg(name);
                b->setAccessibleName(hint);b->setToolTip(hint);
            }
            QString label=turn?tr("Rot "):tr("Pos ");
            if(!available)desc<<label+tr("locked");
            else if(!m->animated)desc<<label+tr("static");
            else if(selected){
                animated=true;
                canRemove|=keys>0;
                desc<<label+(!keys?tr("auto-key"):keys==selected?tr("key"):tr("%1/%2 keyed").arg(keys).arg(selected));
            }
        }
        driverInfo->setText(desc.join("   "));
        bool canSet=animated || canAnimateStatic(currentTransform);
        keyPose->setVisible(canSet);keyPose->setEnabled(canSet);
        unkeyPose->setVisible(animated);unkeyPose->setEnabled(canRemove);
    }
    QSpinBox *skin,*part;
    QComboBox *groups;
    QPushButton *removeModel,*resetBone;
    QString currentModel,pickModel;
    int currentBone=-1;
    bool settingPose=false;

    void initModelControls(QVBoxLayout *ins){
        poseBox=new QScrollArea;poseBox->setWidgetResizable(true);poseBox->hide();
        ins->addWidget(poseBox,1);auto w=new QWidget;poseBox->setWidget(w);
        auto body=new QVBoxLayout(w);body->setContentsMargins(1,1,1,1);body->setSpacing(2);
        auto grid=new QGridLayout;grid->setContentsMargins(2,2,2,2);grid->setSpacing(3);
        // Keep all three decimals visible when the inspector is docked narrowly.
        struct PosePanel final : QWidget {
            QBoxLayout *parts=new QBoxLayout(QBoxLayout::TopToBottom);
            void resizeEvent(QResizeEvent *event)override{
                QWidget::resizeEvent(event);
                int fieldWidth=fontMetrics().horizontalAdvance("Pitch  -1000000.000")+48;
                parts->setDirection(width()>=2*fieldWidth+7?QBoxLayout::LeftToRight:QBoxLayout::TopToBottom);
            }
        };
        auto panel=new PosePanel;
        panel->parts->setSpacing(3);
        grid->addLayout(panel->parts,0,0,1,2);
        QVBoxLayout *columns[]={new QVBoxLayout,new QVBoxLayout};
        for(auto column:columns){column->setSpacing(3);panel->parts->addLayout(column,1);}
        const char *labels[]={"X","Y","Z","Pitch","Yaw","Roll"};
        for(int i=0;i<6;++i){
            auto box=coords[i]=new QDoubleSpinBox;
            box->setDecimals(3);box->setRange(-1000000,1000000);box->setKeyboardTracking(false);
            box->setMinimumWidth(58);box->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
            box->setPrefix(QString(labels[i])+"  ");
            auto line=new QHBoxLayout;line->setContentsMargins(0,0,0,0);line->setSpacing(1);
            columns[i/3]->addLayout(line);line->addWidget(box,1);
            auto button=axisKeys[i]=new QToolButton;
            button->setFixedSize(17,18);button->setAutoRaise(true);button->setCheckable(true);
            QIcon diamond;
            for(bool filled:{false,true}){
                QPixmap pm(24,24);pm.fill(Qt::transparent);
                QPainter painter(&pm);painter.setRenderHint(QPainter::Antialiasing);
                QColor tint=filled?QColor(255,194,76):QColor(167,167,167);
                painter.setPen(QPen(tint,2));if(filled)painter.setBrush(tint);
                painter.drawPolygon(QPolygonF{QPointF(12,2),QPointF(22,12),QPointF(12,22),QPointF(2,12)});
                painter.end();diamond.addPixmap(pm,QIcon::Normal,filled?QIcon::On:QIcon::Off);
            }
            button->setIcon(diamond);button->setIconSize(QSize(12,12));line->addWidget(button);
            connect(button,&QToolButton::clicked,this,[this,i]{
                pause();
                auto t=transforms.constFind(currentTransform);
                if(t!=transforms.cend() && shown==s.frame && coords[i]->isEnabled()){
                    bool remove=axisKeyed(t->part(i/3),i%3);
                    if(!timeline->poseBookmarks(*t,2<<i,remove))
                        statusBar()->showMessage(tr("Could not edit this component key."),5000);
                }
                updateAxisKeys();
            });
            connect(box,SIGNAL(valueChanged(double)),this,SLOT(applyPose()));
        }
        skin=new QSpinBox;skin->setPrefix(tr("Skin  "));grid->addWidget(skin,3,0);
        removeModel=new QPushButton(tr("Delete model"));grid->addWidget(removeModel,3,1);
        groups=new QComboBox;groups->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);grid->addWidget(groups,4,0);
        part=new QSpinBox;part->setPrefix(tr("Body  "));grid->addWidget(part,4,1);
        resetBone=new QPushButton(tr("Reset bone to reference pose"));grid->addWidget(resetBone,5,0,1,2);
        initTransformControls(grid);
        poseDetails=panel;poseDetails->setLayout(grid);
        poseDetails->setVisible(transformDetails->isChecked());
        body->addWidget(poseDetails);body->addStretch();
        auto colors=w->palette();colors.setColor(QPalette::Window,QColor(38,38,39));w->setPalette(colors);
        connect(skin,SIGNAL(valueChanged(int)),this,SLOT(applyPose()));
        connect(part,SIGNAL(valueChanged(int)),this,SLOT(applyPose()));
        connect(groups,SIGNAL(currentIndexChanged(int)),this,SLOT(refreshBody()));
        connect(removeModel,SIGNAL(clicked()),this,SLOT(deleteAdded()));
        connect(resetBone,SIGNAL(clicked()),this,SLOT(clearBone()));
    }
#include "model_appearance.inl"
#include "ase_explorer.inl"
    void insertModel(QString path){
        pause();
        if(!modelHosts.contains(s.uid(s.shotId)) || !viewport->available() || shown!=s.frame){
            statusBar()->showMessage(tr("Move to a shot with a scene and camera before adding a model."),7000);return;
        }
        ModelPose choices={};
        if(path.isEmpty()){
            ModelBrowser picker(this,settings);if(picker.exec()!=QDialog::Accepted)return;
            path=picker.path();picker.applyAppearance(choices);
        }else{
            int pos=path.lastIndexOf("/models/",-1,Qt::CaseInsensitive);
            if(pos>=0)path=path.mid(pos+1);
        }
        AddedModel m;m.pose=choices;m.path=path;m.shot=s.uid(s.shotId);m.id=QUuid::createUuid().toRfc4122().toHex();
        // CreateAnimationSetAndModel (0x223950) uses GenerateUniqueNameIndex
        // from 1: the base name counts as 1, "baseN" as N, and the next
        // index follows the highest one. Global names still must not clash.
        const QString base=QFileInfo(path).completeBaseName();
        QSet<QString> names;int index=1;
        for(const auto &item:s.items){
            names.insert(item.name.toLower());
            if(!item.name.startsWith(base,Qt::CaseInsensitive))continue;
            const QByteArray rest=item.name.mid(base.size()).toLocal8Bit();
            const long found=rest.isEmpty()?1:std::strtol(rest.constData(),nullptr,10);
            if(found>=index && found<100000000)index=int(found)+1;
        }
        --index;
        do{m.name=base+QString::number(++index);}while(names.contains(m.name.toLower()));
        QString problem;
        if(!validModel(m,false,&problem)){
            QMessageBox::warning(this,tr("New Model"),problem);return;
        }
        m.eyes=m.hasEyeFlex();
        auto cam=viewport->currentPose();
        double y=cam.yaw*.01745329252,p=cam.pitch*.01745329252;
        float mins[3],maxs[3];
        if(QtModelHull(path.toUtf8().constData(),mins,maxs)){
            // CMovieDoc::CreateEditorGameModel (0x292800): step along the level
            // view direction by the hull's horizontal reach plus 20 units and
            // centre the hull on the eye. Retail reads hull_min for both axes.
            double dist=std::sqrt(double(mins[0])*mins[0]+double(mins[1])*mins[1])+20;
            m.pose.x=cam.x+dist*cos(y);m.pose.y=cam.y+dist*sin(y);
            m.pose.z=cam.z-.5f*(mins[2]+maxs[2]);
        }else{
            float dist=cam.focus>=60 && cam.focus<600?cam.focus:140;
            m.pose.x=cam.x+dist*cos(p)*cos(y);m.pose.y=cam.y+dist*cos(p)*sin(y);
            m.pose.z=cam.z-dist*sin(p)-38;
        }
        m.pose.yaw=cam.yaw+180;
        filter->clear();showSets();pickModel=m.id;
        history.push(new ModelChange(m));
        if(!addedModels.contains(m.id))QMessageBox::warning(this,tr("New Model"),tr("Could not create this model in the current shot."));
    }
    void populateBones(){
        for(const auto &m:addedModels){
            auto parent=models.value(m.handle);if(!parent || m.shot!=s.uid(s.shotId))continue;
            parent->setData(0,Qt::UserRole+6,m.id);parent->setData(0,Qt::UserRole+8,m.live.poses.first());
            auto root=new QTreeWidgetItem(QStringList()<<tr("Root transform"));
            root->setData(0,Qt::UserRole+8,m.live.poses.first());parent->insertChild(0,root);
            if(pickModel==m.id){restoreSelection=parent;pickModel.clear();}
            for(int i=0;i<m.bones.size();++i){
                auto &b=m.bones[i];
                auto item=new QTreeWidgetItem(controlGroup(parent,resolveFolder(utf(b.name),true)),QStringList()<<utf(b.name));
                item->setData(0,Qt::UserRole+6,m.id);item->setData(0,Qt::UserRole+7,i);
                item->setData(0,Qt::UserRole+8,m.live.poses[i+1]);
            }
        }
    }
    void updatePart(){
        int i=groups->currentIndex();auto m=addedModels.value(currentModel);
        if(i<0 || i>=m.counts.size())return;
        part->setRange(0,m.counts[i]-1);part->setValue((m.pose.body/m.bases[i])%m.counts[i]);
    }
    void showPose(QTreeWidgetItem *it){
        bool visible=showTransform(it);
        QString id=it?it->data(0,Qt::UserRole+6).toString():QString();
        int bone=it && it->data(0,Qt::UserRole+7).isValid()?it->data(0,Qt::UserRole+7).toInt():-1;
        if(!visible){poseBox->hide();reset->show();}
        if(!visible || !addedModels.contains(id)){currentModel.clear();currentBone=-1;return;}
        settingPose=true;
        auto &m=addedModels[id];
        if(id!=currentModel){groups->clear();groups->addItems(m.bodyNames);}
        currentBone=bone;currentModel=id;
        skin->setRange(0,m.skins-1);skin->setValue(m.pose.skin);
        skin->setVisible(bone<0);removeModel->setVisible(bone<0);resetBone->setVisible(bone>=0);
        bool body=bone<0 && !m.bodyNames.isEmpty();
        groups->setVisible(body);part->setVisible(body);
        if(body)updatePart();
        settingPose=false;
    }
    void changeAppearance(){
        if(syncing || settingPose || !addedModels.contains(currentModel))return;
        auto m=addedModels.value(currentModel);if(m.shot!=s.uid(s.shotId))return;
        pause();
        m.pose.skin=skin->value();
        int i=groups->currentIndex();
        if(i>=0 && i<m.bases.size())m.pose.body+=(part->value()-(m.pose.body/m.bases[i])%m.counts[i])*m.bases[i];
        history.push(new ModelChange(m));
    }
    void referencePose(){
        if(currentBone<0 || !addedModels.contains(currentModel) || !transforms.contains(currentTransform) || shown!=s.frame)return;
        auto &t=transforms[currentTransform];
        auto &b=addedModels[currentModel].base[currentBone];
        if(!t.part(0) || !t.part(1))return;
        pause();history.beginMacro(tr("Reset bone to reference pose"));
        for(int i=0;i<2;++i){
            auto m=t.part(i);
            PoseKey k={m->tick(),{b.x,b.y,b.z,0}};
            if(i)k={m->tick(),{b.qx,b.qy,b.qz,b.qw}};
            int j=m->index(k.tick);
            auto next=m->keys;
            if(j<next.size() && next[j].tick==k.tick)next[j]=k;else next.insert(j,k);
            if(!(next==m->keys))history.push(new TransformCommand(m,next));
        }
        history.endMacro();
    }
