// Prepare the mod-relative ZIP used by Workshop's multi-file Scripts category.
// This x64 shell runs without Steam. Packaging never sends or installs files.
static QString writeWorkshopZip(const QDir &mod,const QStringList &names,const QString &destination){
    QTemporaryFile temp(destination+".XXXXXX");
    if(!temp.open())return temp.errorString();
    QZipWriter archive(&temp);
    archive.setCompressionPolicy(QZipWriter::AutoCompress);
    qint64 total=0;
    for(const auto &name:names){
        QFile file(mod.absoluteFilePath(name));
        if(!file.open(QIODevice::ReadOnly))return file.errorString();
        // Qt 4 writes classic ZIP with signed int offsets and buffers each entry.
        total+=file.size()+2*name.size()+256;
        if(total>INT_MAX || names.size()>65535)
            return QObject::tr("This selection exceeds the Qt ZIP writer's capacity.");
        auto bytes=file.readAll();
        if(bytes.size()!=file.size() || file.error()!=QFile::NoError)
            return QObject::tr("Cannot read %1").arg(name);
        archive.addFile(name,bytes);
        if(archive.status()!=QZipWriter::NoError || temp.error()!=QFile::NoError)
            return QObject::tr("Cannot add %1 to the ZIP.").arg(name);
    }
    archive.close();
    if(temp.error()!=QFile::NoError || archive.status()!=QZipWriter::NoError)
        return QObject::tr("Cannot finish the ZIP.");
    if(!temp.rename(destination))return temp.errorString();
    temp.setAutoRemove(false);
    return {};
}
static void packageWorkshopFiles(QWidget *owner){
    const auto title=QObject::tr("Package Workshop Files");
    if(s.modPath.isEmpty()){
        QMessageBox::warning(owner,title,QObject::tr("Cannot locate the active mod."));return;
    }
    QDir mod(s.modPath);QString folder=mod.absolutePath();
    QDialog dialog(owner);dialog.setWindowTitle(title);dialog.resize(590,390);
    QVBoxLayout layout(&dialog);
    auto note=new QLabel(QObject::tr("Select files under %1. The ZIP keeps their mod-relative paths. Nothing is uploaded.").arg(folder));
    note->setTextFormat(Qt::PlainText);note->setWordWrap(true);layout.addWidget(note);
    QListWidget list;list.setSelectionMode(QAbstractItemView::ExtendedSelection);layout.addWidget(&list);
    QDialogButtonBox buttons(QDialogButtonBox::Save|QDialogButtonBox::Cancel);layout.addWidget(&buttons);
    auto add=buttons.addButton(QObject::tr("Add files..."),QDialogButtonBox::ActionRole);
    auto remove=buttons.addButton(QObject::tr("Remove"),QDialogButtonBox::ActionRole);
    QSignalMapper actions;actions.setMapping(add,2);actions.setMapping(remove,3);
    for(auto button:{add,remove})QObject::connect(button,SIGNAL(clicked()),&actions,SLOT(map()));
    QObject::connect(&actions,SIGNAL(mappedInt(int)),&dialog,SLOT(done(int)));
    QObject::connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
    QObject::connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
    for(;;){
        buttons.button(QDialogButtonBox::Save)->setEnabled(list.count()>0);
        int action=dialog.exec();
        if(!action)return;
        if(action==3){qDeleteAll(list.selectedItems());continue;}
        if(action==2){
            auto files=QFileDialog::getOpenFileNames(owner,title,folder,QObject::tr("All files (*)"));
            for(const auto &path:files){
                QFileInfo file(path);
                auto absolute=file.canonicalFilePath();
                auto name=mod.relativeFilePath(absolute);
                if(!file.isFile() || absolute.isEmpty() || !QDir::isRelativePath(name) ||
                   name.startsWith("../") || name.size()>150 || QString::fromLocal8Bit(name.toLocal8Bit())!=name){
                    QMessageBox::warning(owner,title,QObject::tr("Choose a file under the active mod with a relative path of at most 150 characters.\n%1").arg(path));
                    continue;
                }
                folder=file.absolutePath();
                if(list.findItems(name,Qt::MatchFixedString).isEmpty())list.addItem(name);
            }
            continue;
        }
        QString dest=QFileDialog::getSaveFileName(owner,title,QDir::homePath()+"/workshop.zip",QObject::tr("ZIP archive (*.zip)"),0,QFileDialog::DontConfirmOverwrite);
        if(dest.isEmpty())continue;
        if(!dest.endsWith(".zip",Qt::CaseInsensitive))dest+=".zip";
        if(QFileInfo(dest).exists()){QMessageBox::warning(owner,title,QObject::tr("Choose a new ZIP filename."));continue;}
        QStringList names;
        for(int i=0;i<list.count();++i)names<<list.item(i)->text();
        auto error=writeWorkshopZip(mod,names,dest);
        if(error.isEmpty())return;
        QMessageBox::warning(owner,title,error);
    }
}
