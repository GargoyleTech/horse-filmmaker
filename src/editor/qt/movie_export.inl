// Floating point captures are independent of the display BGR readback.
#include <vector>
#include "sequence_codecs.inl"
// Sequence frames use retail's six-digit movie frame numbering.
#include <QtCore/QStorageInfo>

static qint64 posterBufferBytes(int w,int h,const QString &ext,bool depth,unsigned passes=0){
    return qint64(w)*h*((ext=="pfm" || ext=="exr"?12:3)+(depth?4:0)+4*Exr::channels(passes));
}
static qint64 minimumExportFrameBytes(int w,int h,const QString &suffix,bool depth,unsigned passes=0,bool half=false,bool zip=false){
    if(suffix=="exr" && zip)return 0;
    if(suffix=="exr")return qint64(w)*h*exrPixelBytes(depth,passes,half);
    const int color=suffix=="pfm"?12:suffix=="tga" || suffix=="avi"?3:0;
    return qint64(w)*h*(color+(depth?4:0)+4*Exr::channels(passes));
}
#include <QtCore/QDirIterator>
#include "jpeg_export.inl"
struct ImageSequence {
    QString prefix,suffix,audioPath;
    bool poster=false,keepTga=false;
    int dpi=0;
    // Confirmed File Exists targets (case-folded absolute paths). Each one is
    // replaced only when its new file is about to be renamed into place.
    QSet<QString> replace;
    bool replaces(const QString &file)const{
        return !replace.isEmpty() && replace.contains(QFileInfo(file).absoluteFilePath().toCaseFolded());
    }
    // Renames a finished temporary file over path. A confirmed existing file
    // is moved aside first and restored if the rename fails.
    static bool commitFile(QTemporaryFile &out,const QString &path,bool overwrite){
        if(!overwrite || !QFile::exists(path))return out.rename(path);
        QString aside=path+".sfmold";
        for(int n=1;QFile::exists(aside);++n)aside=path+QString(".sfmold%1").arg(n);
        if(!QFile::rename(path,aside))return false;
        if(!out.rename(path)){QFile::rename(aside,path);return false;}
        QFile::remove(aside);return true;
    }
    explicit ImageSequence(const QString &path,bool single,int density,bool tga=false):poster(single),dpi(density){
        QString ext=QFileInfo(path).suffix().toLower();
        // GetMovieFileExtension_277a50 writes JPEG as .jpeg; a saved or
        // typed .jpg name is still accepted.
        const bool jpeg=ext=="jpeg" || ext=="jpg";
        if(ext=="png" || ext=="tga" || jpeg || ext=="pfm" || ext=="exr"){
            keepTga=single && tga && (jpeg || ext=="png");
            suffix="."+ext;prefix=path.left(path.size()-suffix.size());
        }
    }
    bool active()const{return !suffix.isEmpty();}
    QString name(int frame)const{return prefix+(poster?QString():QString::number(frame).rightJustified(6,'0'))+suffix;}
    QString sound()const{return audioPath.isEmpty()?prefix+".wav":audioPath;}
    QString depthName(int frame)const{return prefix+(poster?QString():QString::number(frame).rightJustified(6,'0'))+"_depth.pfm";}
    // Match SFM LayoffFrame and CompositeAndLayoffFrame, including the
    // top-down D3D scanline order and little-endian scale markers.
    static QString savePFM(const QString &path,const float *data,int w,int h,bool depth,bool overwrite=false){
        if(!data)return QObject::tr("Missing floating-point image.");
        QTemporaryFile out(path+".XXXXXX");
        if(!out.open())return out.errorString();
        QByteArray header=QByteArray(depth?"Pf\n":"PF\n")+QByteArray::number(w)+" "+QByteArray::number(h)+
            (depth?"\n-1\n":"\n-1.000000\n");
        if(out.write(header)!=header.size())return out.errorString();
        const qint64 bytes=qint64(w)*h*(depth?4:12);
        if(!writeImageBytes(out,data,bytes))return out.errorString();
        if(!out.flush())return out.errorString();
        out.close();
        if(!commitFile(out,path,overwrite))return QObject::tr("Cannot save %1.\n%2").arg(path,out.errorString());
        out.setAutoRemove(false);return {};
    }
    // Scanline OpenEXR, FLOAT or HALF channels in alphabetical order.
    // RGB is the beauty image; Depth.Z is the optional depth layer.
    static QString saveEXR(const QString &path,const float *rgb,const float *depth,int w,int h,
                           unsigned mask=0,const float *passes=nullptr,bool half=false,bool zip=false,int helpers=0,bool overwrite=false){
        if(!rgb || w<=0 || h<=0)return QObject::tr("Missing floating-point image.");
        auto u32=[](QByteArray &a,quint32 v){for(int i=0;i<4;++i)a.append(char(v>>(8*i)));};
        auto str=[](QByteArray &a,const char *v){a.append(v);a.append(char(0));};
        auto attr=[&](QByteArray &a,const char *name,const char *type,const QByteArray &value){
            str(a,name);str(a,type);u32(a,quint32(value.size()));a.append(value);
        };
        QByteArray header,channels;
        u32(header,20000630);u32(header,2);
        auto channel=[&](const char *name,bool useHalf){str(channels,name);u32(channels,useHalf?1:2);channels.append(char(0));
            channels.append(3,char(0));u32(channels,1);u32(channels,1);};
        struct Plane { QByteArray name;const float *values;int stride;bool half; };
        if(mask && !passes)return QObject::tr("Missing EXR pass data.");
        std::vector<Plane> planes={{"R",rgb,3,half},{"G",rgb+1,3,half},{"B",rgb+2,3,half}};
        if(depth)planes.push_back({"Depth.Z",depth,1,false});
        for(int i=0;i<Exr::Count;++i)if(mask&Exr::bit(i)){
            const auto &layer=Exr::layers[i];
            const int stride=Exr::components(i);
            for(int c=0;c<stride;++c)
                planes.push_back({QByteArray(layer.name)+"."+layer.channels[c],passes+c,stride,half && i!=Exr::LinearDepth});
            passes+=size_t(w)*h*stride;
        }
        std::sort(planes.begin(),planes.end(),[](const Plane &a,const Plane &b){return a.name<b.name;});
        for(const auto &p:planes)channel(p.name.constData(),p.half);
        channels.append(char(0));
        attr(header,"channels","chlist",channels);
        QByteArray compression(1,char(zip?3:0));attr(header,"compression","compression",compression);
        QByteArray box;u32(box,0);u32(box,0);u32(box,quint32(w-1));u32(box,quint32(h-1));
        attr(header,"dataWindow","box2i",box);attr(header,"displayWindow","box2i",box);
        QByteArray order(1,char(0));attr(header,"lineOrder","lineOrder",order);
        QByteArray one;u32(one,0x3f800000);attr(header,"pixelAspectRatio","float",one);
        QByteArray center;u32(center,0);u32(center,0);attr(header,"screenWindowCenter","v2f",center);
        attr(header,"screenWindowWidth","float",one);header.append(char(0));
        QTemporaryFile out(path+".XXXXXX");if(!out.open())return out.errorString();
        if(out.write(header)!=header.size())return out.errorString();
        auto error=writeExrBody(out,planes,w,h,zip,helpers);
        if(!error.isEmpty())return error;
        if(!out.flush())return out.errorString();out.close();
        if(!commitFile(out,path,overwrite))return QObject::tr("Cannot save %1.\n%2").arg(path,out.errorString());
        out.setAutoRemove(false);return {};
    }
    // Existing outputs are errors. With found they are collected instead,
    // for the retail File Exists overwrite question (LayoffMovie 0x2b3100).
    QString check(int first,int stop,bool mix,bool depth=false,const ExportCuts &cuts={},QStringList *found=nullptr)const{
        QFileInfo base(prefix);
        if(base.fileName().isEmpty() || !base.absoluteDir().exists())
            return QObject::tr("Choose an existing folder and a sequence name.");
        auto exists=[&](const QString &file,const QString &error)->QString{
            if(!QFile::exists(file))return {};
            if(found){found->append(file);return {};}
            return error;
        };
        QString error;
        if(poster){
            if(keepTga && !(error=exists(prefix+".tga",QObject::tr("The additional TGA already exists.\n%1").arg(prefix+".tga"))).isEmpty())
                return error;
            if(depth && suffix!=".exr" && !(error=exists(depthName(first),QObject::tr("The depth file already exists.\n%1").arg(depthName(first)))).isEmpty())
                return error;
            return exists(name(first),QObject::tr("Choose a new poster name. The destination exists."));
        }
        if(mix && !(error=exists(sound(),QObject::tr("The audio file already exists. Choose another name or disable audio.\n%1").arg(sound()))).isEmpty())
            return error;
        if(mix && PreviewMix::frameSample(stop)-PreviewMix::frameSample(first)>(0xffffffffLL-36)/4)
            return QObject::tr("This audio mix exceeds the WAV size limit. Shorten the range or disable audio.");
        // Scan the directory once, even when the frame range spans hours.
        QStringList filters;filters<<"*"+suffix;
        if(depth && suffix!=".pfm" && suffix!=".exr")filters<<"*_depth.pfm";
        QDirIterator files(base.absolutePath(),filters,QDir::Files|QDir::Hidden|QDir::System);
        while(files.hasNext()){
            files.next();
            const QString file=files.fileName();
            if(!file.startsWith(base.fileName(),Qt::CaseInsensitive))continue;
            bool ok=false;
            bool z=depth && suffix!=".exr" && file.endsWith("_depth.pfm",Qt::CaseInsensitive);
            int n=file.mid(base.fileName().size(),file.size()-base.fileName().size()-(z?10:suffix.size())).toInt(&ok);
            if(ok && (cuts.spans.isEmpty()?(n>=first && n<stop):cuts.contains(n)) && !files.filePath().compare(QFileInfo(z?depthName(n):name(n)).absoluteFilePath(),Qt::CaseInsensitive) &&
               !(error=exists(files.filePath(),QObject::tr("A frame in this range already exists. Choose another name or range.\n%1").arg(files.filePath()))).isEmpty())
                return error;
        }
        return {};
    }
    QString save(const unsigned char *bgr,int w,int h,int frame,int compression=1)const{
        if(keepTga){
            ImageSequence tga(prefix+".tga",true,dpi);tga.replace=replace;
            auto error=tga.save(bgr,w,h,frame);
            if(!error.isEmpty())return error;
        }
        const QString dest=name(frame);
        QTemporaryFile out(dest+".XXXXXX");
        if(!out.open())return out.errorString();
        if(suffix==".tga"){
            // Uncompressed true color, origin at the upper left.
            const auto header=ClipThumbnail::header(w,h);
            qint64 bytes=qint64(w)*h*3;
            if(out.write(header)!=18 || !writeImageBytes(out,bgr,bytes))return out.errorString();
        }else if(suffix==".jpeg" || suffix==".jpg" || (poster && suffix==".png")){
            const auto temporary=out.fileName();
            out.close();
            if(!encodeWicImage(temporary,bgr,w,h,poster?dpi:0,suffix==".png"))return QObject::tr("Windows could not encode the %1 image.").arg(suffix.mid(1).toUpper());
        }else{
            auto error=writeSequencePng(out,bgr,w,h,compression);
            if(!error.isEmpty())return error;
        }
        if(out.isOpen()){
            if(!out.flush())return out.errorString();
            out.close();
        }
        if(!commitFile(out,dest,replaces(dest)))return QObject::tr("Could not save frame %1.\n%2").arg(dest,out.errorString());
        out.setAutoRemove(false);
        return {};
    }
};
// Both eyes share the same profile. AVI keeps the original BGR samples.
#include "movie_encoding.inl"
#include "hdr_export.inl"
#include "../abi/export_team.h"
#include "movie_recovery.inl"
#include "sequence_queue.inl"
#include "video_pipe.inl"
// OnLayoffFirstFrame header values. The export dialog arms the journal around
// its beginMovie call, so batch renders and other callers never write one.
// Sample counts follow retail: 1 when the effect is off, -1 for per-camera.
static bool layoffJournalArmed=false;
static int layoffJournalBlur=1,layoffJournalDof=1;
// Outputs the user agreed to overwrite (File Exists, LayoffMovie 0x2b3100).
// Armed like the journal; each one is replaced when its new file is written.
static QStringList layoffOverwrite;
// GetSessionShowShotIDOverlay for the next layoff: 0 or 1 from the export
// dialog, or -1 to read renderSettings showShotIDOverlay from the loaded
// session (batch renders). The HDR 3 worker receives the editor's value
// in its request (HdrExport::Request::shotOverlay).
static int layoffShotOverlay=-1;
static bool sessionShotOverlay(){
    if(s.basis.isEmpty())return false;
    try{
        dmx::Document src(dmx::Bytes(s.basis.begin(),s.basis.end()));
        const int settings=src[0].ref("settings");
        const int render=settings>0?src[settings].ref("renderSettings"):-1;
        if(render<=0)return false;
        auto f=src[render].find("showShotIDOverlay");
        return f && f->kind==4 && src.number(*f)!=0;
    }catch(const std::exception &){return false;}
}
// LayoffFrame (layoffframe.cpp:315-340) paints the shot name at top centre
// and the global and shot times at the lower corners, in white bold
// Courier 24, into each eye's layoff buffer before it is written. The
// labels match the viewport overlay. Float outputs blend toward 1.0, the
// display white of the extended sRGB buffers.
struct ShotOverlay {
    QImage mask;
    std::vector<unsigned char> bytes;
    std::vector<float> floats;
    // A pipelined readback of frame N is written after QtScene has already
    // reported frame N+1, so the queued frame's shot is kept here.
    int queuedFrame=-1,queuedShotId=-1,queuedShotTicks=0;
    QString queuedShot;
    void queue(int frame){
        queuedFrame=frame;queuedShotId=s.shotId;queuedShotTicks=s.shotTicks;queuedShot=s.shot;
    }
    QRect paint(int w,int h,int frame){
        if(mask.size()!=QSize(w,h))mask=QImage(w,h,QImage::Format_ARGB32_Premultiplied);
        if(mask.isNull())return {};
        mask.fill(Qt::transparent);
        QPainter p(&mask);
        p.setFont(QFont("Courier",24,QFont::Bold,false));
        p.setPen(Qt::white);
        const bool queued=queuedFrame==frame;
        const int shotId=queued?queuedShotId:s.shotId,shotTicks=queued?queuedShotTicks:s.shotTicks;
        const QString &shot=queued?queuedShot:s.shot;
        const QString name=shotId==-1 || shot.isEmpty()?QStringLiteral("<NO SHOT FOUND>"):shot;
        const QString global=s.fps>0?s.time(frame):QString();
        const QString local=shotId!=-1 && s.fps>0?TimeDisplay::format(shotTicks,s.fps,TimeDisplay::globalMode):global;
        const QFontMetrics metrics=p.fontMetrics();
        QRect dirty;
        auto draw=[&](const QString &text,int x,int y){
            const QRect box=metrics.boundingRect(text);
            p.drawText(QPoint(x,y),text);
            dirty|=box.translated(x,y).adjusted(-2,-2,2,2);
        };
        const QRect nameBox=metrics.boundingRect(name);
        draw(name,(w-nameBox.width())/2,10-nameBox.top());
        const QRect globalBox=metrics.boundingRect(global);
        draw(global,10,h-globalBox.bottom()-10);
        const QRect localBox=metrics.boundingRect(local);
        draw(local,w-localBox.width()-10,h-localBox.bottom()-10);
        p.end();
        return dirty&QRect(0,0,w,h);
    }
    // Returns a painted copy of one eye's colour, or the input on failure.
    const unsigned char *apply(const unsigned char *src,int w,int h,int frame){
        if(!src || w<=0 || h<=0)return src;
        const QRect r=paint(w,h,frame);
        try{bytes.assign(src,src+size_t(3)*w*h);}catch(const std::bad_alloc &){return src;}
        for(int y=r.top();y<=r.bottom();++y){
            auto line=reinterpret_cast<const QRgb*>(mask.constScanLine(y));
            auto out=bytes.data()+(size_t(y)*w+r.left())*3;
            for(int x=r.left();x<=r.right();++x,out+=3){
                const int a=qAlpha(line[x]);
                if(a)for(int c=0;c<3;++c)out[c]=uchar(out[c]+((255-out[c])*a+127)/255);
            }
        }
        return bytes.data();
    }
    const float *apply(const float *rgb,int w,int h,int frame){
        if(!rgb || w<=0 || h<=0)return rgb;
        const QRect r=paint(w,h,frame);
        try{floats.assign(rgb,rgb+size_t(3)*w*h);}catch(const std::bad_alloc &){return rgb;}
        for(int y=r.top();y<=r.bottom();++y){
            auto line=reinterpret_cast<const QRgb*>(mask.constScanLine(y));
            auto out=floats.data()+(size_t(y)*w+r.left())*3;
            for(int x=r.left();x<=r.right();++x,out+=3){
                const float a=qAlpha(line[x])/255.f;
                if(a>0)for(int c=0;c<3;++c)out[c]+=(1.f-out[c])*a;
            }
        }
        return floats.data();
    }
};
// CQtMovieLayoffProgress (movielayoffprogress_ctor.cpp 0x14f9d0,
// movielayoffprogress.cpp 0x14f7a0..0x14f860) and CQPosterLayoffProgress
// (posterprogress_ctor.cpp 0x157910, posterprogressimage.cpp 0x157510).
// The detail line above Cancel is an x64 extension (frame, pass, file).
class LayoffProgress:public QDialog {
    struct Area:public QWidget {
        QImage image;
        int tilesX=0,tilesY=0,current=0;
        bool tiles=false,rendering=false;
        void paintEvent(QPaintEvent *)override{
            QPainter painter(this);
            if(!image.isNull())painter.drawImage(rect(),image);
            if(!tiles || tilesX<1 || tilesY<1)return;
            const int tw=int(float(width())/tilesX),th=int(float(height())/tilesY);
            int n=1;
            for(int y=0;y<tilesY;++y)for(int x=0;x<tilesX;++x,++n){
                const QRect cell(x*tw,y*th,tw,th);
                if(n<current)painter.fillRect(cell,QColor(255,255,255,0x20));
                else if(rendering)painter.fillRect(cell,QColor(255,255,255,n==current?0x60:0x40));
            }
        }
    };
    Area *area;
    QProgressBar *bar;
    QLabel *text,*detail;
    QPushButton *cancelButton;
    QElapsedTimer clock;
    double base=0;
    bool canceled=false;
public:
    const bool poster;
    LayoffProgress(QWidget *owner,bool tiles,int w,int h):
        QDialog(owner,Qt::Tool|Qt::WindowTitleHint|Qt::CustomizeWindowHint),poster(tiles){
        setWindowTitle(poster?QObject::tr("Exporting Poster..."):QObject::tr("Movie Layoff Progress"));
        area=new Area;area->tiles=poster;
        if(poster)area->setFixedSize(640,360);
        else{
            // The preview is the movie size, scaled down to fit the screen.
            if(w<=0 || h<=0){w=1280;h=720;}
            auto screen=owner && owner->screen()?owner->screen():QGuiApplication::primaryScreen();
            const QSize space=screen?screen->availableGeometry().size():QSize(1920,1080);
            const int totalW=w+20,totalH=h+60;
            if(totalW>space.width() || totalH>space.height()){
                const float scale=qMin(float(space.width())/totalW,float(space.height())/totalH);
                w=int(std::floor(totalW*scale))-20;h=int(std::floor(totalH*scale))-60;
            }
            area->setFixedSize(qMax(16,w),qMax(16,h));
        }
        bar=new QProgressBar;
        bar->setRange(0,poster?0:100);
        text=new QLabel(poster?QString():QObject::tr("Time Remaining: -"));
        text->setAlignment(Qt::AlignHCenter);
        detail=new QLabel;
        detail->setAlignment(Qt::AlignHCenter);
        cancelButton=new QPushButton(QObject::tr("Cancel"));
        auto layout=new QVBoxLayout(this);
        layout->setSizeConstraint(QLayout::SetFixedSize);
        layout->addWidget(area);
        layout->addSpacing(5);
        layout->addWidget(bar);
        layout->addWidget(text);
        layout->addWidget(detail);
        layout->addWidget(cancelButton);
        QObject::connect(cancelButton,&QPushButton::clicked,this,[this]{reject();});
        if(poster)text->setText(QObject::tr("Prepare rendering poster..."));
        clock.start();
    }
    // Retail reject ends the layoff. The writer closes the dialog.
    void reject()override{canceled=true;cancelButton->setEnabled(false);}
    bool wasCanceled()const{return canceled;}
    void setDetail(const QString &value){detail->setText(value);}
    // ConvertPoster_291650 (convertposter_291650.cpp:146-155): before the
    // PNG or JPEG encode, Cancel is disabled and the status reads "Convert to
    // png ..." with the lowercase extension. Retail pumps events here; a
    // synchronous repaint shows it without re-entering the render pump.
    void setConverting(const QString &ext){
        cancelButton->setEnabled(false);
        text->setText(QString("Convert to %1 ...").arg(ext.toLower()));
        text->repaint();cancelButton->repaint();
    }
    // PosterLayoffStep_2aeee0 (posterlayoffstep_2aeee0.cpp:325-346): Cancel
    // is disabled under "Writing to file ..." while a tile goes to the TGA,
    // then re-enabled under "Preparing next tile ...". A pressed Cancel stays
    // disabled. A synchronous repaint shows the text without event pumping.
    void setPosterStatus(const QString &value,bool cancelable){
        cancelButton->setEnabled(cancelable && !canceled);
        text->setText(value);
        text->repaint();cancelButton->repaint();
    }
    // Resumed frames are not part of the measured rate.
    void beginTiming(double done){base=done;clock.restart();}
    // UpdateProgress_14f860: elapsed*(1-p)/p, minutes above 60 seconds and
    // hours above 60 minutes, one decimal below 10.
    void updateProgress(double done,double total){
        if(poster || total<=0)return;
        const double percent=qBound(0.0,done/total,1.0);
        const double measured=total>base?qBound(0.0,(done-base)/(total-base),1.0):0;
        double remaining=measured>0?clock.elapsed()/1000.0*(1-measured)/measured:0;
        const char *units="seconds";
        if(remaining>60){
            remaining/=60;units="minutes";
            if(remaining>60){remaining/=60;units="hours";}
        }
        if(remaining<0)remaining=0;
        const double progress=qMin(100.0,percent*100);
        // Nothing is measured until a frame after beginTiming finishes.
        if(progress>0.007 && measured>0)
            text->setText(QString::asprintf(remaining<10?"Time Remaining: %2.1f %s":"Time Remaining: %3.0f %s",remaining,units));
        bar->setValue(int(progress));
    }
    // SetImage_14f7a0 and UpdateImage_157850 draw the frame stretched over
    // the image area. Sample straight to the area size; frames can be huge.
    void setImage(const QImage &image){
        if(image.isNull())return;
        area->image=image.scaled(area->size(),Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        area->update();
    }
    void setFrame(const unsigned char *bgr,const float *rgb,int w,int h){
        if((!bgr && !rgb) || w<=0 || h<=0)return;
        const int tw=area->width(),th=area->height();
        QImage out(tw,th,QImage::Format_RGB888);
        for(int y=0;y<th;++y){
            const size_t sy=size_t(qMin(h-1,int((y+.5)*h/th)));
            auto line=out.scanLine(y);
            for(int x=0;x<tw;++x,line+=3){
                const size_t i=3*(sy*w+size_t(qMin(w-1,int((x+.5)*w/tw))));
                if(bgr){line[0]=bgr[i+2];line[1]=bgr[i+1];line[2]=bgr[i];}
                else for(int c=0;c<3;++c){
                    const float v=rgb[i+c];
                    line[c]=uchar(v>0?(v<1?v*255+.5f:255):0);
                }
            }
        }
        area->image=out;area->update();
    }
    // UpdateProgress_1576e0 and the PosterLayoffStep "Rendering %1 of %2
    // tiles." status. Tiles before the current one are done.
    void setTiles(int x,int y,int done,int count){
        area->tilesX=x;area->tilesY=y;
        area->current=qMin(done+1,count+1);
        area->rendering=done<count;
        bar->setRange(0,count);bar->setValue(done);
        text->setText(QObject::tr("Rendering %1 of %2 tiles.").arg(done).arg(count));
        area->update();
    }
    // The x64 canvas reports tile and pass progress combined; the tile
    // layout follows the output aspect, using 16:9 render targets.
    static QSize tileGrid(int count,int w,int h){
        QSize best(qMax(1,count),1);
        double score=1e30;
        for(int x=1;x<=count;++x)if(count%x==0){
            const int y=count/x;
            const double aspect=(double(qMax(1,w))/x)/(double(qMax(1,h))/y);
            const double d=qAbs(std::log(aspect*9/16));
            if(d<score){score=d;best=QSize(x,y);}
        }
        return best;
    }
};
class MovieWriter {
    friend class MovieExport;
protected:
    ImageSequence sequence;
    SequenceQueue images;
    QString drainImage(){return images.drain();}
    // Confirmed File Exists targets, case-folded absolute paths.
    QSet<QString> overwrite;
    static QString outputKey(const QString &file){return QFileInfo(file).absoluteFilePath().toCaseFolded();}
    bool replaces(const QString &file)const{return !overwrite.isEmpty() && overwrite.contains(outputKey(file));}
    // Removes a confirmed target just before its replacement is written.
    QString clearTarget(const QString &file)const{
        if(!replaces(file) || !QFile::exists(file) || QFile::remove(file))return {};
        return QObject::tr("Cannot overwrite %1.").arg(QDir::toNativeSeparators(file));
    }
    // Moves a confirmed target aside so it can be restored if its
    // replacement cannot be put in place. aside is empty when nothing moved.
    QString setAside(const QString &file,QString &aside)const{
        aside.clear();
        if(!replaces(file) || !QFile::exists(file))return {};
        QString name=file+".sfmold";
        for(int n=1;QFile::exists(name);++n)name=file+QString(".sfmold%1").arg(n);
        if(!QFile::rename(file,name))return QObject::tr("Cannot overwrite %1.").arg(QDir::toNativeSeparators(file));
        aside=name;return {};
    }
    QString checkSequence()const{
        if(overwrite.isEmpty())return sequence.check(first,stop,mix,depth,cuts);
        QStringList found;
        QString error=sequence.check(first,stop,mix,depth,cuts,&found);
        if(error.isEmpty())for(const auto &file:found)if(!replaces(file))
            return QObject::tr("An output file already exists.\n%1").arg(QDir::toNativeSeparators(file));
        return error;
    }
    // Confirmed frame, TGA and depth targets are replaced by the queue's save
    // step (ImageSequence::replace), just as each new file is renamed in.
    QString writeImage(const unsigned char *data,const float *rgb,const float *z,int w,int h,int frame,const float *passes){
        auto result=images.submit(sequence,encoding,w,h,frame,passMask(),floatColor()?nullptr:data,
                                  floatColor()?rgb:nullptr,depth?z:nullptr,passMask()?passes:nullptr);
        return result.isEmpty() && next+1==stop?drainImage():result;
    }
    // Retail per-frame journal row, appended after each laid-off frame.
    LayoffJournal journal;
    bool journaled=false;
    int journalSamples=1;
    void journalFrame(int frame){
        if(!journal.active)return;
        const int perStep=qMax(1,layoffJournalDof);
        journal.frame(frame,s.shot,QFileInfo(s.map).completeBaseName(),perStep,qMax(perStep,journalSamples));
        journalSamples=1;
    }
    MovieEncoding encoding;
    std::unique_ptr<AsyncVideoPipe> encoder{new AsyncVideoPipe};
    // An export that is shared with helper processes. Each process has one
    // segment, a run of whole shots, from partStart up to stop.
    std::unique_ptr<ExportTeam> team;
    int segment=-1,partStart=0,exportEnd=0,recovered=0;
    // Encoders of finished segments. The next segment does not wait for them.
    struct Closing {
        std::unique_ptr<AsyncVideoPipe> pipe;
        QString file,error;
        int segment=0,frames=0;
        std::atomic<bool> done{false};
        std::thread thread;
    };
    std::vector<std::unique_ptr<Closing>> closing;
    void endSegment(){
        if(segment<0)return;
        if(temp.isEmpty() || next<=partStart){team->giveUp(segment);segment=-1;return;}
        closing.push_back(std::make_unique<Closing>());
        auto *part=closing.back().get();
        part->pipe=std::move(encoder);encoder.reset(new AsyncVideoPipe);
        part->file=temp;temp.clear();
        part->segment=segment;part->frames=next-partStart;segment=-1;
        part->thread=std::thread([part,crew=team.get()]{
            part->error=part->pipe->close(part->frames,part->file);
            // A canceled export keeps what there is. After a failure another
            // process has to render the whole segment.
            const bool whole=part->frames==crew->board->segment[part->segment].count;
            if(part->error.isEmpty() && (whole || crew->cancelled()))crew->finish(part->segment,part->frames);
            else crew->giveUp(part->segment);
            part->done=true;
        });
    }
    QString finishParts(bool wait){
        QString error;
        for(size_t i=0;i<closing.size();){
            auto &part=*closing[i];
            if(!wait && !part.done){++i;continue;}
            part.thread.join();
            if(error.isEmpty())error=part.error;
            closing.erase(closing.begin()+i);
        }
        return error;
    }
    int framesDone()const{return team?recovered+team->written():next-first;}
    int framesTotal()const{return (team?exportEnd:stop)-first;}
    QTemporaryFile pcm;
    QElapsedTimer last,uiClock;
    QString temp;
    int width=0,height=0;
    bool mix=false;
    LayoffProgress *dialog=0;
    QSize grid;
    int gridCount=0;
    QString start(int w,int h){
        if(QFile::exists(path) && !replaces(path))return QObject::tr("Choose a new movie name. The destination exists.");
        const MovieCodec &profile=*encoding.codec;
        // rawvideo takes odd sizes, as retail AVI does; see MovieCodec::align.
        if(w<=0 || h<=0 || w%profile.align || h%profile.align)
            return profile.align==2?QObject::tr("Movie export needs even frame dimensions."):
                QObject::tr("%1 needs frame dimensions that are multiples of %2.").arg(QString::fromLatin1(profile.label)).arg(profile.align);
        if(w>profile.limit || h>profile.limit)
            return QObject::tr("%1 supports frames up to %2 pixels on a side.").arg(QString::fromLatin1(profile.label)).arg(profile.limit);
        width=w;height=h;
        temp=team?recovery.segmentPart(team->board->serial+segment+1,partStart-first):recovery.beginPart();
        QStringList args;
        args<<"-nostdin"<<"-hide_banner"<<"-loglevel"<<"error"<<"-xerror"<<"-n"<<"-nostats"<<"-progress"<<"pipe:1"
            <<"-f"<<"rawvideo"<<"-pixel_format"<<(encoding.hdr()?"gbrpf32le":"bgr24")<<"-video_size"<<QString("%1x%2").arg(w).arg(h)
            <<"-framerate"<<QString::number(s.fps,'g',10)<<"-i"<<"pipe:0";
        args<<"-map"<<"0:v:0"<<"-c:v"<<profile.encoder;
        args<<encoding.videoArgs();
        args<<temp;
        return encoder->start(soundEncoder(),args,w,h,encoding.hdr());
    }
    MovieRecovery recovery;
    QString closeVideo(){
        if(temp.isEmpty())return {};
        const auto file=temp;temp.clear();
        QString err=encoder->close(next-first-recovery.size(),file);
        if(!err.isEmpty())return err;
        recovery.finishPart(next-first-recovery.size());
        return {};
    }
    QString assembleVideo(){
        const auto &profile=*encoding.codec;
        const bool avi=QString(profile.suffix)=="avi",vp9=QString(profile.id)=="vp9";
        QStringList args;
        if(mix){
            if(!pcm.open())return pcm.errorString();
            short block[2*PreviewMix::Frames];
            qint64 end=PreviewMix::frameSample(first+recovery.size());
            for(qint64 at=PreviewMix::frameSample(first);at<end;at+=PreviewMix::Frames){
                int n=int(qMin<qint64>(PreviewMix::Frames,end-at));
                cuts.render(block,at,n);
                if(pcm.write((const char*)block,n*4)!=n*4)return pcm.errorString();
            }
            if(!pcm.flush())return pcm.errorString();
            pcm.close();
            args<<"-f"<<"s16le"<<"-ar"<<"44100"<<"-ac"<<"2"<<"-i"<<pcm.fileName()
                <<"-map"<<"1:a:0"<<"-c:a";
            if(avi)args<<"pcm_s16le";
            else args<<(vp9?"libopus":"aac")<<"-b:a"<<"192k"<<"-ar"<<"48000";
        }
        return recovery.assemble(args,profile.x265());
    }
public:
    ExportCuts cuts;
    // resume is where finishMovie leaves the playhead. Retail LayoffMovie
    // (layoffposter.cpp:320) saves no prior time and EndLayoff_2b5190 restores
    // none, so the head stays on the last laid-off frame; submit advances it.
    int first,stop,next,resume;
    int pendingReadback=-1;
    QString path;
    bool batch;
    int outputWidth,outputHeight;
    bool depth;
    bool imageSequence()const{return sequence.active() && !sequence.poster;}
    bool isPoster()const{return sequence.poster;}
    unsigned passMask()const{return sequence.suffix==".exr"?encoding.exrPasses:0;}
    bool floatColor()const{return sequence.active()?sequence.suffix==".pfm" || sequence.suffix==".exr":encoding.hdr();}
    QString encodingName()const{
        if(sequence.active())return sequence.suffix.mid(1).toUpper();
        return encoding.codec?QString::fromLatin1(encoding.codec->label):QObject::tr("unknown codec");
    }
    MovieWriter(QWidget *owner,const QString &to,int begin,int end,bool audio,bool unattended,
                int w,int h,bool poster,int dpi,bool writeDepth,MovieEncoding options):
        sequence(to,poster,dpi,options.keepTga),encoding(options),mix(audio && !poster),first(begin),stop(end),next(begin),resume(s.frame),path(to),
        batch(unattended),outputWidth(w),outputHeight(h),depth(writeDepth){
        journaled=layoffJournalArmed && !batch && !poster;
        for(const auto &file:layoffOverwrite)overwrite.insert(outputKey(file));
        sequence.replace=overwrite;
        if(!batch){
            dialog=new LayoffProgress(owner,poster,w,h);
            if(!poster)dialog->setDetail(QObject::tr("Preparing movie..."));
            dialog->setWindowModality(Qt::WindowModal);dialog->show();
        }
        last.start();
        uiClock.start();
    }
    ~MovieWriter(){
        drainImage();
        delete dialog;
        if(team){endSegment();finishParts(true);}
        else closeVideo();
    }
    QString checkOutput()const{
        if(sequence.active())return checkSequence();
        if(QFile::exists(path) && !replaces(path))return QObject::tr("The destination already exists. Choose a new movie name.");
        return {};
    }
    bool cancelled()const{return HdrExport::cancelled || (dialog && dialog->wasCanceled()) || (team && team->cancelled());}
    void sample(int pass,int total){
        last.restart();
        if(team)team->beat();
        journalSamples=qMax(journalSamples,total);
        if(!dialog)return;
        // A poster tile boundary is always shown, for its retail status text.
        const bool tileDone=sequence.poster && posterSampled && refinementPasses>1 && pass%refinementPasses==0;
        if(pass>1 && pass<total && !tileDone && uiClock.elapsed()<100)return;
        uiClock.restart();
        if(sequence.poster){
            // total is tiles * per-tile passes; QtRenderStatus supplies the latter.
            // A value reported before the first tile can still be the viewport's,
            // so the grid waits for the status that follows the poster's start.
            if(!posterSampled){posterSampled=true;refinementPasses=0;}
            if(refinementPasses<1){
                dialog->setDetail(QObject::tr("%1 x %2    Pass %3 of %4").arg(outputWidth).arg(outputHeight).arg(pass).arg(total));
                return;
            }
            const int passes=refinementPasses>1 && total%refinementPasses==0?refinementPasses:1;
            const int count=qMax(1,total/passes);
            if(count!=gridCount){gridCount=count;grid=LayoffProgress::tileGrid(count,outputWidth,outputHeight);}
            dialog->setTiles(grid.width(),grid.height(),qBound(0,pass/passes,count),count);
            // The x64 canvas writes the whole poster once, after the last
            // tile; between tiles retail reads "Preparing next tile ...".
            if(passes>1 && pass%passes==0 && pass>0 && pass<total)dialog->setPosterStatus(QString("Preparing next tile ..."),true);
            dialog->setDetail(QObject::tr("%1 x %2    Pass %3 of %4").arg(outputWidth).arg(outputHeight).arg(pass).arg(total));
        }else{
            dialog->setDetail(QObject::tr("Frame %1 of %2    Pass %3 of %4").arg(framesDone()+1).arg(framesTotal()).arg(pass).arg(total));
            dialog->updateProgress(framesDone()+double(qMax(0,pass-1))/qMax(1,total),framesTotal());
        }
    }
    // Per-tile refinement passes, from QtRenderStatus during a poster.
    int refinementPasses=0;
    bool posterSampled=false;
    void showPreview(const QImage &image){if(dialog)dialog->setImage(image);}
    bool stalled()const{return last.elapsed()>90000;}
    // A shot's level loaded between two frames: not a stalled renderer.
    void waitedForLevel(){last.restart();}
    QString submit(const unsigned char *data,int w,int h,int frame,const float *rgb=nullptr,const float *z=nullptr,const float *passes=nullptr){
        if((outputWidth || outputHeight) && (w!=outputWidth || h!=outputHeight))
            return QObject::tr("The renderer did not deliver the requested output size.");
        if(sequence.poster && !sequence.active())return QObject::tr("Unsupported poster format.");
        if(frame!=cuts.source(next))return QObject::tr("The renderer returned an unexpected frame.");
        if(sequence.active()){
            if(next==first){
                QString error=checkSequence();
                if(!error.isEmpty())return error;
                width=w;height=h;
            }
            if((floatColor()?!rgb:!data) || (depth && !z) || w!=width || h!=height || w<=0 || h<=0 || w>65535 || h>65535)
                return QObject::tr("Invalid image sequence frame size.");
            if(sequence.poster && dialog && !cancelled() && (sequence.suffix==".png" || sequence.suffix==".jpeg" || sequence.suffix==".jpg"))
                dialog->setConverting(sequence.suffix==".png"?QString("png"):QString("jpeg"));
            else if(sequence.poster && dialog && !cancelled())dialog->setPosterStatus(QString("Writing to file ..."),false);
            QString error=writeImage(data,rgb,z,w,h,frame,passes);
            if(!error.isEmpty())return error;
            ++next;last.restart();resume=frame;
            journalFrame(frame);
            if(dialog && (next==stop || next==first+1 || uiClock.elapsed()>=100)){
                uiClock.restart();
                dialog->setDetail(QObject::tr("Frame %1 of %2\n%3").arg(next-first).arg(stop-first).arg(sequence.name(frame)));
                if(sequence.poster){
                    // Each later tile follows a render status, so a poster
                    // that never drew its grid had a single tile.
                    if(!gridCount){gridCount=1;grid=QSize(1,1);}
                    dialog->setTiles(grid.width(),grid.height(),gridCount,gridCount);
                }else{
                    dialog->setFrame(floatColor()?nullptr:data,floatColor()?rgb:nullptr,w,h);
                    dialog->updateProgress(next-first,stop-first);
                }
            }
            if(next==stop && !cancelled()){
                path=sequence.name(first);
                if(mix){
                    if(dialog)dialog->setDetail(QObject::tr("Writing audio mix..."));
                    error=clearTarget(sequence.sound());
                    if(error.isEmpty())error=writeSoundMix(sequence.sound(),first,stop,nullptr,nullptr,-1,&cuts);
                    if(!error.isEmpty())return QObject::tr("All frames were saved. The WAV could not be written.\n%1").arg(error);
                }
            }
            return {};
        }
        if(temp.isEmpty()){
            QString err=start(w,h);if(!err.isEmpty())return err;
        }
        if(width!=w || height!=h)return QObject::tr("Frame dimensions changed during export.");
        if(encoding.hdr()?!rgb:!data)return QObject::tr("Missing video frame data.");
        QString err=encoder->submit(data,rgb,w,h);
        if(!err.isEmpty())return err;
        ++next;last.restart();resume=frame;
        if(team){team->board->segment[segment].written=next-partStart;team->beat();}
        else journalFrame(frame);
        if(dialog && (next==stop || next==first+1 || uiClock.elapsed()>=100)){
            uiClock.restart();
            dialog->setDetail(QObject::tr("Frame %1 of %2").arg(framesDone()).arg(framesTotal()));
            dialog->setFrame(encoding.hdr()?nullptr:data,encoding.hdr()?rgb:nullptr,w,h);
            dialog->updateProgress(framesDone(),framesTotal());
        }
        return {};
    }
};

// A MovieWriter owns a single stream or sequence. In separate-files mode
// both eyes have their own encoder, but the timeline advances once per pair.
class MovieExport:public MovieWriter {
    QScopedPointer<MovieWriter> partner;
    QByteArray pair;
    std::vector<float> colors,depths,stereoPasses;
    bool haveLeft=false;
    static QString side(const QString &to,const char *eye){
        const QFileInfo info(to);
        return info.absoluteDir().filePath(QString(eye)+"/"+info.fileName());
    }
    QString checkDiskSpace()const{
        struct Space {QStorageInfo volume;qint64 required=0;};
        QMap<QString,Space> volumes;
        auto reserve=[&](const QString &folder,qint64 bytes){
            if(bytes<=0)return;
            const auto canonical=QDir(folder).canonicalPath();
            if(canonical.isEmpty())return;
            const QStorageInfo volume(canonical);
            if(!volume.isValid() || !volume.isReady() || volume.bytesAvailable()<0)return;
            auto &space=volumes[volume.rootPath().toLower()];
            space.volume=volume;space.required+=bytes;
        };
        const int w=outputWidth?outputWidth:1280,h=outputHeight?outputHeight:720;
        const auto suffix=QFileInfo(path).suffix().toLower();
        // Only rawvideo (AVI or MOV) has a predictable size; Cinepak compresses.
        const bool raw=!sequence.active() && encoding.codec && encoding.codec->raw();
        const QString sizeKey=sequence.active()?suffix:raw?QString("avi"):QString();
        const qint64 frameBytes=minimumExportFrameBytes(w,h,sizeKey,depth,passMask(),encoding.exrHalf,encoding.exrZip)*qint64(stop-first);
        const qint64 samples=mix?PreviewMix::frameSample(stop)-PreviewMix::frameSample(first):0;
        const qint64 audio=samples*4;
        // Existing raw frames already occupy space. Reserve the unrendered
        // tail plus one complete copy for the final stream-copy pass.
        const auto required=frameBytes+(sequence.keepTga?qint64(w)*h*3+18:0)+(raw?qint64(w)*h*3*(stop-next)+audio:0);
        reserve(QFileInfo(path).absolutePath(),required);
        if(partner)reserve(QFileInfo(partner->path).absolutePath(),required);
        if(sequence.active())reserve(QFileInfo(sequence.sound()).absolutePath(),audio?audio+44:0);
        else reserve(QDir::tempPath(),audio*(partner?2:1));
        const QLocale locale;
        for(const auto &space:volumes)if(space.required>space.volume.bytesAvailable())
            return QObject::tr("The export needs at least %1 on %2. Only %3 is available.")
                .arg(locale.formattedDataSize(space.required),QDir::toNativeSeparators(space.volume.rootPath()),
                     locale.formattedDataSize(space.volume.bytesAvailable()));
        return {};
    }
    ShotOverlay overlay;
public:
    int layout,eyeWidth;
    // Posters use the poster layoff, which draws no shot ID overlay.
    const bool shotOverlay;
    MovieExport(QWidget *owner,const QString &to,int begin,int end,bool audio,bool unattended,
                int w,int h,bool poster,int dpi,int mode,bool writeDepth,MovieEncoding options):
        MovieWriter(owner,mode==1?side(to,"left"):to,begin,end,audio,unattended,mode==2?2*w:w,h,poster,dpi,writeDepth,options),
        layout(mode),eyeWidth(w),shotOverlay(!poster && (layoffShotOverlay>=0?layoffShotOverlay!=0:sessionShotOverlay())){
        journalBase=to.left(to.size()-QFileInfo(to).suffix().size()-(QFileInfo(to).suffix().isEmpty()?0:1));
        if(layout==1){
            partner.reset(new MovieWriter(nullptr,side(to,"right"),begin,end,audio && !sequence.active(),true,w,h,false,0,writeDepth,options));
            if(sequence.active())sequence.audioPath=ImageSequence(to,false,0).sound();
        }
    }
    void setCuts(const ExportCuts &selection){
        cuts=selection;if(partner)partner->cuts=selection;
    }
    // QtQueueResolved sets pendingReadback and samples at once, while the
    // scene still describes the queued frame; later samples keep that shot.
    void sample(int pass,int total){
        if(pendingReadback>=0 && overlay.queuedFrame!=pendingReadback)overlay.queue(pendingReadback);
        MovieWriter::sample(pass,total);
    }
#include "export_segments.inl"
    bool declined=false;
    QString retainedFolder;
    // InitJournalFilename 0x10275cd0 takes the movie name without its
    // extension; the stereo root name, not the eye folder, is the base.
    QString journalBase;
    // OnLayoffFirstFrame 0x102a7700 writes the header as layoff starts.
    QString prepareRecovery(QWidget *owner){
        auto err=prepareOutput(owner);
        if(err.isEmpty() && !declined && journaled && next<stop)
            journal.begin(journalBase,HdrExport::worker()?HdrExport::source:s.file,0,eyeWidth,outputHeight,s.fps,
                          layout!=0,layoffJournalBlur,layoffJournalDof);
        return err;
    }
    // The finished-rendering line follows a completed export only.
    QString finishExport(QWidget *owner,QString error,bool cancel){
        error=finishOutput(owner,error,cancel);
        if(error.isEmpty() && !cancel && next==stop)journal.finish();
        return error;
    }
    QString prepareOutput(QWidget *owner){
        if(sequence.active())return {};
        QByteArray identity;
        QDataStream stream(&identity,QIODevice::WriteOnly);
        const int w=outputWidth?outputWidth:1280,h=outputHeight?outputHeight:720;
        stream<<QFileInfo(HdrExport::worker()?HdrExport::source:s.file).absoluteFilePath().toCaseFolded()<<s.diskHash<<s.edits<<s.fps<<first<<stop<<w<<h<<layout<<mix
              <<QString::fromLatin1(encoding.codec->id)<<encoding.crf;
        if(encoding.hdr() || encoding.chroma!=encoding.codec->defaultChroma())
            stream<<QString("PQ203-v1")<<encoding.bits<<encoding.chroma;
        for(const auto &c:cuts.spans)stream<<c.start<<c.end;
        // Only an overlay changes the key, so older recovery keys stay valid.
        if(shotOverlay)stream<<QString("ShotIDOverlay");
        const auto key=QString::fromLatin1(QCryptographicHash::hash(identity,QCryptographicHash::Sha256).toHex().left(24));
        auto err=recovery.open(path,key,encoding.codec->suffix,stop-first);
        if(err.isEmpty() && partner)err=partner->recovery.open(partner->path,key,encoding.codec->suffix,stop-first);
        if(!err.isEmpty())return err;
        if(!recovery.hasFiles() && !(partner && partner->recovery.hasFiles()))return checkDiskSpace();
        if(dialog)dialog->setDetail(QObject::tr("Verifying interrupted movie..."));
        err=recovery.scan(w,h);
        if(err.isEmpty() && partner)err=partner->recovery.scan(w,h);
        if(!err.isEmpty())return err;
        int count=recovery.size();
        if(partner)count=qMin(count,partner->recovery.size());
        const int found=partner?count:count+recovery.laterFrames();
        if(found && !batch){
            if(dialog)dialog->hide();
            auto answer=QMessageBox::question(owner,QObject::tr("Recover interrupted movie"),
                // A later segment is only reused if it is complete.
                (found>count?QObject::tr("Up to %1 of %2 frames can be reused for %3."):
                             QObject::tr("%1 of %2 frames verified for %3."))
                .arg(found).arg(stop-first).arg(QDir::toNativeSeparators(path))+
                QObject::tr("\n\nReuse them and finish the movie? "
                            "Check that your scene, assets and render settings are unchanged. "
                            "Choose Cancel to keep these files and export under another name."),
                QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Yes);
            if(answer!=QMessageBox::Yes){declined=true;return {};}
            if(dialog)dialog->show();
        }
        recovery.trim(count);next=first+count;
        if(partner){partner->recovery.trim(count);partner->next=next;}
        if(dialog){dialog->beginTiming(count);dialog->updateProgress(count,stop-first);}
        err=checkDiskSpace();
        last.restart();
        return err;
    }
    QString finishOutput(QWidget *owner,QString error,bool cancel){
        if(sequence.active()){
            auto pending=drainImage();
            if(partner){
                auto right=partner->drainImage();
                if(pending.isEmpty())pending=right;
            }
            return error.isEmpty()?pending:error;
        }
        Q_UNUSED(owner);
        if(declined)return error;
        if(dialog)dialog->hide();
        auto append=[&](const QString &message){
            if(!message.isEmpty())error+=(error.isEmpty()?QString():QString("\n"))+message;
        };
        const bool helper=team && team->index;
        const bool started=team || !temp.isEmpty() || (partner && !partner->temp.isEmpty());
        QString drain=team?gatherTeam(cancel || !error.isEmpty()):closeVideo();
        if(helper)return error.isEmpty()?drain:error;
        if(partner){
            const auto other=partner->closeVideo();
            if(drain.isEmpty())drain=other;
        }
        const bool saved=recovery.hasFiles() || (partner && partner->recovery.hasFiles());
        auto discard=[&](){
            bool ok=recovery.discard();
            if(partner && !partner->recovery.discard())ok=false;
            if(!ok)append(QObject::tr("Some recovery files could not be removed."));
        };
        // Finished segments after a gap, of this export or of an earlier one,
        // are not in the movie that Cancel leaves.
        const bool keep=recovery.unjoined();
        int frames=recovery.size();
        if(partner)frames=qMin(frames,partner->recovery.size());
        // Retail Cancel (movielayoffprogress.cpp:18-24) ends the layoff at once
        // with no question: EndLayoff_2b5190 runs FinishMovie(true), so the
        // frames laid off so far become a playable movie at the destination.
        // Its checkpoints are then discarded, since retail keeps only the movie.
        // The HDR 3 worker runs unattended (batch) but its cancel is the user's
        // Cancel in the parent's 'HDR 3 export' dialog, so it finishes the same
        // way; the parent then shows the in-process 'Export cancelled' message.
        // Only CLI/automation batch renders keep the old retain/preview path.
        const bool userCancel=cancel && (!batch || HdrExport::worker());
        const bool partial=userCancel && error.isEmpty() && drain.isEmpty() && frames>0;
        // A playable copy with the matching audio range is convenient on
        // handled stops. The original checkpoints survive any mux failure.
        if(!partial && (cancel || !error.isEmpty()) && drain.isEmpty() && started){
            auto preview=[&](MovieWriter &eye){
                eye.recovery.trim(frames);
                if(frames && (eye.mix || eye.recovery.needsPreview())){
                    auto result=eye.assembleVideo();
                    if(!result.isEmpty())append(result);
                    else if(!eye.recovery.keepPreview())append(QObject::tr("Could not save the partial preview."));
                }
            };
            preview(*this);
            if(partner)preview(*partner);
        }
        append(drain);
        if(partial || (!cancel && error.isEmpty())){
            if(partial){
                recovery.trim(frames);
                if(partner)partner->recovery.trim(frames);
            }
            append(assembleVideo());
            if(error.isEmpty() && partner)append(partner->assembleVideo());
            // A confirmed File Exists target is replaced only by the finished
            // movie: it is moved aside, the new movie is renamed into place,
            // and the aside copy is deleted only once every eye succeeded.
            QString leftAside,rightAside;
            auto restore=[&](const QString &aside,const QString &file){
                if(aside.isEmpty())return;
                if(QFile::exists(file) || !QFile::rename(aside,file))
                    append(QObject::tr("The original movie was kept as %1.").arg(QDir::toNativeSeparators(aside)));
            };
            if(error.isEmpty()){
                append(setAside(path,leftAside));
                if(error.isEmpty() && partner)append(partner->setAside(partner->path,rightAside));
            }
            if(error.isEmpty()){
                if(!QFile::rename(recovery.staging,path))append(QObject::tr("Cannot create the destination movie."));
                else if(partner && !QFile::rename(partner->recovery.staging,partner->path)){
                    if(!QFile::rename(path,recovery.staging))append(QObject::tr("Left movie was saved to %1.").arg(path));
                    append(QObject::tr("Cannot create the right movie."));
                }else{
                    if(!leftAside.isEmpty())QFile::remove(leftAside);
                    if(!rightAside.isEmpty())QFile::remove(rightAside);
                    // Retail keeps only the movie, so the parts are removed
                    // after a partial cancel as after a finished export.
                    if(partial && keep)retainedFolder=QDir::toNativeSeparators(recovery.dir.absolutePath());
                    else discard();
                    return error;
                }
            }
            restore(leftAside,path);
            if(partner)restore(rightAside,partner->path);
        }
        // An interactive cancel before any frame was encoded leaves nothing to
        // resume or play: retail writes no movie, so nothing is kept.
        if(userCancel && error.isEmpty() && drain.isEmpty() && !frames && !keep){
            if(saved)discard();
            return error;
        }
        if(saved)retainedFolder=QDir::toNativeSeparators(recovery.dir.absolutePath());
        if(saved && !error.isEmpty()){
            append(QObject::tr("Recovery files retained. Export to the same destination with the same settings to resume.\n%1")
                .arg(retainedFolder));
            if(partner)append(QDir::toNativeSeparators(partner->recovery.dir.absolutePath()));
        }
        return error;
    }
    QString validateDestination()const{
        if(sequence.poster){
            if(outputWidth<16 || outputHeight<16 || outputWidth>QtPosterMaxWidth || outputHeight>QtPosterMaxHeight)
                return QObject::tr("Poster dimensions must be between 16 x 16 and 32000 x 18000.");
            const auto bytes=posterBufferBytes(outputWidth,outputHeight,sequence.suffix.mid(1),depth,passMask());
            MEMORYSTATUSEX memory={sizeof(memory)};
            if(GlobalMemoryStatusEx(&memory) && quint64(bytes)>memory.ullAvailPageFile)
                return QObject::tr("The poster needs %1 for image buffers. Windows has %2 of commit space available.")
                    .arg(QLocale().formattedDataSize(bytes),QLocale().formattedDataSize(qint64(memory.ullAvailPageFile)));
        }
        if(!sequence.active() && (!encoding.codec || QFileInfo(path).suffix().toLower()!=encoding.codec->suffix))
            return QObject::tr("Invalid movie codec, CRF or filename extension.");
        if(!sequence.active() && !encoding.supported())
            return QObject::tr("FFmpeg cannot encode the selected HDR and chroma combination with this codec.");
        if(depth && !sequence.active())return QObject::tr("Depth requires image output.");
        if((depth || floatColor()) && !QtFloatOutputAvailable())
            return QObject::tr("HDR level 3 floating-point render targets are unavailable.");
        if(!layout){
            const QString error=!sequence.active() || depth || floatColor()?checkOutput():QString();
            return error.isEmpty() && sequence.active()?checkDiskSpace():error;
        }
        if(layout<1 || layout>3 || sequence.poster || eyeWidth<16 || outputWidth>16384 ||
           outputHeight<16 || outputHeight>16384 || (layout==3 && (sequence.active() || (eyeWidth&1))))
            return QObject::tr("Invalid stereoscopic format or dimensions.");
        if(partner){
            QDir left=QFileInfo(path).absoluteDir(),right=QFileInfo(partner->path).absoluteDir();
            if(!left.mkpath(".") || !right.mkpath(".") ||
               left.canonicalPath().compare(right.canonicalPath(),Qt::CaseInsensitive)==0)
                return QObject::tr("Choose a folder where separate left and right subfolders can be created.");
            QString err=partner->checkOutput();
            if(!err.isEmpty())return err;
        }
        const QString error=checkOutput();
        return error.isEmpty() && sequence.active()?checkDiskSpace():error;
    }
    QString submitEye(const unsigned char *src,int w,int h,int frame,int eye,const float *rgb,const float *z,const float *passes){
        if(passMask() && !passes)return QObject::tr("Missing requested EXR layers.");
        // Each eye gets its own overlay, as each layoff buffer does in retail.
        if(shotOverlay){
            if(floatColor())rgb=overlay.apply(rgb,w,h,frame);
            else src=overlay.apply(src,w,h,frame);
        }
        if(!layout && !eye)return MovieWriter::submit(src,w,h,frame,rgb,z,passes);
        if((floatColor()?!rgb:!src) || (depth && !z) || !layout || w!=eyeWidth || h!=outputHeight || frame!=cuts.source(next) || eye!=(haveLeft?2:1))
            return QObject::tr("Unexpected stereo eye or frame dimensions.");
        if(eye==1){
            try{
                if(!floatColor())pair.resize(3*outputWidth*h);
                else colors.resize(size_t(3)*outputWidth*h);
                if(depth)depths.resize(size_t(outputWidth)*h);
                if(passMask())stereoPasses.resize(size_t(outputWidth)*h*Exr::channels(passMask()));
            }
            catch(const std::bad_alloc &){return QObject::tr("Not enough memory for the stereo frame.");}
            if(!floatColor() && pair.size()!=3*outputWidth*h)return QObject::tr("Cannot allocate the stereo frame.");
        }
        if(passMask() && (eye==1 || !partner)){
            auto output=stereoPasses.data();
            auto input=passes;
            for(int i=0;i<Exr::Count;++i)if(passMask()&Exr::bit(i)){
                const int channels=Exr::components(i);
                for(int y=0;y<h;++y)
                    memcpy(output+(size_t(y)*outputWidth+(eye==2?w:0))*channels,
                           input+size_t(y)*w*channels,size_t(w)*channels*sizeof(float));
                output+=size_t(outputWidth)*h*channels;
                input+=size_t(w)*h*channels;
            }
        }
        if(partner){
            if(eye==1){
                if(floatColor())memcpy(colors.data(),rgb,colors.size()*sizeof(float));
                else memcpy(pair.data(),src,pair.size());
                if(depth)memcpy(depths.data(),z,depths.size()*sizeof(float));
            }
            else{
                auto err=partner->submit(src,w,h,frame,rgb,z,passes);
                if(!err.isEmpty())return err;
            }
        }else{
            // Retail CopyStereoEye puts left first. LayoffFrame uses
            // the reverse ordering specifically for single-file TGAs.
            int offset=((eye==2) != (sequence.suffix==".tga"))?outputWidth/2:0;
            for(int y=0;y<h;++y){
                size_t pixel=size_t(y)*outputWidth+offset;
                if(depth)memcpy(depths.data()+pixel,z+size_t(y)*w,w*sizeof(float));
                if(floatColor()){
                    auto dest=colors.data()+3*pixel;
                    auto row=rgb+size_t(y)*w*3;
                    if(layout==3){
                        for(int x=0;x<w;x+=2,dest+=3)memcpy(dest,row+3*x,3*sizeof(float));
                    }else memcpy(dest,row,3*w*sizeof(float));
                    continue;
                }
                auto dest=pair.data()+3*pixel;
                auto row=src+3*y*w;
                if(layout==3){
                    // Half Width samples even columns of the full eye.
                    for(int x=0;x<w;x+=2,dest+=3)memcpy(dest,row+3*x,3);
                }else memcpy(dest,row,3*w);
            }
        }
        haveLeft=eye==1;
        if(haveLeft)return {};
        return MovieWriter::submit(reinterpret_cast<const unsigned char*>(pair.constData()),outputWidth,h,frame,colors.data(),depths.data(),stereoPasses.data());
    }
    // Mono frames from QtPresent and QtFinishResolved.
    QString submit(const unsigned char *data,int w,int h,int frame,const float *rgb=nullptr,const float *z=nullptr,const float *passes=nullptr){
        if(shotOverlay){
            if(floatColor())rgb=overlay.apply(rgb,w,h,frame);
            else data=overlay.apply(data,w,h,frame);
        }
        return MovieWriter::submit(data,w,h,frame,rgb,z,passes);
    }
};
