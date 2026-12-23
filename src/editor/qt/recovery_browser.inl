// Manual recovery stays available after an interrupted-session prompt is
// dismissed. Never infer a source path from the truncated name in a snapshot.
static QString browseAutosaves(QWidget *parent,const QDir &dir){
    auto tr=[](const char *text){return QCoreApplication::translate("AutosaveBrowser",text);};
    QDialog dialog(parent);
    dialog.setObjectName("AutosaveBrowser");dialog.setWindowTitle(tr("Open Autosave"));
    dialog.resize(760,460);
    QVBoxLayout layout(&dialog);
    QLineEdit search;search.setObjectName("AutosaveFilter");
    search.setAccessibleName(tr("Filter autosaves"));
    search.setPlaceholderText(tr("Filter by session name, date or filename"));
    search.setClearButtonEnabled(true);layout.addWidget(&search);
    QTreeWidget list;list.setObjectName("AutosaveList");list.setAccessibleName(tr("Autosaves"));
    list.setHeaderLabels({tr("Session"),tr("Last modified"),tr("Size")});
    list.setRootIsDecorated(false);list.setUniformRowHeights(true);
    list.setAlternatingRowColors(true);list.setSelectionMode(QAbstractItemView::SingleSelection);
    list.setEditTriggers(QAbstractItemView::NoEditTriggers);
    list.header()->setStretchLastSection(false);
    list.header()->setSectionResizeMode(0,QHeaderView::Stretch);
    list.setColumnWidth(1,172);list.setColumnWidth(2,105);
    layout.addWidget(&list,1);
    QLabel summary;summary.setObjectName("AutosaveCount");layout.addWidget(&summary);
    QLineEdit path;path.setObjectName("AutosavePath");path.setAccessibleName(tr("Autosave path"));
    path.setReadOnly(true);layout.addWidget(&path);
    QLabel status;status.setObjectName("AutosaveIntegrity");status.setTextFormat(Qt::PlainText);
    status.setWordWrap(true);status.setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout.addWidget(&status);
    QDialogButtonBox buttons(QDialogButtonBox::Open|QDialogButtonBox::Cancel);
    auto verify=buttons.addButton(tr("Verify Copy"),QDialogButtonBox::ActionRole);
    verify->setObjectName("VerifyAutosave");verify->setAutoDefault(false);
    auto open=buttons.button(QDialogButtonBox::Open);
    open->setObjectName("OpenAutosave");open->setDefault(true);
    layout.addWidget(&buttons);

    auto files=dir.entryInfoList({"*.dmx"},QDir::Files|QDir::NoSymLinks,QDir::Unsorted);
    std::sort(files.begin(),files.end(),[](const QFileInfo &a,const QFileInfo &b){
        if(a.lastModified()!=b.lastModified())return a.lastModified()>b.lastModified();
        return a.completeBaseName().right(61)>b.completeBaseName().right(61);
    });
    // The source name may itself contain double underscores.
    static const QRegularExpression generated(
        "^(.+)__[0-9a-f]{16}__[0-9]{8}_[0-9]{6}_[0-9]{3}__([0-9a-f]{40})$",
        QRegularExpression::CaseInsensitiveOption);
    for(const auto &file:files){
        const auto match=generated.match(file.completeBaseName());
        auto item=new QTreeWidgetItem(&list,{match.hasMatch()?match.captured(1):file.completeBaseName(),
            file.lastModified().toString("yyyy-MM-dd  HH:mm:ss.zzz"),QLocale().formattedDataSize(file.size())});
        item->setData(0,Qt::UserRole,file.absoluteFilePath());
        item->setData(0,Qt::UserRole+1,match.captured(2).toLatin1().toLower());
        item->setTextAlignment(2,Qt::AlignRight|Qt::AlignVCenter);
        for(int i=0;i<3;++i)item->setToolTip(i,QDir::toNativeSeparators(file.absoluteFilePath()));
    }
    auto selected=[&]()->QTreeWidgetItem*{
        auto item=list.currentItem();
        return item && !item->isHidden() && item->isSelected()?item:nullptr;
    };
    auto details=[&]{
        auto item=selected();
        const bool checksum=item && !item->data(0,Qt::UserRole+1).toByteArray().isEmpty();
        open->setEnabled(item!=nullptr);verify->setEnabled(checksum);
        path.setText(QDir::toNativeSeparators(item?item->data(0,Qt::UserRole).toString():dir.absolutePath()));
        path.setCursorPosition(path.text().size());
        status.setText(!item?tr("Select an autosave to open it."):
            checksum?tr("Open checks the copy against its saved checksum."):
            tr("This filename has no recorded checksum. The copy cannot be verified."));
    };
    auto filter=[&]{
        const auto text=search.text().trimmed();
        int count=0;QTreeWidgetItem *first=nullptr;
        for(int i=0;i<list.topLevelItemCount();++i){
            auto item=list.topLevelItem(i);
            const bool visible=item->text(1).contains(text,Qt::CaseInsensitive) ||
                QFileInfo(item->data(0,Qt::UserRole).toString()).fileName().contains(text,Qt::CaseInsensitive);
            item->setHidden(!visible);
            if(visible){++count;if(!first)first=item;}
        }
        if(!selected()){
            list.clearSelection();list.setCurrentItem(first);
            if(first)first->setSelected(true);
        }
        summary.setText(files.isEmpty()?tr("No autosaves found in this folder."):
            count?tr("Showing %1 of %2 autosaves").arg(count).arg(files.size()):tr("No matching autosaves."));
        details();
    };
    QString result;
    auto check=[&](bool opening){
        auto item=selected();if(!item)return;
        auto file=item->data(0,Qt::UserRole).toString();
        const auto expected=item->data(0,Qt::UserRole+1).toByteArray();
        QFileInfo info(file);
        QFile input(file);
        if(!info.isFile() || info.isSymLink() || !input.open(QIODevice::ReadOnly)){
            status.setText(tr("Could not read this autosave. Check that the file is still available."));return;
        }
        // Opening verifies the hash of the bytes already read by openFile.
        if(!opening && !expected.isEmpty()){
            QCryptographicHash hash(QCryptographicHash::Sha1);
            QApplication::setOverrideCursor(Qt::WaitCursor);
            const bool read=hash.addData(&input) && input.error()==QFileDevice::NoError;
            QApplication::restoreOverrideCursor();
            if(!read){status.setText(tr("The file could not be read completely."));return;}
            if(hash.result().toHex()==expected)status.setText(tr("Verified. The file matches its saved checksum."));
            else{
                status.setText(tr("Checksum mismatch. This autosave has changed since it was written."));
            }
        }
        if(opening){result=file;dialog.accept();}
    };
    QObject::connect(&search,&QLineEdit::textChanged,&dialog,filter);
    auto find=new QShortcut(QKeySequence::Find,&dialog);
    find->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(find,&QShortcut::activated,&dialog,[&]{search.setFocus();search.selectAll();});
    QObject::connect(&list,&QTreeWidget::itemSelectionChanged,&dialog,details);
    QObject::connect(&list,&QTreeWidget::itemActivated,&dialog,[&](QTreeWidgetItem *,int){check(true);});
    QObject::connect(verify,&QPushButton::clicked,&dialog,[&]{check(false);});
    QObject::connect(&buttons,&QDialogButtonBox::accepted,&dialog,[&]{check(true);});
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    filter();search.setFocus();
    return dialog.exec()==QDialog::Accepted?result:QString();
}
