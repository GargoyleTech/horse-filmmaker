    // FieldCommand is keyed by index. A change in length must therefore
    // commit any earlier per-cell edits into the structural undo snapshot.
    enum class ArrayOp { Append, Insert, Duplicate, Remove, Resize };
    struct ArrayTarget {
        FieldKey key;
        int owner=-1,type=0,count=0;
    };
    QString changeArray(const ArrayTarget &target,ArrayOp op,const QString &label,int size,
                        const QByteArray &newValue={},const QVector<QByteArray> &batch={}){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        auto &key=target.key;
        FieldData info={};
        if(!QtResizableArray(s.film,target.owner,key.name.constData(),info) || !info.id ||
           QByteArray(static_cast<const char*>(info.id),16)!=key.guid || info.type!=target.type ||
           !fieldAllowed(key,info.owner) || !originalOwner(key.guid))
            return tr("This array cannot be resized in the current session.");

        int count=target.count,kind=target.type-14,width=fieldWidth(kind);
        if((kind!=5 && !width) || size<0 || (op!=ArrayOp::Resize && op!=ArrayOp::Append &&
            (key.index<0 || key.index>=count)))return tr("Invalid array selection.");
        int at=op==ArrayOp::Append?count:op==ArrayOp::Resize?qMin(size,count):
               key.index+(op==ArrayOp::Duplicate?1:0);
        int remove=qMax(0,count-size),add=qMax(0,size-count);
        if(size==count)return {};
        if(at<0 || at>count || remove>count-at)return tr("Invalid array range.");

        QByteArray before,after;
        int privateCount=0;
        auto error=renderSession(before,privateCount);
        if(!error.isEmpty())return error;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int id=Transfer::find(src,clipGuid(key.guid.constData()));
            auto a=src[id].find(key.name.constData());
            if(!a || a->kind!=target.type || a->count!=size_t(count))
                return tr("The saved array and displayed array no longer match.");
            // The live driven-field table covers destinations. Check both
            // endpoints in the snapshot, including channels in other shots.
            if(channelUsesField(src,id,key.name))return tr("An animation channel uses this array.");
            // Binary 5 stores string-array entries inline, each with a NUL.
            // Copy both unchanged spans byte-for-byte, including float bits.
            auto offset=[&](int i)->qsizetype{
                if(kind!=5)return qsizetype(i)*width;
                if(!i)return 0;
                auto &last=a->strings[i-1];
                return (last.data()-a->strings.front().data())+qsizetype(last.size())+1;
            };
            auto base=before.constData()+a->data;
            QByteArray entry=newValue;
            if(op==ArrayOp::Duplicate){
                auto start=offset(key.index);
                entry=QByteArray(base+start,offset(key.index+1)-start-(kind==5?1:0));
            }
            if(!batch.isEmpty()){
                if(batch.size()!=add)return tr("Invalid paste length.");
                entry.clear();
                for(const auto &raw:batch){
                    FieldChange cell;cell.type=target.type;cell.value=raw;
                    if(!validField(key,cell))return tr("Incompatible array value.");
                    entry+=raw;
                    if(kind==5)entry+='\0';
                }
            }else if(add){
                FieldChange cell;cell.type=target.type;cell.value=entry;
                if(!validField(key,cell))return tr("Invalid array value.");
                if(kind==5)entry+='\0';
            }
            auto left=offset(at),right=offset(at+remove),end=offset(count);
            qint64 growth=qint64(entry.size())*(batch.isEmpty()?add:1)-(right-left);
            if(before.size()+growth>INT_MAX)return tr("The resulting session would be too large.");
            QByteArray data=SessionFile::word(size);
            data.append(base,left);
            if(add)data+=batch.isEmpty()?entry.repeated(add):entry;
            data.append(base+right,end-right);
            SessionFile::DmxWriter out;
            out.import(src,before);
            out.replaceField(src,id,key.name.constData(),target.type,data);
            after=out.encode();
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}

        return commitArray(key,qMin(at,size-1),label,before,after);
    }
    QString createArray(int owner,const QByteArray &name,int kind,int count,const QString &initial){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        FieldKey key={{},name.trimmed(),-1};
        if(!checkNewField(owner,key,kind) || !originalOwner(key.guid))
            return tr("Enter an unused attribute name on an existing document element.");
        FieldChange cell;cell.type=kind;
        if(count && (!parseField(initial,cell) || !validField(key,cell)))
            return tr("Invalid initial array value.");
        if(kind==5)cell.value+='\0';
        QByteArray before,after;int privateCount=0;
        auto error=renderSession(before,privateCount);
        if(!error.isEmpty())return error;
        if(count<0 || before.size()+qint64(cell.value.size())*count+key.name.size()+16>INT_MAX)
            return tr("The resulting session would be too large.");
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int id=Transfer::find(src,clipGuid(key.guid.constData()));
            if(src[id].find(key.name.constData()))return tr("This attribute already exists.");
            SessionFile::DmxWriter out;out.import(src,before);
            out.set(id,key.name,kind+14,SessionFile::word(count)+cell.value.repeated(count));
            after=out.encode();
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
        // Retail Add Attribute selects the created attribute row itself.
        return commitArray(key,-1,tr("Add Attribute"),before,after);
    }
    QString commitArray(const FieldKey &key,int index,const QString &label,const QByteArray &before,const QByteArray &after,
                        const QByteArray &newName={}){
        ClipHistory::Change step;
        step.from.arrayFocus=step.to.arrayFocus=key;
        step.to.arrayFocus.index=index;
        if(!newName.isEmpty())step.to.arrayFocus.name=newName;
        step.label=label;step.from.frame=s.frame;
        step.from.selection=step.to.selection=s.uid(s.shotId);
        step.from.object=step.to.object=objectId(sets->currentItem());
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        return finishStructure(step,before,after,s.frame);
    }
    // Retail OnAddItem (propeditor_tree.cpp:~232-252) appends the default
    // value without a dialog; ask=false matches it for the A key and menu.
    void editArray(const ArrayTarget &target,ArrayOp op,const QString &label,bool ask=true){
        pause();
        int count=target.count,kind=target.type-14;
        QString name=QString::fromUtf8(target.key.name);
        int size=count;
        bool ok=false;
        if(op==ArrayOp::Resize){
            size=QInputDialog::getInt(this,label,tr("Number of items in %1").arg(name),count,0,
                                       qMax(count,1000000),1,&ok);
            if(!ok || size==count)return;
        }else if(op==ArrayOp::Remove)--size;
        else ++size;
        FieldChange cell;cell.type=target.type;
        if(size>count && op!=ArrayOp::Duplicate){
            // Match the Add Attribute dialog. Growth fills with neutral
            // values, including identity quaternions and matrices.
            if(kind==8)cell.value=QByteArray(4,char(255));
            else{
                cell.value=QByteArray(fieldWidth(kind),0);
                if(kind==13)cell.value.replace(12,4,SessionFile::real(1));
                if(kind==14)for(int i=0;i<4;++i)cell.value.replace(20*i,4,SessionFile::real(1));
            }
            if(op!=ArrayOp::Resize && (ask || op!=ArrayOp::Append)){
                auto prompt=(kind==7?tr("Time in seconds for %1"):tr("Value for %1")).arg(name);
                QString value=kind==5?QInputDialog::getMultiLineText(this,label,prompt,QString(),&ok):
                    QInputDialog::getText(this,label,prompt,QLineEdit::Normal,fieldText(cell),&ok);
                if(!ok)return;
                if(!parseField(value,cell) || !validField(target.key,cell)){
                    QMessageBox::warning(this,label,tr("Invalid value for %1. Check the type, range and number of components.").arg(name));
                    return;
                }
            }
        }
        auto error=changeArray(target,op,label,size,cell.value);
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    bool arrayTarget(QTreeWidgetItem *item,ArrayTarget &target){
        if(!item)return false;
        auto header=item;
        if(item->data(0,IndexRole).isValid()){
            target.key.index=item->data(0,IndexRole).toInt();
            if(target.key.index<0)return false;
            header=item->parent();
        }
        if(header && header->data(0,StartRole).isValid())header=header->parent();
        if(!header || !header->parent() || !header->data(0,ArrayRole).isValid() ||
           !header->data(0,SizeRole).isValid() || !header->parent()->data(0,HandleRole).isValid())return false;
        // Even an empty array has an owner, but the header itself need
        // not have a handle until it gains a first expandable cell.
        target.owner=header->parent()->data(0,HandleRole).toInt();
        target.count=header->data(0,SizeRole).toInt();
        target.key.name=header->data(0,ArrayRole).toString().toUtf8();
        FieldData info={};
        if(!QtResizableArray(s.film,target.owner,target.key.name.constData(),info) || !info.id)return false;
        target.key.guid=QByteArray(static_cast<const char*>(info.id),16);
        target.type=info.type;
        if(!fieldAllowed(target.key,info.owner) || target.count<0)return false;
        return true;
    }
    void initElementKeys(){
        auto bind=[this](QKeySequence shortcut,auto action){
            for(QWidget *view:{static_cast<QWidget*>(elements),static_cast<QWidget*>(elementData)}){
                auto key=new QShortcut(shortcut,view);
                key->setContext(Qt::WidgetShortcut);key->setAutoRepeat(false);
                connect(key,&QShortcut::activated,this,action);
            }
        };
        // Retail registers Group (G, id 0x1a9) and ToggleVisibility (V,
        // id 0x1a8) as customizable actions (propeditor_actions_r15.cpp
        // Slot126_1312b0). One QAction attached to both panes keeps the
        // WidgetShortcut scope while exposing it on Keyboard Shortcuts.
        auto command=[this](const char *id,const QString &text,QKeySequence shortcut,auto action){
            auto act=new QAction(text,this);act->setObjectName(QString::fromLatin1(id));
            act->setShortcut(shortcut);act->setShortcutContext(Qt::WidgetShortcut);act->setAutoRepeat(false);
            elements->addAction(act);elementData->addAction(act);
            connect(act,&QAction::triggered,this,action);
            registerBinding(act,tr("Element Viewer"));
        };
        command("Group",tr("Group"),QKeySequence(Qt::Key_G),[this]{groupElementRows();});
        command("ToggleVisibility",tr("Toggle Visibility"),QKeySequence(Qt::Key_V),[this]{toggleElementVisibility();});
        // Cut, Copy, Paste, Delete and Add Item are customizable retail
        // actions too (ids 0x19b-0x19d, 0x19f and 0x1a1). Backspace stays a
        // fixed second Delete key, a plain QShortcut in retail.
        command("Copy",tr("Copy"),QKeySequence(QKeySequence::Copy),[this]{copyElementRows();});
        command("Paste",tr("Paste"),QKeySequence(QKeySequence::Paste),[this]{
            const auto rows=elements->selectedItems();
            if(rows.size()==1)pasteElementRows(rows.first());
            else if(rows.isEmpty() || !pasteSelectedColors(rows.first(),true))
                statusBar()->showMessage(tr("Choose one paste destination or select editable colors."),4000);
        });
        command("Cut",tr("Cut"),QKeySequence(QKeySequence::Cut),[this]{copyElementRows(true);});
        command("Delete",tr("Delete"),QKeySequence(Qt::Key_Delete),[this]{deleteElementRows();});
        bind(QKeySequence(Qt::Key_Backspace),[this]{deleteElementRows();});
        command("AddItem",tr("Add Item"),QKeySequence(Qt::Key_A),[this]{
            LinkTarget link;
            if(linkTarget(elements->currentItem(),link) && link.array && link.nullable){
                link.key.index=-1;link.current.clear();editLink(link,LinkOp::Create,tr("Add Element"));return;
            }
            ArrayTarget target;
            if(arrayTarget(elements->currentItem(),target) && target.count<INT_MAX)
                editArray(target,ArrayOp::Append,tr("Add Item"),false);
        });
    }
    void addArrayCommands(QMenu &menu,QTreeWidgetItem *item){
        ArrayTarget target;if(!arrayTarget(item,target))return;
        menu.addSeparator();
        auto add=[&](ArrayOp op,const QString &label){
            auto action=menu.addAction(label);
            QObject::connect(action,&QAction::triggered,this,[this,target,op,label](){
                editArray(target,op,label,op!=ArrayOp::Append);
            });
        };
        if(target.count<INT_MAX)add(ArrayOp::Append,tr("Add Item"));
        if(target.key.index>=0){
            if(target.count<INT_MAX){
                add(ArrayOp::Insert,tr("Insert Before..."));
                add(ArrayOp::Duplicate,tr("Duplicate Item"));
            }
            add(ArrayOp::Remove,tr("Remove Item"));
        }
        add(ArrayOp::Resize,tr("Resize Array..."));
    }
