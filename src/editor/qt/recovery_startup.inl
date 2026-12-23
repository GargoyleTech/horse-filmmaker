// The retail .sfm_autosave.loc is a single path. Keep a separate receipt
// for each unsaved document so explicit launches cannot retire someone
// else's crash copy. The snapshot is never deleted when dismissing a receipt.
namespace SessionRecovery {
struct Record {
    QString marker,source,path;
    QByteArray hash;
};
static Record active,opening;
static QDir folder(){return QDir("../qt-autosaves");}
// Retail sfm_controller_r8.cpp: m_bAutosave=!CheckParm("-sfm_noautosave").
// It gates both the periodic copy (0xa1f20) and the startup offer (0xa22d0).
static bool disabled(){
    static const bool off=[]{
        int count=0;bool found=false;
        if(auto argv=CommandLineToArgvW(GetCommandLineW(),&count)){
            for(int i=1;i<count && !found;++i)
                found=!QString::fromWCharArray(argv[i]).compare(QLatin1String("-sfm_noautosave"),Qt::CaseInsensitive);
            LocalFree(argv);
        }
        return found;
    }();
    return off;
}
static bool snapshot(const QString &path){
    return !QFileInfo(path).absolutePath().compare(folder().absolutePath(),Qt::CaseInsensitive);
}
static void dismiss(const Record &r){
    if(!r.marker.isEmpty() && QFileInfo::exists(r.marker) && !QFile::remove(r.marker))
        editorWarning("autosave",QObject::tr("Cannot clear the recovery notice for %1.").arg(r.source));
}
static void finish(){
    dismiss(active);
    active={};
}
static QString record(const QString &source,const QString &path){
    Record r=active;
    if(r.marker.isEmpty()){
        r.marker=folder().absoluteFilePath("pending-"+QUuid::createUuid().toString(QUuid::WithoutBraces)+".json");
        r.source=source;
    }
    r.path=QFileInfo(path).absoluteFilePath();
    r.hash=QFileInfo(path).completeBaseName().section("__",-1).toLatin1();
    QJsonObject fields{{"source",r.source},{"file",QFileInfo(path).fileName()},{"sha1",QString::fromLatin1(r.hash)}};
    QSaveFile out(r.marker);
    auto data=QJsonDocument(fields).toJson(QJsonDocument::Compact);
    if(!out.open(QIODevice::WriteOnly) || out.write(data)!=data.size() || !out.commit())
        return QObject::tr("The DMX copy was saved but the startup recovery notice could not be written. %1").arg(out.errorString());
    active=r;return {};
}
static QList<Record> available(){
    QList<Record> result;
    const auto files=folder().entryInfoList({"pending-*.json"},QDir::Files|QDir::NoSymLinks,QDir::Time);
    for(const auto &file:files){
        QFile f(file.absoluteFilePath());
        if(file.size()>16384 || !f.open(QIODevice::ReadOnly))continue;
        auto fields=QJsonDocument::fromJson(f.readAll()).object();
        QString name=fields.value("file").toString();
        auto hash=fields.value("sha1").toString().toLatin1();
        if(name.isEmpty() || name.contains('/') || name.contains('\\') || name.contains(':') ||
           name.contains(QChar(0)) || hash.size()!=40 || QByteArray::fromHex(hash).toHex()!=hash ||
           !name.endsWith("__"+QString::fromLatin1(hash)+".dmx"))continue;
        QFileInfo copy(folder(),name);
        if(!copy.isFile() || copy.isSymLink())continue;
        result.append({file.absoluteFilePath(),fields.value("source").toString(),copy.absoluteFilePath(),hash});
    }
    return result;
}
static Record offer(QWidget *parent){
    if(disabled())return {};
    auto entries=available();
    if(entries.isEmpty())return {};
    QDialog dialog(parent);
    dialog.setObjectName("SessionRecovery");
    dialog.setWindowTitle(QObject::tr("Load Autosave?"));
    dialog.resize(680,295);
    QVBoxLayout layout(&dialog);layout.setContentsMargins(16,16,16,16);layout.setSpacing(10);
    QLabel headline(QObject::tr("Source Filmmaker closed with unsaved changes."));
    QFont font=headline.font();font.setBold(true);font.setPixelSize(15);headline.setFont(font);
    layout.addWidget(&headline);
    QLabel summary(QObject::tr("Open a recovery copy to continue editing. Save As will let you choose where to save your work."));
    summary.setWordWrap(true);layout.addWidget(&summary);
    QTreeWidget list;list.setRootIsDecorated(false);list.setAlternatingRowColors(true);
    list.setHeaderLabels({QObject::tr("Session"),QObject::tr("Autosaved"),QObject::tr("Size")});
    list.header()->setStretchLastSection(false);list.header()->setSectionResizeMode(0,QHeaderView::Stretch);
    list.setColumnWidth(1,155);list.setColumnWidth(2,92);layout.addWidget(&list);
    QLabel path;path.setTextFormat(Qt::PlainText);path.setWordWrap(true);path.setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout.addWidget(&path);
    QDialogButtonBox buttons;
    auto open=buttons.addButton(QObject::tr("Open Recovery Copy"),QDialogButtonBox::AcceptRole);
    open->setObjectName("RecoverSession");open->setDefault(true);
    auto later=buttons.addButton(QObject::tr("Later"),QDialogButtonBox::RejectRole);
    auto skip=buttons.addButton(QObject::tr("Dismiss Selected"),QDialogButtonBox::ActionRole);
    skip->setToolTip(QObject::tr("Stop asking about this copy. It remains available under File > Open Autosave."));
    layout.addWidget(&buttons);
    for(const auto &r:entries){
        QFileInfo copy(r.path);
        auto row=new QTreeWidgetItem(&list,{QFileInfo(r.source).fileName(),copy.lastModified().toString("yyyy-MM-dd  HH:mm:ss"),QLocale().formattedDataSize(copy.size())});
        row->setToolTip(0,QDir::toNativeSeparators(r.path));
    }
    auto current=[&]{return list.indexOfTopLevelItem(list.currentItem());};
    QObject::connect(&list,&QTreeWidget::currentItemChanged,&dialog,[&]{
        if(current()>=0)path.setText(QDir::toNativeSeparators(entries[current()].source));
    });
    list.setCurrentItem(list.topLevelItem(0));
    QObject::connect(open,&QPushButton::clicked,&dialog,&QDialog::accept);
    QObject::connect(later,&QPushButton::clicked,&dialog,&QDialog::reject);
    QObject::connect(&list,&QTreeWidget::itemActivated,&dialog,&QDialog::accept);
    QObject::connect(skip,&QPushButton::clicked,&dialog,[&]{
        const int i=current();if(i<0)return;
        dismiss(entries.at(i));
        delete list.takeTopLevelItem(i);entries.removeAt(i);
        if(entries.isEmpty()){dialog.reject();return;}
        list.setCurrentItem(list.topLevelItem(0));
        path.setText(QDir::toNativeSeparators(entries.first().source));
    });
    if(dialog.exec()==QDialog::Accepted && current()>=0)return entries.at(current());
    return {};
}
}
