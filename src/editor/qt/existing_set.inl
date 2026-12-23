// Retail's ASE picker only descends through containers. Bones and particles
// parented to a model belong to that model, even if it has no animation set.
namespace ExistingSet {
using namespace SessionFile;
#include "existing_light.inl"

enum Kind {Camera,Light,Model,Particle,Other};
static Kind kind(const dmx::Element &e){
    if(e.type=="DmeCamera")return Camera;
    if(e.type=="DmeProjectedLight")return Light;
    if(e.type=="DmeGameModel")return Model;
    if(e.type=="DmeGameParticleSystem")return Particle;
    return Other;
}
static QString label(const dmx::Element &e){
    auto path=e.str("modelName");
    if(e.type=="DmeGameModel" && !path.empty() && path.front()!='*')
        return QString::fromUtf8(path.data(),int(path.size()));
    return SceneTree::name(e);
}
struct Candidates {
    QMap<QString,int> objects;
    QSet<QString> names;
    QSet<int> owned;
    Candidates(const dmx::Document &src,int shot){
        if(src[shot].type!="DmeFilmClip")throw std::runtime_error("Select a shot first.");
        for(int set:src[shot].refs("animationSets"))if(set>=0)names.insert(SceneTree::name(src[set]).toLower());
        // FindAnimationSetForDag also follows a transform control and parents.
        for(const auto &e:src.nodes)if(e.type=="DmeAnimationSet")
            for(const auto &a:e.attrs)for(int v:a.refs)if(v>=0)owned.insert(v);
        for(const auto &e:src.nodes)if(e.type=="DmeChannel" && owned.contains(e.ref("fromElement"))){
            int t=e.ref("toElement");
            if(t>=0 && src[t].type=="DmeTransform")owned.insert(t);
        }
        QSet<int> visited;
        QList<int> todo;todo<<src[shot].ref("scene");
        while(!todo.isEmpty()){
            int i=todo.takeLast();
            if(i<0 || visited.contains(i))continue;
            visited.insert(i);
            if(owned.contains(i) || owned.contains(src[i].ref("transform")))continue;
            if(kind(src[i])==Other){
                for(int c:src[i].refs("children"))todo<<c;
            }else{
                auto id=SceneTree::guid(src,i);
                if(objects.contains(id))throw std::runtime_error("Duplicate scene element ID.");
                objects[id]=i;
            }
        }
    }
};

// Keep original channel clips, recording offsets, bool gates and every log
// layer intact. CM_PLAY takes its samples from the log, so only its input
// needs to change. A missing axis gets its own constant channel.
struct Binding {
    const dmx::Document &src;
    const QByteArray &data;
    const QSet<int> &owned;
    QMap<int,QMap<QByteArray,QVector<int>>> inputs;
    QSet<int> local,claimed;
    Binding(const dmx::Document &src,const QByteArray &data,int shot,const QSet<int> &owned)
        :src(src),data(data),owned(owned){
        for(int g:src[shot].refs("trackGroups"))if(g>=0)
            for(int t:src[g].refs("tracks"))if(t>=0)
                for(int clip:src[t].refs("children"))if(clip>=0 && src[clip].type=="DmeChannelsClip")
                    for(int ch:src[clip].refs("channels"))if(ch>=0)local.insert(ch);
        for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeChannel"){
            auto a=src[i].str("toAttribute");
            inputs[src[i].ref("toElement")][QByteArray(a.data(),int(a.size())).toLower()]<<i;
        }
    }
    void transform(ChannelWriter &writer,int t,const QByteArray &name,int seedTick=0){
        if(t<0 || src[t].type!="DmeTransform" || owned.contains(t) || claimed.contains(t))
            throw std::runtime_error("The transform is missing, shared or already controlled.");
        claimed.insert(t);
        auto &doc=writer.d;
        int ctl=doc.add("DmeTransformControl",name);
        writer.controls<<ctl;
        if(writer.character)writer.folders[ctl]=resolveFolder(QString::fromUtf8(name),true);
        for(int axis=0;axis<2;++axis){
            auto field=axis?"orientation":"position",attr=axis?"valueOrientation":"valuePosition";
            auto type=axis?"DmeQuaternionLog":"DmeVector3Log";
            int k=axis?13:10;
            auto a=src[t].find(field);
            if(a && a->kind!=k)throw std::runtime_error("Invalid recorded transform.");
            auto value=real(0)+real(0)+real(0);
            if(axis)value+=real(1);
            if(a)value=data.mid(int(a->data),value.size());
            else doc.set(t,field,k,value);
            auto drivers=inputs.value(t).value(field);
            int ch=drivers.value(0,-1);
            if(ch>=0){
                int log=src[ch].ref("log"),from=src[ch].ref("fromElement");
                if(drivers.size()!=1 || !local.contains(ch) || src.num(ch,"mode")!=3 ||
                   log<0 || src[log].type!=type || owned.contains(from) ||
                   (from>=0 && from!=t && src[from].type!="DmeTransformControl" && src[from].type!="DmElement"))
                    throw std::runtime_error("A transform has a shared, overlapping or unsupported animation driver.");
                if(from>=0){
                    auto original=src[from].find(src[ch].str("fromAttribute"));
                    if(original && original->kind==k)value=data.mid(int(original->data),value.size());
                }
                doc.replaceField(src,ch,"fromElement",1,word(ctl));
                doc.replaceField(src,ch,"fromAttribute",5,doc.text(attr));
                doc.replaceField(src,ch,"fromIndex",2,word(0));
            }else{
                ch=doc.add("DmeChannel",writer.label+"_"+name+(axis?"_rot_channel":"_pos_channel"));
                QByteArray title=axis?"quaternion log":"vector3 log";
                int log=doc.add(type,title),layer=doc.add(QByteArray(type)+"Layer",title);
                writer.channels<<ch;
                doc.set(ch,"fromElement",1,word(ctl));doc.set(ch,"fromAttribute",5,doc.text(attr));
                doc.set(ch,"toElement",1,word(t));doc.set(ch,"toAttribute",5,doc.text(field));
                doc.set(ch,"fromIndex",2,word(0));doc.set(ch,"toIndex",2,word(0));
                doc.set(ch,"mode",2,word(3));doc.set(ch,"log",1,word(log));
                doc.set(log,"layers",15,refs({layer}));doc.set(log,"curveinfo",1,word(-1));
                doc.set(log,"usedefaultvalue",4,flag(false));
                if(seedTick && !writer.samples.contains(name+"/"+field)){
                    auto &sample=writer.samples[name+"/"+field];
                    sample.times=word(1)+word(seedTick);
                    sample.values=word(1)+value;
                }
                writer.writeSamples(log,layer,name+"/"+field,axis?27:24,value);
            }
            doc.set(ctl,attr,k,value);
            doc.set(ctl,QByteArray(field)+"Channel",1,word(ch));
        }
    }
    void model(ChannelWriter &writer,int id,const QString &shot){
        const auto &m=src[id];
        int index=0;
        for(int t:m.refs("bones")){
            int n=index++;
            if(t<0)continue;
            auto name=SceneTree::name(src[t]);
            int start=name.lastIndexOf("bone ",-1,Qt::CaseInsensitive);
            if(start>=0)name=name.mid(start);
            else if(name.isEmpty())name=QString("bone %1").arg(n);
            else name=QString("bone %1 (%2)").arg(n).arg(name);
            transform(writer,t,name.toUtf8());
        }
        // Do not compete with a recording driving the model's whole flex array.
        if(inputs.value(id).contains("flexweights"))return;
        AddedModel spec;spec.path=label(m).replace('\\','/');spec.shot=shot;spec.name="existing";
        bool loaded=validModel(spec);
        QMap<QByteArray,int> ops;
        for(int op:m.refs("globalFlexControllers"))if(op>=0){
            auto name=SceneTree::name(src[op]).toUtf8().toLower();
            if(ops.contains(name) || src[op].ref("gameModel")!=id || owned.contains(op))
                throw std::runtime_error("This model shares a facial controller.");
            ops[name]=op;
        }
        if(!loaded)spec.flex.clear();
        QVector<int> added;
        for(int i=0;i<spec.flex.size();++i){
            auto &f=spec.flex[i];
            auto key=QByteArray(f.name).toLower();
            int side=QtFlexSide(spec.flex.constData(),spec.flex.size(),i);
            if(!ops.contains(key)){
                added<<writer.flex(id,f.name,f.neutral,f.neutral,side);
                continue;
            }
            int op=ops.take(key);
            if(inputs.value(op).contains("flexweight"))continue;
            float w=float(src.num(op,"flexWeight",f.neutral));
            writer.scalar(op,"flexWeight",f.name,f.neutral,w,"_flex_channel",side);
        }
        for(int op:ops)if(!inputs.value(op).contains("flexweight")){
            float w=float(src.num(op,"flexWeight"));
            writer.scalar(op,"flexWeight",SceneTree::name(src[op]).toUtf8(),w,w,"_flex_channel");
        }
        if(!added.isEmpty())writer.d.appendRefs(src,id,"globalFlexControllers",added);
    }
    void particle(ChannelWriter &writer,int id){
        // Existing simulating, emitting and visible channels retain their
        // source clip; moving them would require retiming every log layer.
        QSet<int> points;
        for(int child:src[id].refs("children"))if(child>=0 && src[child].type=="DmeDag"){
            int t=src[child].ref("transform");
            if(t>=0 && !points.contains(t)){
                transform(writer,t,SceneTree::name(src[child]).toUtf8());
                points.insert(t);
            }
        }
        int index=0;
        for(int t:src[id].refs("controlPoints")){
            if(t>=0 && !points.contains(t)){
                transform(writer,t,"controlPoint"+QByteArray::number(index));
                points.insert(t);
            }
            ++index;
        }
    }
};

static void attach(QByteArray &data,const dmx::Document &src,int shot,const Candidates &available,
                   const QStringList &chosen){
    int tf=src[shot].ref("timeFrame");
    if(tf<0)throw std::runtime_error("The shot has no time frame.");
    double scale=src.num(tf,"scale",1),offset=src.num(tf,"offset"),duration=src.num(tf,"duration");
    double lo=(offset-50000)*scale,hi=(offset+duration+50000)*scale;
    if(!(duration>0 && scale>0 && lo>INT_MIN && hi<INT_MAX &&
         qRound64(hi)>qRound64(lo) && qRound64(hi)-qRound64(lo)<INT_MAX))
        throw std::runtime_error("Unsupported shot timing.");
    int start=int(qRound64(lo)),length=int(qRound64(hi)-qRound64(lo));
    auto shotId=SceneTree::guid(src,shot);
    auto names=available.names;
    QSet<int> seen;
    QStringList cameras;
    QVector<int> clips,sets;
    DmxWriter doc;doc.import(src,data);
    Binding binding(src,data,shot,available.owned);
    for(auto id:chosen){
        int object=available.objects.value(id,-1);
        if(object<0 || seen.contains(object))throw std::runtime_error("Invalid scene selection.");
        seen.insert(object);
        auto &e=src[object];
        auto type=kind(e);
        auto base=label(e);
        if(type==Model)base=QFileInfo(base.replace('\\','/')).completeBaseName();
        if(base.isEmpty())base=type==Camera?"camera1":type==Light?"light1":type==Model?"model1":"particle1";
        auto title=ClipPaste::distinctName(base,names);
        names.insert(title.toLower());
        auto name=title.toUtf8();
        doc.rename(object,name);
        if(type==Camera){cameras<<id;continue;}
        int set=doc.add("DmeAnimationSet",name);
        sets<<set;
        auto key=type==Model?"gameModel":type==Particle?"particleSystem":"light";
        doc.set(set,key,1,word(object));
        ChannelWriter writer(doc,name);writer.character=type==Model;
        binding.transform(writer,e.ref("transform"),type==Model?"rootTransform":"transform");
        if(type==Model)binding.model(writer,object,shotId);
        if(type==Light)light(writer,src,object);
        if(type==Particle)binding.particle(writer,object);
        int clip=writer.finish(set,start,length,start);
        clips<<clip;
    }
    if(!clips.isEmpty())doc.appendRefs(src,shot,"trackGroups",QVector<int>()<<channelTrack(doc,clips));
    if(!sets.isEmpty())doc.appendRefs(src,shot,"animationSets",sets);
    auto out=doc.encode();
    for(auto camera:cameras){
        auto error=createCameraSetData(out,shotId,camera);
        if(!error.isEmpty())throw std::runtime_error(error.toLocal8Bit().constData());
    }
    data.swap(out);
}

class NameFilter:public QSortFilterProxyModel {
    bool lessThan(const QModelIndex &left,const QModelIndex &right)const override{
        auto a=left.data(Qt::UserRole+1).toString(),b=right.data(Qt::UserRole+1).toString();
        if(a!=b)return a<b;
        return left.data(Qt::UserRole+2).toLongLong()<right.data(Qt::UserRole+2).toLongLong();
    }
};
// QModelIndexList is allocated by QtGui's CRT. Collect only the individual
// indices on the stack, both for the preview and the final selection.
static QStringList selectedIds(const QListView *view){
    QStringList ids;
    auto model=view->model();
    if(model && view->selectionModel())for(int i=0;i<model->rowCount();++i){
        auto index=model->index(i,0);
        if(view->selectionModel()->isSelected(index))ids<<index.data(Qt::UserRole).toString();
    }
    return ids;
}
struct Preview {
    struct Target {
        QString label,root;
        QStringList points;
        QVector3D origin;
        bool sampled=false;
    };
    QMap<QString,Target> targets;
    QStringList selection[Other];
    QString hover;
    QPointer<QWidget> first,second;
    int shot=s.shotId,frame=s.frame;
    Preview(QWidget *a,QWidget *b):first(a),second(b){}
    void update(){
        if(first)first->update();
        if(second)second->update();
    }
    void add(const dmx::Document &src,int i){
        auto &e=src[i];
        auto &t=targets[SceneTree::guid(src,i)];
        t.label=SceneTree::name(e);
        if(t.label.isEmpty())t.label=label(e);
        t.root=SceneTree::guid(src,e.ref("transform"));
        auto native=transforms.constFind(t.root);
        float p[3];
        if(native!=transforms.constEnd() && native->shot==shot &&
           QtDagOrigin(native->ref.dag,p) && qIsFinite(p[0]) && qIsFinite(p[1]) && qIsFinite(p[2])){
            t.sampled=true;t.origin=QVector3D(p[0],p[1],p[2]);
        }
        for(auto key:{"bones","controlPoints"})for(int j:e.refs(key))if(j>=0)
            t.points<<SceneTree::guid(src,j);
    }
};
static Preview *preview=nullptr;
struct PreviewScope {
    Preview *old;
    explicit PreviewScope(Preview &p):old(preview){preview=&p;}
    ~PreviewScope(){auto p=preview;preview=old;p->update();}
};
class PickerList:public QListView {
    Preview &state;
    int type;
    void pointAt(const QString &id){
        if(preview!=&state || state.hover==id)return;
        state.hover=id;state.update();
    }
public:
    PickerList(Preview &p,int kind):state(p),type(kind){setMouseTracking(true);}
protected:
    void selectionChanged(const QItemSelection &added,const QItemSelection &removed)override{
        QListView::selectionChanged(added,removed);
        if(preview!=&state)return;
        state.selection[type]=selectedIds(this);state.update();
    }
    void mouseMoveEvent(QMouseEvent *event)override{
        QListView::mouseMoveEvent(event);
        pointAt(indexAt(event->pos()).data(Qt::UserRole).toString());
    }
    bool viewportEvent(QEvent *event)override{
        if(event->type()==QEvent::Leave)pointAt(QString());
        return QListView::viewportEvent(event);
    }
    void paintEvent(QPaintEvent *event)override{
        QListView::paintEvent(event);
        // Filtering or scrolling can change the row under a stationary mouse.
        if(viewport()->underMouse())
            pointAt(indexAt(viewport()->mapFromGlobal(QCursor::pos())).data(Qt::UserRole).toString());
    }
};
static QStringList pick(QWidget *owner,const dmx::Document &src,const Candidates &available,QSettings &settings,
                        QWidget *first,QWidget *second){
    Preview state(first,second);
    // CQDagPickerDialog (0x1241a0): title-only frame, 6 pixel margins and
    // one borderless panel per kind, named after its list.
    QDialog dialog(owner,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
    dialog.setWindowTitle(QObject::tr("Select Dag..."));
    dialog.setObjectName("CQDagPickerDialog");
    auto layout=new QVBoxLayout(&dialog);
    layout->setContentsMargins(6,6,6,6);
    auto split=new QSplitter(Qt::Vertical);
    split->setObjectName("CQDagPickerDialogSplitter");
    layout->addWidget(split);
    QList<QListView*> views;
    auto filter=new QLineEdit(&dialog);
    auto titles=QStringList()<<QObject::tr("Cameras:")<<QObject::tr("Lights:")<<QObject::tr("Models:")<<QObject::tr("Particles:");
    for(int type=Camera;type<Other;++type){
        auto model=new QStandardItemModel(&dialog);
        for(int i:available.objects)if(kind(src[i])==type){
            state.add(src,i);
            auto name=label(src[i]);
            if(name.isEmpty())name=QObject::tr("<unnamed>");
            auto item=new QStandardItem(name);
            int suffix=name.size();
            while(suffix && name.at(suffix-1).isDigit())--suffix;
            item->setData(SceneTree::guid(src,i),Qt::UserRole);
            item->setData(name.left(suffix).toLower(),Qt::UserRole+1);
            item->setData(name.mid(suffix).toLongLong(),Qt::UserRole+2);
            item->setToolTip(SceneTree::name(src[i])+"\n"+SceneTree::guid(src,i));
            item->setEditable(false);model->appendRow(item);
        }
        if(!model->rowCount())continue;
        static const char *const panelNames[]={"Cameras","Lights","Models","Particles"};
        auto panel=new QWidget;panel->setObjectName(panelNames[type]);
        auto box=new QVBoxLayout(panel);box->setContentsMargins(0,0,0,0);
        auto proxy=new NameFilter;proxy->setParent(panel);proxy->setSourceModel(model);
        proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);proxy->sort(0);
        auto view=new PickerList(state,type);
        view->setSelectionMode(QAbstractItemView::ExtendedSelection);view->setModel(proxy);
        views<<view;
        box->addWidget(new QLabel(titles[type]));box->addWidget(view);split->addWidget(panel);
        QObject::connect(filter,SIGNAL(textChanged(QString)),proxy,SLOT(setFilterWildcard(QString)));
        QObject::connect(view,SIGNAL(doubleClicked(QModelIndex)),&dialog,SLOT(accept()));
    }
    if(views.isEmpty()){
        filter->hide();split->hide();
        auto message=new QLabel(QObject::tr("No dags found!"));
        message->setAlignment(Qt::AlignCenter);layout->addWidget(message,1);dialog.setFixedSize(300,150);
    }else{
        auto row=new QHBoxLayout;
        row->addWidget(new QLabel(QObject::tr("Filter:")));row->addWidget(filter);layout->addLayout(row);
        dialog.setMinimumSize(300,300);dialog.resize(460,240+85*views.size());
        dialog.restoreGeometry(settings.value("DagPicker/geometry").toByteArray());
        split->restoreState(settings.value("DagPicker/splitter").toByteArray());
        filter->setFocus();
    }
    auto buttons=new QDialogButtonBox(QDialogButtonBox::Cancel);
    if(!views.isEmpty())buttons->addButton(QDialogButtonBox::Ok);
    layout->addWidget(buttons);
    QObject::connect(buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
    QObject::connect(buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
    QStringList ids;
    PreviewScope scope(state);
    if(dialog.exec()==QDialog::Accepted)
        for(auto view:views)ids+=selectedIds(view);
    if(!views.isEmpty()){
        settings.setValue("DagPicker/geometry",dialog.saveGeometry());
        settings.setValue("DagPicker/splitter",split->saveState());
    }
    return ids;
}
} // ExistingSet
