    // Only whole attributes have names. A scalar array cell has an index,
    // while a reference array cell displays the linked element's name.
    bool valueAttribute(QTreeWidgetItem *item,ArrayTarget &out){
        if(!item || !item->parent() || item->data(0,StartRole).isValid())return false;
        if(item->data(0,ArrayRole).isValid()){
            if(!arrayTarget(item,out))return false;
        }else{
            FieldChange field;
            if(!fieldFor(item,out.key,field) || out.key.index>=0)return false;
            out.owner=item->parent()->data(0,HandleRole).toInt();
            out.type=field.type;
        }
        return QtLinkRemovable(s.film,out.owner,out.key.name.constData()) && originalOwner(out.key.guid);
    }
    static bool channelUsesField(const dmx::Document &src,int owner,const QByteArray &name){
        for(const auto &node:src.nodes)if(node.type=="DmeChannel"){
            auto uses=[&](const char *element,const char *field){
                if(node.ref(element)!=owner)return false;
                auto value=node.str(field);
                return QByteArray(value.data(),int(value.size())).compare(name,Qt::CaseInsensitive)==0;
            };
            if(uses("fromElement","fromAttribute") || uses("toElement","toAttribute"))return true;
        }
        return false;
    }
    QString changeValueAttribute(const ArrayTarget &target,bool remove,const QByteArray &name={}){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        const auto &key=target.key;
        FieldData info={};
        if(!fieldSchema || !fieldSchema(s.film,target.owner,nullptr,key.name.constData(),0,CheckField,info) ||
           !info.id || QByteArray(static_cast<const char*>(info.id),16)!=key.guid || info.type!=target.type ||
           !fieldAllowed(key,info.owner) || !QtLinkRemovable(s.film,target.owner,key.name.constData()))
            return tr("Refresh the Element Viewer before changing this attribute.");
        if(!remove){
            if(name==key.name)return {};
            FieldKey candidate{{},name};
            if(!checkNewField(target.owner,candidate,2))return tr("Choose a valid, unused attribute name.");
        }
        QByteArray before,after;int count=0;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int owner=Transfer::find(src,clipGuid(key.guid.constData()));
            auto attr=src[owner].find(key.name.constData());
            if(!attr || attr->kind!=target.type || (attr->kind>14 && attr->count!=size_t(target.count)))
                return tr("The attribute changed since it was displayed.");
            if(channelUsesField(src,owner,key.name) || (!remove && channelUsesField(src,owner,name)))
                return tr("An animation channel uses this attribute name.");
            SessionFile::DmxWriter out;out.import(src,before);
            if(remove)out.removeProperty(src,owner,*attr);
            else{
                if(src[owner].find(name.constData()))return tr("That attribute already exists.");
                out.renameProperty(src,owner,*attr,name);
            }
            after=out.encode();
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
        // Retail OnRemoveAttribute (propeditor_r9.cpp:107) uses the undo "Remove".
        return commitArray(key,-1,remove?tr("Remove"):tr("Rename Attribute"),before,after,name);
    }
    QString inlineElementName(QTreeWidgetItem *item){
        ArrayTarget field;
        if(valueAttribute(item,field))return QString::fromUtf8(field.key.name);
        LinkTarget link;
        if(!linkTarget(item,link))return {};
        if(link.key.index>=0 && !link.current.isEmpty())return rowName(item);
        if(removableLink(link))return QString::fromUtf8(link.key.name);
        return {};
    }
    void commitElementName(QTreeWidgetItem *item,QString input){
        pause();
        auto name=input.trimmed().toUtf8();
        auto previous=inlineElementName(item);
        if(previous.isNull() || previous.toUtf8()==name)return;
        ArrayTarget field;LinkTarget link;
        QString error;
        if(valueAttribute(item,field))error=changeValueAttribute(field,false,name);
        else if(linkTarget(item,link))error=renameLink(link,link.key.index<0,name);
        if(!error.isEmpty())QMessageBox::warning(this,tr("Rename"),error);
    }
    // Returns true when the row is a renamable value attribute.
    bool addValueAttributeCommands(QMenu &menu,QTreeWidgetItem *item){
        ArrayTarget field;
        if(!valueAttribute(item,field))return false;
        auto rename=menu.addAction(tr("Rename Attribute..."));
        auto remove=menu.addAction(tr("Remove Attribute"));
        const QPoint at=elementRowPopup(item);
        connect(rename,&QAction::triggered,this,[this,field,at]{
            bool ok=false;
            auto name=renamePopup(true,QString::fromUtf8(field.key.name),at,&ok,field.owner);
            if(!ok)return;
            auto error=changeValueAttribute(field,false,name.trimmed().toUtf8());
            if(!error.isEmpty())QMessageBox::warning(this,tr("Rename Attribute"),error);
        });
        // Retail OnRemoveAttribute (propeditor_r9.cpp:101-120) removes at
        // once as one undoable "Remove" step, with no confirmation.
        connect(remove,&QAction::triggered,this,[this,field]{
            auto error=changeValueAttribute(field,true);
            if(!error.isEmpty())QMessageBox::warning(this,tr("Remove Attribute"),error);
        });
        return true;
    }
