// Per-eye video checkpoints. Each new encoder starts on a keyframe. The
// ordinal records which take supersedes the previous tail after a restart.
// Only names generated here may enter the concat list or be removed.
class MovieRecovery {
    struct Part { QString name; int offset,count; };
    QVector<Part> parts;
    QVector<Part> later;    // finished segments after a gap, of an export that several processes share
    QStringList files,previews,scratch;
    std::unique_ptr<QLockFile> lock;
    int serial=0;
    QString suffix;
    double rate=0;
    int limit=0;
    int verified(const QString &file,int w,int h){
        // One framecrc line per decoded frame, even when a torn final
        // fragment causes FFmpeg to exit before its last progress report.
        // Threaded decoding can withhold several good frames when the
        // last packet is corrupt. Drain each frame before reading the next.
        QProcess p;
        p.start(soundEncoder(),{"-nostdin","-v","error","-xerror","-err_detect","explode","-threads","1",
            "-protocol_whitelist","file","-i",file,"-map","0:v:0","-vsync","0",
            "-c:v","wrapped_avframe","-f","framecrc","-"});
        if(!p.waitForStarted(5000))return -1;
        int count=0;
        bool dimensions=false;
        for(;;){
            while(p.canReadLine()){
                const auto line=p.readLine();
                if(line.startsWith("#dimensions 0:"))
                    dimensions=line.mid(14).trimmed()==QByteArray::number(w)+"x"+QByteArray::number(h);
                if(line.startsWith("0,")){
                    // A timestamp gap must never shift later frames forward.
                    const auto pts=line.split(',').value(2).trimmed().toLongLong();
                    if(!dimensions || pts!=count || count>=limit){
                        p.kill();p.waitForFinished();return dimensions?count:-1;
                    }
                    ++count;
                }
            }
            if(p.state()==QProcess::NotRunning)break;
            if(!p.waitForReadyRead(90000) && p.state()!=QProcess::NotRunning){
                p.kill();p.waitForFinished();return -1;
            }
        }
        return count;
    }
public:
    QDir dir;
    QString staging;
    int size()const{return parts.isEmpty()?0:parts.last().offset+parts.last().count;}
    bool hasFiles()const{return !files.isEmpty();}
    void trim(int n){
        while(!parts.isEmpty() && parts.last().offset>=n)parts.removeLast();
        if(!parts.isEmpty())parts.last().count=n-parts.last().offset;
    }
    QString open(const QString &path,const QString &key,const QString &ext,int frames){
        rate=s.fps;limit=frames;suffix=ext;
        const QString parent=QFileInfo(path).absoluteFilePath()+".sfm-render";
        dir=QDir(parent+"/"+key);
        if(QFileInfo(parent).isSymLink() || QFileInfo(dir.absolutePath()).isSymLink() || !dir.mkpath("."))
            return QObject::tr("Cannot create the movie recovery folder.");
        lock.reset(new QLockFile(dir.filePath("render.lock")));
        lock->setStaleLockTime(0);
        if(!lock->tryLock())return QObject::tr("This movie recovery folder is in use.");
        const QRegularExpression pattern("^part-([0-9]{8})-([0-9]{10})\\.partial\\."+suffix+"$");
        const QRegularExpression preview("^preview-[a-f0-9]{32}\\."+suffix+"$");
        const QRegularExpression unfinished("^movie-[a-f0-9]{32}\\."+suffix+"$");
        for(const auto &name:dir.entryList(QDir::Files|QDir::NoSymLinks,QDir::Name)){
            if(preview.match(name).hasMatch())previews<<name;
            if(unfinished.match(name).hasMatch())scratch<<name;
            auto m=pattern.match(name);
            if(!m.hasMatch())continue;
            serial=qMax(serial,m.captured(1).toInt());
            files<<name;
        }
        return {};
    }
    QString scan(int w,int h){
        for(const auto &name:files){
            bool ok=false;
            int offset=name.mid(14,10).toInt(&ok);
            if(!ok)continue;
            int count=verified(dir.filePath(name),w,h);
            if(count<0)return QObject::tr("Could not verify the interrupted movie in %1.").arg(dir.absolutePath());
            if(!count || count>limit-offset)continue;
            for(int i=later.size();i--;)if(later[i].offset==offset)later.remove(i);
            if(offset>size()){later.append(Part{name,offset,count});continue;}
            trim(offset);
            parts.append(Part{name,offset,count});
        }
        for(int i=0;i<later.size();){
            if(later[i].offset!=size()){++i;continue;}
            parts.append(later[i]);later.remove(i);i=0;
        }
        for(int i=later.size();i--;)if(later[i].offset<size())later.remove(i);
        return {};
    }
    // Whether some of them did not become part of the movie.
    bool unjoined()const{
        for(const auto &part:later)if(part.offset>=size())return true;
        return false;
    }
    int laterFrames()const{int n=0;for(const auto &part:later)n+=part.count;return n;}
    // The frames of a finished segment that begins here, or 0.
    int laterAt(int offset)const{
        for(const auto &part:later)if(part.offset==offset)return part.count;
        return 0;
    }
    // Makes that segment part of this export.
    bool reuse(int offset,int number){
        for(const auto &part:later)if(part.offset==offset){
            const auto name=segmentName(number,offset);
            if(name!=part.name && !dir.rename(part.name,name))return false;
            files.removeAll(part.name);files<<name;
            return true;
        }
        return false;
    }
    QString beginPart(){
        auto name=QString("part-%1-%2.partial.%3").arg(++serial,8,10,QChar('0')).arg(size(),10,10,QChar('0')).arg(suffix);
        files<<name;
        return dir.filePath(name);
    }
    // Parts of an export that several processes share.
    QString segmentName(int number,int offset)const{
        return QString("part-%1-%2.partial.%3").arg(number,8,10,QChar('0')).arg(offset,10,10,QChar('0')).arg(suffix);
    }
    QString segmentPart(int number,int offset)const{
        const auto file=dir.filePath(segmentName(number,offset));
        // Left by a helper that failed. Its encoder may still have to write
        // the frames it holds.
        for(int i=0;i<1200 && QFile::exists(file) && !QFile::remove(file);++i)QThread::msleep(50);
        return file;
    }
    int lastSerial()const{return serial;}
    QString extension()const{return suffix;}
    void attach(const QString &folder,const QString &ext,int frames){
        dir=QDir(folder);suffix=ext;limit=frames;rate=s.fps;
    }
    void adopt(const ExportBoard &board){
        bool joined=true;
        for(int i=0;i<board.segments;++i){
            const auto &part=board.segment[i];
            const auto name=segmentName(board.serial+i+1,part.offset);
            if(dir.exists(name) && !files.contains(name))files<<name;
            joined=joined && part.state==ExportBoard::Done && part.written>0 && part.offset==size();
            if(joined)parts.append(Part{name,part.offset,int(part.written)});
            else if(part.state==ExportBoard::Done && part.written==part.count && dir.exists(name) && !laterAt(part.offset))
                later.append(Part{name,part.offset,part.count});    // for the next export to the same name
        }
    }
    void finishPart(int frames){
        if(frames>0)parts.append(Part{files.last(),size(),frames});
    }
    static int progress(QProcess &p){
        int frames=-1;
        for(auto line:p.readAllStandardOutput().split('\n'))
            if(line.startsWith("frame="))frames=line.mid(6).trimmed().toInt();
        return frames;
    }
    QString assemble(const QStringList &audio,bool hevc){
        if(size()<=0)return QObject::tr("No complete movie frames.");
        QTemporaryFile list(dir.filePath("join-XXXXXX"));
        if(!list.open())return list.errorString();
        QByteArray entries="ffconcat version 1.0\n";
        for(const auto &part:parts){
            entries+="file '"+part.name.toLatin1()+"'\n";
            // No B frames. Cut between successive decode timestamps so
            // a damaged packet or the extra frame of one eye stays out.
            entries+="outpoint "+QByteArray::number((part.count-0.5)/rate,'f',9)+"\n";
            entries+="duration "+QByteArray::number(part.count/rate,'f',9)+"\n";
        }
        if(list.write(entries)!=entries.size() || !list.flush())return list.errorString();
        list.close();
        QStringList args={"-nostdin","-v","error","-n","-nostats","-progress","pipe:1",
            "-f","concat","-safe","1","-protocol_whitelist","file","-i",list.fileName()};
        args<<audio<<"-map"<<"0:v:0"<<"-c:v"<<"copy";
        if(suffix=="mp4")args<<"-movflags"<<"+faststart";
        if(hevc)args<<"-tag:v"<<"hvc1";
        staging=dir.filePath("movie-"+QUuid::createUuid().toString(QUuid::Id128)+"."+suffix);
        // Threaded decoding can withhold several good frames when the
        // last packet is corrupt. Drain each frame before reading the next.
        QProcess p;
        p.start(soundEncoder(),args<<staging);
        if(!p.waitForStarted(5000))return p.errorString();
        while(p.state()!=QProcess::NotRunning){
            if(!p.waitForReadyRead(120000) && p.state()!=QProcess::NotRunning){
                p.kill();p.waitForFinished();return QObject::tr("Movie assembly timed out.");
            }
        }
        if(p.exitStatus()!=QProcess::NormalExit || p.exitCode() || progress(p)!=size() || QFileInfo(staging).size()<=0)
            return QObject::tr("Could not assemble %1 video frames.\n%2").arg(size()).arg(QString::fromLocal8Bit(p.readAllStandardError()).right(1200));
        return {};
    }
    bool needsPreview()const{return parts.size()>1;}
    bool keepPreview(){
        QString preview=dir.filePath("preview-"+QUuid::createUuid().toString(QUuid::Id128)+"."+suffix);
        if(QFile::rename(staging,preview)){
            staging.clear();
            for(const auto &name:previews)dir.remove(name);
            return true;
        }
        return false;
    }
    bool discard(){
        bool ok=true;
        for(const auto &name:files+previews+scratch)if(dir.exists(name) && !dir.remove(name))ok=false;
        return ok;
    }
    ~MovieRecovery(){
        if(!staging.isEmpty())QFile::remove(staging);
        if(lock && lock->isLocked()){
            lock->unlock();
            const auto folder=dir.absolutePath();
            if(QDir().rmdir(folder))QDir().rmdir(QFileInfo(folder).absolutePath());
        }
    }
};
