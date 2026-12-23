// The TF schema uses different names from the mounted player MDLs.
namespace TFItems {
static QString player(int handle){
    auto id=s.uid(handle);
    auto path=(addedModels.contains(id)?addedModels.value(id).path:s.recorded.value(id).path).toLower();
    // Retail GetTF2ClassIndexFromModel (0x109fc0) tests the text after
    // models/player/ for "<class>.mdl" anywhere, in this order, so variants
    // such as hwm/heavy.mdl or a prefixed red_scout.mdl also qualify.
    path.replace('\\','/');
    if(!path.startsWith("models/player/"))return {};
    auto rest=path.mid(14);
    if(rest.contains("demo.mdl"))return "demoman";
    for(auto key:{"engineer","heavy","medic","pyro","scout","sniper","soldier","spy"})
        if(rest.contains(QString::fromLatin1(key)+QLatin1String(".mdl")))return key;
    return {};
}
struct Entry {QString name,path;int slot;};
struct Catalog {
    QHash<QString,QString> labels;
    QMap<QString,QVector<Entry>> items;
    static void language(void *ptr,const char *text,int bytes){
        auto &table=static_cast<Catalog*>(ptr)->labels;
        QString decoded;
        if(bytes>=2 && uchar(text[0])==255 && uchar(text[1])==254)
            decoded=QString::fromUtf16(reinterpret_cast<const ushort*>(text+2),bytes/2-1);
        else decoded=QString::fromUtf8(text,bytes);
        QRegExp entry("^\\s*\"([^\"]+)\"\\s+\"((?:[^\"\\\\]|\\\\.)*)\"");
        for(auto line:decoded.split('\n'))if(entry.indexIn(line)>=0){
            auto value=entry.cap(2);
            table[entry.cap(1).toLower()]=value.replace("\\\"","\"").replace("\\n"," ");
        }
    }
    static void receive(void *ptr,const char *player,const char *token,const char *fallback,const char *model,int slot){
        auto &c=*static_cast<Catalog*>(ptr);
        QString name=utf(token);
        if(name.startsWith('#'))name=c.labels.value(name.mid(1).toLower());
        if(name.isEmpty())name=utf(fallback);
        auto path=QDir::fromNativeSeparators(utf(model));
        if(name.isEmpty() || !path.startsWith("models/",Qt::CaseInsensitive) || !path.endsWith(".mdl",Qt::CaseInsensitive))return;
        c.items[utf(player).toLower()].append(Entry{name,path,slot});
    }
};
static const QVector<Entry> &lookup(const QString &player){
    static Catalog catalog;
    if(catalog.items.isEmpty()){
        QtReadTFItems(&catalog,Catalog::receive,Catalog::language);
        catalog.labels.clear();
    }
    return catalog.items[player];
}
static QString boneName(QString name){
    // Generated transform labels contain the studio index, which differs
    // between a character and an accessory with a reduced skeleton.
    int start=name.lastIndexOf('(');
    if(start>=0 && name.endsWith(')'))name=name.mid(start+1,name.size()-start-2);
    return name.trimmed().toLower();
}
class Attach:public QUndoCommand{
    AddedModel model;
    QMap<int,QString> parents;
    bool first=true;
public:
    Attach(const AddedModel &m,const QMap<int,QString> &targets,const QString &label):model(m),parents(targets){
        setText(QObject::tr("Add %1").arg(label));
    }
    bool install(){
        if(!putModel(model,true))return false;
        auto poses=addedModels.value(model.id).live.poses;
        for(auto i=parents.constBegin();i!=parents.constEnd();++i){
            auto key=poses.value(i.key()+1);
            auto child=transforms.constFind(key);
            if(child==transforms.constEnd() || child->drivers[0].size()!=1 || child->drivers[1].size()!=1 ||
               !applyLink(key,{i.value(),3})){
                putModel(model,false);return false;
            }
            // Retail's reset option zeroes just the matched controls and
            // replaces both logs with a single identity key at time zero.
            for(int k=0;k<2;++k){
                PoseKey zero={0,{0,0,0,k?1.f:0.f}};
                child->ref.write(child->ref.transform,k,zero);
                motions[child->drivers[k].first()].apply(Samples()<<zero);
            }
        }
        return true;
    }
    void undo(){putModel(model,false);}
    void redo(){if(!first)install();first=false;}
};
static QString add(int handle,const Entry &item,QUndoStack &history,QString &selection){
    auto id=s.uid(handle);
    AddedModel m;m.id=QUuid::createUuid().toRfc4122().toHex();m.shot=s.uid(s.shotId);m.path=item.path;
    QSet<QString> names;
    for(auto &i:s.items)names.insert(i.name.toLower());
    for(auto &i:addedModels)if(i.shot==m.shot)names.insert(i.name.toLower());
    int n=0;
    do{m.name=QFileInfo(m.path).completeBaseName()+QString::number(++n);}while(names.contains(m.name.toLower()));
    if(!validModel(m))return QObject::tr("The mounted model or its mesh files are missing or unsupported.\n%1").arg(m.path);
    int skin=0;
    if(addedModels.contains(id))skin=addedModels.value(id).pose.skin;
    else{
        FieldData f={};
        if(fieldAccess && fieldAccess(s.film,handle,nullptr,"skin",-1,f,2,nullptr))memcpy(&skin,f.value,4);
    }
    if(skin>0 && m.skins>1)m.pose.skin=skin<m.skins?skin:skin%2;
    QMap<QString,QString> bones;
    QMap<int,QString> targets;
    for(const auto &t:transforms)if(t.shot==s.shotId && t.model==handle && t.ref.dag){
        if(t.bone==-1)targets[-1]=t.id;
        if(t.bone>=0){
            auto name=boneName(t.name);
            bones[name]=bones.contains(name)?QString():t.id;
        }
    }
    if(!targets.contains(-1))return QObject::tr("The selected character has no root transform in this shot.");
    for(int j=0;j<m.bones.size();++j){
        auto target=bones.value(boneName(utf(m.bones[j].name)));
        if(!target.isEmpty())targets[j]=target;
    }
    auto command=new Attach(m,targets,item.name);
    if(!command->install()){delete command;return QObject::tr("Could not attach the item to this animation set.");}
    selection=m.id;history.push(command);return {};
}
} // namespace TFItems

class TFItemPicker:public QDialog {
    Q_OBJECT
    QLineEdit search;
    QComboBox category;
    QListWidget choices;
    QDialogButtonBox buttons;
    const QVector<TFItems::Entry> &items;
public:
    TFItemPicker(QWidget *parent,const QString &player):QDialog(parent),items(TFItems::lookup(player)){
        setWindowTitle(tr("Item Chooser"));resize(480,520);
        auto layout=new QVBoxLayout(this);auto row=new QHBoxLayout;layout->addLayout(row);
        search.setPlaceholderText(tr("Name Filter"));row->addWidget(&search,1);
        for(auto title:{"Melee Weapons","Primary Weapons","Secondary Weapons","Misc Weapons","Hats","Medals","Other Cosmetics","All Items"})
            category.addItem(tr(title));
        category.setCurrentIndex(7);row->addWidget(&category);layout->addWidget(&choices,1);
        choices.setUniformItemSizes(true);
        for(int i=0;i<items.size();++i){
            auto item=new QListWidgetItem(items[i].name,&choices);
            item->setData(Qt::UserRole,i);item->setToolTip(items[i].path);
        }
        choices.sortItems();
        buttons.setStandardButtons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        layout->addWidget(&buttons);
        connect(&search,SIGNAL(textChanged(QString)),this,SLOT(filterItems()));
        connect(&category,SIGNAL(currentIndexChanged(int)),this,SLOT(filterItems()));
        connect(&buttons,SIGNAL(accepted()),this,SLOT(accept()));
        connect(&buttons,SIGNAL(rejected()),this,SLOT(reject()));
        connect(&choices,SIGNAL(doubleClicked(QModelIndex)),this,SLOT(accept()));
        filterItems();search.setFocus();
    }
    const TFItems::Entry *selected()const{
        auto row=choices.currentItem();
        return row && !row->isHidden()?&items.at(row->data(Qt::UserRole).toInt()):nullptr;
    }
private slots:
    void filterItems(){
        auto query=search.text().trimmed();int slot=category.currentIndex();
        QListWidgetItem *first=nullptr;
        for(int i=0;i<choices.count();++i){
            auto row=choices.item(i);auto &entry=items.at(row->data(Qt::UserRole).toInt());
            bool hit=(slot==7 || entry.slot==slot) && entry.name.contains(query,Qt::CaseInsensitive);
            row->setHidden(!hit);if(hit && !first)first=row;
        }
        if(!selected())choices.setCurrentItem(first);
        if(first)choices.scrollToItem(choices.currentItem());
        buttons.button(QDialogButtonBox::Ok)->setEnabled(first!=nullptr);
    }
};
#include "tfitems.moc"
