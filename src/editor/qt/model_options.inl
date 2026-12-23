#include <shlobj.h>
bool QtLooseModelPath(const char *path,char *out,int capacity);
// Defined host-side in model_preview_host.inl (qt_models.obj), exported from ifm.dll.
bool QtModelHull(const char *path,float *mins,float *maxs);
class ModelImage:public QWidget {
    QPoint anchor;
    QImage image;
    QString note;
public:
    ModelPreview view;
    bool dirty=false;
    ModelImage(){
        setMinimumSize(260,230);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        setCursor(Qt::OpenHandCursor);
        message(tr("Select a model to preview it."));
    }
    void message(const QString &text){note=text;image=QImage();update();}
    void render(const AddedModel &m,int skin,int body){
        dirty=false;view.skin=skin;view.body=body;
        // Even widths keep the Qt scanline stride identical to the BGR
        // readback pitch. Smaller game windows may need a smaller target.
        for(int side:{640,400,256}){
            view.width=view.height=side;
            QImage result(side,side,QImage::Format_RGB888);
            if(!QtModelPreview(m.path.toUtf8(),m.bones.constData(),m.bones.size(),view,result.bits()))continue;
            image=result.rgbSwapped();update();return;
        }
        message(tr("Preview unavailable for this model."));
    }
    // Double-click re-frames the camera (CMDLPanel::LookAtMDL); the light
    // keeps its direction.
    void reset(){
        const float yaw=view.lightYaw,pitch=view.lightPitch;
        view=ModelPreview();view.lightYaw=yaw;view.lightPitch=pitch;dirty=true;
    }
protected:
    void paintEvent(QPaintEvent*){
        QPainter painter(this);painter.fillRect(rect(),QColor(61,66,72));
        if(image.isNull()){
            painter.setPen(QColor(220,220,220));painter.drawText(rect().adjusted(12,8,-12,-8),Qt::AlignCenter|Qt::TextWordWrap,note);return;
        }
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        int side=qMin(width(),height());
        painter.drawImage(QRect((width()-side)/2,(height()-side)/2,side,side),image);
    }
    void mousePressEvent(QMouseEvent *e){anchor=e->pos();setCursor(Qt::ClosedHandCursor);}
    void mouseReleaseEvent(QMouseEvent *e){if(!e->buttons())setCursor(Qt::OpenHandCursor);}
    // CPotteryWheelPanel::OnMousePressed: Shift translates and Ctrl turns the
    // light whatever the button; otherwise left rotates, middle translates
    // and right zooms. Modifiers are read on every move, so pressing or
    // releasing Shift or Ctrl mid-drag switches mode as OnKeyCodePressed and
    // OnKeyCodeReleased do.
    void mouseMoveEvent(QMouseEvent *e){
        QPoint d=e->pos()-anchor;anchor=e->pos();
        const auto buttons=e->buttons();
        if(!(buttons&(Qt::LeftButton|Qt::MiddleButton|Qt::RightButton)))return;
        enum {Rotate,Translate,Zoom,Light} mode=Rotate;
        if(e->modifiers()&Qt::ShiftModifier)mode=Translate;
        else if(e->modifiers()&Qt::ControlModifier)mode=Light;
        else if(buttons&Qt::LeftButton)mode=Rotate;
        else if(buttons&Qt::MiddleButton)mode=Translate;
        else mode=Zoom;
        if(mode==Rotate){
            view.yaw-=.55f*d.x();view.pitch=qBound(-89.f,view.pitch+.5f*d.y(),89.f);
        }else if(mode==Translate){
            float scale=2.58f*view.distance/qMin(width(),height());
            view.panX-=d.x()*scale;view.panY+=d.y()*scale;
        }else if(mode==Zoom){
            view.distance=qBound(.06f,float(view.distance*std::pow(1.01,double(d.y()))),12.f);
        }else{
            view.lightYaw=std::fmod(view.lightYaw-.55f*d.x(),360.f);
            view.lightPitch=qBound(-89.f,view.lightPitch+.5f*d.y(),89.f);
        }
        dirty=true;
    }
    void mouseDoubleClickEvent(QMouseEvent*){reset();}
    void wheelEvent(QWheelEvent *e){
        view.distance=qBound(.06f,float(view.distance*std::pow(.87,e->angleDelta().y()/120.)),12.f);dirty=true;e->accept();
    }
};

class ModelOptions:public QWidget {
    ModelImage picture;
    QLabel details;
    QScrollArea scroll;
    QComboBox *skin=nullptr;
    QList<QComboBox*> groups;
    // mdlpickerrender.res RenderPage, model browser only. The toggles are
    // declared after their parent so they are destroyed first.
    QWidget renderOptions;
    QCheckBox lockView,wireframe,collision,noGround,lookAtCamera;
    float heldEye[5]={6,18,1,0,0};
    void applyRenderOptions(){
        auto &v=picture.view;
        const bool wire=wireframe.isChecked(),hull=collision.isChecked(),ground=!noGround.isChecked(),look=lookAtCamera.isChecked();
        const float eye[5]={heldEye[0],heldEye[1],heldEye[2],heldEye[3],heldEye[4]};
        if(v.wireframe==wire && v.collision==hull && v.ground==ground && v.lookAtCamera==look && v.eyePitch==eye[0]
           && v.eyeYaw==eye[1] && v.eyeDistance==eye[2] && v.eyePanX==eye[3] && v.eyePanY==eye[4])return;
        v.wireframe=wire;v.collision=hull;v.ground=ground;v.lookAtCamera=look;
        v.eyePitch=eye[0];v.eyeYaw=eye[1];v.eyeDistance=eye[2];v.eyePanX=eye[3];v.eyePanY=eye[4];
        picture.dirty=true;
    }
    int timer;
    QComboBox *choice(int count,const QStringList &labels,int index,bool enabled){
        auto box=new QComboBox;box->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        box->setMaxVisibleItems(14);
        for(int j=0;j<count;++j){
            auto tag=labels.value(j);
            QString display=QString::number(j);
            if(!tag.isEmpty())display+="   "+tag;
            box->addItem(display);box->setItemData(j,display,Qt::ToolTipRole);
        }
        box->setCurrentIndex(index);box->setEnabled(enabled && count>1);return box;
    }
public:
    AddedModel model;
    ModelOptions(){
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);
        layout->addWidget(&picture,1);
        auto help=new QLabel(tr("Drag to orbit   /   Middle or Shift+drag to pan   /   Right-drag or wheel to zoom   /   Ctrl+drag to turn the light   /   Double-click to reset"));
        help->setWordWrap(true);layout->addWidget(help);layout->addWidget(&details);
        // mdlpickerrender.res LockView: CMDLPanel::LookAtMDL keeps the view
        // when another model is picked. Only the model browser shows it.
        // CMDLPicker::RefreshRenderSettings reads every toggle on change.
        // Retail grid: Wireframe, Collision Model, No Ground, Lock View in
        // the left column; Look At Camera (selected) at the top right.
        renderOptions.setObjectName("RenderPage");
        auto toggles=new QGridLayout(&renderOptions);toggles->setContentsMargins(6,2,6,2);toggles->setVerticalSpacing(0);
        const struct {QCheckBox *box;const char *name;QString text;int row,column;} retail[]={
            {&wireframe,"Wireframe",tr("Wireframe"),0,0},{&collision,"Collision",tr("Collision Model"),1,0},
            {&noGround,"NoGround",tr("No Ground"),2,0},{&lockView,"LockView",tr("Lock View"),3,0},
            {&lookAtCamera,"LookAtCamera",tr("Look At Camera"),0,1}};
        for(const auto &entry:retail){
            entry.box->setText(entry.text);entry.box->setObjectName(entry.name);
            toggles->addWidget(entry.box,entry.row,entry.column);
        }
        toggles->setColumnStretch(2,1);lookAtCamera.setChecked(true);
        // Unticking freezes the eye target at the current camera, as the
        // retail CDmeMdl keeps its last world-space view target.
        connect(&lookAtCamera,&QCheckBox::toggled,this,[this](bool on){
            if(on)return;
            const auto &v=picture.view;
            heldEye[0]=v.pitch;heldEye[1]=v.yaw;heldEye[2]=v.distance;heldEye[3]=v.panX;heldEye[4]=v.panY;
        });
        renderOptions.hide();layout->addWidget(&renderOptions);
        scroll.setWidgetResizable(true);scroll.setMinimumHeight(195);scroll.setMaximumHeight(210);
        layout->addWidget(&scroll);timer=startTimer(25);
    }
    void clear(QString text){
        model=AddedModel();skin=nullptr;groups.clear();delete scroll.takeWidget();
        details.clear();picture.message(text);
    }
    void load(const AddedModel &m,bool changeSkin=true,bool changeBody=true){
        clear(QString());model=m;
        auto panel=new QWidget;auto form=new QFormLayout(panel);form->setContentsMargins(6,5,6,5);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        skin=choice(m.skins,m.skinLabels,m.pose.skin,changeSkin);
        connect(skin,&QComboBox::currentIndexChanged,this,[this](int index){if(skinChanged)skinChanged(index);});
        form->addRow(tr("Skin"),skin);
        if(!changeSkin)skin->setToolTip(tr("Skin is controlled by the session."));
        for(int i=0;i<m.counts.size();++i){
            auto box=choice(m.counts[i],m.partLabels.value(i),(m.pose.body/m.bases[i])%m.counts[i],changeBody);
            if(!changeBody)box->setToolTip(tr("Body is controlled by the session."));
            groups<<box;form->addRow(m.bodyNames[i].isEmpty()?tr("Group %1").arg(i):m.bodyNames[i],box);
        }
        scroll.setWidget(panel);
        if(renderOptions.isHidden() || !lockView.isChecked())picture.reset();else picture.dirty=true;
        details.setText(tr("%1 bones     %2 flexes     %3 skins     %4 body groups")
            .arg(m.bones.size()).arg(m.flex.size()).arg(m.skins).arg(groups.size()));
    }
    void showRenderOptions(){renderOptions.show();}
    // CMDLPicker: the preview sits above the views sheet and the Render page
    // holds only the toggles. The caller adds the returned widget to that
    // page; the skin and body choices stay under the preview, shorter.
    QWidget *detachRenderOptions(){
        layout()->removeWidget(&renderOptions);renderOptions.show();
        scroll.setMinimumHeight(60);scroll.setMaximumHeight(120);
        return &renderOptions;
    }
    // mdlpickerrender.res is loaded with its user config, so the toggles
    // survive reopening.
    void saveRenderOptions(QSettings &settings,const QString &group)const{
        for(auto box:{&wireframe,&collision,&noGround,&lockView,&lookAtCamera})
            settings.setValue(group+"/"+box->objectName(),box->isChecked());
    }
    void restoreRenderOptions(QSettings &settings,const QString &group){
        for(auto box:{&wireframe,&collision,&noGround,&lockView,&lookAtCamera}){
            const QVariant value=settings.value(group+"/"+box->objectName());
            if(value.isValid())box->setChecked(value.toBool());
        }
    }
    // Animated preview (CMDLPanel::OnTick): replace the drawn pose of the
    // loaded model with a sampled one of the same bone count.
    void setBones(const QVector<BonePose> &bones){
        if(bones.size()!=model.bones.size() || bones.isEmpty())return;
        if(!memcmp(bones.constData(),model.bones.constData(),sizeof(BonePose)*size_t(bones.size())))return;
        model.bones=bones;picture.dirty=true;
    }
    int skinValue()const{return skin?skin->currentIndex():0;}
    // CMDLPicker::SelectSkin: the model browser's Skins page drives the same
    // Skin choice, which reports back through skinChanged.
    std::function<void(int)> skinChanged;
    void setSkin(int index){
        if(skin && skin->isEnabled() && index>=0 && index<skin->count())skin->setCurrentIndex(index);
    }
    int bodyValue()const{
        int body=0;for(int i=0;i<groups.size();++i)body+=groups[i]->currentIndex()*model.bases[i];
        return body;
    }
protected:
    void timerEvent(QTimerEvent *e){
        if(e->timerId()!=timer){QWidget::timerEvent(e);return;}
        if(!skin || !isVisible())return;
        if(!renderOptions.isHidden())applyRenderOptions();
        int a=skinValue(),b=bodyValue();
        if(picture.dirty || a!=picture.view.skin || b!=picture.view.body)picture.render(model,a,b);
    }
};
