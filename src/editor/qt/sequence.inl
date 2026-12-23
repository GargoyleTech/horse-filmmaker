// Sequence names and pose ranges come from the engine's virtual model.
// Keep edits local to this dialog until every requested frame has decoded.
#include "sequence_path_view.inl"
class SequencePicker:public QDialog {
    Q_OBJECT
    struct Param {QString name;float low,high,neutral;QDoubleSpinBox *value;QSlider *slider;QLabel *label=nullptr;};
    struct SequenceChoice {QString name;int index;bool hidden;};
    QVector<Param> params;
    QVector<SequenceChoice> choices;
    QListWidget names;
    QLineEdit search;
    QCheckBox hidden,play,previewImport;
    struct InputBinding {int bone,axis;Motion *motion;PoseKey fallback;};
    QVector<InputBinding> inputs;
    QVector<SequenceInput> pose;
    QVector<int> selection;
    ModelImage picture;
    QSlider scrub;
    QComboBox layers[3],range;
    PropertyNumbers::Decimal weights[3];
    QSlider layerWeight[3];
    QCheckBox allParams;
    QLabel noParams,previewTime;
    QComboBox speed;
    PropertyNumbers::Decimal stride;
    QLabel driveInfo;
    int movement[2]={-1,-1};
    bool useStride=false;
    double phase=0;
    Motion *path[2]={};
    QMap<int,unsigned> poseMasks;
    QDialogButtonBox buttons;
    QLabel status;
    QElapsedTimer timer;
    int edge[4]={};
    bool ready=false,dirty=true;
    AddedModel actor;
    float duration=0;
    int frames=0;
    static void addSequence(void *p,const char *name,int index,bool isHidden){
        auto &dlg=*static_cast<SequencePicker*>(p);
        dlg.choices.append(SequenceChoice{utf(name),index,isHidden});
    }
    static void addPose(void *p,const char *name,int index,float a,float b,float neutral){
        auto &dlg=*static_cast<SequencePicker*>(p);
        dlg.params.append(Param{utf(name),qMin(a,b),qMax(a,b),neutral,nullptr,nullptr});
    }
    void timerEvent(QTimerEvent *event)override{
        if(!isVisible() || !ready || mix.index[0]<0)return;
        double seconds=timer.restart()*.001;
        bool shotPreview=previewImport.isChecked();
        double length=shotPreview?(last-first)/s.fps:duration;
        if(play.isChecked() && length>0){
            phase+=seconds*speed.currentData().toDouble()/length;
            phase-=std::floor(phase);
            QSignalBlocker guard(scrub);
            scrub.setValue(qRound(phase*10000.));
            dirty=true;
        }
        if(!dirty && !picture.dirty)return;
        dirty=picture.dirty=false;
        int frame=qMin(last,first+qRound(phase*(shotPreview || fit()?last-first:frames)));
        if(trace.isVisible())trace.setFrame(frame-first);
        float at=shotPreview?cycle(frame):float(phase);
        float elapsed=shotPreview?float((frame-first)/s.fps):float(duration*phase);
        previewTime.setText(shotPreview?tr("Frame %1").arg(frame):tr("%1 / %2 s").arg(elapsed,0,'f',2).arg(duration,0,'f',2));
        SequenceMix preview=mix;
        if(!drive(preview,frame)){
            picture.message(tr("Root motion or movement parameters unavailable."));return;
        }
        auto source=shotPreview?sourcePose(frame):nullptr;
        if(QtSequenceSample(model,preview,at,elapsed,actor.bones.data(),actor.bones.size(),nullptr,nullptr,source)){
            if(source)for(int i=0;i<actor.bones.size();++i){
                auto &b=actor.bones[i];const auto &a=source[i];
                float w=strength(frame);
                if(a.mask&1){
                    float t=(selection[i]&0x0e)?w:0;
                    b.x=a.pos[0]+t*(b.x-a.pos[0]);b.y=a.pos[1]+t*(b.y-a.pos[1]);b.z=a.pos[2]+t*(b.z-a.pos[2]);
                }
                if(a.mask&2)setBoneRotation(b,QQuaternion::slerp(QQuaternion(a.rot[3],a.rot[0],a.rot[1],a.rot[2]),
                    boneRotation(b),(selection[i]&0x70)?w:0));
            }
            picture.render(actor,actor.pose.skin,actor.pose.body);
        }
        else picture.message(tr("Unable to sample this sequence."));
    }
private slots:
    void filter(){
        auto text=search.text().trimmed();
        int first=-1,exact=-1;
        for(int i=0;i<names.count();++i){
            auto item=names.item(i);
            bool show=(hidden.isChecked() || !item->data(Qt::UserRole+1).toBool()) && item->text().contains(text,Qt::CaseInsensitive);
            item->setHidden(!show);
            if(show && first<0)first=i;
            if(show && !item->text().compare(text,Qt::CaseInsensitive))exact=i;
        }
        if(exact>=0)names.setCurrentRow(exact);
        else if(!names.currentItem() || names.currentItem()->isHidden())names.setCurrentRow(first);
        refresh();
    }
    void poseInput(){
        for(auto &p:params){
            if(sender()==p.slider){
                p.value->blockSignals(true);p.value->setValue(p.low+(p.high-p.low)*p.slider->value()/1000.);p.value->blockSignals(false);
            }else if(sender()==p.value && p.high>p.low){
                p.slider->blockSignals(true);p.slider->setValue(qRound(1000*(p.value->value()-p.low)/(p.high-p.low)));p.slider->blockSignals(false);
            }
        }
        refresh();
    }
    void resetPose(){for(auto &p:params)p.value->setValue(p.neutral);}
    void refresh(){
        if(!ready)return;
        dirty=true;
        auto row=names.currentItem();
        bool valid=row && !row->isHidden();
        int id=valid?row->data(Qt::UserRole).toInt():-1;
        if(id!=mix.index[0]){phase=0;scrub.setValue(0);timer.start();}
        mix.index[0]=id;
        buttons.button(QDialogButtonBox::Ok)->setEnabled(valid);
        if(!valid){traceTimer.stop();trace.setPaths({},{},0);joinInfo.clear();status.setText(tr("No matching sequences"));picture.message(QString());return;}
        for(int i=0;i<3;++i){
            mix.index[i+1]=layers[i].itemData(layers[i].currentIndex()).toInt();
            mix.weight[i+1]=float(weights[i].value()/100.);
            weights[i].setEnabled(mix.index[i+1]>=0);
            layerWeight[i].setEnabled(mix.index[i+1]>=0);
        }
        unsigned active=0;
        for(int seq:mix.index)if(seq>=0){
            if(!poseMasks.contains(seq))poseMasks[seq]=QtSequencePoseMask(model,seq);
            active|=poseMasks.value(seq);
        }
        int visible=0;
        for(int i=0;i<params.size();++i){
            auto &p=params[i];
            bool show=allParams.isChecked() || (active&(1u<<i));
            if(show)++visible;
            p.label->setVisible(show);p.slider->setVisible(show);p.value->setVisible(show);
            bool driven=root.currentData().toInt()==2 && (p.name.toLower()=="move_x" || p.name.toLower()=="move_y");
            p.slider->setEnabled(!driven);p.value->setEnabled(!driven);
            mix.pose[i]=float(p.value->value());
        }
        noParams.setVisible(!visible);
        bool driven=root.currentData().toInt()==2;
        movement[0]=movement[1]=-1;
        for(int i=0;i<params.size();++i)if(active&(1u<<i)){
            if(params[i].name.toLower()=="move_x")movement[0]=i;
            if(params[i].name.toLower()=="move_y")movement[1]=i;
        }
        SequenceMix probe=mix;
        useStride=driven && !QtSequenceDrivePose(model,probe,0,0);
        QString issue;
        if(driven && (!path[0] || !path[0]->animated || !path[1]))issue=tr("Select a model with an unlocked animated root path.");
        else if(driven && movement[0]<0 && movement[1]<0)issue=tr("This sequence has no active move_x or move_y.");
        if(!issue.isEmpty())buttons.button(QDialogButtonBox::Ok)->setEnabled(false);
        stride.setVisible(useStride && issue.isEmpty());
        driveInfo.setVisible(driven);
        driveInfo.setText(!issue.isEmpty()?issue:useStride?tr("In-place blend. Set speed for full stride."):tr("Stride speed from sequence movement."));
        duration=qBound(0.f,QtSequenceDuration(model,mix),3600.f);
        frames=duration>0?qMax(1,qRound(duration*s.fps)):0;
        auto shot=speechShot();
        first=fit()?edge[0]:s.frame;
        last=fit()?edge[3]:qMin(shot->end-1,first+frames);
        bool generate=root.currentData().toInt()==1;
        trace.setVisible(generate);join.setVisible(generate);joinInfo.setVisible(generate);
        blendFrames.setVisible(generate && join.currentIndex()==Blend);
        if(generate)traceTimer.start();else traceTimer.stop();
        status.setText(tr("%1 s    /    %2 fps    /    Frames %3 to %4%5").arg(duration,0,'f',2).arg(s.fps,0,'g',5)
            .arg(first).arg(last).arg(!fit() && last-first<frames?tr("  (trimmed at shot end)"):QString()));
    }
    void stopPreview(){play.setChecked(false);}
    void redraw(){phase=scrub.value()/10000.;dirty=true;}
public:
    void done(int result)override{
        QSettings(HdrExport::settingsPath(),QSettings::IniFormat).setValue("SequencePickerDialog/geometry",saveGeometry());
        QDialog::done(result);
    }
    const SequenceInput *sourcePose(int frame){
        for(const auto &entry:inputs){
            PoseKey k=entry.fallback;
            auto m=entry.motion;
            if(m && !m->animated)k=m->keys.first();
            else if(m && m->active(m->log,frame)){
                int tick=m->log.tick(m->log,frame);
                if(!m->evaluate(tick,k)){
                    TransformGraph graph;graph.motion=m;graph.fallback=entry.fallback;
                    k=graph.sample(m->keys,tick);
                }
            }
            auto &out=pose[entry.bone];
            memcpy(entry.axis?out.rot:out.pos,k.v,entry.axis?16:12);
            out.mask|=1u<<entry.axis;
        }
        return pose.constData();
    }
    SequenceModel *model=nullptr;
    SequenceMix mix;
    QComboBox root;
    // The retail sampler rotates velocity by the previous root orientation.
    // This mode only reads the path. It never records over the root channels.
    bool drive(SequenceMix &sample,int f)const{
        if(root.currentData().toInt()!=2)return true;
        if(!path[0] || !path[1])return false;
        auto read=[](Motion *m,int frame,PoseKey &key){
            if(!m->animated){key=m->keys.first();return true;}
            if(!m->active(m->log,frame))return false;
            int tick=m->log.tick(m->log,frame);
            if(m->evaluate(tick,key))return true;
            if(m->keys.isEmpty())return false;
            TransformGraph graph;graph.motion=m;key=graph.sample(m->keys,tick);return true;
        };
        QVector3D velocity;
        if(f>first){
            PoseKey a={},b={},q={};
            if(!read(path[0],f-1,a) || !read(path[0],f,b) || !read(path[1],f-1,q))return false;
            velocity=QVector3D(b.v[0]-a.v[0],b.v[1]-a.v[1],b.v[2]-a.v[2])*float(s.fps);
            velocity=TransformGraph::rotation(q).normalized().conjugated().rotatedVector(velocity);
        }
        if(movement[0]<0 && movement[1]<0)return false;
        if(!useStride)return QtSequenceDrivePose(model,sample,velocity.x(),velocity.y());
        // In-place blends lack a native displacement vector. Map local
        // forward and left to the two pose ranges at the displayed speed.
        for(int axis=0;axis<2;++axis){
            int i=movement[axis];if(i<0)continue;
            auto &p=params[i];
            double fraction=qBound(-1.,velocity[axis]/stride.value(),1.);
            sample.pose[i]=float(p.low+(p.high-p.low)*(.5+.5*fraction));
        }
        return true;
    }
    int first=0,last=0;
    QString label()const{return names.currentItem()?names.currentItem()->text():QString();}
    bool fit()const{return range.currentIndex()>0;}
    float cycle(int frame)const{
        if(range.currentIndex()==2 && duration*s.fps>=1)
            return float((frame-first)/s.fps/duration);
        int length=fit()?last-first:frames;
        return length>0?float(frame-first)/length:0;
    }
    float strength(int f)const{
        if(fit() && f<edge[1])return float(f-edge[0])/(edge[1]-edge[0]);
        if(fit() && f>edge[2])return float(edge[3]-f)/(edge[3]-edge[2]);
        return 1;
    }
#include "sequence_join.inl"
    SequencePicker(QWidget *parent,const AddedModel &m,Timestrip *timeline,int handle,const QMap<QString,int> *parts):QDialog(parent),actor(m){
        pose.fill(SequenceInput{},m.bones.size());selection.fill(0,m.bones.size());
        for(const auto &t:transforms)if(t.model==handle && t.shot==s.shotId && t.bone>=0 && t.bone<m.bones.size()){
            selection[t.bone]=currentLink(t.id).flags?0:parts?parts->value(t.id):0x7e;
            for(int axis=0;axis<2;++axis){
                auto fallback=motions.constFind(staticId(t.id,axis));
                if(fallback==motions.constEnd() || fallback->keys.isEmpty())continue;
                auto original=fallback->keys.first();
                Motion *motion=t.part(axis);
                if(t.blocked[axis] || t.drivers[axis].size()>1 || !motion)
                    selection[t.bone]&=~(axis?0x70:0x0e);
                inputs.append(InputBinding{t.bone,axis,motion,original});
            }
        }
        for(const auto &t:transforms)if(t.model==handle && t.shot==s.shotId && t.bone==-1 &&
            !currentLink(t.id).flags && t.drivers[0].size()<=1 && t.drivers[1].size()<=1){
            path[0]=t.part(0);path[1]=t.part(1);break;
        }
        // Retail CQSequencePickerDialog (dialogs_qt/sequencepicker.cpp:9).
        setWindowTitle(tr("Select Sequence/Activity"));setAccessibleDescription(m.name);resize(1010,655);
        // CQVGUIWrapperDialog persists "SequencePickerDialog/geometry".
        setObjectName("SequencePickerDialog");
        restoreGeometry(QSettings(HdrExport::settingsPath(),QSettings::IniFormat).value("SequencePickerDialog/geometry").toByteArray());
        for(auto &box:layers){box.addItem(tr("None"),-1);box.setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);box.setMaxVisibleItems(16);}
        model=QtOpenSequences(m.path.toUtf8(),m.bones.size(),this,addSequence,addPose);
        if(!model)return;
        // Retail sorts sequence selectors by name, independently of model order.
        std::sort(choices.begin(),choices.end(),[](const SequenceChoice &a,const SequenceChoice &b){
            int order=a.name.compare(b.name,Qt::CaseInsensitive);
            return order?order<0:a.index<b.index;
        });
        for(const auto &choice:choices){
            auto row=new QListWidgetItem(choice.name,&names);
            row->setData(Qt::UserRole,choice.index);row->setData(Qt::UserRole+1,choice.hidden);
            for(auto &box:layers)box.addItem(choice.name,choice.index);
        }
        auto outer=new QVBoxLayout(this);auto layout=new QHBoxLayout;outer->addLayout(layout,1);
        auto left=new QVBoxLayout;layout->addLayout(left,3);
        search.setPlaceholderText(tr("Filter sequences"));left->addWidget(&search);
        search.setToolTip(tr("For movement blends such as run_PRIMARY, set move_x or move_y to preview a direction."));
        names.setAlternatingRowColors(true);left->addWidget(&names,1);
        hidden.setText(tr("Show hidden sequences"));left->addWidget(&hidden);
        auto middle=new QVBoxLayout;layout->addLayout(middle,5);
        middle->addWidget(&picture,1);
        previewImport.setText(tr("Preview import on shot pose"));
        previewImport.setChecked(true);
        previewImport.setToolTip(tr("Preview the selected components and falloff at shot frames. Turn off to view the sequence in isolation."));
        middle->addWidget(&previewImport);
        connect(&previewImport,&QCheckBox::toggled,this,[this]{dirty=true;timer.start();});
        auto transport=new QHBoxLayout;middle->addLayout(transport);
        play.setText(tr("Play"));play.setChecked(true);transport->addWidget(&play);
        scrub.setOrientation(Qt::Horizontal);scrub.setRange(0,10000);transport->addWidget(&scrub);
        scrub.setAccessibleName(tr("Sequence preview position"));
        speed.setAccessibleName(tr("Preview speed"));
        for(double rate:{.25,.5,1.,2.})speed.addItem(QString::number(rate)+"x",rate);
        speed.setCurrentIndex(2);transport->addWidget(&speed);
        transport->addWidget(&previewTime);
        connect(&play,&QCheckBox::toggled,this,[this]{timer.start();});
        connect(&scrub,&QSlider::actionTriggered,this,[this]{stopPreview();});
        connect(&scrub,SIGNAL(sliderPressed()),this,SLOT(stopPreview())); // pause when scrubbing
        connect(&scrub,SIGNAL(valueChanged(int)),this,SLOT(redraw()));
        auto right=new QVBoxLayout;layout->addLayout(right,4);
        auto header=new QHBoxLayout;right->addLayout(header);
        header->addWidget(new QLabel(tr("Pose Parameters")),1);
        auto reset=new QPushButton(tr("Reset"));reset->setAutoDefault(false);header->addWidget(reset);
        allParams.setText(tr("Show all"));header->addWidget(&allParams);
        connect(&allParams,&QCheckBox::toggled,this,&SequencePicker::refresh);
        auto scroll=new QScrollArea;scroll->setWidgetResizable(true);right->addWidget(scroll,1);
        auto content=new QWidget;scroll->setWidget(content);auto grid=new QVBoxLayout(content);
        for(auto &p:params){
            p.label=new QLabel(p.name);grid->addWidget(p.label);
            if(p.name=="move_x" || p.name=="move_y")
                grid->itemAt(grid->count()-1)->widget()->setToolTip(tr("Choose a direction to animate locomotion sequences."));
            auto line=new QHBoxLayout;grid->addLayout(line);
            auto v=p.value=new PropertyNumbers::Decimal;v->setDecimals(3);v->setRange(p.low,p.high);v->setSingleStep((p.high-p.low)/100.);v->setValue(p.neutral);
            auto slider=p.slider=new QSlider(Qt::Horizontal);slider->setRange(0,1000);
            if(p.high>p.low)slider->setValue(qRound(1000*(p.neutral-p.low)/(p.high-p.low)));
            slider->setAccessibleName(p.name);v->setAccessibleName(p.name);
            line->addWidget(slider,1);line->addWidget(v);
            connect(v,SIGNAL(valueChanged(double)),this,SLOT(poseInput()));
            connect(slider,SIGNAL(valueChanged(int)),this,SLOT(poseInput()));
        }
        noParams.setText(tr("No active pose parameters"));grid->addWidget(&noParams);
        grid->addStretch();connect(reset,SIGNAL(clicked()),this,SLOT(resetPose()));
        right->addWidget(new QLabel(tr("Sequence Layers")));
        for(int i=0;i<3;++i){
            auto line=new QHBoxLayout;right->addLayout(line);line->addWidget(&layers[i],1);
            auto &slider=layerWeight[i];slider.setOrientation(Qt::Horizontal);slider.setRange(0,1000);
            slider.setMinimumWidth(45);line->addWidget(&slider,1);line->setStretch(0,2);
            auto &w=weights[i];w.setRange(0,100);w.setValue(0);w.setDecimals(1);w.setSuffix(" %");line->addWidget(&w);
            layers[i].setAccessibleName(tr("Sequence layer %1").arg(i+1));
            slider.setAccessibleName(tr("Layer %1 weight").arg(i+1));w.setAccessibleName(slider.accessibleName());
            connect(&slider,&QSlider::valueChanged,this,[this,i](int v){weights[i].setValue(v/10.);});
            connect(&w,&QDoubleSpinBox::valueChanged,this,[this,i](double v){
                QSignalBlocker guard(layerWeight[i]);layerWeight[i].setValue(qRound(v*10));
            });
            connect(&layers[i],SIGNAL(currentIndexChanged(int)),this,SLOT(refresh()));
            connect(&w,SIGNAL(valueChanged(double)),this,SLOT(refresh()));
        }
        range.addItem(tr("Start at playhead"));
        int bounds[6];
        if(timeline->motionSelection(bounds) && bounds[0]>=speechShot()->begin && bounds[3]<speechShot()->end && bounds[3]>bounds[0]){
            for(int i=0;i<4;++i)edge[i]=bounds[i];
            range.addItem(tr("Fit to time selection with falloff"));
            range.addItem(tr("Loop over time selection"));
        }
        right->addWidget(&range);
        root.addItem(tr("Don't Generate Root Motion"),0);
        root.addItem(tr("Pose Params Drive Root"),1);
        root.addItem(tr("Root Drives Pose Params"),2);
        root.setAccessibleName(tr("Root motion"));
        root.setToolTip(tr("Root Drives Pose Params uses the existing unlocked root path to set move_x and move_y."));
        right->addWidget(&root);
        join.setAccessibleName(tr("Root path transition"));
        join.addItems({tr("Auto — reconnect or hold"),tr("Match original endpoints"),
                       tr("Blend into original path"),tr("Hard cut")});
        join.setToolTip(tr("Auto matches the original path when later keys exist. Otherwise it holds the final pose. Hard cut restores the original path one tick after the range."));
        blendFrames.setAccessibleName(tr("Root blend length"));blendFrames.setRange(1,10000);
        blendFrames.setValue(qMax(1,qRound(s.fps*.5)));blendFrames.setSuffix(tr(" frames"));
        auto transition=new QHBoxLayout;right->addLayout(transition);
        transition->addWidget(&join,1);transition->addWidget(&blendFrames);
        joinInfo.setWordWrap(true);right->addWidget(&joinInfo);
        left->addWidget(&trace);
        traceTimer.setInterval(85);traceTimer.setSingleShot(true);
        connect(&traceTimer,&QTimer::timeout,this,&SequencePicker::previewTravel);
        connect(&join,&QComboBox::currentIndexChanged,this,&SequencePicker::refresh);
        connect(&blendFrames,&QSpinBox::valueChanged,this,&SequencePicker::refresh);
        driveInfo.setWordWrap(true);right->addWidget(&driveInfo);
        stride.setRange(1,100000);stride.setDecimals(1);stride.setValue(300);
        stride.setAccessibleName(tr("Full stride speed"));stride.setSuffix(tr(" units/s"));
        right->addWidget(&stride);
        connect(&stride,&QDoubleSpinBox::valueChanged,this,[this]{dirty=true;});
        connect(&root,&QComboBox::currentIndexChanged,this,&SequencePicker::refresh);
        auto footer=new QHBoxLayout;outer->addLayout(footer);footer->addWidget(&status,1);
        buttons.setStandardButtons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        buttons.button(QDialogButtonBox::Ok)->setText(tr("Import"));footer->addWidget(&buttons);
        connect(&buttons,SIGNAL(accepted()),this,SLOT(accept()));connect(&buttons,SIGNAL(rejected()),this,SLOT(reject()));
        connect(&range,SIGNAL(currentIndexChanged(int)),this,SLOT(refresh()));
        connect(&hidden,SIGNAL(toggled(bool)),this,SLOT(filter()));
        connect(&search,SIGNAL(textChanged(QString)),this,SLOT(filter()));
        connect(&names,SIGNAL(currentRowChanged(int)),this,SLOT(refresh()));
        ready=true;filter();search.setFocus();timer.start();startTimer(33);
    }
    ~SequencePicker(){QtCloseSequences(model);}
};
#include "sequence.moc"

struct SequenceTrack {
    int bone=0;
    Motion *motion=nullptr;
    int lo=0,hi=0;
    bool hold=false;
    Samples data;
    SampleMask mask;
    TransformGraph graph;
    const QVector<int> *shotTimes=nullptr;
    int firstFrame=0;
    int tick(int f)const{return shotTimes?shotTimes->at(f-firstFrame):motion->log.tick(motion->log,f);}
    PoseKey original(int t)const{
        auto k=shotTimes?motion->keys.first():graph.sample(motion->keys,t);k.tick=t;return k;
    }
    const char *prepare(Motion *m,int index,int first,int last,const QVector<int> *times=nullptr){
        bone=index;motion=m;
        shotTimes=times;firstFrame=first;
        if(!m || (!m->animated && !times))return "static or unavailable channel";
        if(times){
            lo=tick(first);hi=tick(last);
            data.append(original(lo-1));
            return nullptr;
        }
        if(!m->active(m->log,first) || !m->active(m->log,last))return "inactive at a range endpoint";
        lo=tick(first);hi=tick(last);
        if(lo<=INT_MIN+1 || hi>=INT_MAX-1 || hi<lo || (first!=last && lo==hi))return "unrepresentable channel time range";
        graph.motion=m;graph.fallback=motions[staticId(m->target,m->rotation)].base.first();
        mask=generatedTicks.value(m->id);
        for(auto &k:m->keys){
            if(k.tick<lo)data.append(k);
            else if(k.tick<=hi)mask.remove(k.tick);
        }
        if(data.isEmpty() || data.last().tick<lo-1)data.append(original(lo-1));
        return nullptr;
    }
    bool append(int frame,const BonePose &b,float blend){
        int t=tick(frame);
        if(t<=data.last().tick || t>hi)return false;
        PoseKey k={t,{b.x,b.y,b.z,0}};
        if(motion->rotation){
            auto q=boneRotation(b).normalized();
            if(blend<1)q=QQuaternion::slerp(graph.rotation(original(t)),q,blend);
            auto v=data.last().v;
            if(v[0]*q.x()+v[1]*q.y()+v[2]*q.z()+v[3]*q.scalar()<0)q=-q;
            graph.store(k,q);
        }else if(blend<1){
            auto old=original(t);for(int i=0;i<3;++i)k.v[i]=old.v[i]+blend*(k.v[i]-old.v[i]);
        }
        data.append(k);return true;
    }
    void commit(QUndoStack &history){
        int right=motion->index(hi+1);
        if(!hold && (right==motion->keys.size() || motion->keys[right].tick>hi+1))data.append(original(hi+1));
        for(int i=right;i<motion->keys.size();++i)data.append(motion->keys[i]);
        if(data!=motion->keys || mask!=generatedTicks.value(motion->id))history.push(new TransformCommand(motion,data,0,&mask));
    }
};
struct SequenceSkips {
    QMap<QString,int> counts;
    QStringList examples;
    int total=0;
    void add(const char *reason,const QString &bone,const char *component,int n=1){
        total+=n;counts[QString::fromLatin1(reason)]+=n;
        if(examples.size()<6)examples<<QString("%1 %2 (%3)").arg(bone,QString::fromLatin1(component),QString::fromLatin1(reason));
    }
    QString summary()const{
        QStringList grouped;
        for(auto it=counts.cbegin();it!=counts.cend();++it)grouped<<QString("%1=%2").arg(it.key()).arg(it.value());
        return grouped.isEmpty()?QString():QString("Skipped %1. %2. Examples: %3")
            .arg(total).arg(grouped.join(", "),examples.join(", "));
    }
};
static QString bakeSequence(SequencePicker &dlg,int handle,AddedModel &m,SequenceSkips &skipped,
                            const QSet<QString> &eligible,QVector<SequenceTrack> &animated,
                            QMap<QString,Samples> &created,const QMap<QString,int> *parts=nullptr){
    if(dlg.mix.index[0]<0 || dlg.last<dlg.first)return QObject::tr("Choose a sequence and a valid frame range.");
    if(qint64(dlg.last-dlg.first+1)*(m.bones.size()+1)>3000000)
        return QObject::tr("The selection is too long to sample in one pass. Choose a shorter range.");
    QVector<SequenceTrack> tracks;
    QVector<int> shotTimes;
    int roots=0;
    bool root=dlg.root.currentData().toInt()==1;
    for(const auto &t:transforms){
        if(t.shot!=s.shotId || t.model!=handle || t.bone< (root?-1:0) || t.bone>=m.bones.size())continue;
        const int mask=parts?parts->value(t.id):0x7e;
        if(!mask)continue;
        const auto bone=t.bone<0?QObject::tr("root transform"):utf(m.bones.at(t.bone).name);
        if(currentLink(t.id).flags){skipped.add("locked or constrained",bone,"transform",2);continue;}
        for(int i=0;i<2;++i){
            if(!(mask&(i?0x70:0x0e)))continue;
            SequenceTrack track;
            const auto drivers=t.drivers[i].size();
            bool seed=drivers==0 && eligible.contains(t.id);
            if(seed && shotTimes.isEmpty()){
                auto shot=speechShot();
                for(int f=dlg.first;f<=dlg.last;++f){
                    int tick;
                    if(!shot || !QtAudioShotTime(s.film,shot->ref.clip,qRound(f*10000./s.fps),tick) ||
                       tick<=INT_MIN+1 || tick>=INT_MAX-1 || (!shotTimes.isEmpty() && tick<=shotTimes.last()))
                        return QObject::tr("The shot time scale cannot represent each sampled frame.");
                    shotTimes<<tick;
                }
            }
            const char *reason=seed?track.prepare(t.part(i),t.bone,dlg.first,dlg.last,&shotTimes):
                drivers==0?"no channel binding":drivers>1?"multiple channel drivers":
                track.prepare(t.part(i),t.bone,dlg.first,dlg.last);
            if(reason){skipped.add(reason,bone,i?"rotation":"position");continue;}
            if(t.bone==-1){++roots;track.hold=dlg.holdEnd();}
            tracks.append(track);
        }
    }
    if(root && roots!=2)return QObject::tr("Root motion needs unlocked position and rotation channels.");
    if(tracks.isEmpty() || (!parts && tracks.size()==roots))return QObject::tr("No unlocked, animated bone channels were found for this model.");
    bool moved=false;
    SequenceRootState state;state.accumulated.qw=1;
    QVector<BonePose> travel;
    if(root)travel.reserve(dlg.last-dlg.first+1);
    for(int f=dlg.first;f<=dlg.last;++f){
        BonePose motion={};
        SequenceMix sample=dlg.mix;
        if(!dlg.drive(sample,f))return QObject::tr("Could not sample the root path at frame %1. Check that the root channels cover the import range.").arg(f);
        if(!QtSequenceSample(dlg.model,sample,dlg.cycle(f),float((f-dlg.first)/s.fps),m.bones.data(),m.bones.size(),root?&motion:nullptr,&state,dlg.sourcePose(f)))
            return QObject::tr("The model could not supply a pose at frame %1. No changes were applied.").arg(f);
        if(root){
            travel.append(motion);
            if(motion.x || motion.y || motion.z || motion.qx || motion.qy || motion.qz)moved=true;
        }
        for(auto &track:tracks)if(track.bone>=0 && !track.append(f,m.bones.at(track.bone),dlg.strength(f)))
            return QObject::tr("The channel time scale cannot represent each sampled frame.");
    }
    if(moved){
        if(!dlg.resolveTravel(travel,false))return QObject::tr("The root path is unavailable for part of the import range.");
        for(auto &track:tracks)if(track.bone==-1)
            for(int f=dlg.first;f<=dlg.last;++f)
                if(!track.append(f,travel.at(f-dlg.first),1.f))
                    return QObject::tr("The root time scale cannot represent each sampled frame.");
    }
    for(auto &track:tracks)if(moved || track.bone>=0){
        if(track.shotTimes){
            if(!track.hold)track.data.append(track.original(track.hi+1));
            created.insert(track.motion->id,track.data);
        }else animated.append(track);
    }
    return {};
}
