// Direct3D chooses integer vs float caps at device creation. A level 2
// editor cannot promote its live render targets by changing a cvar.
// Render an editable DMX snapshot in a level 3 instance of this build.
namespace HdrExport {
    static const QString folder=qEnvironmentVariable("SFM_QT_HDR_JOB");
    static bool worker(){return !folder.isEmpty();}
    static QString settingsPath(){return worker()?folder+"/layout.ini":QString("../qt-layout.ini");}
    static QString source;
    static bool cancelled=false;
    static void report(const QString &error){
        if(!worker())return;
        QSaveFile result(folder+"/result");
        if(result.open(QIODevice::WriteOnly)){
            result.write(error.isEmpty()?QByteArray(cancelled?"cancelled":"done"):"error\n"+error.toUtf8());
            result.commit();
        }
    }
    static void progress(int frame){
        static int previous=-1;
        if(frame==previous)return;
        previous=frame;
        QSaveFile file(folder+"/progress");
        if(file.open(QIODevice::WriteOnly)){
            file.write(QByteArray::number(frame));file.commit();
        }
    }
    struct Request {
        QString path,original;
        int first=0,stop=0,width=0,height=0,dpi=0,layout=0;
        bool mix=false,poster=false,depth=false;
        MovieEncoding encoding;
        ExportCuts cuts;
        // The editor's resolved layoffShotOverlay (0, 1 or -1 for the session's).
        int shotOverlay=-1;
        // Output frames the worker wrote, filled by run() on every outcome.
        mutable int written=0;
        // Retail EndLayoff (moviedoc.cpp:6330) restores no time: the head
        // stays on the last laid-off frame after success, cancel or error,
        // as MovieWriter::resume does for in-process exports.
        int playhead(int fallback)const{return written>0?cuts.source(first+written-1):fallback;}
        bool write(const QString &dir)const{
            QFile file(dir+"/request");
            if(!file.open(QIODevice::WriteOnly))return false;
            QDataStream out(&file);
            out<<path<<original<<first<<stop<<width<<height<<dpi<<layout<<mix<<poster<<depth
               <<QByteArray(encoding.codec->id)<<encoding.crf<<encoding.keepTga<<encoding.bits<<encoding.chroma<<encoding.exrPasses<<encoding.pngCompression<<encoding.exrHalf<<encoding.exrZip<<shotOverlay;
            for(const auto &cut:cuts.spans)out<<cut.start<<cut.end;
            return out.status()==QDataStream::Ok && file.flush();
        }
        bool load(){
            QFile file(folder+"/request");
            if(!file.open(QIODevice::ReadOnly))return false;
            QDataStream in(&file);
            QByteArray codec;
            in>>path>>original>>first>>stop>>width>>height>>dpi>>layout>>mix>>poster>>depth
              >>codec>>encoding.crf>>encoding.keepTga>>encoding.bits>>encoding.chroma>>encoding.exrPasses>>encoding.pngCompression>>encoding.exrHalf>>encoding.exrZip>>shotOverlay;
            encoding.codec=nullptr;
            for(const auto &c:movieCodecs)if(codec==c.id)encoding.codec=&c;
            while(!in.atEnd()){
                int a,b;in>>a>>b;
                if(in.status()!=QDataStream::Ok || a<0 || b<=a || b>s.count)return false;
                cuts.append(a,b);
            }
            source=original;
            return in.status()==QDataStream::Ok && encoding.codec && first==s.frame &&
                   stop>first && stop<=s.count && (cuts.spans.isEmpty() || cuts.stop()==stop);
        }
        QString run(QWidget *owner,const QByteArray &snapshot,bool &stopped)const{
            QTemporaryDir dir(QDir::tempPath()+"/sfm-hdr-XXXXXX");
            if(!dir.isValid() || !write(dir.path()))return QObject::tr("Cannot prepare the HDR 3 export.");
            const auto session=dir.filePath("session.dmx");
            if(session.toLocal8Bit().size()>=MAX_PATH || QString::fromLocal8Bit(session.toLocal8Bit())!=session)
                return QObject::tr("The temporary folder path cannot be used by the renderer.");
            QFile file(session);
            if(!file.open(QIODevice::WriteOnly) || file.write(snapshot)!=snapshot.size() || !file.flush())
                return QObject::tr("Cannot save the temporary HDR 3 session. %1").arg(file.errorString());
            file.close();
            int count=0;
            auto argv=CommandLineToArgvW(GetCommandLineW(),&count);
            if(!argv)return QObject::tr("Cannot read the renderer launch options.");
            QStringList args;
            for(int i=1;i<count;++i){
                auto arg=QString::fromWCharArray(argv[i]);
                const auto key=arg.toLower();
                if(key=="+mat_hdr_level" || key=="-sfm_frame" || key=="-sfm_loadsession"){++i;continue;}
                if(key=="-sfm_home" || key=="-sfm_half_hdr" || key=="-sfm_cpu_resolve" || key=="-nosound")continue;
                args<<arg;
            }
            LocalFree(argv);
            args<<"-allowmultiple"<<"-nosound"<<"+mat_hdr_level"<<"3"<<"-sfm_loadsession"<<session
                <<"-sfm_frame"<<QString::number(first);
            QProcess child;
            auto env=QProcessEnvironment::systemEnvironment();
            env.insert("SFM_QT_HDR_JOB",dir.path());
            const int game=args.indexOf("-game");
            env.insert("VPROJECT",QDir::current().absoluteFilePath(game<0?"usermod":args.value(game+1)));
            for(auto name:{"SFM_QT_MOVIE","SFM_QT_ADJUSTMENTS","SFM_RENDER_PROFILE"})env.remove(name);
            child.setProcessEnvironment(env);
            child.setStandardOutputFile(QProcess::nullDevice());
            child.setStandardErrorFile(QProcess::nullDevice());
            child.start(QCoreApplication::applicationFilePath(),args);
            if(!child.waitForStarted(10000))return child.errorString();
            QProgressDialog progress(QObject::tr("Starting the HDR 3 renderer..."),QObject::tr("Cancel"),0,stop-first,owner);
            progress.setWindowTitle(QObject::tr("HDR 3 export"));
            progress.setWindowModality(Qt::ApplicationModal);
            progress.setAutoClose(false);progress.setAutoReset(false);progress.show();
            QElapsedTimer cancelling;
            int lastFrame=-1;
            while(child.state()!=QProcess::NotRunning){
                child.waitForFinished(100);
                QCoreApplication::processEvents(QEventLoop::AllEvents,10);
                if(!stopped && progress.wasCanceled()){
                    stopped=true;cancelling.start();
                    QFile cancel(dir.filePath("cancel"));cancel.open(QIODevice::WriteOnly);
                }
                if(stopped){
                    if(cancelling.elapsed()>30000)child.kill();
                    continue;
                }
                QFile position(dir.filePath("progress"));
                if(position.open(QIODevice::ReadOnly)){
                    const int frame=position.readAll().toInt();
                    if(frame==lastFrame)continue;
                    lastFrame=frame;
                    progress.setValue(frame);
                    progress.setLabelText(QObject::tr("Rendering HDR 3    Frame %1 of %2").arg(frame+1).arg(stop-first));
                }
            }
            {
                QFile position(dir.filePath("progress"));
                if(position.open(QIODevice::ReadOnly))written=qBound(0,position.readAll().toInt(),stop-first);
            }
            QFile result(dir.filePath("result"));
            if(!result.open(QIODevice::ReadOnly))
                return stopped?QString():QObject::tr("The HDR 3 renderer stopped before completing the export. See sfm-movie.log.");
            const auto status=result.readAll();
            if(status=="done"){stopped=false;written=stop-first;return {};}
            if(status=="cancelled"){stopped=true;return {};}
            return QString::fromUtf8(status.mid(6));
        }
    };
}
