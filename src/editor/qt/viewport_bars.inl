// Match the recovered viewport header and transport positions. Both views
// share playback actions and edit state. Each has its own camera selector.
class FrameNumber:public QSpinBox {
    bool editing=false;
    bool showingFormatMenu=false;
    int mode=TimeDisplay::globalMode;
public:
    FrameNumber(QWidget *parent):QSpinBox(parent){
        setRange(0,s.count-1);setKeyboardTracking(false);
        // The header handles left-click focus so a right-click only opens the menu.
        setFocusPolicy(Qt::TabFocus);
        lineEdit()->setFocusPolicy(Qt::TabFocus);
        setButtonSymbols(QAbstractSpinBox::NoButtons);setFrame(false);
        setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
        lineEdit()->setStyleSheet("QLineEdit{background: transparent; border:none; padding:0px;}");
    }
    QLineEdit *field()const{return lineEdit();}
    bool isEditing()const{return editing;}
    void showFormatMenu(QMenu &menu,const QPoint &position){
        QScopedValueRollback<bool> displaying(showingFormatMenu,true);
        menu.exec(position);
    }
    void setMode(int valueMode){
        mode=valueMode;
        if(!editing){
            QSignalBlocker block(this);
            lineEdit()->setText(textFromValue(value()));
        }
    }
    QString textFromValue(int frame)const override{
        return editing?QString::number(frame):TimeDisplay::fromFrame(frame,s.fps,mode);
    }
    void focusInEvent(QFocusEvent *e)override{
        if(editing)return;
        editing=true;QSpinBox::focusInEvent(e);lineEdit()->setText(QString::number(value()));selectAll();
    }
    void focusOutEvent(QFocusEvent *e)override{
        if(showingFormatMenu || e->reason()==Qt::PopupFocusReason)return;
        QSpinBox::focusOutEvent(e);editing=false;lineEdit()->setText(textFromValue(value()));
    }
    void keyPressEvent(QKeyEvent *e)override{
        QSpinBox::keyPressEvent(e);
        if(e->key()==Qt::Key_Enter || e->key()==Qt::Key_Return)clearFocus();
    }
};
class ViewHeader:public QWidget {
    QLabel *sequence,*shot,*local;
    QString sequenceName,shotName;
    void fitTitles(){
        auto fit=[](QLabel *label,const QString &name){
            QString text=label->fontMetrics().elidedText(name,Qt::ElideMiddle,label->width());
            label->setText(text);
            label->setToolTip(text==name?QString():Qt::convertFromPlainText(name));
        };
        fit(sequence,sequenceName);fit(shot,shotName);
    }
    QSettings *prefs=nullptr;
    QString keys[2];
    int modes[2]={TimeDisplay::globalMode,TimeDisplay::globalMode};
    std::function<void(int)> changeGlobal;
    bool offFrame=false;
    void apply(int index,int mode){
        modes[index]=mode;
        if(index==0){number->setMode(mode);return;}
        // viewport_editor_r7b.cpp UpdateUI_1afc40: the shot clock runs at
        // framerate*(int)(movie scale*shot scale), so retimed shots count at
        // their own rate. A factor below 1 keeps the session rate.
        double fps=s.fps;
        if(s.shotId!=-1){
            const QString shotGuid=s.uid(s.shotId);
            for(const auto &c:s.clips)if(!c.lane && c.id==shotGuid){
                const double scale=double(c.ref.scale)*c.ref.parentScale;
                if(qIsFinite(scale) && scale>=2 && scale<1e6)fps*=double(int(scale));
                break;
            }
        }
        local->setText(s.shotId==-1?"--:--:--":TimeDisplay::format(s.shotTicks,fps,mode));
        // CQSFMTimeLabel::SetTime 0xb4be0 flags a fractional frame in the frame modes;
        // paintEvent 0xb5640 then draws (182,0,0) and the tooltip adds the timelabel.cpp:74 note.
        bool off=false;
        if(s.shotId!=-1 && (mode==TimeDisplay::Frames || mode==TimeDisplay::Timecode) && fps>0 && qIsFinite(fps)){
            const double f=double(qAbs(s.shotTicks)%10000)*fps/10000.;
            off=qAbs(f-std::round(f))>fps*.0001+1e-9;
        }
        if(off!=offFrame){offFrame=off;local->setStyleSheet(off?"color: rgb(182,0,0);":QString());}
        const int frame=qRound(double(s.shotTicks)*fps/10000.);
        QString tip=tr("Local shot frame %1. Click to cycle all clocks, Shift-click for this clock only. Right-click for formats.").arg(frame);
        if(off)tip+=tr("\nThis time is not on a frame.\nShowing the closest frame.");
        local->setToolTip(tip);
    }
    void changeLocal(int index,int mode){
        prefs->setValue("TimeDisplayMode/"+keys[index],mode);
        apply(index,mode);
    }
    bool eventFilter(QObject *obj,QEvent *event)override{
        const int index=obj==local?1:0;
        if(event->type()==QEvent::ContextMenu){
            QMenu menu(this);
            TimeDisplay::choices(&menu,TimeDisplay::globalMode,changeGlobal);
            menu.addSeparator();
            TimeDisplay::choices(menu.addMenu(tr("Local")),modes[index],
                [this,index](int mode){changeLocal(index,mode);});
            const auto position=static_cast<QContextMenuEvent*>(event)->globalPos();
            number->showFormatMenu(menu,position);
            return true;
        }
        if(event->type()==QEvent::MouseButtonPress){
            auto mouse=static_cast<QMouseEvent*>(event);
            if(mouse->button()==Qt::LeftButton){
                if(mouse->modifiers()&Qt::ShiftModifier)changeLocal(index,(modes[index]+1)%4);
                else if(index)changeGlobal((TimeDisplay::globalMode+1)%4);
                else{
                    number->setFocus(Qt::MouseFocusReason);
                    return false;
                }
                return true;
            }
        }
        return QWidget::eventFilter(obj,event);
    }
public:
    FrameNumber *number;
    ViewHeader(){
        setFixedHeight(40);
        number=new FrameNumber(this);
        sequence=new QLabel(this);shot=new QLabel(this);local=new QLabel(this);
        // CreateControls 0x1b0740: both time read-outs use a 20 px font;
        // the shot time is AlignRight only (top), the titles AlignHCenter.
        QFont large=font();large.setPixelSize(20);
        number->setFont(large);local->setFont(large);
        local->setAlignment(Qt::AlignRight|Qt::AlignTop);
        for(auto l:{sequence,shot}){
            l->setAlignment(Qt::AlignCenter);l->setTextFormat(Qt::PlainText);
        }
    }
    void configure(QSettings &settings,QString prefix,std::function<void(int)> change){
        prefs=&settings;changeGlobal=change;
        keys[0]=prefix+"Time";keys[1]=prefix+"ShotTime";
        // timelabel.cpp:38,47-49: a label without its own key starts in Timecode:Seconds.
        for(int i=0;i<2;++i)apply(i,TimeDisplay::read(settings,keys[i],TimeDisplay::HMS));
        number->installEventFilter(this);number->field()->installEventFilter(this);local->installEventFilter(this);
        local->setCursor(Qt::PointingHandCursor);
    }
    // A global change reaches each label through its Local setter (0xb54d0),
    // which saves the pushed mode under the label's key.
    void resetMode(int mode){
        for(int i=0;i<2;++i)changeLocal(i,mode);
    }
    void refresh(int frame){
        if(frame<0)return;
        if(!number->isEditing()){
            number->blockSignals(true);number->setValue(frame);number->blockSignals(false);
        }
        number->setToolTip(tr("Global frame %1 of %2 at %3 fps. Click to enter a frame. Right-click for time formats.").arg(frame).arg(s.count).arg(s.fps));
        apply(1,modes[1]);
        // SetFilmClip (viewport_editor_r7b.cpp:107) shows this when no sequence is current.
        auto current=s.sequence.isEmpty()?tr("<No Current Sequence>"):s.sequence;
        auto clip=s.shot.isEmpty()?tr("<No Current Shot>"):s.shot;
        if(current!=sequenceName || clip!=shotName){sequenceName=current;shotName=clip;fitTitles();}
    }
    void resizeEvent(QResizeEvent *){
        int w=width();
        // UpdateLayout_1aea40: read-outs at (20,12) and (w-148,12), 128x25;
        // sequence and shot titles at y=4 and y=19, height 13.
        number->setGeometry(20,12,128,25);local->setGeometry(w-148,12,128,25);
        sequence->setGeometry(150,4,qMax(0,w-300),13);shot->setGeometry(150,19,qMax(0,w-300),13);
        number->setVisible(w>148);local->setVisible(w>296);
        sequence->setVisible(w>376);shot->setVisible(w>376);fitTitles();
    }
    void paintEvent(QPaintEvent*){
        QPainter p(this);p.setBrush(QColor(38,38,38));p.setPen(Qt::NoPen);p.setRenderHint(QPainter::Antialiasing);
        p.drawRoundedRect(QRectF(2,3,width()-4,height()),6,6);
    }
};
class ViewFooter:public QWidget {
public:
    QList<HandleButton*> tools;
    QList<QToolButton*> transport;
    QToolButton *camera,*gear,*aim,*loop,*mute;
    QToolButton *button(QAction *action,int w=32,int h=32){
        auto b=new QToolButton(this);b->setFixedSize(w,h);b->setIconSize(QSize(w,h));b->setAutoRaise(true);
        if(action)b->setDefaultAction(action);
        return b;
    }
    Viewport *view;
    ViewFooter(Viewport *panel):view(panel){
        setFixedHeight(46);
        camera=panel->camera;camera->setParent(this);
        gear=button(nullptr,40);gear->setIcon(icon("gear"));gear->setToolTip(tr("Tools"));
        gear->setMenu(new QMenu(gear));gear->setPopupMode(QToolButton::InstantPopup);
    }
    bool controlsVisible=true;
    void layoutButtons(){
        int w=width(),mid=w/2;
        // Reserve both frame steps when the manipulators first reappear.
        // Grow the camera label to its normal width before growing the tools.
        const bool showTools=w>=315;
        const int toolSize=qBound(24,24+(w-381)/4,32);
        const int left=showTools?2+4*toolSize-3+6:2;
        const int cameraWidth=showTools?qBound(62,w-left-98-6-48,128):128;
        const int cam=w-48-cameraWidth;
        if(camera->width()!=cameraWidth){camera->setFixedWidth(cameraWidth);view->fitCameraLabel();}
        camera->move(cam,8);camera->setVisible(controlsVisible && cam>2);
        gear->move(w-42,8);gear->setVisible(controlsVisible);
        aim->move(cam-38,8);aim->setVisible(controlsVisible && mid+130<cam-44);
        loop->move(cam-72,8);mute->move(cam-106,8);
        bool showLoop=controlsVisible && mid+130<cam-112;
        loop->setVisible(showLoop);mute->setVisible(showLoop);
        // Keep the original 0x1aea40 positions where the full strip fits.
        // A docked secondary view can be as small as 240 px. Reserve the
        // camera and gear, then reveal groups of playback controls together.
        const bool wide=mid+130<cam-6;
        for(int i=0;i<tools.size();++i){
            auto b=tools[i];
            if(b->width()!=toolSize){b->setFixedSize(toolSize,toolSize);b->setIconSize(QSize(toolSize,toolSize));}
            b->move(2+i*(toolSize-1),8+(32-toolSize)/2);b->setVisible(controlsVisible && showTools);
        }
        int room=cam-6-left;
        // Start with Play. Add frame steps, Record, shot steps, then bounds.
        int level=room>=262?5:room>=198?4:room>=134?3:room>=98?2:room>=34?1:0;
        constexpr int required[]={5,4,2,3,1,2,4,5};
        constexpr int lengths[]={0,34,98,134,198,262};
        int x=wide?mid-132:left+(room-lengths[level])/2;
        for(int i=0;i<transport.size();++i){
            const bool show=level>=required[i];
            if(show){
                transport[i]->move(x,i==3 || i==4?6:8);
                x+=transport[i]->width();
            }
            transport[i]->setVisible(controlsVisible && show);
        }
    }
    void setControlsVisible(bool visible){controlsVisible=visible;layoutButtons();}
    void resizeEvent(QResizeEvent *)override{layoutButtons();}
    // CQEditorLowerBarWidget::paintEvent -> PaintEditorLowerBar 0x1069d970 (short bar):
    // a (104,104,104) line on the top row, then a (54,54,54) to (40,40,40) gradient.
    // Colours from the CRT initializers 0x10a716e0, 0x10a71720 and 0x10a71740.
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);
        const QRect r=rect();
        p.setPen(QColor(104,104,104));p.setBrush(Qt::NoBrush);
        p.drawLine(r.left(),r.top(),r.width(),r.top());
        QLinearGradient gradient(r.left(),r.top()+1,r.left(),r.bottom()+1);
        gradient.setColorAt(0.0,QColor(54,54,54));
        gradient.setColorAt(1.0,QColor(40,40,40));
        p.fillRect(QRect(r.left(),r.top()+1,r.width(),r.height()-1),QBrush(gradient));
    }
};
