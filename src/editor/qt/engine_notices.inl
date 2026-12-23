// Retail notices that need engine state: CIFMTool::Init (init.cpp:245),
// SetupSceneImageProcessing (0x2bdfa0), OnToolActivate (ontoolactivate.cpp:84-170)
// and ClientLevelInitPostEntity (r3_hdrcheck.cpp). Each one runs once per process.
// Automated exports (SFM_QT_MOVIE, SFM_QT_SILENT) and HDR export workers write
// them to the log and console instead of opening a modal box.
bool QtRenderHardware(int &dxLevel,int &hdrType,int &width,int &height);
int QtMissingMods(char *skipped,int capacity,void *ctx,void (*add)(void*,const char*));
namespace EngineNotices {
static bool quiet(){
    return !qgetenv("SFM_QT_MOVIE").isEmpty() || !qgetenv("SFM_QT_SILENT").isEmpty() || HdrExport::worker();
}
static QStringList arguments(){
    QStringList result;int count=0;
    if(auto argv=CommandLineToArgvW(GetCommandLineW(),&count)){
        for(int i=1;i<count;++i)result<<QString::fromWCharArray(argv[i]);
        LocalFree(argv);
    }
    return result;
}
static bool hasFlag(const QStringList &args,const char *flag){
    for(const auto &arg:args)if(!arg.compare(QLatin1String(flag),Qt::CaseInsensitive))return true;
    return false;
}
static void warn(const char *area,const QString &title,const QString &text){
    if(quiet()){editorWarning(area,title+": "+text);return;}
    QMessageBox::warning(editorFrame,title,text);
}
// CIFMTool::Init: DX support level 95 is Shader Model 3.0. The retail
// -sfm_resolution choice (720, 1080 or 2160 lines) sizes the layoff target.
static void hardware(){
    int dxLevel=-1,hdrType=-1,width=0,height=0;
    if(!QtRenderHardware(dxLevel,hdrType,width,height))return;
    if(dxLevel>=0 && dxLevel<95)
        warn("graphics","Unsupported Graphics Card",
            "Your graphics card does not meet the minimum requirements to run the SFM.\nYou need a graphics card that supports at least DirectX 9.0 Shader Model 3.0.\nIf you have a system that contains both integrated and higher-end graphics,\nyou may need to change your driver settings to enable the higher-end graphics.");
    const auto args=arguments();
    int lines=720;
    for(int i=0;i+1<args.size();++i)if(!args[i].compare(QLatin1String("-sfm_resolution"),Qt::CaseInsensitive)){
        bool ok=false;const int value=args[i+1].toInt(&ok);
        if(ok)lines=value;
        break;
    }
    const int layoffWidth=lines>=2160?3840:lines>=1080?1920:1280,layoffHeight=lines>=2160?2160:lines>=1080?1080:720;
    // Viewports render at their own size on screen. Only the CPU resolve still
    // draws them through the game window.
    if(!gpuResolve && width>0 && height>0 && (width<layoffWidth || height<layoffHeight))
        warn("viewport","Game Window Smaller Than SFM Resolution",
            "The game window is smaller than the SFM render resolution.\n\nWhile rendering will be unaffected, the viewports will be\n"
            "unable to display an accurate preview of your render.\n\nTo fix this problem, increase the game window size at launch\n"
            "with the -w and -h command-line parameters,\nor remove -sfm_resolution 1080 from your command line.\n");
}
// Returns false when the user chose Quit.
static bool missingMods(){
    QStringList found;
    char skipped[1024]={};
    const int count=QtMissingMods(skipped,sizeof skipped,&found,[](void *ctx,const char *name){
        static_cast<QStringList*>(ctx)->append(QString::fromLocal8Bit(name));
    });
    if(count<=0)return true;
    QStringList shown=found;
    const QString skippedPath=QString::fromLocal8Bit(skipped);
    QFile previous(skippedPath);
    if(!skippedPath.isEmpty() && previous.size()<=1024*1024 && previous.open(QIODevice::ReadOnly)){
        for(const auto &name:QString::fromLocal8Bit(previous.readAll()).simplified().split(' ',Qt::SkipEmptyParts))
            shown.removeAll(name);
        previous.close();
    }
    if(shown.isEmpty())return true;
    QString msg("The following mods were found, but are not part of the current search paths:\n");
    for(const auto &name:shown)msg+="\n\t"+name;
    msg+="\n\n";
    msg+="This can happen because you've downloaded DLC or added a new mod manually, and haven't edited gameinfo.txt to add these mods to your search paths. Any assets in those mods won't be loaded, and will result in errors if they are referenced in your session.\n\nIt's possible that this is intentional, if you're not using any assets from the missing mods, and especially if there are conflicts between those mods and other, loaded, mods.\n\nIf you would like those mods to be part of your current search paths, follow these steps:\n\tQuit now\n\tLaunch the SDK from Steam ('Launch SDK' instead of 'Launch Source Filmmaker')\n\tChoose 'Edit Search Paths For Selected Mod'\n\tAdd the mods that you would like to be part of the search paths\n\tRestart Source Filmmaker\n\nOtherwise, you can continue without those mods.\n";
    // An automated run neither blocks nor records the choice.
    if(quiet()){editorWarning("mods",QString("Missing Mods In Search Paths: ")+shown.join(", "));return true;}
    QMessageBox box(editorFrame);
    box.setWindowTitle("Missing Mods In Search Paths");
    box.setText(msg);
    auto quit=box.addButton("Quit",QMessageBox::RejectRole);
    box.addButton("Continue",QMessageBox::AcceptRole);
    box.exec();
    if(box.clickedButton()==quit)return false;
    // WriteSkippedMods stores every missing mod, including ones skipped before.
    QSaveFile out(skippedPath);
    QByteArray data;
    for(const auto &name:found)data+=name.toLocal8Bit()+'\n';
    if(skippedPath.isEmpty() || !out.open(QIODevice::WriteOnly) || out.write(data)!=data.size() || !out.commit())
        editorWarning("mods",QObject::tr("Cannot record skipped mods in %1.").arg(QDir::toNativeSeparators(skippedPath)));
    return true;
}
static bool started=false,quitting=false;
// Call before the first session or the session home appears.
static bool startup(){
    if(quitting)return false;
    if(started)return true;
    started=true;
    hardware();
    if(!missingMods()){
        quitting=true;
        QTimer::singleShot(0,qApp,[]{if(editorFrame)editorFrame->close();});
        return false;
    }
    return true;
}
// The viewport reports the first frame whose engine level matches the session map.
static void levelReady(){
    static bool checked=false;
    if(checked)return;
    checked=true;
    QTimer::singleShot(0,qApp,[]{
        if(!startup())return;
        if(hasFlag(arguments(),"-sfm_buildcubemaps"))return;
        int dxLevel=-1,hdrType=-1,width=0,height=0;
        if(!QtRenderHardware(dxLevel,hdrType,width,height) || hdrType!=0)return;
        warn("map","HDR Disabled",
            "This map is missing high dynamic range (HDR) lightmaps.\nThe SFM requires HDR lightmaps to render properly.\nYou can create HDR lightmaps for your map with hammer or vrad.\nSee the Source Developer Wiki for more info.\n");
    });
}
}
// sfm_flushsoundsamplecache. Retail empties the clip preview sample dictionary and
// refills it on demand. Qt playback shares these samples, so drop the entries no
// clip uses and decode the rest again. A failed decode keeps the previous samples.
void QtFlushSoundSampleCache(){
    if(!window){waves.clear();return;}
    if(window->movie){
        window->statusBar()->showMessage(QObject::tr("The sound sample cache cannot be flushed during an export."),5000);
        return;
    }
    window->pause();
    QSet<QString> used;
    for(const auto &c:s.clips)if(c.lane && !c.wave.isEmpty())used.insert(c.wave);
    for(auto it=waves.begin();it!=waves.end();)it=used.contains(it.key())?std::next(it):waves.erase(it);
    int reloaded=0;
    if(s.trackHost.prototype.load){
        QApplication::setOverrideCursor(Qt::WaitCursor);
        for(const auto &path:used){
            const auto previous=waves.value(path).bytes;
            s.trackHost.prototype.load(path.toUtf8());
            auto pcm=waves.constFind(path);
            if(pcm!=waves.cend() && pcm->bytes.constData()!=previous.constData())++reloaded;
        }
        QApplication::restoreOverrideCursor();
    }
    ++s.audioRevision;
    window->timeline->update();
    window->statusBar()->showMessage(QObject::tr("Flushed the sound sample cache. Reloaded %1 of %2 sound sources.").arg(reloaded).arg(used.size()),5000);
}
