    // Root, owner and target are distinct. For an array row the owner is
    // above the header, and there may also be a page between header and row.
    struct LinkTarget {
        FieldKey key;
        QByteArray expected,current;
        int owner=-1,count=0;
        bool array=false,nullable=false;
        bool header()const{return array && key.index<0;}
    };
    bool linkInfo(LinkTarget &link,const QByteArray &candidate={}){
        FieldData field={};const char *expected=nullptr;
        if(!candidate.isEmpty() && candidate.size()!=16)return false;
        if(!QtLinkInfo(s.film,link.owner,link.key.name.constData(),link.key.index,
                       candidate.isEmpty()?nullptr:candidate.constData(),field,expected,link.count,link.nullable) ||
            !field.id || !expected)return false;
        link.key.guid=QByteArray(static_cast<const char*>(field.id),16);
        link.current=field.value?QByteArray(static_cast<const char*>(field.value),16):QByteArray();
        link.expected=expected;link.array=field.type==15;
        return fieldAllowed(link.key,field.owner);
    }
    bool linkTarget(QTreeWidgetItem *item,LinkTarget &link){
        if(!item || !item->parent())return false;
        auto header=item;
        if(item->parent()->data(0,ArrayRole).isValid() && !item->data(0,StartRole).isValid()){
            bool ok=false;
            const auto label=rowLabel(item);
            if(label.size()<3 || !label.startsWith(QLatin1Char('[')))return false;
            link.key.index=label.sliced(1,label.size()-2).toInt(&ok);
            if(!ok || link.key.index<0)return false;
            header=item->parent();
        }
        if(header->data(0,StartRole).isValid())header=header->parent();
        auto owner=header->parent();
        if(!owner || !owner->data(0,HandleRole).isValid())return false;
        link.key.name=rowLabel(header).toUtf8();
        link.owner=owner->data(0,HandleRole).toInt();
        return linkInfo(link);
    }
    bool linkReferenceAvailable(const LinkTarget &target,const ElementClipboard &clip){
        if((clip.roots.isEmpty() && clip.id.size()!=16) || QFileInfo(clip.file)!=QFileInfo(s.file))return false;
        auto check=target;
        if(clip.roots.isEmpty())return linkInfo(check,clip.id);
        if(!target.array)return false;
        for(auto &id:clip.roots)if(id.isEmpty()?!target.nullable:!linkInfo(check,id))return false;
        return true;
    }
#include "element_link_move.inl"
    enum class LinkOp { Reference, Paste, Import, Create, Delete, Sort, RemoveField };
    QString changeLink(const LinkTarget &target,LinkOp op,const QString &label,
                       const ElementClipboard &clip={},const QByteArray &newType={},
                       const LinkTarget *moveSource=nullptr,int edge=0,const QVector<LinkTarget> &moving={},
                       const QVector<QByteArray> *imports=nullptr){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        const auto &key=target.key;
        auto check=target;
        if(!linkInfo(check) || check.key.guid!=key.guid || check.array!=target.array ||
           check.count!=target.count || check.current!=target.current || check.expected!=target.expected ||
           !originalOwner(key.guid))return tr("Refresh the Element Viewer before editing this property.");
        if(!check.nullable && (op==LinkOp::Delete || op==LinkOp::RemoveField || check.header()))
            return tr("This field requires an element.");
        if(op==LinkOp::Reference && !linkReferenceAvailable(check,clip))
            return tr("Paste as Reference requires a compatible element in this document.");
        QByteArray before,after;
        int count=0,focusIndex=key.index;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int owner=Transfer::find(src,clipGuid(key.guid.constData()));
            auto a=src[owner].find(key.name.constData());
            if(a && (a->kind!=(target.array?15:1) || !a->strings.empty()))
                return tr("Cannot change an external reference or an incompatible field.");
            QVector<int> links;
            if(a)for(int r:a->refs)links.append(r);
            else if(!target.array)links.append(-1);
            int pos=target.array?key.index:0;
            if(links.size()!=(target.array?target.count:1) ||
               (pos>=0 && (pos>=links.size() || (links[pos]<0?!target.current.isEmpty():
                Transfer::guid(src,links[pos])!=QString::fromLatin1(target.current.toHex())))))
                return tr("The reference has changed since the tree was displayed.");
            SessionFile::DmxWriter out;out.import(src,before);
            if(op==LinkOp::RemoveField){
                if(key.index>=0 || !a || !removableLink(target))return tr("This attribute is managed by the editor.");
                if(channelUsesField(src,owner,key.name))return tr("An animation channel uses this attribute.");
                out.removeProperty(src,owner,*a);
            }else{
                if(!clip.roots.isEmpty() && (op==LinkOp::Paste || op==LinkOp::Reference)){
                    if(!target.array || !clipboardFitsLink(target,clip))
                        return tr("Choose an element array compatible with the entire selection.");
                    QVector<int> values;
                    if(op==LinkOp::Reference){
                        const auto live=ElementLinkCopy::populated(clip.roots);
                        auto indices=ElementLinkCopy::rootIndices(src,live);
                        int i=0;
                        for(const auto &id:clip.roots)values.append(id.isEmpty()?-1:indices[i++]);
                    }else{
                        bool same=QFileInfo(clip.file)==QFileInfo(s.file);
                        values=ElementLinkCopy::pasteSlots(out,clip.bytes,clip.roots,same?&src:nullptr,clip.borrowed);
                    }
                    if(values.size()!=clip.roots.size() || values.size()>INT_MAX-links.size())
                        return tr("Invalid element selection size.");
                    if(channelUsesField(src,owner,key.name))return tr("An animation channel uses this destination.");
                    focusIndex=pos<0?int(links.size()):pos+(edge>0?1:0);
                    if(!moving.isEmpty()){
                        auto error=detachDraggedLinks(moving,values,src,out,owner,key.name,links,focusIndex);
                        if(!error.isEmpty())return error;
                    }
                    links=links.mid(0,focusIndex)+values+links.mid(focusIndex);
                }else if(op==LinkOp::Delete){
                    if(!target.array)links[0]=-1;
                    else if(pos<0)links.clear();
                    else{links.removeAt(pos);focusIndex=qMin(pos,int(links.size())-1);}
                }else if(op==LinkOp::Sort){
                    if(!target.header())return tr("Select an element array to sort it.");
                    auto name=[&](int id){
                        if(id<0)return QByteArray();
                        auto v=src[id].name;return QByteArray(v.data(),int(v.size()));
                    };
                    // Retail ElementNameSortFunc (0x10130c60) calls the tier0
                    // stricmp at 0x109751a0: bytes, folding only ASCII A-Z.
                    auto fold=[](unsigned char c){return c>='A' && c<='Z'?c+32:int(c);};
                    std::stable_sort(links.begin(),links.end(),[&](int x,int y){
                        const auto a=name(x),b=name(y);
                        for(int i=0;;++i){
                            int p=i<a.size()?fold(a[i]):0,q=i<b.size()?fold(b[i]):0;
                            if(p!=q)return p<q;
                            if(!p)return false;
                        }
                    });
                }else if(op==LinkOp::Import && imports){
                    // Retail ImportIntoDataRef (importintodataref_a6bf0.cpp:150-170)
                    // appends every imported root to the array in one undo step.
                    if(!target.array || imports->isEmpty())return tr("Select an element array to import several files.");
                    QVector<int> values;
                    for(const auto &bytes:*imports)values.append(ElementLinkCopy::paste(out,bytes));
                    focusIndex=pos<0?int(links.size()):pos;
                    links=links.mid(0,focusIndex)+values+links.mid(focusIndex);
                }else{
                    int next=-1;
                    if(op==LinkOp::Reference)next=Transfer::find(src,clipGuid(clip.id.constData()));
                    else if(op==LinkOp::Create){
                        if(newType.isEmpty() || !QtLinkAccepts(target.expected.constData(),newType.constData()))
                            return tr("Invalid element type.");
                        next=out.add(newType,"newElement");
                    }else{
                        if(clip.bytes.isEmpty() || !QtLinkAccepts(target.expected.constData(),clip.type.constData()))
                            return tr("Expected an element of type %1.").arg(utf(target.expected.constData()));
                        bool same=op==LinkOp::Paste && QFileInfo(clip.file)==QFileInfo(s.file);
                        next=ElementLinkCopy::paste(out,clip.bytes,same?&src:nullptr,clip.borrowed);
                    }
                    if(pos<0){focusIndex=int(links.size());links.append(next);}
                    else if(edge && target.array){
                        focusIndex=pos+(edge>0?1:0);
                        links.insert(focusIndex,next);
                    }else links[pos]=next;
                    // Retail removes an item only on an array-to-array move.
                    // Both changes must be part of the same history snapshot.
                    if(moveSource){
                        auto from=*moveSource;
                        const auto &k=from.key;
                        if(!target.array || op!=LinkOp::Reference || !linkInfo(from) || !from.array ||
                           !from.nullable || from.current!=clip.id || from.key.guid!=moveSource->key.guid ||
                           k.index<0 || from.count!=moveSource->count)
                            return tr("The source item can no longer be moved.");
                        int source=Transfer::find(src,clipGuid(k.guid.constData()));
                        auto old=src[source].find(k.name.constData());
                        if(!old || old->kind!=15 || !old->strings.empty() || k.index>=int(old->refs.size()) ||
                           old->refs[k.index]!=next)return tr("The source array has changed.");
                        if(source==owner && k.name==key.name){
                            if(k.index==pos)return {};
                            int remove=k.index+((pos<0 || edge) && focusIndex<=k.index?1:0);
                            links.removeAt(remove);
                            if(remove<focusIndex)--focusIndex;
                        }else{
                            if(!source && k.name.toLower()=="clipbin" && next==src[0].ref("activeClip"))
                                return tr("The active movie must remain in the clip bin.");
                            QByteArray data=SessionFile::word(int(old->refs.size())-1);
                            for(int i=0;i<int(old->refs.size());++i)if(i!=k.index)data+=SessionFile::word(old->refs[i]);
                            out.replaceField(src,source,k.name.constData(),15,data);
                        }
                    }
                }
                if(!owner && key.name.toLower()=="clipbin"){
                    int active=src[0].ref("activeClip");
                    if(active>=0 && !links.contains(active))return tr("The active movie must remain in the clip bin.");
                }
                if(a && moving.isEmpty() && (!moveSource || (moveSource->key.guid==key.guid && moveSource->key.name==key.name)) &&
                   std::equal(links.begin(),links.end(),a->refs.begin(),a->refs.end()))return {};
                QByteArray payload;
                if(target.array)payload=SessionFile::word(int(links.size()));
                for(int r:links)payload+=SessionFile::word(r);
                out.replaceField(src,owner,key.name.constData(),target.array?15:1,payload);
            }
            after=out.encode();
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
        return commitArray(key,focusIndex,label,before,after);
    }
    bool removableLink(const LinkTarget &link){
        if(!link.nullable || link.key.index>=0)return false;
        if(link.owner==inspectRoot){
            auto name=link.key.name.toLower();
            if(name=="clipbin" || name=="camerabin" || name=="miscbin")return false;
        }
        return QtLinkRemovable(s.film,link.owner,link.key.name.constData());
    }
    QString createLink(int owner,QByteArray name,bool array){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        FieldKey key={{},name.trimmed(),-1};
        if(!checkNewField(owner,key,2) || !originalOwner(key.guid))
            return tr("Enter an unused attribute name on a saved element.");
        QByteArray before,after;int count=0;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int id=Transfer::find(src,clipGuid(key.guid.constData()));
            if(src[id].find(key.name.constData()))return tr("This attribute already exists.");
            SessionFile::DmxWriter out;out.import(src,before);
            out.set(id,key.name,array?15:1,SessionFile::word(array?0:-1));
            after=out.encode();
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
        return commitArray(key,-1,tr("Add Attribute"),before,after);
    }
    QString renameLink(const LinkTarget &target,bool attribute,const QByteArray &name){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        auto check=target;
        if(!linkInfo(check) || check.key.guid!=target.key.guid || check.current!=target.current ||
           (attribute && !removableLink(check)) || (!attribute && check.current.isEmpty()))
            return tr("This field is no longer editable.");
        if(name.trimmed().isEmpty() || name.contains('\0') || name.contains('\n') || name.contains('\r'))
            return tr("Invalid name.");
        if(attribute){
            if(name==target.key.name)return {};
            FieldKey renamed={{},name,-1};
            if(!checkNewField(target.owner,renamed,2))return tr("Choose an unused property name.");
        }
        QByteArray before,after;int count=0;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            SessionFile::DmxWriter out;out.import(src,before);
            if(attribute){
                int id=Transfer::find(src,clipGuid(target.key.guid.constData()));
                auto a=src[id].find(target.key.name.constData());
                if(!a || src[id].find(name.constData()))return tr("Cannot rename this field.");
                if(channelUsesField(src,id,target.key.name) || channelUsesField(src,id,name))
                    return tr("An animation channel uses this attribute name.");
                out.renameProperty(src,id,*a,name);
            }else{
                int id=Transfer::find(src,clipGuid(target.current.constData()));
                if(ElementLinkCopy::bytes(src[id].name)==name)return {};
                out.rename(id,name);
            }
            after=out.encode();
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
        auto dest=target.key;
        if(attribute)dest.name=name;
        // Retail rename_12cda0.cpp:36-50 CUndoScopeGuard labels.
        return commitArray(target.key,dest.index,attribute?tr("Rename Attribute"):tr("Rename Element"),before,after,dest.name);
    }
    // Retail OnRename (propeditor_r9.cpp:144-162) opens a Qt::Popup
    // QInputDialog under the row (Slot138_12fad0) whose label is set once
    // from the old name. OnRenameDialogTextValueChanged (:369-391) disables
    // the default button while the typed name belongs to another attribute
    // of the owner; owner is -1 for element renames.
    QString renamePopup(bool attribute,const QString &oldName,QPoint at,bool *ok,int owner=-1){
        QInputDialog dialog(this,at.isNull()?Qt::WindowFlags():Qt::WindowFlags(Qt::Popup));
        dialog.setInputMode(QInputDialog::TextInput);
        dialog.setWindowTitle(attribute?tr("Rename Attribute"):tr("Rename Element"));
        dialog.setTextValue(oldName);
        dialog.setLabelText((attribute?tr("Rename Attribute (%1):"):tr("Rename Element (%1):")).arg(oldName));
        if(attribute && owner!=-1){
            QInputDialog *live=&dialog;
            auto check=[this,live,owner,oldName](const QString &text){
                // Callers commit the trimmed text.
                const QString trimmed=text.trimmed();
                const auto name=trimmed.toUtf8();
                FieldData info={};
                const bool taken=trimmed!=oldName.trimmed() && fieldSchema &&
                    fieldSchema(s.film,owner,nullptr,name.constData(),0,CheckField,info) && info.type!=0;
                if(auto box=live->findChild<QDialogButtonBox*>())
                    if(auto accept=box->button(QDialogButtonBox::Ok))accept->setEnabled(!taken);
            };
            connect(&dialog,&QInputDialog::textValueChanged,&dialog,check);
            // The buttons exist only once the dialog is shown.
            QTimer::singleShot(0,&dialog,[check,live]{check(live->textValue());});
        }
        if(!at.isNull()){dialog.adjustSize();dialog.move(at);}
        *ok=dialog.exec()==QDialog::Accepted;
        return dialog.textValue();
    }
    QPoint elementRowPopup(QTreeWidgetItem *item){
        if(!item)return {};
        auto rect=elements->visualItemRect(item);
        if(!rect.isValid())return {};
        return elements->viewport()->mapToGlobal(rect.bottomLeft());
    }
    void promptLinkName(LinkTarget target,bool attribute,QString oldName,QPoint at={}){
        pause();bool ok=false;
        auto name=renamePopup(attribute,oldName,at,&ok,attribute?target.owner:-1);
        if(!ok)return;
        auto error=renameLink(target,attribute,name.trimmed().toUtf8());
        if(!error.isEmpty())QMessageBox::warning(this,tr("Rename"),error);
    }
    QString captureElement(const QByteArray &guid,ElementClipboard &clip){
        if(guid.size()!=16 || !originalOwner(guid))return tr("Save and reopen this element first.");
        QByteArray before;int count=0;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        try{
            clip.bytes=ElementLinkCopy::capture(before,guid,&clip.borrowed);
            dmx::Document doc(dmx::Bytes(clip.bytes.begin(),clip.bytes.end()));
            clip.type=ElementLinkCopy::bytes(doc[0].type);
            clip.id=guid;clip.file=s.file;clip.token=QUuid::createUuid().toRfc4122();
        }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
        return {};
    }
    bool copyElement(const QByteArray &id){
        ElementClipboard next;
        auto error=captureElement(id,next);
        if(!error.isEmpty()){statusBar()->showMessage(error,6000);return false;}
        auto data=new QMimeData;
        data->setData(ElementClipboard::mime(),next.token);
        data->setText(displayUniqueId(id.constData()));
        elementClipboard=std::move(next);
        QApplication::clipboard()->setMimeData(data);
        return true;
    }
    void exportElement(const QByteArray &id){
        pause();
        ElementClipboard clip;auto error=captureElement(id,clip);
        if(!error.isEmpty()){QMessageBox::warning(this,tr("Export Element"),error);return;}
        auto path=editorFilePicker(this,settings,tr("Export Element..."),QString(),true,"ExportImportElement",
                                   tr("DMX (*.dmx);;All Files (*.*)"),"dmx");
        if(path.isEmpty())return;
        if(QFileInfo(path)==QFileInfo(s.file) || QFileInfo(path)==QFileInfo(s.basePath)){
            QMessageBox::warning(this,tr("Export Element"),tr("Choose a file separate from the open session."));return;
        }
        QSaveFile file(path);
        if(!file.open(QIODevice::WriteOnly) || file.write(clip.bytes)!=clip.bytes.size() || !file.commit())
            QMessageBox::warning(this,tr("Export Element"),file.errorString());
    }
    // Retail OnExportElement (propeditor_r4.cpp:14-20) gathers every
    // selected element (Slot102), including element array contents, and
    // writes them to one file.
    void exportElements(QTreeWidgetItem *item){
        pause();
        const auto title=tr("Export Element");
        auto rows=item && item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QByteArray before;int count=0;
        auto error=renderSession(before,count);
        if(!error.isEmpty()){QMessageBox::warning(this,title,error);return;}
        QVector<QByteArray> ids;
        try{
            dmx::Document doc(dmx::Bytes(before.begin(),before.end()));
            for(auto row:rows){
                if(!row)continue;
                LinkTarget link;
                if(linkTarget(row,link) && link.header()){
                    int owner=Transfer::find(doc,clipGuid(link.key.guid.constData()));
                    if(owner<0 || owner>=int(doc.nodes.size()))continue;
                    auto field=doc[owner].find(link.key.name.constData());
                    if(!field || field->kind!=15)continue;
                    for(int index:field->refs)if(index>=0 && index<int(doc.nodes.size())){
                        QByteArray id(doc[index].guid.data(),16);
                        if(!ids.contains(id))ids<<id;
                    }
                    continue;
                }
                auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
                if(id.size()!=16 || ids.contains(id))continue;
                if(!originalOwner(id)){QMessageBox::warning(this,title,tr("Save and reopen this element first."));return;}
                ids<<id;
            }
            if(ids.isEmpty()){QMessageBox::information(this,title,tr("No elements to export."));return;}
            before=ElementLinkCopy::captureMany(before,ids,nullptr);
        }catch(const std::exception &e){QMessageBox::warning(this,title,QString::fromLocal8Bit(e.what()));return;}
        auto path=editorFilePicker(this,settings,tr("Export Element..."),QString(),true,"ExportImportElement",
                                   tr("DMX (*.dmx);;All Files (*.*)"),"dmx");
        if(path.isEmpty())return;
        if(QFileInfo(path)==QFileInfo(s.file) || QFileInfo(path)==QFileInfo(s.basePath)){
            QMessageBox::warning(this,title,tr("Choose a file separate from the open session."));return;
        }
        QSaveFile file(path);
        if(!file.open(QIODevice::WriteOnly) || file.write(before)!=before.size() || !file.commit())
            QMessageBox::warning(this,title,file.errorString());
    }
    // Retail ImportIntoDataRef (importintodataref_a6bf0.cpp:60-82, 190-194):
    // an element array header gets the multi-select "Import Elements..."
    // picker; the undo is "Import Elements" when more than one file is
    // chosen, and unreadable files are listed in "Import Elements Failed".
    QStringList importElementFiles(){
        const QString prefix="FileDialogs/ExportImportElement/";
        const QString remembered=settings.value(prefix+"directory_1").toString();
        const auto files=QFileDialog::getOpenFileNames(this,tr("Import Elements..."),
            !remembered.isEmpty() && QDir(remembered).exists()?remembered:QString(),
            tr("DMX (*.dmx);;All Files (*.*)"));
        if(!files.isEmpty())settings.setValue(prefix+"directory_1",QFileInfo(files.first()).absolutePath());
        return files;
    }
    QString importElements(const LinkTarget &target){
        const auto files=importElementFiles();
        if(files.isEmpty())return {};
        const QString title=tr("Import Elements Failed");
        QVector<QByteArray> roots;QStringList failed;
        for(const auto &path:files){
            QFile file(path);
            if(!file.open(QIODevice::ReadOnly) || file.size()<=0 || file.size()>INT_MAX){failed<<path;continue;}
            auto bytes=file.readAll();
            if(bytes.size()!=file.size()){failed<<path;continue;}
            try{
                dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
                if(src.nodes.empty() ||
                   !QtLinkAccepts(target.expected.constData(),ElementLinkCopy::bytes(src[0].type).constData())){
                    failed<<path;continue;
                }
                // Dry-run the copy so a graph transferGraph rejects (external
                // or duplicate IDs) is listed here instead of failing the batch.
                SessionFile::DmxWriter scratch;
                ElementLinkCopy::paste(scratch,bytes);
            }catch(const std::exception&){failed<<path;continue;}
            roots.append(bytes);
        }
        if(roots.isEmpty()){
            QMessageBox::warning(this,title,files.size()==1?tr("Unable to import file."):tr("Unable to import any files."));
            return {};
        }
        auto error=changeLink(target,LinkOp::Import,files.size()==1?tr("Import Element"):tr("Import Elements"),
                              {},{},nullptr,0,{},&roots);
        if(error.isEmpty() && !failed.isEmpty()){
            QStringList names;
            for(const auto &path:failed)names<<QDir::toNativeSeparators(path);
            QMessageBox::warning(this,title,tr("Some files failed to import:\n  %1").arg(names.join("\n  ")));
        }
        return error;
    }
    QString importElement(const LinkTarget &target){
        if(target.header())return importElements(target);
        auto path=editorFilePicker(this,settings,tr("Import Element..."),QString(),false,"ExportImportElement",
                                   tr("DMX (*.dmx);;All Files (*.*)"),QString());
        if(path.isEmpty())return {};
        QFile file(path);
        if(!file.open(QIODevice::ReadOnly))return file.errorString();
        if(file.size()<=0 || file.size()>INT_MAX)return tr("Unsupported DMX file size.");
        ElementClipboard input;
        input.bytes=file.readAll();
        if(input.bytes.size()!=file.size())return tr("Unable to read the entire DMX file.");
        try{
            dmx::Document src(dmx::Bytes(input.bytes.begin(),input.bytes.end()));
            if(src.nodes.empty())return tr("The file contains no elements.");
            input.type=ElementLinkCopy::bytes(src[0].type);
        }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
        return changeLink(target,LinkOp::Import,tr("Import Element"),input);
    }
    static QStringList linkTypes(const LinkTarget &target){
        QStringList choices;
        QtLinkTypes(target.expected.constData(),&choices,[](void *p,const char *type){
            static_cast<QStringList*>(p)->append(utf(type));
        });
        choices.removeDuplicates();choices.sort(Qt::CaseInsensitive);return choices;
    }
    // Retail Slot136_12f650 attaches a class menu to Add/Set Element:
    // AddElementTypeTree_12f2c0 lists the attribute's element type, a
    // separator and each subclass; AddElementType_12f3f0 turns a subclass
    // with children into a submenu that repeats the tree. Abstract classes
    // stay listed but disabled. A pick creates "newElement" at once.
    // x64: siblings are sorted by name (the native child lists are not
    // populated here, so the base symbols are followed instead).
    void attachLinkTypeMenu(QMenu &owner,QAction *action,const LinkTarget &target,const QString &label){
        void QtElementClasses(void *context,void (*send)(void*,const char*,const char*,bool));
        struct Classes {
            QHash<QString,QPair<QString,bool>> info;
            QHash<QString,QStringList> children;
        } classes;
        QtElementClasses(&classes,[](void *p,const char *name,const char *parent,bool abstract){
            auto &c=*static_cast<Classes*>(p);
            const auto type=utf(name);
            c.info.insert(type.toLower(),{type,abstract});
            QString base=utf(parent);
            // Classes without a declared base still construct as DmElement.
            if(base.isEmpty() && type.compare("DmElement",Qt::CaseInsensitive))base="DmElement";
            if(!base.isEmpty())c.children[base.toLower()].append(type);
        });
        auto menu=new QMenu(label,&owner);
        auto pick=[this,target,label](QMenu *into,const QString &type,bool abstract){
            auto a=into->addAction(type);
            a->setEnabled(!abstract);
            connect(a,&QAction::triggered,this,[this,target,label,type]{
                pause();
                auto error=changeLink(target,LinkOp::Create,label,{},type.toUtf8());
                if(!error.isEmpty())QMessageBox::warning(this,label,error);
            });
        };
        QString root=utf(target.expected.constData());
        if(root.isEmpty())root="DmElement";
        if(classes.info.contains(root.toLower())){
            std::function<void(QMenu*,const QString&,int)> tree=[&](QMenu *into,const QString &key,int depth){
                const auto self=classes.info.value(key);
                pick(into,self.first,self.second);
                auto kids=classes.children.value(key);
                kids.removeDuplicates();
                kids.removeIf([&](const QString &k){return !k.compare(self.first,Qt::CaseInsensitive);});
                if(kids.isEmpty() || depth>=64)return;
                kids.sort(Qt::CaseInsensitive);
                into->addSeparator();
                for(const auto &kid:kids){
                    const auto k=kid.toLower();
                    auto grand=classes.children.value(k);
                    grand.removeIf([&](const QString &g){return !g.compare(kid,Qt::CaseInsensitive);});
                    if(!grand.isEmpty())tree(into->addMenu(kid),k,depth+1);
                    else pick(into,kid,classes.info.value(k).second);
                }
            };
            tree(menu,root.toLower(),0);
        }else for(const auto &type:linkTypes(target))pick(menu,type,false);
        if(menu->isEmpty())action->setEnabled(false);
        action->setMenu(menu);
    }
    void editLink(LinkTarget target,LinkOp op,QString label){
        pause();QString error;
        if(op==LinkOp::Import)error=importElement(target);
        else if(op==LinkOp::Create){
            auto choices=linkTypes(target);
            if(choices.isEmpty())error=tr("No compatible element class is available.");
            else{
                bool ok=false;
                auto type=QInputDialog::getItem(this,label,tr("Element type"),choices,
                    qMax(0,int(choices.indexOf(utf(target.expected.constData())))),false,&ok);
                if(!ok)return;
                error=changeLink(target,op,label,{},type.toUtf8());
            }
        }else{
            if((op==LinkOp::Paste || op==LinkOp::Reference) && !elementClipboard.active())return;
            error=changeLink(target,op,label,elementClipboard);
        }
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    bool deleteLink(QTreeWidgetItem *item,bool cut){
        LinkTarget target;
        if(!linkTarget(item,target))return false;
        if(!target.nullable || (cut && target.current.isEmpty()))return true;
        if(cut && !copyElement(target.current))return true;
        editLink(target,LinkOp::Delete,cut?tr("Cut"):tr("Delete"));return true;
    }
    // part: -1 everything, 0 Cut/Copy/Paste/Paste Special, 1 Rename and
    // Remove Attribute, 2 the kind block (Add/Set Element, Sort by Name,
    // Import, Export), matching retail OnCustomContextMenuRequested order.
    // Returns true when part 1 added an attribute rename or removal.
    bool addLinkCommands(QMenu &menu,QTreeWidgetItem *item,int part=-1){
        LinkTarget target;
        bool dest=linkTarget(item,target);
        auto id=QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1());
        if(!dest && id.isEmpty())return false;
        auto add=[this,&menu,target](QString label,LinkOp op,QMenu *parent=nullptr){
            auto a=(parent?parent:&menu)->addAction(label);
            connect(a,&QAction::triggered,this,[this,target,label,op]{editLink(target,op,label);});
            return a;
        };
        bool attribute=false;
        if(part<0)menu.addSeparator();
        if(part<=0){
            if(dest && target.nullable && !target.current.isEmpty()){
                auto cut=menu.addAction(tr("Cut"));
                connect(cut,&QAction::triggered,this,[this,target]{
                    if(copyElement(target.current))editLink(target,LinkOp::Delete,tr("Cut"));
                });
            }
            if(!id.isEmpty()){
                auto copy=menu.addAction(tr("Copy"));
                connect(copy,&QAction::triggered,this,[this,id]{copyElement(id);});
                // Retail disables Cut and Copy on the root item.
                copy->setEnabled(item->parent()!=nullptr);
            }
            if(dest){
                bool pasted=elementClipboard.active() && clipboardFitsLink(target,elementClipboard);
                add(tr("Paste"),LinkOp::Paste)->setEnabled(pasted);
                auto special=menu.addMenu(tr("Paste Special"));
                add(tr("Paste as Reference"),LinkOp::Reference,special);
                special->setEnabled(pasted && linkReferenceAvailable(target,elementClipboard));
            }
        }
        if((part<0 || part==1) && dest){
            const QPoint at=elementRowPopup(item);
            if(removableLink(target)){
                auto rename=menu.addAction(tr("Rename Attribute..."));
                connect(rename,&QAction::triggered,this,[this,target,at]{
                    promptLinkName(target,true,QString::fromUtf8(target.key.name),at);
                });
                attribute=true;
            }
            if(!target.current.isEmpty()){
                auto rename=menu.addAction(tr("Rename Element..."));
                connect(rename,&QAction::triggered,this,[this,target,at,name=rowName(item)]{
                    promptLinkName(target,false,name,at);
                });
            }
            if(removableLink(target)){
                // Retail OnRemoveAttribute (propeditor_r9.cpp:107): undo "Remove".
                auto remove=menu.addAction(tr("Remove Attribute"));
                connect(remove,&QAction::triggered,this,[this,target]{editLink(target,LinkOp::RemoveField,tr("Remove"));});
            }
        }
        if(part<0 || part==2){
            if(dest){
                if(target.header()){
                    attachLinkTypeMenu(menu,menu.addAction(tr("Add Element")),target,tr("Add Element"));
                    add(tr("Sort by Name"),LinkOp::Sort)->setEnabled(target.count>1);
                    menu.addSeparator();
                }else attachLinkTypeMenu(menu,menu.addAction(tr("Set Element")),target,tr("Set Element"));
                add(tr("Import Element..."),LinkOp::Import);
            }
            if(!id.isEmpty() || (dest && target.header())){
                auto save=menu.addAction(tr("Export Element..."));
                save->setEnabled(dest && target.header()?true:!id.isEmpty());
                connect(save,&QAction::triggered,this,[this,item]{exportElements(item);});
            }
            // x64: retail offers the CQSFMElementPickerWidget list only as the
            // value editor of DmeFilmClip camera/scene; the menu reaches it
            // for every single element slot.
            if(dest && !target.header()){
                auto pick=menu.addAction(tr("Select Element..."));
                connect(pick,&QAction::triggered,this,[this,target]{selectElementLink(target);});
            }
        }
        return attribute;
    }

#include "element_drop.inl"
    class ElementValues;
    class ElementTree : public QTreeWidget {
        friend class ElementValues;
        Editor *editor;
#include "element_drag_tree.inl"
        void dragMoveEvent(QDragMoveEvent *e)override{handleDrop(e,false);}
        void dropEvent(QDropEvent *e)override{handleDrop(e,true);}
        // Retail selectionCommand (propeditor_r4.cpp) ignores mouse moves, so
        // a press in empty space never sweeps a rubber-band row selection.
        QItemSelectionModel::SelectionFlags selectionCommand(const QModelIndex &index,const QEvent *event)const override{
            if(event && event->type()==QEvent::MouseMove)return QItemSelectionModel::NoUpdate;
            return QTreeWidget::selectionCommand(index,event);
        }
        void paintEvent(QPaintEvent *event)override{
            QTreeWidget::paintEvent(event);
            if(!indicator.isEmpty()){
                QPainter p(viewport());p.setPen(QColor(245,192,97));
                p.drawRect(indicator.adjusted(0,0,-1,-1));
                p.fillRect(badge,palette().highlight());
                p.setPen(palette().highlightedText().color());
                p.drawText(badge,Qt::AlignCenter,dropLabel);
            }
        }
    public:
        explicit ElementTree(Editor *owner):editor(owner){
            connect(model(),&QAbstractItemModel::modelAboutToBeReset,this,[this]{
                cancelInlinePending();finishInline(false);
            });
        }
#include "element_inline.inl"
    };
