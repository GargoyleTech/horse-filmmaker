// Scan loose models in GAME search order. A virtual path also opens packed
// assets. Keep the first instance of a path, as the engine does on load.
#include "model_options.inl"
// CAssetCache strips the "models\" subdirectory from asset names
// (baseassetpicker.cpp:669-676); the MDL Files column shows the relative
// name and this role keeps the models/ path.
enum {ModelBrowserPathRole=Qt::UserRole+1};
class ModelFilter:public QSortFilterProxyModel {
    int mount=-1;
    bool usedOnly=false;
    bool favoritesOnly=false;
    bool subfolders=true;
    const QSet<QString> &favorites;
    QString prefix,keep;
    QStringList terms;
public:
    explicit ModelFilter(const QSet<QString> &saved):favorites(saved){}
    // CBaseAssetPicker::IsAssetVisible keeps m_SelectedAsset listed past
    // every filter except the mod filter.
    void keepVisible(const QString &path){if(keep.compare(path,Qt::CaseInsensitive)){keep=path;invalidateFilter();}}
    void select(int folder,bool used,bool starred,bool recursive,QString directory,QString text){
        mount=folder;usedOnly=used;favoritesOnly=starred;subfolders=recursive;prefix=directory;
        terms=QDir::fromNativeSeparators(text.trimmed()).split(' ',Qt::SkipEmptyParts);
        invalidateFilter();
    }
    bool filterAcceptsRow(int row,const QModelIndex &parent)const override{
        auto idx=sourceModel()->index(row,1,parent);
        if(mount>=0 && idx.data(Qt::UserRole).toInt()!=mount)return false;
        const QString path=idx.data(ModelBrowserPathRole).toString(),name=idx.data().toString();
        if(!keep.isEmpty() && !path.compare(keep,Qt::CaseInsensitive))return true;
        if(usedOnly && !idx.sibling(row,2).data().toInt())return false;
        if(favoritesOnly && !favorites.contains(path.toLower()))return false;
        // Terms match the relative name; a typed models/ path still matches.
        for(const auto &term:terms)
            if(!(term.startsWith(QLatin1String("models/"),Qt::CaseInsensitive)?path:name).contains(term,Qt::CaseInsensitive))return false;
        const QString directory=prefix.isEmpty()?QStringLiteral("models/"):prefix;
        if(!subfolders && path.mid(directory.size()).contains('/'))return false;
        return path.startsWith(prefix,Qt::CaseInsensitive);
    }
};
// CMDLPicker (vgui2/matsys_controls/mdlpicker.cpp) fills the Sequences,
// Activities and Info pages from studiohdr_t. Read the 32-bit disk layout:
// flags 152, numlocalseq 188, keyvalues 312, mass 328, seqdesc 212 bytes.
struct StudioPickerInfo {
    QStringList sequences,activities;
    QVector<QPair<QString,QString>> propData;
    // Every local sequence in order, hidden ones included, as label and
    // activity (CMDLPicker::SelectActivity walks them all).
    QVector<QPair<QString,QString>> sequenceActivities;
    int mass=0,skins=0;
    bool isStatic=false,missingStatic=false;
};
// studiohdr_t::GetNumSeq/pSeqdesc go through the virtual model when the MDL
// has $includemodel entries (studio.cpp:269-277). virtualmodel_t::AppendModels
// (studio_virtualmodel.cpp:81-215) appends the local sequences, then each
// include model depth-first; a label already listed is skipped unless the
// listed one is a STUDIO_OVERRIDE (0x0800) forward declaration.
struct StudioSequenceEntry {QString label,activity;int flags;};
using StudioModelLoader=std::function<bool(const QString&,QByteArray&)>;
static void appendStudioSequences(const QByteArray &data,QVector<StudioSequenceEntry> &list,
                                  const StudioModelLoader &load,QSet<QString> &visited,int depth){
    if(data.size()<408 || !data.startsWith("IDST"))return;
    auto integer=[&](qint64 offset){int n;memcpy(&n,data.constData()+offset,4);return n;};
    auto text=[&](qint64 offset){
        if(offset<=0 || offset>=data.size())return QString();
        const qsizetype end=data.indexOf('\0',offset);
        if(end<0 || end-offset>256)return QString();
        return QString::fromUtf8(data.constData()+offset,int(end-offset));
    };
    const int count=integer(188),table=integer(192);
    if(count>0 && count<=65536 && table>=408 && table<=data.size()-212LL*count){
        const int existing=list.size();
        for(int i=0;i<count;++i){
            const qint64 p=table+212LL*i;
            StudioSequenceEntry entry={text(p+integer(p+4)),text(p+integer(p+8)),integer(p+12)};
            int k=0;
            while(k<existing && list[k].label.compare(entry.label,Qt::CaseInsensitive))++k;
            if(k==existing)list.append(entry);
            else if(list[k].flags&0x0800)list[k]=entry;
        }
    }
    // numincludemodels 336, includemodelindex 340; mstudiomodelgroup_t is
    // {szlabelindex,sznameindex} relative to itself. Missing or invalid
    // includes are skipped (FindModel fails), and a model already merged is
    // not read again, so include cycles end.
    if(!load || depth>=32)return;
    const int includes=integer(336),index=integer(340);
    // Retail AppendModels merges the first 64 includes rather than none.
    const int used=qMin(includes,64);
    if(includes<=0 || index<408 || index>data.size()-8LL*used)return;
    for(int j=0;j<used;++j){
        const qint64 p=index+8LL*j;
        QString name=QDir::fromNativeSeparators(text(p+integer(p+4))).trimmed();
        if(name.isEmpty())continue;
        const QString key=name.toLower();
        if(visited.contains(key))continue;
        visited.insert(key);
        QByteArray included;
        if(load(name,included))appendStudioSequences(included,list,load,visited,depth+1);
    }
}
static bool readStudioPickerInfo(const QByteArray &data,StudioPickerInfo &info,
                                 const QString &path=QString(),const StudioModelLoader &load=StudioModelLoader()){
    info=StudioPickerInfo();
    if(data.size()<408 || !data.startsWith("IDST"))return false;
    auto integer=[&](int offset){int n;memcpy(&n,data.constData()+offset,4);return n;};
    info.isStatic=(integer(152)&0x10)!=0; // STUDIOHDR_FLAGS_STATIC_PROP
    float mass;memcpy(&mass,data.constData()+328,4);
    info.mass=qIsFinite(mass) && fabs(mass)<2e9f?int(mass):0;
    info.skins=qBound(0,integer(224),4096); // numskinfamilies (UpdateSkinsList)
    QVector<StudioSequenceEntry> merged;
    QSet<QString> visited;
    if(!path.isEmpty())visited.insert(QDir::fromNativeSeparators(path).toLower());
    appendStudioSequences(data,merged,load,visited,0);
    QSet<QString> seen;
    for(const auto &entry:merged){
        info.sequenceActivities.append(qMakePair(entry.label,entry.activity));
        if(entry.flags&0x0400)continue; // STUDIO_HIDDEN
        if(!entry.activity.isEmpty() && !seen.contains(entry.activity.toLower())){seen.insert(entry.activity.toLower());info.activities<<entry.activity;}
        if(!entry.label.isEmpty())info.sequences<<entry.label;
    }
    const int kvIndex=integer(312),kvSize=integer(316);
    if(kvSize<=0 || kvIndex<408 || kvIndex>data.size()-kvSize)return true;
    QByteArray keys=data.mid(kvIndex,kvSize);
    if(keys.indexOf('\0')>=0)keys.truncate(keys.indexOf('\0'));
    // KeyValues tokens: quoted or bare strings, braces, // comments.
    struct Token {QString text;bool brace;};
    QVector<Token> tokens;
    for(int i=0,n=keys.size();i<n;){
        const char c=keys[i];
        if(isspace(uchar(c))){++i;continue;}
        if(c=='/' && i+1<n && keys[i+1]=='/'){while(i<n && keys[i]!='\n')++i;continue;}
        if(c=='{' || c=='}'){tokens.append(Token{QString(QChar::fromLatin1(c)),true});++i;continue;}
        if(c=='"'){
            int end=keys.indexOf('"',i+1);if(end<0)end=n;
            tokens.append(Token{QString::fromUtf8(keys.mid(i+1,end-i-1)),false});i=end+1;continue;
        }
        int start=i;
        while(i<n && !isspace(uchar(keys[i])) && keys[i]!='{' && keys[i]!='}' && keys[i]!='"')++i;
        tokens.append(Token{QString::fromUtf8(keys.mid(start,i-start)),false});
    }
    // The root block (mdlkeyvalue) holds prop_data as a direct child.
    int depth=0,found=-1;
    for(int i=0;i+1<tokens.size() && found<0;++i){
        if(tokens[i].brace){depth+=tokens[i].text=="{"?1:-1;continue;}
        if(depth==1 && !tokens[i].text.compare("prop_data",Qt::CaseInsensitive) && tokens[i+1].brace && tokens[i+1].text=="{")
            found=i+2;
    }
    if(found<0)return true;
    for(int k=found,local=0;k<tokens.size();){
        if(tokens[k].brace){
            if(tokens[k].text=="}"){if(!local)break;--local;}else ++local;
            ++k;continue;
        }
        if(local || k+1>=tokens.size() || tokens[k+1].brace){++k;continue;}
        const QString key=tokens[k].text,value=tokens[k+1].text;
        if(key=="allowstatic" && value=="1" && !info.isStatic)info.missingStatic=true;
        info.propData.append(qMakePair(key,value));k+=2;
    }
    return true;
}
class ModelBrowser:public QDialog {
    Q_OBJECT
    ModelOptions preview;
    QSettings &settings;
    QStringList folders,packed;
    int nextPacked=0;
    QScopedPointer<QDirIterator> iterator;
    int folder=-1,scan=0;
    QSet<QString> known;
    QSet<QString> favorites;
    QMap<QString,int> usage;
    QMap<QString,QTreeWidgetItem*> dirs;
    QStandardItemModel source;
    ModelFilter filtered;
    QTreeView list;
    QTreeWidget tree;
    QComboBox mods;
    QCheckBox used,starred,subfolders;
    QPushButton favorite,providers;
    QLabel status;
    QLineEdit filter,fullPath;
    QTimer debounce;
    QString current;
    // Retail CMDLPicker pages after Render (PAGE_ALL): Sequences, Activities,
    // Skins, Info.
    QTabWidget *pages=nullptr;
    QTreeWidget sequences,activities,skins,propData;
    QLabel massValue,staticNote;
    QCheckBox physicsObject,dynamicObject,staticObject;
    QString described;
    // CBaseAssetPicker user config: the folder restored (or open at Rescan)
    // is reselected when the scan finishes.
    QString pendingFolder;
    // SetInitialSelection: selected when it streams in, if nothing else is.
    QString initial;
    bool initialPending=false;
    // RefreshAssetList selects row 0 when nothing is selected. That default
    // pick is not pinned past the filters.
    QString defaultPath;
    bool autoPicking=false;
    // Set while the proxy re-filters: the selection model may move the
    // current index to a neighbour from inside the proxy's row removal, and
    // selection() must not pin it (keepVisible re-filters reentrantly).
    bool refiltering=false;
    // The filter text names an explicit model path only once the user has
    // edited it, not when it is restored from the saved user config.
    bool typedPath=false;
    // CMDLPanel plays the current sequence on the global autoplay clock.
    SequenceModel *animation=nullptr;
    QHash<QString,int> sequenceIndex;
    QVector<QPair<QString,QString>> sequenceActivities;
    SequenceMix animationMix;
    float animationLength=0;
    QVector<BonePose> animationBones;
    QTimer animationTick;
    static float autoPlayTime(){
        static QElapsedTimer clock;
        if(!clock.isValid())clock.start();
        return float(clock.elapsed()*.001);
    }
    static void addAnimationSequence(void *p,const char *name,int index,bool){
        auto &self=*static_cast<ModelBrowser*>(p);
        const QString key=QString::fromUtf8(name).toLower();
        if(!self.sequenceIndex.contains(key))self.sequenceIndex.insert(key,index);
    }
    static void addAnimationPose(void *p,const char*,int index,float,float,float neutral){
        auto &self=*static_cast<ModelBrowser*>(p);
        if(index>=0 && index<24 && qIsFinite(neutral))self.animationMix.pose[index]=neutral;
    }
    void closeAnimation(){
        animationTick.stop();
        if(animation){QtCloseSequences(animation);animation=nullptr;}
        sequenceIndex.clear();animationMix=SequenceMix();animationLength=0;animationBones.clear();
    }
    // RefreshActivitiesAndSequencesList: a new model starts on sequence 0.
    void openAnimation(){
        closeAnimation();
        const auto &m=preview.model;
        if(m.path.isEmpty() || m.bones.isEmpty())return;
        animation=QtOpenSequences(m.path.toUtf8(),m.bones.size(),this,addAnimationSequence,addAnimationPose);
        if(!animation)return;
        animationBones=m.bones;
        playSequence(0);
    }
    void playSequence(int index){
        if(!animation || index<0)return;
        animationMix.index[0]=index;
        animationLength=QtSequenceDuration(animation,animationMix);
        if(!qIsFinite(animationLength) || animationLength<=0)animationLength=0;
        stepAnimation();
        if(!animationTick.isActive())animationTick.start(33);
    }
    void stepAnimation(){
        if(!animation || !isVisible() || animationMix.index[0]<0 || preview.model.path!=current)return;
        const float time=autoPlayTime();
        float cycle=animationLength>0?time/animationLength:0;
        cycle-=std::floor(cycle);
        if(QtSequenceSample(animation,animationMix,cycle,time,animationBones.data(),animationBones.size(),nullptr,nullptr,nullptr))
            preview.setBones(animationBones);
    }
    // CMDLPicker::SelectSequence / SelectActivity (first sequence whose
    // activity matches).
    void selectSequence(const QString &name){
        if(animation)playSequence(sequenceIndex.value(name.toLower(),-1));
    }
    void selectActivity(const QString &name){
        for(const auto &pair:sequenceActivities)
            if(!pair.second.compare(name,Qt::CaseInsensitive)){selectSequence(pair.first);return;}
    }
    // CMDLPicker::OnPageChanged replays the selected row of the shown page.
    void pageChanged(){
        describeSelection();
        const int page=pages?pages->currentIndex():0;
        QTreeWidget *view=page==1?&sequences:page==2?&activities:nullptr;
        if(!view)return;
        view->setFocus();
        auto item=view->currentItem();
        if(!item || !(item->flags()&Qt::ItemIsEnabled))return;
        if(page==1)selectSequence(item->text(0));else selectActivity(item->text(0));
    }
    void pickDefault(bool replaceDefault=false){
        if(!filtered.rowCount())return;
        const auto at=list.currentIndex();
        if(at.isValid() && (!replaceDefault || at.row()==0
           || at.sibling(at.row(),1).data(ModelBrowserPathRole).toString()!=defaultPath))return;
        autoPicking=true;list.setCurrentIndex(filtered.index(0,1));autoPicking=false;
    }
    static void emptyRow(QTreeWidget &view,const QString &text){
        auto item=new QTreeWidgetItem(&view,QStringList()<<text);item->setFlags(Qt::NoItemFlags);
    }
    // Mirrors the Render page's Skin choice on the Skins page without
    // feeding the change back.
    void syncSkinRow(int index){
        QSignalBlocker quiet(&skins);
        auto item=index>=0 && index<skins.topLevelItemCount()?skins.topLevelItem(index):nullptr;
        if(item && !(item->flags()&Qt::ItemIsEnabled))item=nullptr;
        if(item){skins.setCurrentItem(item);skins.scrollToItem(item);}
        else{skins.clearSelection();skins.setCurrentItem(nullptr);}
    }
    void clearPages(const QString &note){
        described.clear();sequenceActivities.clear();sequences.clear();activities.clear();propData.clear();
        emptyRow(sequences,note);emptyRow(activities,note);
        {QSignalBlocker quiet(&skins);skins.clear();emptyRow(skins,tr("No .MDL file currently selected."));}
        massValue.setText(QString());staticNote.hide();
        for(auto box:{&physicsObject,&dynamicObject,&staticObject})box->setChecked(false);
    }
    // Read the MDL only for a visible data page; the Render page keeps its
    // single validated read in previewSelection.
    void describeSelection(){
        if(!pages || pages->currentIndex()==0 || current.isEmpty() || described==current || debounce.isActive())return;
        const QString file=current;
        clearPages(tr("No .MDL file currently selected"));described=file;
        const auto host=modelHosts.value(s.uid(s.shotId));
        QByteArray data;StudioPickerInfo info;
        auto append=[](void *d,const char *p,int n){static_cast<QByteArray*>(d)->append(p,n);};
        if(!host.read || host.read(file.toUtf8(),&data,append)!=ModelRead::Ok)return;
        // Included MDLs ($includemodel) go through the same reader.
        // QtReadModel hands over a valid MDL even when its VVD/VTX companions
        // are absent, as they are for animation-only include models.
        const StudioModelLoader load=[&host,append](const QString &name,QByteArray &out){
            out.clear();
            const QByteArray path=name.toUtf8(),lower=path.toLower();
            if(path.size()<11 || path.size()>=250 || !lower.startsWith("models/") || !lower.endsWith(".mdl")
               || path.contains("..") || path.contains(':'))return false;
            const auto result=host.read(path,&out,append);
            return result!=ModelRead::MissingModel && result!=ModelRead::InvalidModel && !out.isEmpty();
        };
        if(!readStudioPickerInfo(data,info,file,load))return;
        sequences.clear();activities.clear();sequenceActivities=info.sequenceActivities;
        for(const auto &name:info.sequences)new QTreeWidgetItem(&sequences,QStringList()<<name);
        for(const auto &name:info.activities)new QTreeWidgetItem(&activities,QStringList()<<name);
        if(info.sequences.isEmpty())emptyRow(sequences,tr(".MDL file contains no sequences"));
        if(info.activities.isEmpty())emptyRow(activities,tr(".MDL file contains no activities"));
        for(const auto &pair:info.propData)new QTreeWidgetItem(&propData,QStringList()<<pair.first<<pair.second);
        if(info.propData.isEmpty())emptyRow(propData,tr("No prop_data available."));
        if(info.skins>0){
            QSignalBlocker quiet(&skins);skins.clear();
            for(int i=0;i<info.skins;++i)new QTreeWidgetItem(&skins,QStringList()<<QStringLiteral("skin%1").arg(i));
            syncSkinRow(preview.model.path==file?preview.skinValue():-1);
        }
        massValue.setText(QString::number(info.mass));
        staticNote.setVisible(info.missingStatic);
        const bool physics=!info.propData.isEmpty();
        staticObject.setChecked(info.isStatic);physicsObject.setChecked(physics);dynamicObject.setChecked(!physics);
    }
    QWidget *listPage(QTreeWidget &view,const QString &header){
        view.setHeaderLabels(QStringList()<<header);view.setRootIsDecorated(false);view.setUniformRowHeights(true);
        view.setSelectionBehavior(QAbstractItemView::SelectRows);view.setAlternatingRowColors(true);
        auto page=new QWidget;auto box=new QVBoxLayout(page);box->setContentsMargins(6,6,6,6);box->addWidget(&view);
        return page;
    }
    QWidget *infoPage(){
        auto page=new QWidget;auto box=new QVBoxLayout(page);box->setContentsMargins(6,6,6,6);
        auto flags=new QHBoxLayout;
        physicsObject.setText(tr("physics"));dynamicObject.setText(tr("dynamic"));staticObject.setText(tr("static"));
        for(auto check:{&physicsObject,&dynamicObject,&staticObject}){
            check->setAttribute(Qt::WA_TransparentForMouseEvents);check->setFocusPolicy(Qt::NoFocus);flags->addWidget(check);
        }
        flags->addStretch();flags->addWidget(new QLabel(tr("Mass")));flags->addWidget(&massValue);
        box->addLayout(flags);
        staticNote.setText(tr("Model is missing $staticprop entry"));staticNote.hide();box->addWidget(&staticNote);
        propData.setHeaderLabels(QStringList()<<tr("key")<<tr("value"));propData.setRootIsDecorated(false);
        propData.setUniformRowHeights(true);propData.setColumnWidth(0,250);box->addWidget(&propData,1);
        return page;
    }
    static bool modelPath(const QString &path){
        return path.startsWith("models/",Qt::CaseInsensitive) && path.endsWith(".mdl",Qt::CaseInsensitive)
            && !path.contains("..") && !path.contains(':') && !path.contains(QChar(0));
    }
    void updateActions(){
        favorite.setEnabled(modelPath(current));
        providers.setEnabled(favorite.isEnabled());
        favorite.setText(favorites.contains(current.toLower())?tr("Remove Favorite"):tr("Add Favorite"));
    }
    void toggleFavorite(){
        if(!modelPath(current))return;
        const QString key=current.toLower();
        if(!favorites.remove(key))favorites.insert(key);
        QStringList saved=favorites.values();saved.sort();
        settings.setValue("modelBrowser/favorites",saved);
        refilter();
        updateActions();
    }
    void showProviders(){
        if(!modelPath(current))return;
        QStringList copies;
        for(const auto &root:folders){
            const QFileInfo file(root+current.mid(6));
            if(file.isFile())copies<<QDir::toNativeSeparators(file.absoluteFilePath());
        }
        QString details=tr("%1\n\nLoose files in GAME search order").arg(current);
        if(copies.isEmpty())details+="\n"+tr("No loose matches");
        else for(int i=0;i<copies.size();++i)
            details+="\n"+(i==0?tr("First loose match: %1").arg(copies[i]):copies[i]);
        if(packed.contains(current,Qt::CaseInsensitive))
            details+="\n\n"+tr("Also indexed in the installed Source VPK fallback. Regular GAME mounts take priority.");
        QDialog dialog(this);dialog.setWindowTitle(tr("Model File Providers"));dialog.resize(650,280);
        QVBoxLayout form(&dialog);
        QPlainTextEdit body(details);body.setReadOnly(true);form.addWidget(&body);
        QDialogButtonBox buttons(QDialogButtonBox::Close);form.addWidget(&buttons);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        dialog.exec();
    }
    void addFolder(const QString &path){
        QString directory=path.left(path.lastIndexOf('/'));
        if(dirs.contains(directory.toLower()))return;
        auto parent=dirs.value("models");QString key="models";
        for(auto part:directory.split('/').mid(1)){
            key+="/"+part.toLower();
            if(!dirs.contains(key)){
                auto item=new QTreeWidgetItem(parent,QStringList()<<part);
                item->setData(0,Qt::UserRole,key+"/");dirs[key]=item;
            }
            parent=dirs[key];
        }
    }
    void counts(){
        // CBaseAssetPicker::UpdateAssetColumnHeader: "%s (%d/%d)%s", " ..." while scanning.
        source.setHeaderData(1,Qt::Horizontal,tr("MDL Files (%1/%2)%3").arg(filtered.rowCount()).arg(source.rowCount()).arg(scan?QStringLiteral(" ..."):QString()));
        if(scan)status.setText(tr("Scanning %1   /   %2 models").arg(mods.itemText(folder+1)).arg(source.rowCount()));
        else status.setText(tr("%1 of %2 models").arg(filtered.rowCount()).arg(source.rowCount()));
    }
    void timerEvent(QTimerEvent *event) override{
        if(event->timerId()!=scan){QDialog::timerEvent(event);return;}
        QElapsedTimer elapsed;elapsed.start();
        while(elapsed.elapsed()<8){
            QString path;
            if(folder==folders.size()){
                if(nextPacked==packed.size()){
                    killTimer(scan);scan=0;iterator.reset();
                    tree.sortItems(0,Qt::AscendingOrder);
                    list.setSortingEnabled(true);
                    // OnTick: SelectFolder(m_FolderFilter), then RefreshAssetList,
                    // which selects the first row if nothing is selected.
                    initialPending=false;
                    const QString wanted=pendingFolder;pendingFolder.clear();
                    QString key=wanted.toLower();if(key.endsWith('/'))key.chop(1);
                    if(auto item=dirs.value(key))if(item!=tree.currentItem() && tree.currentItem()==dirs.value("models"))tree.setCurrentItem(item);
                    if(tree.currentItem())tree.scrollToItem(tree.currentItem());
                    selection();pickDefault(true);counts();
                    if(list.currentIndex().isValid())list.scrollTo(list.currentIndex());
                    break;
                }
                path=packed[nextPacked++];
            }else if(!iterator || !iterator->hasNext()){
                if(++folder<folders.size())
                    iterator.reset(new QDirIterator(folders[folder],QStringList()<<"*.mdl",QDir::Files,QDirIterator::Subdirectories));
                continue;
            }else path="models/"+iterator->next().mid(folders[folder].size()+1);
            QString key=path.toLower();
            if(key.endsWith("_animations.mdl") || known.contains(key))continue;
            known.insert(key);addFolder(path);
            auto asset=new QStandardItem(path.mid(7));asset->setData(path,ModelBrowserPathRole);
            asset->setData(folder,Qt::UserRole);asset->setToolTip(folder==folders.size()?path:folders[folder]+path.mid(6));
            auto count=new QStandardItem;count->setData(usage.value(key),Qt::DisplayRole);
            count->setTextAlignment(Qt::AlignCenter);
            source.appendRow(QList<QStandardItem*>()<<new QStandardItem(mods.itemText(folder+1))<<asset<<count);
            // AddAssetToList selects m_SelectedAsset when it arrives and
            // nothing else is selected.
            if(initialPending && !key.compare(initial,Qt::CaseInsensitive)){
                initialPending=false;
                const auto index=filtered.mapFromSource(asset->index());
                if(index.isValid() && !list.currentIndex().isValid()){list.setCurrentIndex(index);list.scrollTo(index);}
            }
        }
        counts();
    }
    bool eventFilter(QObject *watched,QEvent *event) override{
        if(watched==&filter && event->type()==QEvent::KeyPress){
            int key=static_cast<QKeyEvent*>(event)->key();
            if(key==Qt::Key_Up || key==Qt::Key_Down || key==Qt::Key_PageUp || key==Qt::Key_PageDown){
                QApplication::sendEvent(&list,event);return true;
            }
        }
        return QDialog::eventFilter(watched,event);
    }
private slots:
    void rescan(){
        if(scan)killTimer(scan);
        closeAnimation();
        // RescanAssets keeps m_FolderFilter; reselect it after the scan.
        auto open=tree.currentItem();
        if(open && open!=dirs.value("models"))pendingFolder=open->data(0,Qt::UserRole).toString();
        list.setSortingEnabled(false);source.setRowCount(0);
        iterator.reset();folder=-1;nextPacked=0;known.clear();dirs.clear();
        QSignalBlocker quietTree(&tree);tree.clear();
        auto root=new QTreeWidgetItem(&tree,QStringList()<<tr("All Models"));
        dirs["models"]=root;tree.setCurrentItem(root);root->setExpanded(true);
        initialPending=!initial.isEmpty();defaultPath.clear();
        current.clear();filtered.keepVisible(initialPending?initial:QString());fullPath.clear();updateActions();debounce.stop();preview.clear(tr("Select a model to preview it."));
        clearPages(tr("No .MDL file currently selected"));
        scan=startTimer(10);refilter();
    }
    void refilter(){
        auto item=tree.currentItem();
        auto rowPath=[](const QModelIndex &at){
            return at.isValid()?at.sibling(at.row(),1).data(ModelBrowserPathRole).toString():QString();
        };
        const QString before=rowPath(list.currentIndex());
        refiltering=true;
        filtered.select(mods.currentIndex()-1,used.isChecked(),starred.isChecked(),subfolders.isChecked(),
                        item?item->data(0,Qt::UserRole).toString():QString(),filter.text());
        // A current row the filter removed (the unpinned default pick, or a
        // pick the mod filter drops) was moved to a neighbour by the selection
        // model. That is no user pick: drop it so pickDefault() takes row 0.
        const auto after=list.currentIndex();
        if(after.isValid() && rowPath(after).compare(before,Qt::CaseInsensitive))list.selectionModel()->clear();
        refiltering=false;
        counts();pickDefault();selection();
    }
    void selection(){
        if(refiltering)return;
        // Exempt an explicit list pick or a pending initial selection, not
        // the default first-row pick or the single-match fallback, and drop
        // the exemption before path() counts the remaining rows.
        auto picked=list.currentIndex();
        const QString pickedPath=picked.isValid()?picked.sibling(picked.row(),1).data(ModelBrowserPathRole).toString():QString();
        if(autoPicking)defaultPath=pickedPath;
        else if(pickedPath!=defaultPath)defaultPath.clear();
        filtered.keepVisible(!pickedPath.isEmpty() && pickedPath!=defaultPath?pickedPath:initialPending?initial:QString());
        auto file=path();
        if(file==current)return;
        closeAnimation();
        current=file;fullPath.setText(file);debounce.stop();updateActions();
        preview.clear(file.isEmpty()?tr("Select a model to preview it."):tr("Loading model..."));
        clearPages(tr("No .MDL file currently selected"));
        if(!file.isEmpty())debounce.start(125);
    }
    void previewSelection(){
        AddedModel m;m.path=current;m.shot=s.uid(s.shotId);m.name="preview";
        QString problem;
        if(validModel(m,true,&problem)){preview.load(m);openAnimation();}
        else{closeAnimation();preview.clear(problem);}
        describeSelection();
    }
public:
    ModelBrowser(QWidget *parent,QSettings &preferences)
        :QDialog(parent),settings(preferences),folders(modelRoots),
         favorites(asSet(settings.value("modelBrowser/favorites").toStringList())),filtered(favorites){
        setWindowTitle(tr("Select .MDL file"));resize(1040,725);
        // CQVGUIWrapperDialog::ShowDialog restores "<GetDialogId>/geometry";
        // with nothing stored the default size is centred on the parent.
        setObjectName("MDLPickerDialog");
        restoreGeometry(settings.value("MDLPickerDialog/geometry").toByteArray());
        for(auto path:s.originalModels)++usage[QDir::fromNativeSeparators(path).toLower()];
        for(auto &m:addedModels)++usage[m.path.toLower()];
        auto layout=new QVBoxLayout(this);
        auto split=new QSplitter(Qt::Horizontal);split->setChildrenCollapsible(false);
        auto browser=new QWidget;auto left=new QVBoxLayout(browser);left->setContentsMargins(0,0,5,0);
        auto bar=new QHBoxLayout;bar->addWidget(new QLabel(tr("Mod Filter")));
        packed=packedAssets(".mdl");
        mods.addItem(tr("All Mods"));for(auto &root:folders)mods.addItem(QFileInfo(root).dir().dirName());
        if(!packed.isEmpty())mods.addItem(tr("Source VPKs"));
        bar->addWidget(&mods,1);auto reload=new QPushButton(tr("Rescan"));reload->setAutoDefault(false);bar->addWidget(reload);
        left->addLayout(bar);
        auto files=new QSplitter(Qt::Vertical);files->setChildrenCollapsible(false);
        subfolders.setText(tr("Check subfolders for files?"));subfolders.setChecked(true);
        left->addWidget(&subfolders);
        tree.setHeaderHidden(true);tree.setUniformRowHeights(true);tree.setIndentation(14);tree.setMinimumHeight(75);
        files->addWidget(&tree);
        source.setHorizontalHeaderLabels(QStringList()<<tr("Mod")<<tr("MDL Files")<<tr("Times Used"));
        filtered.setSourceModel(&source);filtered.setFilterCaseSensitivity(Qt::CaseInsensitive);
        filtered.setFilterKeyColumn(1);filtered.setSortCaseSensitivity(Qt::CaseInsensitive);
        list.setModel(&filtered);list.setUniformRowHeights(true);list.setRootIsDecorated(false);
        list.setEditTriggers(QAbstractItemView::NoEditTriggers);list.setSelectionBehavior(QAbstractItemView::SelectRows);
        list.header()->setStretchLastSection(false);list.header()->setSectionResizeMode(1,QHeaderView::Stretch);
        list.setColumnWidth(0,83);list.setColumnWidth(2,90);list.header()->setSortIndicator(1,Qt::AscendingOrder);
        auto colors=list.palette();colors.setColor(QPalette::AlternateBase,QColor(46,46,46));list.setPalette(colors);
        list.setAlternatingRowColors(true);list.setMinimumHeight(125);
        files->addWidget(&list);files->setSizes(QList<int>()<<140<<380);left->addWidget(files,1);
        filter.setPlaceholderText(tr("Filter or enter models/player/hwm/scout.mdl"));
        filter.installEventFilter(this);
        // AutoLayoutStandardControls: Full Path row with Find Asset, then Filter,
        // then Show used assets only. SFM never supplies a used-asset list, so
        // FindButton stays disabled as in mdlpicker.res.
        auto search=new QFormLayout;auto pathRow=new QHBoxLayout;
        fullPath.setReadOnly(true);fullPath.setObjectName("FullPath");pathRow->addWidget(&fullPath,1);
        auto find=new QPushButton(tr("Find..."));find->setObjectName("FindButton");find->setAutoDefault(false);find->setEnabled(false);
        pathRow->addWidget(find);search->addRow(tr("Full Path"),pathRow);
        filter.setObjectName("FilterList");search->addRow(tr("Filter"),&filter);left->addLayout(search);
        auto result=new QHBoxLayout;used.setText(tr("Show used assets only"));result->addWidget(&used);
        starred.setText(tr("Favorites only"));result->addWidget(&starred);
        result->addStretch();result->addWidget(&status);left->addLayout(result);
        auto actions=new QHBoxLayout;favorite.setAutoDefault(false);providers.setAutoDefault(false);
        providers.setText(tr("File Providers..."));actions->addWidget(&favorite);actions->addWidget(&providers);
        actions->addStretch();left->addLayout(actions);updateActions();
        pages=new QTabWidget;pages->setObjectName("ViewsSheet");pages->setDocumentMode(true);
        // mdlpicker.cpp:94-120: the MDL preview is the top of a preview
        // splitter, above the views sheet, and the Render page holds only
        // the mdlpickerrender.res toggles.
        preview.showRenderOptions();
        auto renderPage=new QWidget;auto renderBox=new QVBoxLayout(renderPage);renderBox->setContentsMargins(0,4,0,0);
        renderBox->addWidget(preview.detachRenderOptions());renderBox->addStretch();
        preview.restoreRenderOptions(settings,"MDLPickerDialog");
        pages->addTab(renderPage,tr("Render"));
        pages->addTab(listPage(sequences,tr("sequence")),tr("Sequences"));
        pages->addTab(listPage(activities,tr("activity")),tr("Activities"));
        // CMDLPicker SkinsPage/SkinsList: skin0..skinN-1; a pick sets the
        // preview skin (SelectSkin), shared with the Render page's Skin.
        auto skinsPage=listPage(skins,tr("skin"));skinsPage->setObjectName("SkinsPage");
        skins.setObjectName("SkinsList");skins.setToolTip(QString());
        pages->addTab(skinsPage,tr("Skins"));
        connect(&skins,&QTreeWidget::currentItemChanged,this,[this](QTreeWidgetItem *item){
            if(item)preview.setSkin(skins.indexOfTopLevelItem(item));
        });
        preview.skinChanged=[this](int index){if(described==current)syncSkinRow(index);};
        pages->addTab(infoPage(),tr("Info"));
        clearPages(tr("No .MDL file currently selected"));
        connect(pages,&QTabWidget::currentChanged,this,[this]{pageChanged();});
        // CMDLPicker::OnItemSelected routes Sequences and Activities picks
        // to SelectSequence and SelectActivity.
        connect(&sequences,&QTreeWidget::currentItemChanged,this,[this](QTreeWidgetItem *item){
            if(item && (item->flags()&Qt::ItemIsEnabled))selectSequence(item->text(0));
        });
        connect(&activities,&QTreeWidget::currentItemChanged,this,[this](QTreeWidgetItem *item){
            if(item && (item->flags()&Qt::ItemIsEnabled))selectActivity(item->text(0));
        });
        connect(&animationTick,&QTimer::timeout,this,[this]{stepAnimation();});
        auto right=new QSplitter(Qt::Vertical);right->setObjectName("PreviewSplitter");right->setChildrenCollapsible(false);
        right->addWidget(&preview);right->addWidget(pages);right->setStretchFactor(0,1);
        right->setSizes(QList<int>()<<440<<220);
        split->addWidget(browser);split->addWidget(right);split->setSizes(QList<int>()<<550<<455);
        layout->addWidget(split,1);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Open|QDialogButtonBox::Cancel);
        layout->addWidget(buttons);buttons->button(QDialogButtonBox::Open)->setDefault(true);
        debounce.setSingleShot(true);
        // CBaseAssetPicker::ApplyUserConfigSettings: filter, folder filter
        // and mod (matched by name). The folder is reselected after the scan.
        filter.setText(settings.value("MDLPickerDialog/filter").toString());
        const QString savedMod=settings.value("MDLPickerDialog/mod").toString();
        const int modRow=savedMod.isEmpty()?-1:mods.findText(savedMod);
        if(modRow>0)mods.setCurrentIndex(modRow);
        pendingFolder=settings.value("MDLPickerDialog/folder").toString();
        connect(&debounce,SIGNAL(timeout()),this,SLOT(previewSelection()));
        // textEdited follows textChanged, so re-run selection() for the first edit.
        connect(&filter,&QLineEdit::textEdited,this,[this]{if(!typedPath){typedPath=true;selection();}});
        connect(&filter,SIGNAL(textChanged(QString)),this,SLOT(refilter()));
        connect(&mods,SIGNAL(currentIndexChanged(int)),this,SLOT(refilter()));
        connect(&used,SIGNAL(toggled(bool)),this,SLOT(refilter()));
        connect(&starred,SIGNAL(toggled(bool)),this,SLOT(refilter()));
        connect(&subfolders,SIGNAL(toggled(bool)),this,SLOT(refilter()));
        connect(&favorite,&QPushButton::clicked,this,&ModelBrowser::toggleFavorite);
        connect(&providers,&QPushButton::clicked,this,&ModelBrowser::showProviders);
        // A folder the user opens during the scan replaces the restored one.
        connect(&tree,&QTreeWidget::currentItemChanged,this,[this]{if(scan)pendingFolder.clear();refilter();});
        connect(list.selectionModel(),SIGNAL(currentChanged(QModelIndex,QModelIndex)),this,SLOT(selection()));
        // A click on the row that is the auto-picked default makes it an
        // explicit pick (currentChanged does not fire for it), pinned past
        // the filters and kept when the scan end re-sorts the list.
        connect(&list,&QAbstractItemView::pressed,this,[this](const QModelIndex &index){
            if(!index.isValid() || defaultPath.isEmpty() || index!=list.currentIndex())return;
            if(index.sibling(index.row(),1).data(ModelBrowserPathRole).toString()!=defaultPath)return;
            defaultPath.clear();selection();
        });
        connect(reload,SIGNAL(clicked()),this,SLOT(rescan()));
        connect(&list,SIGNAL(doubleClicked(QModelIndex)),this,SLOT(accept()));
        connect(buttons,SIGNAL(accepted()),this,SLOT(accept()));connect(buttons,SIGNAL(rejected()),this,SLOT(reject()));
        rescan();filter.setFocus();
    }
    void accept() override{
        if(path().isEmpty()){status.setText(tr("Select a model first."));filter.setFocus();return;}
        QDialog::accept();
    }
    // The wrapper's destructor saves geometry on every close.
    void done(int result) override{
        settings.setValue("MDLPickerDialog/geometry",saveGeometry());
        // ~CBaseAssetPicker saves the user config on every close.
        settings.setValue("MDLPickerDialog/filter",filter.text());
        settings.setValue("MDLPickerDialog/mod",mods.currentIndex()>0?mods.currentText():QString());
        auto open=tree.currentItem();
        settings.setValue("MDLPickerDialog/folder",open && open!=dirs.value("models")?open->data(0,Qt::UserRole).toString():pendingFolder);
        preview.saveRenderOptions(settings,"MDLPickerDialog");
        animationTick.stop();
        QDialog::done(result);
    }
    ~ModelBrowser() override{
        // The list widgets outlive the sequence lookups during member
        // destruction; stop their pick handlers first.
        QObject::disconnect(&sequences,nullptr,this,nullptr);QObject::disconnect(&activities,nullptr,this,nullptr);
        if(list.selectionModel())QObject::disconnect(list.selectionModel(),nullptr,this,nullptr);
        if(pages)QObject::disconnect(pages,nullptr,this,nullptr);
        closeAnimation();
    }
    // CAttributeMDLPickerPanel::ShowPickerDialog passes the field text to
    // SetInitialSelection: kept visible and selected once scanned.
    void setInitialSelection(const QString &model){
        QString text=QDir::fromNativeSeparators(model.trimmed());
        if(!text.isEmpty() && !text.startsWith(QLatin1String("models/"),Qt::CaseInsensitive))text.prepend(QLatin1String("models/"));
        initial=modelPath(text)?text:QString();
        initialPending=!initial.isEmpty();
        if(initialPending && !list.currentIndex().isValid())filtered.keepVisible(initial);
    }
    void applyAppearance(ModelPose &pose)const{
        if(preview.model.path!=path())return;
        pose.skin=preview.skinValue();pose.body=preview.bodyValue();
    }
    QString path()const{
        QString text=QDir::fromNativeSeparators(filter.text().trimmed());
        // Explicit paths can also name packed models absent from the loose
        // file listing. Respect an active folder, mod or usage restriction.
        if(typedPath && !used.isChecked() && !starred.isChecked() && subfolders.isChecked() && mods.currentIndex()==0 &&
           tree.currentItem()==dirs.value("models") && modelPath(text))return text;
        int row=list.currentIndex().row();if(row<0 && filtered.rowCount()==1)row=0;
        return filtered.index(row,1).data(ModelBrowserPathRole).toString();
    }
};
#include "model_browser.moc"
