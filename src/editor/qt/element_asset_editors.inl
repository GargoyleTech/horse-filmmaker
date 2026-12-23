    // Typed value editors of the retail CQSFMPropertyEditorDelegate.
    // GetEditorInfo_Slot2 (propdelegate_editorinfo_r17.cpp) chooses one by
    // attribute name and owner type; each is a line edit (or a disabled
    // label) with a 26 px "..." button (sfmwidgets_c6.cpp, voiddialog).
    enum class AssetEditor { None, Map, Avi, Raw, Material, Texture, Model, Element, Binary, Matrix };
    QByteArray elementOwnerType(int handle){
        FieldData info={};
        if(!s.film || handle==-1 || !QtScriptValue(s.film,handle,nullptr,nullptr,-1,info) || !info.owner)return {};
        return QByteArray(info.owner);
    }
    AssetEditor assetEditorFor(QTreeWidgetItem *item){
        if(!item || !s.film)return AssetEditor::None;
        auto parent=item->parent();
        if(!parent || parent->data(0,ArrayRole).isValid() || !parent->data(0,HandleRole).isValid())return AssetEditor::None;
        const int owner=parent->data(0,HandleRole).toInt();
        const auto type=item->text(3);
        // A null link keeps FieldRole (addField) but is still an element slot.
        if(!item->data(0,FieldRole).isValid() || type==QLatin1String("element")){
            // Retail maps only DmeFilmClip camera and scene to the
            // CQSFMElementPickerWidget ("element", CreateEditor_13b6e0).
            const auto name=item->text(0);
            if((name!=QLatin1String("camera") && name!=QLatin1String("scene")) || item->data(0,ArrayRole).isValid())
                return AssetEditor::None;
            return QtLinkAccepts("DmeFilmClip",elementOwnerType(owner).constData())?AssetEditor::Element:AssetEditor::None;
        }
        if(item->data(0,IndexRole).toInt()>=0)return AssetEditor::None;
        // Retail delegate creator 14 (r5_delegatector.cpp:74): CQVMatrixLabel.
        if(type==QLatin1String("matrix"))return AssetEditor::Matrix;
        const auto name=item->data(0,FieldRole).toByteArray();
        if(type==QLatin1String("binary")){
            FieldData info={};
            return QtVoidField(s.film,owner,name.constData(),info)?AssetEditor::Binary:AssetEditor::None;
        }
        if(type!=QLatin1String("string"))return AssetEditor::None;
        const char *base=nullptr;AssetEditor kind=AssetEditor::None;
        if(name=="mapname"){base="DmeFilmClip";kind=AssetEditor::Map;}
        else if(name=="aviFile"){base="DmeFilmClip";kind=AssetEditor::Avi;}
        else if(name=="filename"){base="DmeColorCorrectionFXClip";kind=AssetEditor::Raw;}
        else if(name=="material"){base="DmeMaterialOverlayFXClip";kind=AssetEditor::Material;}
        else if(name=="texture"){base="DmeProjectedLight";kind=AssetEditor::Texture;}
        else if(name=="modelName"){base="DmeGameModel";kind=AssetEditor::Model;}
        // DmeGameSound.soundname (CQSFMSoundWidget) keeps the plain line
        // edit: the x64 sound picker is built around clip placement.
        else return AssetEditor::None;
        return QtLinkAccepts(base,elementOwnerType(owner).constData())?kind:AssetEditor::None;
    }
    static QPushButton *browseButton(QWidget *parent){
        auto button=new QPushButton(QStringLiteral("..."),parent);
        button->setMinimumWidth(26);button->setMaximumWidth(26);
        button->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Ignored);
        button->setFocusPolicy(Qt::NoFocus);button->setAutoDefault(false);
        return button;
    }
    QLineEdit *cellLine()const{
        if(auto line=qobject_cast<QLineEdit*>(cellWidget.data()))return line;
        return cellWidget?cellWidget->findChild<QLineEdit*>(QString(),Qt::FindDirectChildrenOnly):nullptr;
    }
    bool cellOwns(QObject *watched)const{
        if(!cellWidget)return false;
        if(watched==cellWidget.data())return true;
        auto widget=qobject_cast<QWidget*>(watched);
        return widget && cellWidget->isAncestorOf(widget);
    }
    // String asset rows: the line edit and its "..." button. The cell
    // closes before the picker opens; typed text only seeds the picker.
    QWidget *assetCell(QLineEdit *line,AssetEditor kind,const FieldKey &key,bool activate){
        auto box=new QWidget(elementData->viewport());
        box->setAutoFillBackground(true);
        auto row=new QHBoxLayout(box);row->setContentsMargins(0,0,0,0);row->setSpacing(0);
        row->addWidget(line,1);
        auto button=browseButton(box);row->addWidget(button);
        // Retail CreateEditor_13d060 leaves the MDL picker button disabled.
        button->setEnabled(kind!=AssetEditor::Model);
        line->setFocusPolicy(activate?Qt::StrongFocus:Qt::NoFocus);
        box->setFocusProxy(line);
        connect(button,&QPushButton::clicked,this,[this,kind,key]{
            auto edit=cellLine();
            const QString text=edit?edit->text():QString();
            closeCell();
            QTimer::singleShot(0,this,[this,kind,key,text]{browseAsset(kind,key,text);elementData->setFocus();});
        });
        return box;
    }
    // CQVoidLabel / CQSFMElementPickerWidget: a disabled label with the
    // value text and a "..." button that opens the dialog.
    void openButtonCell(const QPersistentModelIndex &target,bool activate){
        auto item=elements->itemFromIndex(target);
        auto kind=assetEditorFor(item);
        // mapname and modelName are not field edits (fieldAllowed): the
        // map goes through the Load Map command, the MDL button is disabled.
        if(kind!=AssetEditor::Element && kind!=AssetEditor::Binary && kind!=AssetEditor::Map &&
           kind!=AssetEditor::Model && kind!=AssetEditor::Matrix)return;
        if(activate){
            elementData->selectionModel()->setCurrentIndex(target,QItemSelectionModel::ClearAndSelect|QItemSelectionModel::Rows);
            if(!target.isValid())return;
            item=elements->itemFromIndex(target);if(!item)return;
        }
        cellIndex=target;cellKey=FieldKey();cellOriginal=FieldChange();cellActive=activate;
        auto box=new QWidget(elementData->viewport());
        box->setAutoFillBackground(true);box->setProperty("browseCell",true);
        auto row=new QHBoxLayout(box);row->setContentsMargins(0,0,0,0);row->setSpacing(0);
        // The element picker keeps showing the linked element's name; the
        // Data column itself shows its class (retail slot44_12e8b0).
        auto label=new QLabel(kind==AssetEditor::Element?rowName(item):item->text(1),box);
        label->setEnabled(false);label->setIndent(2);
        row->addWidget(label,1);
        auto button=browseButton(box);row->addWidget(button);
        FieldKey matrixKey;FieldChange matrixValue;
        button->setEnabled(kind!=AssetEditor::Model && (kind!=AssetEditor::Matrix || fieldFor(item,matrixKey,matrixValue)));
        connect(button,&QPushButton::clicked,this,[this,target]{
            closeCell();
            QTimer::singleShot(0,this,[this,target]{
                if(!target.isValid())return;
                if(auto row=elements->itemFromIndex(target))openSpecialEditor(row);
                elementData->setFocus();
            });
        });
        cellWidget=box;
        box->setAttribute(Qt::WA_TransparentForMouseEvents,!activate);
        box->setFocusPolicy(activate?Qt::StrongFocus:Qt::NoFocus);
        placeCell();
        if(activate)box->setFocus(Qt::OtherFocusReason);
    }
    bool openSpecialEditor(QTreeWidgetItem *item){
        auto kind=assetEditorFor(item);
        if(kind==AssetEditor::Binary){editVoidField(item);return true;}
        if(kind==AssetEditor::Matrix){editMatrixField(item);return true;}
        if(kind==AssetEditor::Map){changeFilmMap(item);return true;}
        if(kind==AssetEditor::Element){
            LinkTarget link;
            if(linkTarget(item,link) && !link.header())selectElementLink(link);
            return true;
        }
        return false;
    }
    // CQSFMMapnameWidget::OnShowEditor: CQAssetPickerDialog "Select .BSP
    // file" / "BSP Files", filtered by the current text. Retail stores the
    // file name of the chosen BSP.
    QString selectBspFile(const QString &text){
        QStringList names;
        QtMountedMaps(&names,[](void *ctx,const char *path){
            static_cast<QStringList*>(ctx)->append(QString::fromLocal8Bit(path)+".bsp");
        });
        names.removeDuplicates();names.sort(Qt::CaseInsensitive);
        QDialog dlg(this);dlg.setWindowTitle(tr("Select .BSP file"));dlg.resize(420,480);
        QVBoxLayout layout(&dlg);
        layout.addWidget(new QLabel(tr("BSP Files")));
        QLineEdit filter;filter.setPlaceholderText(tr("Filter"));filter.setClearButtonEnabled(true);
        QStringListModel model(names);QSortFilterProxyModel proxy;
        proxy.setSourceModel(&model);proxy.setFilterCaseSensitivity(Qt::CaseInsensitive);
        connect(&filter,&QLineEdit::textChanged,&proxy,&QSortFilterProxyModel::setFilterFixedString);
        QListView list;list.setModel(&proxy);list.setEditTriggers(QAbstractItemView::NoEditTriggers);
        list.setAlternatingRowColors(true);
        layout.addWidget(&filter);layout.addWidget(&list,1);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);layout.addWidget(&buttons);
        connect(&buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
        connect(&list,&QListView::doubleClicked,&dlg,&QDialog::accept);
        auto ok=buttons.button(QDialogButtonBox::Ok);
        auto update=[&]{ok->setEnabled(list.currentIndex().isValid());};
        connect(list.selectionModel(),&QItemSelectionModel::currentChanged,&dlg,update);
        const QString wanted=QFileInfo(QDir::fromNativeSeparators(text.trimmed())).fileName();
        if(!wanted.isEmpty()){
            filter.setText(wanted);
            if(proxy.rowCount()==0)filter.clear();
        }
        for(int i=0;i<proxy.rowCount();++i){
            auto index=proxy.index(i,0);
            if(!index.data().toString().compare(wanted,Qt::CaseInsensitive) || (!wanted.isEmpty() &&
               !QFileInfo(index.data().toString()).fileName().compare(wanted,Qt::CaseInsensitive))){
                list.setCurrentIndex(index);list.scrollTo(index);break;
            }
        }
        update();
        if(dlg.exec()!=QDialog::Accepted || !list.currentIndex().isValid())return {};
        return list.currentIndex().data().toString();
    }
    // DmeFilmClip.mapname: the active movie's map is session state (s.map,
    // written back by SessionMaps::write), so the pick runs the Load Map
    // command. Other movies' mapname stays read-only here.
    void changeFilmMap(QTreeWidgetItem *item){
        auto parent=item?item->parent():nullptr;
        if(!parent || !parent->data(0,HandleRole).isValid() || !s.film)return;
        if(movie || openRequested)return;
        FieldData info={};
        if(!QtScriptValue(s.film,parent->data(0,HandleRole).toInt(),nullptr,nullptr,-1,info) || !info.id)return;
        const QByteArray owner((const char*)info.id,16);
        pause();
        // A film shot's mapname is its own level (shot_levels.inl).
        if(shotGuids.contains(owner)){
            const auto id=clipGuid(owner.constData());
            QString current=s.map;
            for(const auto &c:s.clips)if(!c.lane && c.id==id && !c.level.isEmpty())current=c.level;
            chooseShotLevel({id},current);return;
        }
        const QString title=tr("Select .BSP file");
        QByteArray data;int count=0;
        auto error=renderSession(data,count);
        if(!error.isEmpty()){QMessageBox::warning(this,title,error);return;}
        bool active=false;
        try{
            dmx::Document doc(dmx::Bytes(data.begin(),data.end()));
            const int film=doc[0].ref("activeClip");
            active=film>=0 && film<int(doc.nodes.size()) && doc[film].guid.size()==16 &&
                   QByteArray(doc[film].guid.data(),16)==owner;
        }catch(const std::exception &ex){QMessageBox::warning(this,title,QString::fromLocal8Bit(ex.what()));return;}
        if(!active){
            QMessageBox::information(this,title,tr("Only the active movie's map can be changed. Make this movie active first."));
            return;
        }
        auto picked=selectBspFile(s.map.isEmpty()?QString():s.map+".bsp");
        if(picked.isEmpty())return;
        const QString level=QString::fromUtf8(SessionFile::levelName(picked.toUtf8()));
        if(level.isEmpty() || movie || openRequested)return;
        // The same header check Load Map runs: a mounted .bsp is not
        // necessarily one the engine can load.
        if(!SessionMaps::valid(level)){QMessageBox::warning(this,title,SessionMaps::details(level));return;}
        const bool changed=level.compare(s.map,Qt::CaseInsensitive)!=0;
        if(!changed && SessionMaps::levelLoaded && SessionMaps::autoLevel.isEmpty())return;
        SessionMaps::explicitLoad();
        if(changed)history.push(new SessionMaps::Change(level));
        SessionMaps::reloadRequested=true;
        statusBar()->showMessage(tr("Loading map %1...").arg(level),5000);
    }
    // CQSFMFilenameWidget::OnShowEditor (onshoweditor.cpp:26-41): "Open
    // File", then a GAME-relative path or the "Selecting File" warning.
    QString selectGameFile(AssetEditor kind,const QString &text){
        const bool avi=kind==AssetEditor::Avi;
        QString initial=s.modPath.isEmpty()?QDir("usermod").absolutePath():QDir(s.modPath).absolutePath();
        const QString current=QDir::fromNativeSeparators(text.trimmed());
        if(!current.isEmpty()){
            char full[4096]={};
            // Only local drive paths seed the dialog: a stored UNC value
            // must not make the picker reach out over the network.
            if(QFileInfo(current).isAbsolute()){
                if(!current.startsWith("//") && current.size()>2 && current[0].isLetter() && current[1]==QChar(':'))
                    initial=QFileInfo(current).absolutePath();
            }
            else if(QtWorkshopPath(current.toUtf8().constData(),full,sizeof full))
                initial=QFileInfo(QString::fromLocal8Bit(full)).absolutePath();
        }
        auto path=editorFilePicker(this,settings,tr("Open File"),initial,false,
                                   avi?"PropertyEditorOpenAviFile":"PropertyEditorOpenRawFile",
                                   avi?tr("AVI (*.avi);;All Files (*.*)"):tr("RAW (*.raw);;All Files (*.*)"),
                                   QString(),false,true);
        if(path.isEmpty())return {};
        char relative[4096]={};
        if(!QtGameRelativePath(QDir::toNativeSeparators(path).toLocal8Bit().constData(),relative,sizeof relative)){
            QMessageBox::warning(this,tr("Selecting File"),tr("Unable to generate a relative path to the chosen file. "
                "Please check that the file exists, and is within one of the mods listed in your gameinfo.txt."));
            return {};
        }
        return QString::fromLocal8Bit(relative);
    }
    void browseAsset(AssetEditor kind,FieldKey key,QString text){
        pause();
        if(kind==AssetEditor::Map){
            chooseShotLevel({clipGuid(key.guid.constData())},text.isEmpty()?s.map:text);return;
        }
        QString value;
        if(kind==AssetEditor::Avi || kind==AssetEditor::Raw)value=selectGameFile(kind,text);
        else if(kind==AssetEditor::Material || kind==AssetEditor::Texture){
            // CQVMTPickerDialog / CQVTFPickerDialog.
            GoboPicker picker(this,text,kind==AssetEditor::Material);
            if(picker.exec()!=QDialog::Accepted)return;
            value=picker.value();
        }else return;
        if(value.isEmpty())return;
        submitField(key,value);
    }
    // CQSFMElementPickerWidget::OnShowEditor (onshoweditor.cpp:150-199):
    // AddElementsRecursively from the root, SelectFromList "Select Element"
    // with the current value preselected, then "Set Attribute".
    void selectElementLink(LinkTarget target){
        pause();
        const QString title=tr("Select Element");
        QByteArray before;int count=0;
        auto error=renderSession(before,count);
        if(!error.isEmpty()){QMessageBox::warning(this,title,error);return;}
        struct Choice {QString name,type;QByteArray guid;};
        QVector<Choice> choices;int current=-1;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            const int n=int(src.nodes.size());
            QVector<bool> seen(n,false);QVector<int> stack{0};
            while(!stack.isEmpty()){
                const int id=stack.takeLast();
                if(id<0 || id>=n || seen[id])continue;
                seen[id]=true;
                const auto &e=src[id];
                const auto type=ElementLinkCopy::bytes(e.type);
                if(e.guid.size()==16 && QtLinkAccepts(target.expected.constData(),type.constData())){
                    const QByteArray guid(e.guid.data(),16);
                    if(guid==target.current)current=int(choices.size());
                    choices.append(Choice{QString::fromUtf8(ElementLinkCopy::bytes(e.name)),QString::fromUtf8(type),guid});
                }
                // Reverse pushes keep the retail depth-first attribute order.
                for(auto a=e.attrs.rbegin();a!=e.attrs.rend();++a)
                    if(a->base()==1)for(auto r=a->refs.rbegin();r!=a->refs.rend();++r)if(*r>=0)stack.append(*r);
            }
        }catch(const std::exception &ex){QMessageBox::warning(this,title,QString::fromLocal8Bit(ex.what()));return;}
        if(choices.isEmpty()){QMessageBox::warning(this,tr("Get Element"),tr("No elements found..."));return;}
        // SelectFromListDialog_006d47d0: sorted list, filter line, OK/Cancel,
        // geometry kept under the title's settings group.
        QStandardItemModel model;
        for(int i=0;i<choices.size();++i){
            auto row=new QStandardItem(choices[i].name);
            row->setData(i,Qt::UserRole+1);row->setEditable(false);
            row->setToolTip(QString("%1  /  %2").arg(choices[i].type,displayUniqueId(choices[i].guid.constData())));
            model.appendRow(row);
        }
        QSortFilterProxyModel proxy;proxy.setSourceModel(&model);
        proxy.setSortCaseSensitivity(Qt::CaseInsensitive);proxy.setFilterCaseSensitivity(Qt::CaseInsensitive);
        proxy.sort(0);
        QDialog dlg(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
        dlg.setWindowTitle(title);
        QGridLayout grid(&dlg);
        QListView list;list.setModel(&proxy);list.setSelectionMode(QAbstractItemView::SingleSelection);
        list.setEditTriggers(QAbstractItemView::NoEditTriggers);
        grid.addWidget(&list,0,0);
        QLineEdit filter;grid.addWidget(&filter,1,0);
        connect(&filter,&QLineEdit::textEdited,&proxy,&QSortFilterProxyModel::setFilterFixedString);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);grid.addWidget(&buttons,2,0);
        connect(&buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
        connect(&list,&QListView::doubleClicked,&dlg,&QDialog::accept);
        if(current>=0){
            auto index=proxy.mapFromSource(model.index(current,0));
            list.setCurrentIndex(index);list.scrollTo(index);
        }
        dlg.restoreGeometry(settings.value("Select Element/geometry").toByteArray());
        const bool accepted=dlg.exec()==QDialog::Accepted;
        settings.setValue("Select Element/geometry",dlg.saveGeometry());
        if(!accepted || !list.currentIndex().isValid())return;
        const int chosen=list.currentIndex().data(Qt::UserRole+1).toInt();
        if(chosen<0 || chosen>=choices.size() || choices[chosen].guid==target.current)return;
        ElementClipboard clip;clip.id=choices[chosen].guid;clip.file=s.file;
        error=changeLink(target,LinkOp::Reference,tr("Set Attribute"),clip);
        if(!error.isEmpty())QMessageBox::warning(this,title,error);
    }
    // CQVoidLabel::OnShowEditor / CQVoidDialog (voiddialog_ctor.cpp:13-50):
    // "Edit binary data:" with a live size label, Revert and an Overwrite
    // toggle kept with the geometry under PropertyEditorVoidDialog.
    static QString voidHexText(const QByteArray &data){
        QStringList lines;
        for(int i=0;i<data.size();i+=16)lines<<QString::fromLatin1(data.mid(i,16).toHex(' ').toUpper());
        return lines.join('\n');
    }
    QString writeVoidField(const FieldKey &key,const QByteArray &original,const QByteArray &data){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        QByteArray before,after;int count=0;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int id=Transfer::find(src,clipGuid(key.guid.constData()));
            if(id<0)return tr("Save and reopen this element first.");
            auto a=src[id].find(key.name.constData());
            if(!a || a->kind!=6)return tr("This attribute is no longer binary data.");
            auto blob=src.binary(*a);
            if(QByteArray(blob.data(),int(blob.size()))!=original)
                return tr("This value changed while editing. Reopen it to make your change.");
            if(original==data)return {};
            SessionFile::DmxWriter out;out.import(src,before);
            out.replaceField(src,id,key.name.constData(),6,SessionFile::word(int(data.size()))+data);
            after=out.encode();
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
        return commitArray(key,-1,tr("Set Attribute"),before,after);
    }
    // CQVMatrixLabel::OnShowEditor (r3_labels.cpp:92-107): a CQVMatrixDialog
    // Qt::Popup at the cursor with 16 float edits (vmatrixdialog.cpp);
    // OnAccepted commits under the undo label "Set Attribute". Like the
    // retail GetMatrix, unparsable text reads as 0.
    void editMatrixField(QTreeWidgetItem *item){
        FieldKey key;FieldChange field;
        if(!fieldFor(item,key,field) || field.kind()!=14 || field.value.size()<64){
            statusBar()->showMessage(tr("This matrix is read only in the current session."),5000);return;
        }
        pause();
        QDialog dlg(this,Qt::Popup);dlg.setObjectName("VMatrixDialog");
        auto grid=new QGridLayout(&dlg);
        QList<QLineEdit*> edits;
        for(int i=0;i<16;++i){
            float v=0;memcpy(&v,field.value.constData()+i*4,4);
            auto edit=new QLineEdit(QString::number(v,'g',9),&dlg);
            edit->setObjectName(QString("m_floatEdit%1%2").arg(i/4).arg(i%4));
            grid->addWidget(edit,i/4,i%4);edits<<edit;
        }
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dlg);
        grid->addWidget(buttons,4,0,1,4);
        connect(buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
        dlg.ensurePolished();dlg.move(QCursor::pos());
        if(dlg.exec()!=QDialog::Accepted)return;
        QStringList parts;
        for(auto edit:edits)parts<<QString::number(edit->text().toFloat(),'g',9);
        const int depth=history.index();
        if(submitField(key,parts.join(' ')) && history.index()==depth+1)
            if(auto command=history.command(depth)){
                // The label lands after push's indexChanged; refresh its readers.
                const_cast<QUndoCommand*>(command)->setText(tr("Set Attribute"));
                if(workspace->active(PanelWorkspace::History))refreshHistory();
                refreshEditMenu();
            }
    }
    void editVoidField(QTreeWidgetItem *item){
        if(!item || !item->parent() || !item->data(0,FieldRole).isValid())return;
        const int owner=item->parent()->data(0,HandleRole).toInt();
        const QByteArray name=item->data(0,FieldRole).toByteArray();
        FieldData info={};
        if(!QtVoidField(s.film,owner,name.constData(),info) || !info.id || !info.owner)return;
        pause();
        FieldKey key;key.guid=QByteArray(static_cast<const char*>(info.id),16);key.name=name;key.index=-1;
        const bool writable=info.type && originalOwner(key.guid) && fieldAllowed(key,QByteArray(info.owner));
        const QString title=tr("Edit binary data:");
        QByteArray before,original;int count=0;
        auto error=renderSession(before,count);
        if(error.isEmpty())try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int id=Transfer::find(src,clipGuid(key.guid.constData()));
            auto a=id<0?nullptr:src[id].find(name.constData());
            if(!a || a->kind!=6)error=tr("Save and reopen this element first.");
            else{auto blob=src.binary(*a);original=QByteArray(blob.data(),int(blob.size()));}
        }catch(const std::exception &ex){error=QString::fromLocal8Bit(ex.what());}
        if(error.isEmpty() && original.size()>(1<<20))error=tr("This binary value is too large to edit here.");
        if(!error.isEmpty()){QMessageBox::warning(this,title,error);return;}
        QDialog dlg(this,Qt::Dialog|Qt::WindowTitleHint|Qt::WindowStaysOnTopHint|Qt::CustomizeWindowHint);
        dlg.setObjectName("PropertyEditorVoidDialog");dlg.setFixedWidth(610);dlg.setWindowTitle(title);
        QGridLayout grid(&dlg);
        QLabel size(tr("0 bytes"));grid.addWidget(&size,0,0);
        QPlainTextEdit hex;hex.setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        hex.setLineWrapMode(QPlainTextEdit::NoWrap);hex.setReadOnly(!writable);
        hex.setPlainText(voidHexText(original));grid.addWidget(&hex,1,0);
        auto hexDigit=[](QChar c){return c.unicode()<128 && isxdigit(static_cast<unsigned char>(c.toLatin1()));};
        auto count2=[&]{
            int digits=0;
            for(auto c:hex.toPlainText())if(hexDigit(c))++digits;
            const int n=digits/2;
            size.setText(n==1?tr("1 Byte"):tr("%1 Bytes").arg(n));
        };
        connect(&hex,&QPlainTextEdit::textChanged,&dlg,count2);count2();
        QDialogButtonBox buttons;
        auto revert=new QPushButton(tr("Revert"));buttons.addButton(revert,QDialogButtonBox::ResetRole);
        connect(revert,&QPushButton::clicked,&dlg,[&]{hex.setPlainText(voidHexText(original));});
        auto overwrite=new QCheckBox(tr("Overwrite"));overwrite->setFocusPolicy(Qt::NoFocus);
        buttons.addButton(overwrite,QDialogButtonBox::ResetRole);
        connect(overwrite,&QCheckBox::toggled,&hex,&QPlainTextEdit::setOverwriteMode);
        auto ok=new QPushButton(tr("OK"));ok->setAutoDefault(true);ok->setEnabled(writable);
        buttons.addButton(ok,QDialogButtonBox::AcceptRole);
        buttons.addButton(new QPushButton(tr("Cancel")),QDialogButtonBox::RejectRole);
        connect(&buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
        grid.addWidget(&buttons,2,0);
        dlg.restoreGeometry(settings.value("PropertyEditorVoidDialog/geometry").toByteArray());
        overwrite->setChecked(settings.value("PropertyEditorVoidDialog/overwrite").toBool());
        hex.setOverwriteMode(overwrite->isChecked());
        if(!writable)hex.setToolTip(tr("This binary attribute is read only in the current session."));
        QByteArray data;bool accepted=false;
        while(dlg.exec()==QDialog::Accepted){
            QByteArray digits;bool valid=true;
            for(auto c:hex.toPlainText()){
                if(c.isSpace())continue;
                if(!hexDigit(c)){valid=false;break;}
                digits+=c.toLatin1();
            }
            if(!valid || digits.size()%2){
                QMessageBox::warning(&dlg,title,tr("Enter the data as pairs of hexadecimal digits."));continue;
            }
            data=QByteArray::fromHex(digits);accepted=true;break;
        }
        settings.setValue("PropertyEditorVoidDialog/geometry",dlg.saveGeometry());
        settings.setValue("PropertyEditorVoidDialog/overwrite",overwrite->isChecked());
        if(!accepted || !writable)return;
        error=writeVoidField(key,original,data);
        if(!error.isEmpty())QMessageBox::warning(this,title,error);
    }
