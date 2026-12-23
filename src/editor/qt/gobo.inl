#include <limits>

// Browse the engine's mounted materials, including search paths that
// have no ordinary Windows directory to pass to QFileDialog.
bool QtLooseTexturePath(const char *path,char *out,int capacity);

class OverlayMaterialPreview : public QObject {
    QLabel *image;
    QLabel *details;
    QPushButton *play;
    QSlider *slider;
    QSize bounds;
    QString name;
    QString emptyText, unavailableText;
    QTimer timer;
    QElapsedTimer clock;
    int startFrame=0;
    int frame=0, count=0;
    float fps=0;
    bool noWrap=false;

    static void receive(void *context,const unsigned char *rgba,int w,int h,bool alpha,
        int actualFrame,int frameCount,float rate,bool clamp){
        auto self=static_cast<OverlayMaterialPreview*>(context);
        self->frame=actualFrame;
        self->count=frameCount;
        self->fps=rate;
        self->noWrap=clamp;
        self->image->setProperty("sourceSize",QSize(w,h));
        QImage decoded(rgba,w,h,4*w,alpha?QImage::Format_RGBA8888:QImage::Format_RGBX8888);
        self->image->setPixmap(QPixmap::fromImage(decoded.scaled(self->bounds,Qt::KeepAspectRatio,Qt::SmoothTransformation)));
        if(self->details){
            auto description=tr("%1 x %2     %3").arg(w).arg(h).arg(alpha?tr("Translucent"):tr("Opaque"));
            if(frameCount>1)description+=tr("     Frame %1 of %2").arg(actualFrame+1).arg(frameCount);
            if(frameCount>1 && rate>0)description+=tr("     %1 fps").arg(rate,0,'g',5);
            self->details->setText(description);
        }
        if(self->slider){
            const QSignalBlocker guard(self->slider);
            self->slider->setRange(0,qMax(0,frameCount-1));
            self->slider->setValue(actualFrame);
            self->slider->setVisible(frameCount>1);
        }
        self->play->setVisible(frameCount>1 && std::isfinite(rate) && rate>0);
    }

    bool display(int index){
        if(!name.isEmpty() && !name.contains(QChar(0)) && QtOverlayPreview(name.toUtf8(),index,this,receive))return true;
        if(index>=0){
            pause();
            if(slider){
                const QSignalBlocker guard(slider);
                slider->setValue(frame);
            }
            return false;
        }
        const bool empty=name.isEmpty();
        clear();
        image->setText(empty?emptyText:unavailableText);
        return false;
    }

    void toggle(){
        if(timer.isActive()){
            pause();
            return;
        }
        if(count<2 || !std::isfinite(fps) || fps<=0)return;
        if(noWrap && frame>=count-1 && !display(0))return;
        startFrame=frame;clock.restart();timer.setTimerType(Qt::PreciseTimer);
        timer.start(qRound(qBound(1.0,1000.0/fps,static_cast<double>(std::numeric_limits<int>::max()))));
        play->setText(tr("Pause"));
    }

    void advance(){
        if(!timer.isActive())return;
        const double position=startFrame+clock.nsecsElapsed()*1.e-9*fps;
        const int next=noWrap && position>=count?count-1:int(std::fmod(position,double(count)));
        if(next!=frame)display(next);
        if(noWrap && frame>=count-1)pause();
    }

public:
    OverlayMaterialPreview(QDialog *dialog,QLabel *label,QPushButton *button,QSize size,
        const QString &empty,const QString &unavailable,QLabel *info=nullptr,QSlider *frames=nullptr)
        :QObject(dialog),image(label),details(info),play(button),slider(frames),bounds(size),
        emptyText(empty),unavailableText(unavailable){
        timer.setTimerType(Qt::PreciseTimer);
        play->setAutoDefault(false);
        connect(dialog,&QDialog::finished,this,&OverlayMaterialPreview::pause);
        connect(play,&QPushButton::clicked,this,&OverlayMaterialPreview::toggle);
        connect(&timer,&QTimer::timeout,this,&OverlayMaterialPreview::advance);
        if(slider){
            slider->setAccessibleName(tr("Material frame"));
            connect(slider,&QSlider::valueChanged,this,[this](int index){
                pause();
                display(index);
            });
        }
        clear();
    }

    void pause(){
        timer.stop();
        play->setText(tr("Play"));
    }

    void clear(){
        pause();
        name.clear();
        count=0;
        image->setProperty("sourceSize",QSize());
        image->clear();
        if(details)details->clear();
        if(slider)slider->hide();
        play->hide();
    }

    bool setMaterial(const QString &material){
        if(name==material && count>0)return true;
        pause();
        name=material;
        return display(-1);
    }
};

class GoboPicker:public QDialog {
    Q_OBJECT
    QLineEdit *path,*filter;
    QListWidget *files;
    QLabel *image,*details,*folder;
    QPushButton *ok;
    QSlider *frames;
    QString dir;
    bool overlay=false;
    OverlayMaterialPreview *materialPreview=nullptr;
    int shots=0;
    QListWidget *sequence=nullptr;
    QLabel *sequenceCount=nullptr;
    QPushButton *addMaterial=nullptr,*removeMaterial=nullptr,*earlier=nullptr,*later=nullptr;
    bool candidateValid=false;
    // Last-chance archives are outside FindFirstEx. Keep one snapshot per
    // dialog, using mounted spelling when both sources contain the same path.
    QStringList packed;
    QMap<QString,bool> listing;
    QTimer delay;
    // CBaseAssetPicker lists every asset recursively with mod and folder
    // filters. Mods are the GAME search paths in mount order; the first
    // spelling of a path wins, and archive-only assets form a last entry.
    struct Asset {QString path;int mod;};
    QCheckBox *recursive=nullptr;
    QComboBox *modFilter=nullptr,*folderFilter=nullptr;
    QWidget *filters=nullptr;
    QPushButton *upButton=nullptr;
    QVector<Asset> assets;
    QStringList modRoots;
    bool scanned=false;
    bool listingAll()const{return recursive && recursive->isChecked();}
    void scanAssets(){
        if(scanned)return;
        scanned=true;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        const QString suffix=overlay?".vmt":".vtf";
        QSet<QString> seen;QMap<QString,QString> folders;
        auto add=[&](QString rel,int mod){
            rel.chop(4);
            const QString key=rel.toLower();
            if(rel.isEmpty() || seen.contains(key))return;
            seen.insert(key);assets.append({rel,mod});
            // Every ancestor folder is a filter choice, so a parent whose
            // assets all sit in subfolders (effects/gobos/...) still lists.
            for(int slash=rel.indexOf('/');slash>0;slash=rel.indexOf('/',slash+1))
                if(!folders.contains(key.left(slash)))folders.insert(key.left(slash),rel.left(slash));
        };
        for(int m=0;m<modRoots.size();++m){
            const QString root=modRoots[m];
            QDirIterator it(root,QStringList()<<"*"+suffix,QDir::Files,QDirIterator::Subdirectories);
            while(it.hasNext()){
                const QString file=QDir::fromNativeSeparators(it.next());
                if(file.size()>root.size()+1)add(file.mid(root.size()+1),m);
            }
        }
        for(const auto &file:packed)if(file.startsWith("materials/") && file.endsWith(suffix))add(file.mid(10),modRoots.size());
        const QStringList sorted=folders.values();
        {
            const QSignalBlocker guard(folderFilter);
            folderFilter->addItems(sorted);
        }
        QApplication::restoreOverrideCursor();
    }
    void setListingMode(bool all){
        if(all)scanAssets();
        filters->setVisible(all);
        upButton->setEnabled(!all);
        folder->setText(all?tr("All materials"):"materials/"+dir);
        filter->setPlaceholderText(all?tr("Filter assets"):tr("Filter this folder"));
        populate();
    }
    static void collect(void *p,const char *file,bool isDir){
        auto self=static_cast<GoboPicker*>(p);QString name=utf(file);
        if(!isDir)name.chop(4);
        self->listing[name+(isDir?"/":"")]=isDir;
    }
    static void preview(void *p,const unsigned char *pixels,int x,int y,int w,int h,int count){
        auto self=static_cast<GoboPicker*>(p);
        QImage decoded(pixels,x,y,4*x,QImage::Format_RGB32);
        self->image->setPixmap(QPixmap::fromImage(decoded.scaled(270,270,Qt::KeepAspectRatio,Qt::SmoothTransformation)));
        self->details->setText(tr("%1 x %2     Frame %3 of %4").arg(w).arg(h).arg(self->frames->value()+1).arg(count));
        self->frames->setRange(0,count-1);self->frames->setVisible(count>1);
    }
    void browse(QString next){
        dir=next;listing.clear();
        QtBrowseTextures(dir.toUtf8(),this,collect,overlay);
        if(!packed.isEmpty()){
            QSet<QString> seen;
            for(auto it=listing.constBegin();it!=listing.constEnd();++it)seen.insert(it.key().toLower());
            const QString prefix="materials/"+dir.toLower();
            for(const auto &file:packed){
                if(!file.startsWith(prefix))continue;
                int slash=file.indexOf('/',prefix.size());
                int end=slash<0?file.size()-4:slash+1;
                QString name=file.mid(prefix.size(),end-prefix.size());
                if(!name.isEmpty() && !seen.contains(name))listing[name]=slash>=0;
            }
        }
        folder->setText("materials/"+dir);
        filter->clear();populate();
    }
    void updateSequence(){
        if(!sequence)return;
        const int row=sequence->currentRow(),total=sequence->count();
        const int count=total?total:int(candidateValid);
        sequenceCount->setText(tr("%n material(s) selected",nullptr,count)+"   "+tr("%n shot(s)",nullptr,shots));
        addMaterial->setEnabled(candidateValid);
        removeMaterial->setEnabled(row>=0);
        earlier->setEnabled(row>0);
        later->setEnabled(row>=0 && row+1<total);
        ok->setEnabled(count>0);
    }
    void appendMaterial(){
        check();
        if(!candidateValid)return;
        sequence->addItem(value());
        sequence->setCurrentRow(sequence->count()-1);
        updateSequence();
    }
    void moveMaterial(int direction){
        const int row=sequence->currentRow(),target=row+direction;
        if(row<0 || target<0 || target>=sequence->count())return;
        {
            const QSignalBlocker guard(sequence);
            sequence->insertItem(target,sequence->takeItem(row));
            sequence->setCurrentRow(target);
        }
        updateSequence();
    }
public:
    GoboPicker(QWidget *parent,QString current,bool material=false,int shotCount=0)
        :QDialog(parent),overlay(material),shots(material?qMax(0,shotCount):0),packed(packedAssets(material?".vmt":".vtf")){
        setWindowTitle(shots?tr("Select Overlay Materials"):overlay?tr("Select Overlay Material"):tr("Set Light Gobo Texture"));
        // CQVTFPickerDialog::GetDefaultWidth/Height return 700 x 700.
        if(overlay)resize(shots?930:695,448);else resize(700,700);
        // CQVGUIWrapperDialog::ShowDialog/~CQVGUIWrapperDialog persist
        // "<GetDialogId>/geometry": VMTPickerDialog or VTFPickerDialog.
        setObjectName(overlay?"VMTPickerDialog":"VTFPickerDialog");
        restoreGeometry(QSettings(HdrExport::settingsPath(),QSettings::IniFormat).value(objectName()+"/geometry").toByteArray());
        auto layout=new QVBoxLayout(this);
        auto body=new QHBoxLayout;layout->addLayout(body,1);
        auto left=new QVBoxLayout;body->addLayout(left,1);
        auto toolbar=new QHBoxLayout;left->addLayout(toolbar);
        auto up=new QPushButton(tr("Up"));up->setAutoDefault(false);toolbar->addWidget(up);upButton=up;
        auto effects=new QPushButton(tr("Effects"));effects->setAutoDefault(false);toolbar->addWidget(effects);
        folder=new QLabel;folder->setTextFormat(Qt::PlainText);folder->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);toolbar->addWidget(folder,1);
        recursive=new QCheckBox(tr("List all assets in subfolders"));left->addWidget(recursive);
        filters=new QWidget;
        {
            auto row=new QHBoxLayout(filters);row->setContentsMargins(0,0,0,0);
            row->addWidget(new QLabel(tr("Mod")));
            modFilter=new QComboBox;modFilter->addItem(tr("All Mods"));
            for(const auto &root:modelRoots){
                // modelRoots holds <GAME path>/models; list the sibling materials folder.
                const QDir mod=QFileInfo(root).dir();
                const QString materials=QDir::fromNativeSeparators(mod.absoluteFilePath("materials"));
                if(!QFileInfo(materials).isDir() || modRoots.contains(materials,Qt::CaseInsensitive))continue;
                modRoots.append(materials);modFilter->addItem(mod.dirName());
            }
            if(!packed.isEmpty())modFilter->addItem(tr("Source VPKs"));
            row->addWidget(modFilter,1);
            row->addWidget(new QLabel(tr("Folder")));
            folderFilter=new QComboBox;folderFilter->addItem(tr("All Folders"));
            folderFilter->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            folderFilter->setMinimumContentsLength(12);
            row->addWidget(folderFilter,2);
        }
        left->addWidget(filters);filters->hide();
        filter=new QLineEdit;filter->setPlaceholderText(tr("Filter this folder"));left->addWidget(filter);
        files=new QListWidget;files->setUniformItemSizes(true);left->addWidget(files);
        if(shots){
            auto ordered=new QVBoxLayout;body->addLayout(ordered,1);
            ordered->addWidget(new QLabel(tr("Material Order")));
            sequence=new QListWidget;sequence->setUniformItemSizes(true);ordered->addWidget(sequence,1);
            auto controls=new QGridLayout;ordered->addLayout(controls);
            addMaterial=new QPushButton(tr("Add"));controls->addWidget(addMaterial,0,0);
            removeMaterial=new QPushButton(tr("Remove"));controls->addWidget(removeMaterial,0,1);
            earlier=new QPushButton(tr("Move Up"));controls->addWidget(earlier,1,0);
            later=new QPushButton(tr("Move Down"));controls->addWidget(later,1,1);
            for(auto button:{addMaterial,removeMaterial,earlier,later})button->setAutoDefault(false);
            sequenceCount=new QLabel;ordered->addWidget(sequenceCount);
            auto hint=new QLabel(tr("Extra materials split the last shot. If there are fewer materials than shots, the last material repeats."));
            hint->setWordWrap(true);ordered->addWidget(hint);
        }
        auto right=new QVBoxLayout;body->addLayout(right);
        image=new QLabel;image->setAlignment(Qt::AlignCenter);image->setFixedSize(280,280);image->setStyleSheet("background:#111;color:#ddd;");
        right->addWidget(image);details=new QLabel;details->setAlignment(Qt::AlignCenter);right->addWidget(details);
        frames=new QSlider(Qt::Horizontal);right->addWidget(frames);frames->hide();
        if(overlay){
            auto play=new QPushButton;
            right->addWidget(play);
            materialPreview=new OverlayMaterialPreview(this,image,play,QSize(270,270),
                tr("Choose an overlay material"),tr("Missing or unsupported material"),details,frames);
        }
        right->addStretch();
        path=new QLineEdit;path->setPlaceholderText(overlay?tr("VMT path relative to materials"):tr("Texture path relative to materials"));layout->addWidget(path);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        auto reset=buttons->addButton(tr("Use Default"),QDialogButtonBox::ResetRole);reset->setAutoDefault(false);reset->setVisible(!overlay);
        layout->addWidget(buttons);ok=buttons->button(QDialogButtonBox::Ok);ok->setEnabled(false);
        delay.setSingleShot(true);delay.setInterval(140);
        connect(buttons,SIGNAL(accepted()),this,SLOT(accept()));
        connect(buttons,SIGNAL(rejected()),this,SLOT(reject()));
        connect(up,SIGNAL(clicked()),this,SLOT(up()));
        connect(effects,SIGNAL(clicked()),this,SLOT(effects()));
        connect(reset,SIGNAL(clicked()),this,SLOT(reset()));
        connect(filter,SIGNAL(textChanged(QString)),this,SLOT(populate()));
        connect(files,SIGNAL(currentTextChanged(QString)),this,SLOT(selected(QString)));
        connect(files,SIGNAL(itemDoubleClicked(QListWidgetItem*)),this,SLOT(openItem(QListWidgetItem*)));
        connect(path,SIGNAL(textChanged(QString)),this,SLOT(changed()));
        connect(&delay,SIGNAL(timeout()),this,SLOT(check()));
        if(sequence){
            connect(addMaterial,&QPushButton::clicked,this,&GoboPicker::appendMaterial);
            connect(removeMaterial,&QPushButton::clicked,this,[this]{
                auto item=sequence->takeItem(sequence->currentRow());
                if(item && !sequence->count() && value()==item->text())path->clear();
                delete item;
                updateSequence();
            });
            connect(earlier,&QPushButton::clicked,this,[this]{moveMaterial(-1);});
            connect(later,&QPushButton::clicked,this,[this]{moveMaterial(1);});
            connect(sequence,&QListWidget::currentTextChanged,this,[this](const QString &name){
                if(!name.isEmpty()){
                    path->setText(name);
                    check();
                }else updateSequence();
            });
        }
        connect(recursive,&QCheckBox::toggled,this,&GoboPicker::setListingMode);
        for(auto combo:{modFilter,folderFilter})
            connect(combo,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){populate();});
        if(!overlay)connect(frames,SIGNAL(valueChanged(int)),this,SLOT(check()));
        connect(this,&QDialog::finished,&delay,&QTimer::stop);
        path->setText(current);auto text=value();
        browse(text.isEmpty()?QString("effects/"):text.left(text.lastIndexOf('/')+1));
        // SetInitialSelection (0x123360) highlights the current asset.
        const auto leaf=text.mid(text.lastIndexOf('/')+1);
        if(!leaf.isEmpty()){
            const auto found=files->findItems(leaf,Qt::MatchFixedString);
            if(!found.isEmpty()){
                const QSignalBlocker guard(files);
                files->setCurrentItem(found.first());
                files->scrollToItem(found.first(),QAbstractItemView::PositionAtCenter);
            }
        }
        check();
    }
    QString value()const{
        auto v=QDir::fromNativeSeparators(path->text().trimmed());
        if(v.startsWith("materials/",Qt::CaseInsensitive))v.remove(0,10);
        if(v.endsWith(overlay?".vmt":".vtf",Qt::CaseInsensitive))v.chop(4);
        return v;
    }
    QStringList overlayValues()const{
        QStringList values;
        if(sequence)for(int i=0;i<sequence->count();++i)values.append(sequence->item(i)->text());
        if(overlay && values.isEmpty() && candidateValid)values.append(value());
        return values;
    }
    void accept()override{
        if(!sequence || !sequence->count())check();
        if(ok->isEnabled())QDialog::accept();
    }
    void done(int result)override{
        QSettings(HdrExport::settingsPath(),QSettings::IniFormat).setValue(objectName()+"/geometry",saveGeometry());
        QDialog::done(result);
    }
private slots:
    void populate(){
        files->clear();
        if(listingAll()){
            const int mod=modFilter->currentIndex()-1;
            const QString within=folderFilter->currentIndex()>0?folderFilter->currentText()+"/":QString();
            const QString text=filter->text();
            const auto fileIcon=style()->standardIcon(QStyle::SP_FileIcon);
            files->setUpdatesEnabled(false);
            for(const auto &a:assets){
                if(mod>=0 && a.mod!=mod)continue;
                if(!within.isEmpty() && !a.path.startsWith(within,Qt::CaseInsensitive))continue;
                if(!text.isEmpty() && !a.path.contains(text,Qt::CaseInsensitive))continue;
                files->addItem(new QListWidgetItem(fileIcon,a.path));
            }
            files->sortItems();
            files->setUpdatesEnabled(true);
            return;
        }
        for(int folders=1;folders>=0;--folders)
            for(auto it=listing.constBegin();it!=listing.constEnd();++it)
                if(int(it.value())==folders && it.key().contains(filter->text(),Qt::CaseInsensitive))
                    files->addItem(new QListWidgetItem(style()->standardIcon(folders?QStyle::SP_DirIcon:QStyle::SP_FileIcon),it.key()));
    }
    void up(){auto parent=dir;parent.chop(1);browse(parent.left(parent.lastIndexOf('/')+1));}
    void effects(){
        if(listingAll()){
            const int index=folderFilter->findText("effects",Qt::MatchFixedString);
            folderFilter->setCurrentIndex(index<0?0:index);
            return;
        }
        browse("effects/");
    }
    void reset(){path->setText("effects/gobo_radial");check();}
    void selected(QString entry){
        if(entry.isEmpty() || entry.endsWith('/'))return;
        path->setText(listingAll()?entry:dir+entry);
    }
    void openItem(QListWidgetItem *item){
        auto entry=item->text();
        if(entry.endsWith('/') && !listingAll())browse(dir+entry);
        else{
            selected(entry);
            if(sequence)appendMaterial();
            else accept();
        }
    }
    void changed(){
        ok->setEnabled(false);
        if(overlay){
            materialPreview->clear();
            candidateValid=false;
            updateSequence();
        }
        else{
            const QSignalBlocker guard(frames);
            frames->setValue(0);
        }
        delay.start();
    }
    void check(){
        delay.stop();auto name=value();
        if(overlay){
            candidateValid=materialPreview->setMaterial(name);
            if(sequence)updateSequence();
            else ok->setEnabled(candidateValid);
            return;
        }
        bool valid=QtTexturePreview(name.toUtf8(),frames->value(),this,preview);
        if(!valid){
            // CVTFPreviewPanel paints vgui/vtfnotloaded for a texture it cannot load.
            bool placeholder=false;
            {
                // preview() resizes the frame slider; keep that from re-entering check().
                const QSignalBlocker guard(frames);
                placeholder=QtTexturePreview("vgui/vtfnotloaded",0,this,preview);
            }
            if(!placeholder)image->setText(tr("No preview"));
            details->setText(tr("Missing or unsupported texture"));frames->hide();
        }
        ok->setEnabled(valid);
    }
};
#include "gobo.moc"
