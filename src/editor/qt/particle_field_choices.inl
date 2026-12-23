    // Editor hints for particle operator fields. The runtime factory catalog
    // exposes no DMXELEMENT_UNPACK_FIELD_USERDATA strings, so this table is
    // taken from the retail operator unpack lists (src/particles/*.cpp).
    // "intchoice particlefield*" fields resolve through
    // CMovieDoc::GetIntChoiceList (moviedoc.cpp:1188-1260), which lists
    // CParticleSystemMgr::GetParticleFieldName (s_pParticleFieldNames,
    // particles.cpp:3825) filtered by ATTRIBUTES_WHICH_ARE_VEC3S_MASK or
    // ATTRIBUTES_WHICH_ARE_ROTATION.
    enum ParticleFieldChoice {NoFieldChoice,AnyParticleField,ScalarParticleField,VectorParticleField,RotationParticleField};
    static int particleFieldChoice(const QByteArray &function,const QByteArray &key){
        if(key=="Inherited Field" || key=="field to read" || key=="field to write" || key=="field to init")return AnyParticleField;
        if(key=="rotation field")return RotationParticleField;
        if(key!="output field" && key!="input field" && key!="oscillation field" && key!="ramp field" &&
           key!="Scalar field" && key!="animation rate scale field")return NoFieldChoice;
        // The operators whose field uses "intchoice particlefield_vector".
        static const char *const vectors[][2]={
            {"Clamp Vector","output field"},{"Color Fade","output field"},{"Color Random","output field"},
            {"Lerp EndCap Vector","output field"},{"Lerp Initial Vector","output field"},{"Noise Vector","output field"},
            {"Normalize Vector","output field"},{"Offset Vector to Vector","input field"},{"Offset Vector to Vector","output field"},
            {"Oscillate Vector","oscillation field"},{"Oscillate Vector Simple","oscillation field"},
            {"Remap CP Velocity to Vector","output field"},{"Remap Control Point Direction to Vector","output field"},
            {"Remap Control Point to Vector","output field"},{"Remap Difference of Sequential Particle Vector to Scalar","input field"},
            {"Remap Direction to CP to Vector","output field"},{"Remap Distance to Control Point to Vector","output field"},
            {"Remap Initial Direction to CP to Vector","output field"},{"Remap Percentage Between Two Control Points to Vector","output field"},
            {"Remap Scalar to Vector","output field"},{"Remap Velocity to Vector","output field"},
            {"Rotate Vector Random","output field"},{"Vector Component Random","output field"},{"Vector Random","output field"}};
        for(const auto &entry:vectors)
            if(key==entry[1] && !QString::fromUtf8(function).compare(QLatin1String(entry[0]),Qt::CaseInsensitive))return VectorParticleField;
        return ScalarParticleField;
    }
    // Retail lists only the named fields. A stored value outside the list,
    // such as the -1 default of "field to read", stays selectable.
    static QVector<QPair<QString,int>> particleFieldChoices(int choice,int current){
        static const char *const names[24]={
            "Position","Life Duration","Position Previous","Radius","Roll","Roll Speed","Color","Alpha",
            "Creation Time","Sequence Number","Trail Length","Particle ID","Yaw","Sequence Number 1","Hitbox Index",
            "Hitbox Offset Position","Alpha Alternate","Scratch Vector","Scratch Float",nullptr,"Pitch","Normal","Glow RGB","Glow Alpha"};
        const unsigned vec3=1u<<0|1u<<2|1u<<6|1u<<15|1u<<17|1u<<21|1u<<22;
        const unsigned rotation=1u<<4|1u<<5|1u<<12|1u<<20;
        QVector<QPair<QString,int>> list;bool found=false;
        for(int i=0;i<24;++i){
            if(!names[i])continue;
            const bool vector=(vec3>>i)&1;
            if((choice==ScalarParticleField && vector) || (choice==VectorParticleField && !vector) ||
               (choice==RotationParticleField && !((rotation>>i)&1)))continue;
            list.append(qMakePair(QString::fromLatin1(names[i]),i));
            if(i==current)found=true;
        }
        if(!found)list.append(qMakePair(current<0?tr("<none>"):tr("Field %1").arg(current),current));
        return list;
    }
    static QString particleFieldLabel(int choice,int value){
        for(const auto &entry:particleFieldChoices(choice,value))if(entry.second==value)return entry.first;
        return QString::number(value);
    }
    // vmtPicker (particles.cpp:356) and mdlPicker (builtin_particle_render_ops.cpp:3315).
    enum ParticleAssetHint {NoParticleAsset,ParticleMaterialAsset,ParticleModelAsset};
    static int particleAssetHint(bool system,const QByteArray &function,const QByteArray &key){
        if(system && key=="material")return ParticleMaterialAsset;
        if(!system && key=="sequence 0 model" && !QString::fromUtf8(function).compare(QLatin1String("Render models"),Qt::CaseInsensitive))
            return ParticleModelAsset;
        return NoParticleAsset;
    }
    // CAttributeVmtPickerPanel "Select .VMT file" stores the asset path
    // relative to materials with its extension; CAttributeMDLPickerPanel
    // stores the models/ path from CMDLPickerFrame.
    QString pickParticleAsset(QWidget *owner,int hint,const QString &current){
        pause();
        if(hint==ParticleMaterialAsset){
            GoboPicker picker(owner,current,true);
            picker.setWindowTitle(tr("Select .VMT file"));
            if(picker.exec()!=QDialog::Accepted)return {};
            auto value=picker.value();
            return value.isEmpty()?value:value+".vmt";
        }
        if(hint==ParticleModelAsset){
            ModelBrowser picker(owner,settings);
            // attributemdlpickerpanel.cpp:37-47 SetInitialSelection(field text).
            picker.setInitialSelection(current);
            if(picker.exec()!=QDialog::Accepted)return {};
            return picker.path();
        }
        return {};
    }
    // "sheetsequencepicker" and "sheetsequencepicker_second" fields
    // (particles.cpp:373-374, builtin_initializers.cpp:3102-3103, 5437-5438).
    enum ParticleSheetHint {NoParticleSheet,ParticleSheetPrimary,ParticleSheetSecond};
    static int particleSheetHint(bool system,const QByteArray &function,const QByteArray &key){
        if(system)return key=="sequence_number"?ParticleSheetPrimary:key=="sequence_number 1"?ParticleSheetSecond:NoParticleSheet;
        if(key!="sequence_min" && key!="sequence_max")return NoParticleSheet;
        const auto name=QString::fromUtf8(function);
        if(!name.compare(QLatin1String("Sequence Random"),Qt::CaseInsensitive))return ParticleSheetPrimary;
        if(!name.compare(QLatin1String("Sequence Two Random"),Qt::CaseInsensitive))return ParticleSheetSecond;
        return NoParticleSheet;
    }
    // One sequence per index; flags are the SEQ_FLAG bits, or -1 for an index
    // the sheet skips. Frames hold duration,u0,v0,u1,v1.
    struct ParticleSheet {QImage image;QVector<int> flags;QVector<QVector<float>> frames;int mode=0;};
    static ParticleSheet loadParticleSheet(const QString &material){
        ParticleSheet sheet;
        const auto name=material.trimmed().toUtf8();
        if(name.isEmpty() || name.contains('\0'))return sheet;
        QtParticleSheet(name.constData(),&sheet,[](void *ctx,const unsigned char *bgra,int w,int h,int count,const int *flags,
                                                   const int *starts,const float *frames,int mode){
            auto &out=*static_cast<ParticleSheet*>(ctx);
            if(!bgra || w<1 || h<1 || count<1 || count>1024 || !flags || !starts)return;
            out.image=QImage(bgra,w,h,4*w,QImage::Format_ARGB32).copy();
            out.mode=mode;
            for(int i=0;i<count;++i){
                out.flags<<flags[i];
                QVector<float> list;
                if(frames)for(int f=starts[i]*5;f<starts[i+1]*5;++f)list<<frames[f];
                out.frames<<list;
            }
        });
        return sheet;
    }
    // CSheetSequencePanel (sheetsequencepanel.cpp): a 256 px grid with
    // ceil(sqrt(n)) columns. Each cell loops its sequence at the panel's
    // preview speed (750 samples a second over 512), numbered at the top
    // left and outlined white while hovered. With $SEQUENCE_BLEND_MODE 1 the
    // first view shows alpha and the second colour; a cell without that
    // channel shows a red x. Releasing the mouse picks the hovered cell.
    struct ParticleSheetGrid final:QWidget {
        ParticleSheet sheet;
        bool second=false;
        int hot=-1;
        QImage alpha,color;
        QElapsedTimer clock;
        QTimer tick;
        std::function<void(int)> chosen;
        ParticleSheetGrid(ParticleSheet value,bool secondView):sheet(std::move(value)),second(secondView){
            setMouseTracking(true);
            const int n=int(sheet.flags.size()),c=columns(),size=cell();
            setFixedSize(n?c*size+4:32,n?((n+c-1)/c)*size+4:32);
            if(sheet.mode&2){
                alpha=QImage(sheet.image.size(),QImage::Format_RGB32);
                color=sheet.image.convertToFormat(QImage::Format_RGB32);
                for(int y=0;y<alpha.height();++y){
                    auto src=reinterpret_cast<const QRgb*>(sheet.image.constScanLine(y));
                    auto dst=reinterpret_cast<QRgb*>(alpha.scanLine(y));
                    for(int x=0;x<alpha.width();++x){const int a=qAlpha(src[x]);dst[x]=qRgb(a,a,a);}
                }
            }
            clock.start();
            connect(&tick,&QTimer::timeout,this,[this]{update();});
            tick.start(33);
        }
        int columns()const{const int n=int(sheet.flags.size());return n?int(std::ceil(std::sqrt(double(n)))):0;}
        int cell()const{const int c=columns();return c?256/c:0;}
        bool missing(int i)const{
            const int f=sheet.flags.value(i,-1);
            if(!(sheet.mode&2) || f<0)return false;
            return second?(f&4)!=0:(f&2)!=0;
        }
        int hit(QPoint p)const{
            const int c=columns(),size=cell();
            if(!size || p.x()<2 || p.y()<2)return -1;
            const int x=(p.x()-2)/size,y=(p.y()-2)/size,i=x+y*c;
            return x<c && y<c && i<int(sheet.flags.size())?i:-1;
        }
        void mouseMoveEvent(QMouseEvent *e) override{
            const int next=hit(e->position().toPoint());
            if(next!=hot){hot=next;update();}
        }
        void leaveEvent(QEvent*) override{hot=-1;update();}
        // A release that belongs to the click which opened the menu is ignored.
        bool pressed=false;
        void mousePressEvent(QMouseEvent*) override{pressed=true;}
        void mouseReleaseEvent(QMouseEvent *e) override{
            if(!pressed)return;
            pressed=false;
            if(chosen)chosen(hit(e->position().toPoint()));
        }
        static float span(const QVector<float> &frames){
            float total=0;
            for(int f=0;f+4<frames.size();f+=5)total+=frames.at(f);
            return total;
        }
        void paintEvent(QPaintEvent*) override{
            QPainter p(this);
            p.fillRect(rect(),palette().color(QPalette::Window));
            p.setPen(Qt::black);p.drawRect(rect().adjusted(1,1,-2,-2));
            const int c=columns(),size=cell();
            if(!size)return;
            const QImage &source=(sheet.mode&2)?(second?color:alpha):sheet.image;
            // flAge = fmod(time, span of sequence 0); sample (age * 750) & 511.
            const float first=sheet.frames.isEmpty()?0.f:span(sheet.frames.first());
            const double age=first>0?std::fmod(clock.elapsed()*.001,double(first)):clock.elapsed()*.001;
            const double phase=(int(age*750.)&511)/512.;
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            QFont tiny=font();tiny.setPixelSize(qBound(7,size/4,10));p.setFont(tiny);
            for(int i=0;i<int(sheet.flags.size());++i){
                const QRect box(2+(i%c)*size,2+(i/c)*size,size,size);
                const auto &frames=sheet.frames.at(i);
                if(sheet.flags.at(i)>=0 && !missing(i) && frames.size()>=5){
                    const float total=span(frames);
                    const double when=phase*total;
                    double at=0;int f=0;
                    for(;f+9<frames.size();f+=5){at+=frames.at(f);if(at>when)break;}
                    const QRectF from(frames.at(f+1)*source.width(),frames.at(f+2)*source.height(),
                                      (frames.at(f+3)-frames.at(f+1))*source.width(),(frames.at(f+4)-frames.at(f+2))*source.height());
                    if(from.width()>0 && from.height()>0)p.drawImage(QRectF(box),source,from);
                }
                const QColor ink=i==hot?Qt::white:Qt::black;
                p.setPen(ink);p.setBrush(Qt::NoBrush);
                p.drawRect(box.adjusted(0,0,-1,-1));
                p.drawText(box.adjusted(2,1,0,0),Qt::AlignLeft|Qt::AlignTop,QString::number(i));
                if(missing(i)){p.setPen(Qt::red);p.drawText(box,Qt::AlignCenter,QStringLiteral("x"));}
            }
        }
    };
    // CAttributeSheetSequencePickerPanel: the "seq" ("sq2") menu button opens
    // the sheet of the definition's material. Returns -1 when nothing is picked.
    int pickParticleSheetSequence(QWidget *owner,QPoint global,const QString &material,bool second){
        QMenu menu(owner);
        int result=-1;
        auto sheet=loadParticleSheet(material);
        if(sheet.flags.isEmpty()){
            // CVMTPreviewToolbar::UpdateToolbarGUI shows "No Sequences".
            menu.addAction(tr("No Sequences"))->setEnabled(false);
        }else{
            auto grid=new ParticleSheetGrid(std::move(sheet),second);
            grid->setToolTip(material);
            // OnMouseReleased posts the hovered sequence, then always hides.
            grid->chosen=[&](int i){result=i;menu.close();};
            auto action=new QWidgetAction(&menu);
            action->setDefaultWidget(grid);
            menu.addAction(action);
        }
        menu.exec(global);
        return result;
    }
    // CAttributeVmtPickerPanel::OnAssetSelected (attributeassetpickerpanel.cpp
    // :28-56): picking a VMT that has sheet sequences sets "sequence_number"
    // and "sequence_number 1" to the picker's sequences. The Qt picker has no
    // sequence stepper, so both take its starting sequence, 0.
    static bool particleMaterialHasSheet(const QString &material){
        return !loadParticleSheet(material).flags.isEmpty();
    }
