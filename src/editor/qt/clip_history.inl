// Native session objects belong to a single movie-host lifetime. Store
// structural undo as self-contained DMX documents, never as stale handles.
namespace ClipHistory {
struct Temporary {
    QString path;
    ~Temporary(){if(!path.isEmpty())QFile::remove(path);}
};
struct GraphFilter {
    int shot=-1,axis=-1;
    QString focus;
    QSet<QString> sourceScalars,scalars;
    QMap<QString,int> sourceParts,parts;
};
struct GraphView {
    QStringList rows;
    QString isolated,beforeIsolation;
    SampleMasks selected;
    QMap<QString,QMap<int,int>> handles;
    int left=0,span=0,key=0;
    float low=0,high=1;
    bool normalized=false;
};
struct State {
    GraphView graphView;
    GraphFilter graph;
    QSharedPointer<Temporary> file;
    QByteArray hash;
    int frame=0,generation=-1;
    QString selection,object,currentControl,trackFocus,sequenceMap,browserAnchor;
    QStringList selectedControls,selectedClips,binItems;
    bool binEdit=false;
    bool explicitEmptyClips=false;
    FieldKey arrayFocus;
    QString path()const{return file?file->path:QString();}
    bool put(const QByteArray &bytes){
        QTemporaryFile out("../clip-edit-XXXXXX.dmx");
        if(!out.open() || out.write(bytes)!=bytes.size() || !out.flush())return false;
        file=QSharedPointer<Temporary>(new Temporary);
        file->path=QFileInfo(out.fileName()).absoluteFilePath();
        hash=SessionFile::digest(bytes).toHex();
        out.setAutoRemove(false);
        return true;
    }
};
struct Change { State from,to;QString label;int operations=1; };
// Transient widget state, never serialized into the project or undo stack.
struct Viewer {
    QByteArray root,columns;
    QVector<QByteArray> visits;
    QSet<QString> expanded;
    QString filter,ownerPath;
    int source=-1,cursor=-1,x=0,y=0,dataX=0;
};
struct TreePosition {
    QString top;
    int vertical=0,horizontal=0,inset=0;
};
struct SetView {
    QString shot,query;
    TreePosition visible,unfiltered;
    QMap<QString,bool> expansion,filteredExpansion;
};
struct Journal {
    SetView sets;
    Viewer viewer;
    int shotLists=0;
    bool boardOpen=false,boardActive=false;
    QByteArray boardGeometry;
    QString boardShot,boardAnchor;
    QStringList boardSelection;
    int boardScroll=0;
    bool browserFocus=false;
    int browserScroll=0;
    bool binOpen=false;
    QByteArray binGeometry;
    QStringList binSelection;
    QPoint shotScroll[2];
    QString expandedShot;
    QSet<QString> expandedRows;
    QList<Change> back,forward;
    State basis,floor;
    int generation=0;
    struct Request {
        Viewer viewer;
        int action=0;
        Change step,trailing,undone;
        int reverseCount=1,localOperations=1;
        State rollback,initial;
        QString document,backup;
        QByteArray diskHash;
        CameraPose pose={};
        bool work=false,usingWork=false,secondaryWork=false;
        QList<Timestrip::ClipLevel> levels;
        int left=0,span=0,mode=0;
    } pending;
    QList<Timestrip::ClipLevel> levels;
    bool switched=false,dirty=false,converted=false;
    int left=0,span=0,mode=0;
    bool usingWork=false,secondaryWork=false;
    QString selection,backup,object;
    void begin(const QString &path){
        if(!pending.action){*this=Journal();return;}
        bool reverse=pending.action<0;
        auto &step=pending.step;
        auto goal=reverse?step.from:step.to;
        bool ok=QFileInfo(path).absoluteFilePath()==goal.path();
        if(ok){
            if(pending.action==1){
                // Local native commands stop at a reload boundary. Keep a
                // single reversible checkpoint for edits between cuts.
                auto prior=floor.file?floor:basis.file?basis:pending.initial;
                floor=State();
                if(prior.file && prior.hash!=step.from.hash)
                    back.append({prior,step.from,QObject::tr("Edits before %1").arg(step.label),pending.localOperations});
                forward.clear();
            }else if(reverse){
                if(pending.undone.to.file)forward.append(pending.undone);
                if(pending.trailing.to.file)forward.append(pending.trailing);
                for(int i=0;i<pending.reverseCount && !back.isEmpty();++i)
                    forward.append(back.takeLast());
            }else forward.removeLast();
            if(!reverse)back.append(step);
            while(back.size()>32)back.removeFirst();
        }
        basis=ok?goal:pending.rollback;
        s.file=pending.document;s.basePath=s.file;s.diskHash=pending.diskHash;
        dirty=basis.generation!=generation && basis.hash!=s.diskHash;
        object=basis.object;mode=pending.mode;selection=basis.selection;backup=pending.backup;
        hasWork=pending.work;workPose=pending.pose;usingWork=pending.usingWork;secondaryWork=pending.secondaryWork;
        left=pending.left;span=pending.span;levels=pending.levels;switched=true;
        viewer=std::move(pending.viewer);
        pending=Request();
    }
    // An adjustment file references its exact native baseline. A transient
    // structural edit needs a durable baseline before the editor can exit.
    QString adjustmentSource(const QString &path)const{
        if(!basis.file)return converted?QString():s.basePath;
        if(basis.hash==s.diskHash)return s.file;
        auto dest=QFileInfo(path).absolutePath()+"/"+QFileInfo(path).completeBaseName()+
            "_basis_"+QString::fromLatin1(basis.hash.left(12))+".dmx";
        if(!QFile::exists(dest) && !QFile::copy(basis.path(),dest))return {};
        SessionFile::Loaded copy;
        return SessionFile::readSource(dest,copy) && copy.hash==basis.hash?dest:QString();
    }
};
static Journal journal;
static int length(const QByteArray &data){
    dmx::Document doc(dmx::Bytes(data.begin(),data.end()));
    int film=doc[0].ref("activeClip");
    return int(std::ceil(doc.num(doc[film].ref("timeFrame"),"duration")*s.fps/10000.));
}
}
