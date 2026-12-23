// Screencast slide viewer, based on the retail Qt slide editor.
class ScreencastSlides : public QWidget {
    QLabel *image;
    QPixmap pixmap;
    QString current;
    QAction *next,*previous,*first,*scale,*directory;
    QSettings &settings;
    void updateImage(){
        QRect area=rect().adjusted(2,2,-2,-2);
        image->setGeometry(area);
        QSize target=area.size();
        if(scale->isChecked() && !pixmap.isNull())
            target=target.boundedTo(pixmap.size());
        image->setPixmap(pixmap.scaled(target,Qt::KeepAspectRatio,Qt::FastTransformation));
    }
    void showSlide(bool initial,bool forward){
        QString path=settings.value("ScreencastSlides/directory").toString();
        QDir dir(path);
        if(!path.isEmpty() && dir.exists()){
            dir.setFilter(QDir::Files|QDir::Hidden);
            dir.setSorting(QDir::IgnoreCase|QDir::LocaleAware);
            auto files=dir.entryList();
            if(!files.isEmpty()){
                int index=0;
                if(!initial && files.size()>1){
                    int old=files.indexOf(current);
                    if(old>=0)index=(old+(forward?1:-1)+files.size())%files.size();
                }
                QPixmap candidate;
                if(candidate.load(dir.absoluteFilePath(files[index]))){
                    current=files[index];pixmap=candidate;updateImage();return;
                }
            }
        }
        pixmap.load("tools:images/sfm/sfm_screencast_default.png");updateImage();
    }
protected:
    void resizeEvent(QResizeEvent *event)override{QWidget::resizeEvent(event);updateImage();}
    void contextMenuEvent(QContextMenuEvent *event)override{
        QMenu menu(this);
        menu.addAction(next);menu.addAction(previous);menu.addAction(first);
        menu.addSeparator();menu.addAction(scale);menu.addSeparator();menu.addAction(directory);
        menu.exec(event->globalPos());
    }
public:
    void setFirstShortcutHint(const QKeySequence &key){
        first->setText(key.isEmpty()?tr("First"):tr("First")+"\t"+key.toString(QKeySequence::NativeText));
    }
    void firstSlide(){showSlide(true,true);}
    ScreencastSlides(QSettings &store,QWidget *shortcuts):settings(store){
        setObjectName("QScreencastSlides");
        image=new QLabel(this);image->setAlignment(Qt::AlignCenter);
        auto action=[this,shortcuts](QString name,QKeySequence key,const char *id){
            auto a=new QAction(name,this);a->setObjectName(id);
            if(!key.isEmpty()){a->setShortcut(key);a->setShortcutContext(Qt::ApplicationShortcut);shortcuts->addAction(a);}
            return a;
        };
        // Object names are the retail command ids (CreateActions 0x115d50).
        next=action(tr("Next"),QKeySequence(Qt::Key_F10),"NextSlide");
        previous=action(tr("Previous"),QKeySequence(Qt::SHIFT|Qt::Key_F10),"PreviousSlide");
        // The main window routes the layout 10 binding here when Slides is active.
        first=action(tr("First"),{},"FirstSlide");
        scale=action(tr("Scale Down Only"),{},"ToggleScaleDownOnly");scale->setCheckable(true);
        scale->setChecked(settings.value("ScreencastSlides/scaleDownOnly",true).toBool());
        directory=action(tr("Set Directory"),{},"SetDirectory");
        connect(next,&QAction::triggered,this,[this](){showSlide(false,true);});
        connect(previous,&QAction::triggered,this,[this](){showSlide(false,false);});
        connect(first,&QAction::triggered,this,[this](){showSlide(true,true);});
        connect(scale,&QAction::toggled,this,[this](bool on){settings.setValue("ScreencastSlides/scaleDownOnly",on);settings.sync();updateImage();});
        connect(directory,&QAction::triggered,this,[this](){
            QString path=QFileDialog::getExistingDirectory(this,tr("Select Directory"),settings.value("ScreencastSlides/directory").toString());
            if(!path.isEmpty()){settings.setValue("ScreencastSlides/directory",path);settings.sync();showSlide(true,true);}
        });
        showSlide(true,true);
    }
};
