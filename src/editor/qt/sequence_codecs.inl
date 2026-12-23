#include <QtCore/qfloat16.h>
#include <QtCore/QThreadPool>
#include <atomic>
#include <mutex>
#include <condition_variable>

// Avoid a large blocking Windows write and keep the syscall count low.
static bool writeImageBytes(QIODevice &out,const void *data,qint64 bytes){
    auto src=static_cast<const char*>(data);
    while(bytes){
        const qint64 block=qMin(bytes,qint64(1024*1024));
        if(out.write(src,block)!=block)return false;
        src+=block;bytes-=block;
    }
    return true;
}

// PNG truecolor. Fuse BGR conversion with Up filtering and keep all rows
// tightly packed, including odd widths. qCompress prepends a Qt length word.
static QString writeSequencePng(QIODevice &out,const uchar *bgr,int w,int h,int level){
    const qsizetype stride=qsizetype(w)*3+1;
    if(stride*h>INT_MAX)return QObject::tr("PNG frame exceeds the compressor size limit.");
    QByteArray rows(stride*h,Qt::Uninitialized);
    auto dst=reinterpret_cast<uchar*>(rows.data());
    for(int y=0;y<h;++y){
        *dst++=y?2:0;
        if(!y){
            for(int x=0;x<w;++x,bgr+=3){*dst++=bgr[2];*dst++=bgr[1];*dst++=bgr[0];}
            continue;
        }
        auto up=bgr-3*w;
        for(int x=0;x<w;++x,bgr+=3,up+=3){
            *dst++=uchar(bgr[2]-up[2]);*dst++=uchar(bgr[1]-up[1]);*dst++=uchar(bgr[0]-up[0]);
        }
    }
    auto packed=qCompress(rows,level);
    if(packed.size()<=4)return QObject::tr("PNG compression failed.");
    struct CrcTable {
        quint32 values[256];
        CrcTable(){
            for(quint32 i=0;i<256;++i){
                quint32 v=i;
                for(int j=0;j<8;++j)v=(v>>1)^((v&1)?0xedb88320u:0u);
                values[i]=v;
            }
        }
    };
    static const CrcTable table;
    auto be=[](quint32 v){QByteArray word;for(int i=3;i>=0;--i)word.append(char(v>>(8*i)));return word;};
    auto chunk=[&](const char *tag,const char *data,qsizetype size){
        quint32 crc=~0u;
        auto update=[&](const char *p,qsizetype n){
            for(qsizetype i=0;i<n;++i)crc=table.values[uchar(crc^p[i])]^(crc>>8);
        };
        update(tag,4);update(data,size);
        return out.write(be(quint32(size)))==4 && out.write(tag,4)==4 &&
            writeImageBytes(out,data,size) && out.write(be(~crc))==4;
    };
    QByteArray header=be(w)+be(h)+QByteArray("\x08\x02\0\0\0",5);
    if(out.write("\x89PNG\r\n\x1a\n",8)!=8 || !chunk("IHDR",header.constData(),13) ||
       !chunk("IDAT",packed.constData()+4,packed.size()-4) || !chunk("IEND",nullptr,0))return out.errorString();
    return {};
}

// The Windows pool is independent of the image queue. A frame can always
// finish its own stripes, even when every image worker is busy.
struct ExrStripes {
    std::atomic<int> next{0};
    int count=0;
    std::atomic<bool> failed{false};
    std::function<void(int)> pack;
    void run(){
        try{
            for(int i=next++;i<count && !failed;i=next++)pack(i);
        }catch(...){failed=true;}
    }
    static void CALLBACK worker(PTP_CALLBACK_INSTANCE,void *context,PTP_WORK){
        static_cast<ExrStripes*>(context)->run();
    }
    PTP_WORK work=CreateThreadpoolWork(worker,this,nullptr);
    ~ExrStripes(){if(work)CloseThreadpoolWork(work);}
    bool process(int n,int helpers){
        count=n;next=0;
        if(work)for(int i=0;i<qMin(n-1,helpers);++i)SubmitThreadpoolWork(work);
        run();
        if(work)WaitForThreadpoolWorkCallbacks(work,FALSE);
        return !failed;
    }
};
// SFM uses depth sentinels above the largest finite HALF. Preserve both
// depth channels as FLOAT even when the other passes use HALF.
static int exrPixelBytes(bool depth,unsigned mask,bool half){
    const int channels=3+int(depth)+Exr::channels(mask);
    const int z=int(depth)+int(!!(mask&Exr::bit(Exr::LinearDepth)));
    return half?2*(channels+z):4*channels;
}
static int exrBatch(qsizetype stripe){
    return int(qBound(1,int(4*1024*1024/stripe),16));
}
template<class Planes> static QString writeExrBody(QTemporaryFile &out,const Planes &planes,
                                                  int w,int h,bool zip,int helpers){
    // The x64 host and EXR use little-endian values. Each ZIP chunk covers
    // 16 rows. Group plain scanlines into equal stripes for bulk writes.
    qsizetype row=0;
    for(const auto &p:planes)row+=qsizetype(w)*(p.half?2:4);
    const int stripes=(h+15)/16;
    const qint64 table=out.pos();
    std::vector<quint64> offsets(zip?stripes:h);
    const qint64 bytes=qint64(offsets.size())*8;
    if(out.write(reinterpret_cast<const char*>(offsets.data()),bytes)!=bytes)return out.errorString();
    const int batch=exrBatch(16*(row+8));
    std::vector<QByteArray> buffers(batch);
    ExrStripes group;
    int start=0;
    group.pack=[&](int i){
        int y0=(start+i)*16,rows=qMin(h-y0,16);
        auto &raw=buffers[i];
        raw.resize(rows*row+8*(zip?1:rows));
        char *at=raw.data();
        auto word=[&](int v){memcpy(at,&v,4);at+=4;};
        for(int y=y0;y<y0+rows;++y){
            if(!zip || y==y0){word(y);word(int(zip?row*rows:row));}
            for(const auto &plane:planes){
                const float *p=plane.values+size_t(y)*w*plane.stride;
                if(plane.half){
                    auto dst=reinterpret_cast<qfloat16*>(at);
                    for(int x=0;x<w;++x)dst[x]=qfloat16(qBound(-65504.f,p[x*plane.stride],65504.f));
                    at+=w*2;
                }else{
                    if(plane.stride==1)memcpy(at,p,w*4);
                    else for(int x=0;x<w;++x)memcpy(at+4*x,p+x*plane.stride,4);
                    at+=w*4;
                }
            }
        }
        if(!zip)return;
        const int n=int(row*rows);
        QByteArray filtered(n,Qt::Uninitialized);
        const char *src=raw.constData()+8;
        auto dst=reinterpret_cast<uchar*>(filtered.data());
        for(int x=0;x<n/2;++x){dst[x]=uchar(src[2*x]);dst[x+n/2]=uchar(src[2*x+1]);}
        for(int x=n-1;x>0;--x)dst[x]=uchar(dst[x]-dst[x-1]+128);
        auto packed=qCompress(filtered,1);
        int size=int(packed.size()-4);
        if(size<=0){group.failed=true;return;}
        // EXR readers identify incompressible raw blocks by their size.
        if(size<n){
            memcpy(raw.data()+4,&size,4);memcpy(raw.data()+8,packed.constData()+4,size);
            raw.resize(size+8);
        }
    };
    for(;start<stripes;start+=batch){
        const int count=qMin(batch,stripes-start);
        if(!group.process(count,helpers))return QObject::tr("EXR packing failed.");
        for(int i=0;i<count;++i){
            auto &data=buffers[i];
            if(zip)offsets[start+i]=out.pos();
            else for(int y=0;y<16 && (start+i)*16+y<h;++y)offsets[(start+i)*16+y]=out.pos()+y*(8+row);
            if(out.write(data)!=data.size())return out.errorString();
        }
    }
    if(!out.seek(table) || out.write(reinterpret_cast<const char*>(offsets.data()),bytes)!=bytes)return out.errorString();
    return {};
}

// Retail layoff journal. CMovieDoc::InitJournalFilename (ifm 0x275cd0) names
// it <movie base>_<COMPUTERNAME>.txt. OnLayoffFirstFrame (0x2a7700) writes the
// header and the per-frame branch appends one tab separated row (format at
// ifm 0x10aedafc). Like retail, each write reopens the file so a crash keeps
// the rows already written, and write failures never stop the export.
struct LayoffJournal {
    QString path;
    QElapsedTimer clock;
    qint64 last=0;
    int frames=0;
    bool active=false;
    static QString fileFor(const QString &base){
        char machine[64];
        DWORD size=sizeof(machine);
        QString name=base;
        if(GetComputerNameA(machine,&size))name+="_"+QString::fromLocal8Bit(machine,int(size));
        return name+".txt";
    }
    // blurSteps and dofSamples below 1 print "per-camera settings", as retail
    // does when the session leaves quality to each camera.
    void begin(const QString &base,const QString &session,int revision,int w,int h,double fps,bool stereo,
               int blurSteps,int dofSamples){
        active=false;frames=0;
        if(base.isEmpty())return;
        path=fileFor(base);
        QFile file(path);
        if(!file.open(QIODevice::WriteOnly|QIODevice::Truncate|QIODevice::Text))return;
        auto samples=[](int n){return n>0?QString::number(n):QString("per-camera settings");};
        QString text=QString::fromWCharArray(GetCommandLineW())+"\n\n";
        text+=QString("%1#%2\n\n").arg(QDir::toNativeSeparators(session),QString::number(revision));
        text+=QString::asprintf("%dx%d @%.2f fps",w,h,fps)+(stereo?" (x2 - stereoscopic)":"")+"\n";
        text+="motion blur samples:    "+samples(blurSteps)+"\n";
        text+="depth of field samples: "+samples(dofSamples)+"\n\n";
        text+="Frame  \tFrame  \tTotal  \tShot                   \tMap                    \tDoF    \tMBlur  \tTotal\n";
        text+="Number \tTime   \tTime   \tName                   \tName                   \tCount  \tCount  \tCount\n";
        active=file.write(text.toUtf8())>0;
        clock.start();last=0;
    }
    // perStep is the depth of field sample count per time step and total the
    // number of samples for the frame. Retail prints total/perStep as MBlur.
    void frame(int number,const QString &shot,const QString &map,int perStep,int total){
        if(!active)return;
        const qint64 now=clock.elapsed();
        auto column=[](const QString &s){return s.left(23).leftJustified(23,' ');};
        perStep=qMax(1,perStep);total=qMax(perStep,total);
        const QString row=QString::asprintf("%7d\t%7.3f\t%7.0f\t",number,(now-last)/1000.,now/1000.)+
            column(shot)+"\t"+column(map)+QString::asprintf("\t%5d\t%5d\t%5d\n",perStep,total/perStep,total);
        last=now;++frames;
        QFile file(path);
        if(file.open(QIODevice::Append|QIODevice::Text))file.write(row.toUtf8());
    }
    void finish(){
        if(!active)return;
        active=false;
        QFile file(path);
        if(file.open(QIODevice::Append|QIODevice::Text))file.write(QString("\nfinished rendering %1 frames\n").arg(frames).toUtf8());
    }
};
