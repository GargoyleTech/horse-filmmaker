// The MOD search path follows the SDK launcher's selected game folder.
void QtNarrationPath(const char *paths){
    auto dirs=QString::fromLocal8Bit(paths).split(';',Qt::SkipEmptyParts);
    for(const auto &path:dirs){
        QDir dir(path);
        if(dir.exists("gameinfo.txt")){s.modPath=dir.canonicalPath();break;}
    }
}
static QString nextNarration(QString &relative,QString &absolute){
    if(s.modPath.isEmpty())return QObject::tr("Could not locate the active mod's gameinfo.txt.");
    QDir dir(s.modPath+"/sound/sfm_scratch");
    if(!dir.mkpath("."))return QObject::tr("Cannot create %1.").arg(dir.absolutePath());
    // GetNextNarrationIndex_2765d0 starts at 1, then increments the maximum.
    int last=1;
    QRegExp pattern("narration([0-9]{4})\\.wav",Qt::CaseInsensitive);
    for(const auto &name:dir.entryList(QStringList()<<"narration????.wav",QDir::Files|QDir::Hidden))
        if(pattern.exactMatch(name))last=qMax(last,pattern.cap(1).toInt());
    for(int i=last+1;i<10000;++i){
        auto name=QString("narration%1.wav").arg(i,4,10,QChar('0'));
        relative="sfm_scratch/"+name;absolute=dir.absoluteFilePath(name);
        if(waves.contains(relative) || QFileInfo(absolute).exists())continue;
        bool used=false;
        for(const auto &c:s.clips)if(!c.wave.compare(relative,Qt::CaseInsensitive)){used=true;break;}
        if(!used)return {};
    }
    return QObject::tr("All narration numbers through 9999 are in use in %1.").arg(dir.absolutePath());
}
static QString publishNarration(const QString &path,const QByteArray &pcm,int rate){
    if(rate<8000 || rate>48000 || pcm.isEmpty() || pcm.size()%2)return QObject::tr("No complete audio samples were recorded.");
    QString pending;
    {
        QTemporaryFile file(path+".XXXXXX");
        if(!file.open())return file.errorString();
        QDataStream h(&file);h.setByteOrder(QDataStream::LittleEndian);
        h.writeRawData("RIFF",4);h<<quint32(36+pcm.size());
        h.writeRawData("WAVEfmt ",8);h<<quint32(16)<<quint16(1)<<quint16(1);
        h<<quint32(rate)<<quint32(2*rate)<<quint16(2)<<quint16(16);
        h.writeRawData("data",4);h<<quint32(pcm.size());
        if(h.status()!=QDataStream::Ok || file.write(pcm)!=pcm.size() || !file.flush())
            return QObject::tr("Could not write the recording. %1").arg(file.errorString());
        pending=QDir::toNativeSeparators(file.fileName());
        file.setAutoRemove(false);
    }
    auto dest=QDir::toNativeSeparators(path);
    // Publish only a complete take. Never replace a recording made elsewhere.
    if(!MoveFileW((LPCWSTR)pending.utf16(),(LPCWSTR)dest.utf16())){
        auto code=GetLastError();
        return QObject::tr("Could not rename the WAV to %1 (Windows error %2). The complete recording is at %3.").arg(dest).arg(code).arg(pending);
    }
    return {};
}

// Attach a newly created track and its first take atomically. Undo removes
// the clip but leaves the underlying recording for redo and other sessions.
class NarrationEdit:public QUndoCommand {
    Session::Lane track;
    Clip clip;
    int index;
    bool create,active=false;
public:
    NarrationEdit(const Clip &sound,const Session::Lane &target,bool newLane)
        :track(target),clip(sound),index(s.clips.size()),create(newLane){
        setText(QObject::tr("Start Recording Narration")); // editor_actions_r6.cpp:114
    }
    bool install(){
        if(create && !attachTrack(track))return false;
        if(!addSound(clip,index)){if(create)detachTrack();return false;}
        active=true;return true;
    }
    void redo(){if(!active)install();}
    void undo(){
        if(!active || index>=s.clips.size() || s.clips[index].id!=clip.id)return;
        detachSound(index);
        if(create)detachTrack();
        active=false;
    }
};
class NarrationTake : public QDialog {
    void keyPressEvent(QKeyEvent *key)override{
        // CIFMTool::TrapKey finishes (keeps) narration on Escape as well as Y.
        if(key->key()==Qt::Key_Y || key->key()==Qt::Key_Space || key->key()==Qt::Key_Escape){
            if(!key->isAutoRepeat())accept();
            return;
        }
        QDialog::keyPressEvent(key);
    }
public:
    NarrationInput input;
    QString relative,path,group,name;
    int lane=0,first=0,reset=0,end=0,received=0;
    qint64 lastData=0;
    bool playback=false;
    QElapsedTimer clock;
    QLabel *elapsed;
    QProgressBar *level;
    explicit NarrationTake(QWidget *parent):QDialog(parent){
        setWindowTitle(tr("Recording Narration"));
        setWindowModality(Qt::ApplicationModal);
        auto layout=new QVBoxLayout(this);
        elapsed=new QLabel;layout->addWidget(elapsed);
        level=new QProgressBar;level->setRange(0,100);level->setTextVisible(false);
        level->setMinimumWidth(300);level->setMaximumHeight(12);
        layout->addWidget(level);
        auto buttons=new QDialogButtonBox;
        auto stop=buttons->addButton(tr("Stop and Keep (Y, Esc)"),QDialogButtonBox::AcceptRole);
        stop->setDefault(true);
        buttons->addButton(tr("Discard"),QDialogButtonBox::RejectRole);
        connect(buttons,SIGNAL(accepted()),this,SLOT(accept()));
        connect(buttons,SIGNAL(rejected()),this,SLOT(reject()));
        layout->addWidget(buttons);
    }
    void refresh(){
        double seconds=input.pcm.size()/(2.*input.rate);
        elapsed->setText(tr("Recording %1   |   %2 s   |   %3 Hz").arg(name).arg(seconds,0,'f',1).arg(input.rate));
        level->setValue(qBound(0,qRound(100*sqrt(input.peak)),100));
    }
};
