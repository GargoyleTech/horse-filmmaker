    bool clipboardFitsLink(const LinkTarget &target,const ElementClipboard &clip){
        if(clip.valueKind || (clip.roots.isEmpty() && clip.type.isEmpty()))return false;
        if(clip.roots.isEmpty())return QtLinkAccepts(target.expected.constData(),clip.type.constData());
        if(!target.array || clip.types.size()!=clip.roots.size())return false;
        for(qsizetype i=0;i<clip.roots.size();++i){
            if(clip.roots[i].isEmpty()){if(!target.nullable)return false;}
            else if(!QtLinkAccepts(target.expected.constData(),clip.types[i].constData()))return false;
        }
        return true;
    }
    bool clipboardArray(QTreeWidgetItem *row,ArrayTarget &a){
        if(!row || !row->data(0,SizeRole).isValid())return false;
        if(arrayTarget(row,a))return a.count>0;
        LinkTarget link;
        if(!linkTarget(row,link) || !link.header() || link.count<=0 ||
           link.count!=row->data(0,SizeRole).toInt())return false;
        a={link.key,link.owner,15,link.count};
        return true;
    }
    // Use the serialized values even if the header has never been expanded.
    bool appendArrayRows(QTreeWidgetItem *row,ElementClipboard &next,QByteArray &before,
                         std::unique_ptr<dmx::Document> &snapshot,QStringList *text,RowDrag *drag){
        ArrayTarget a;
        if(!clipboardArray(row,a) || (a.type==15?next.valueKind!=0:
           !next.roots.isEmpty() || (next.valueKind && next.valueKind!=a.type-14))){
            statusBar()->showMessage(tr("Select populated, editable arrays of one type."),5000);return false;
        }
        if(before.isEmpty()){
            int count=0;
            auto error=renderSession(before,count);
            if(!error.isEmpty()){statusBar()->showMessage(error,6000);return false;}
        }
        if(drag){
            if(!originalOwner(a.key.guid))return false;
            drag->whole=true;
        }
        try{
            if(!snapshot)snapshot=std::make_unique<dmx::Document>(dmx::Bytes(before.begin(),before.end()));
            const auto &doc=*snapshot;
            int owner=Transfer::find(doc,clipGuid(a.key.guid.constData()));
            auto field=doc[owner].find(a.key.name.constData());
            if(!field || field->kind!=a.type || field->count!=size_t(a.count))
                throw std::runtime_error("Refresh the array before copying.");
            if(a.type==15){
                if(!field->strings.empty() || field->refs.size()!=size_t(a.count))
                    throw std::runtime_error("Cannot copy external references.");
                LinkTarget from;
                if(drag && (!linkTarget(row,from) || !from.header() || from.count!=a.count))return false;
                int slot=0;
                for(int index:field->refs){
                    if(index< -1)throw std::runtime_error("Unresolved element reference.");
                    auto id=index<0?QByteArray():ElementLinkCopy::bytes(doc[index].guid);
                    next.roots.append(id);
                    if(drag){
                        from.key.index=slot++;from.current=id;
                        drag->links.append(from);
                        if(!from.nullable)drag->canMove=false;
                        next.types.append(index<0?QByteArray():ElementLinkCopy::bytes(doc[index].type));
                    }else text->append(index<0?QStringLiteral("null"):displayUniqueId(id.constData()));
                }
            }else{
                next.valueKind=a.type-14;
                int width=fieldWidth(next.valueKind);
                if(!width && next.valueKind!=5)throw std::runtime_error("Unsupported array type.");
                FieldChange cell;cell.type=a.type;
                for(int i=0;i<a.count;++i){
                    cell.value=next.valueKind==5?ElementLinkCopy::bytes(field->strings.at(i)):
                        before.mid(qsizetype(field->data)+qsizetype(i)*width,width);
                    next.values.append(cell.value);
                    if(drag)drag->fields.append(SessionFile::DeleteField{a.key.guid,a.key.name,a.type,a.count,i,{}});
                    else text->append(fieldText(cell));
                }
            }
        }catch(const std::exception &ex){statusBar()->showMessage(QString::fromLocal8Bit(ex.what()),6000);return false;}
        return true;
    }
    bool copyElementRows(bool cut=false,QTreeWidgetItem *clicked=nullptr){
        auto rows=elements->selectedItems();
        if(clicked && !rows.contains(clicked))rows={clicked};
        orderColorRows(rows);
        if(rows.isEmpty())return false;
        pause();
        QVector<SessionFile::DeleteField> requests;
        if(cut && !elementDeleteSelection(clicked,requests)){
            statusBar()->showMessage(tr("The selection includes a protected row. Nothing was cut."),5000);return false;
        }
        QSet<QTreeWidgetItem*> selected(rows.cbegin(),rows.cend());
        ElementClipboard next;
        QStringList text;
        QByteArray before;
        bool whole=false;
        std::unique_ptr<dmx::Document> snapshot;
        auto render=[&](){
            if(!before.isEmpty())return true;
            int count=0;
            auto error=renderSession(before,count);
            if(!error.isEmpty())statusBar()->showMessage(error,6000);
            return error.isEmpty();
        };
        for(auto row:rows){
            bool covered=false;
            for(auto p=row->parent();p;p=p->parent())if(selected.contains(p)){covered=true;break;}
            if(covered)continue;
            if(row->data(0,SizeRole).isValid()){
                if(!appendArrayRows(row,next,before,snapshot,&text,nullptr))return false;
                whole=true;
                continue;
            }
            auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            if(id.size()==16 && !next.valueKind){
                if(!originalOwner(id)){
                    statusBar()->showMessage(tr("Save and reopen the selected elements first."),5000);return false;
                }
                next.roots.append(id);text.append(displayUniqueId(id.constData()));continue;
            }
            FieldKey key;FieldChange value;
            if(!next.roots.isEmpty() || !fieldFor(row,key,value) || (next.valueKind && value.kind()!=next.valueKind)){
                if(!cut && rows.size()==1){QApplication::clipboard()->setText(rowName(row));return true;}
                statusBar()->showMessage(tr("Select linked elements or values of one type."),5000);return false;
            }
            next.valueKind=value.kind();next.values.append(value.value);text.append(fieldText(value));
        }
        snapshot.reset();
        if(!whole && next.roots.size()==1){
            if(!copyElement(next.roots.first()))return false;
        }else{
            if(!next.roots.isEmpty()){
                if(!render())return false;
                try{
                    auto live=ElementLinkCopy::populated(next.roots);
                    QHash<QByteArray,QByteArray> types;
                    if(!live.isEmpty()){
                        next.bytes=ElementLinkCopy::captureMany(before,live,&next.borrowed);
                        dmx::Document doc(dmx::Bytes(next.bytes.begin(),next.bytes.end()));
                        for(auto &node:doc.nodes)types.insert(ElementLinkCopy::bytes(node.guid),ElementLinkCopy::bytes(node.type));
                    }
                    for(auto &id:next.roots)next.types.append(types.value(id));
                    next.id=live.value(0);next.type=types.value(next.id);next.file=s.file;
                }catch(const std::exception &ex){statusBar()->showMessage(QString::fromLocal8Bit(ex.what()),6000);return false;}
            }
            next.token=QUuid::createUuid().toRfc4122();
            auto mime=new QMimeData;mime->setText(text.join('\n'));mime->setData(ElementClipboard::mime(),next.token);
            if(next.valueKind==8 && !next.values.isEmpty()){
                QStringList colors;
                for(const auto &raw:next.values)colors<<ElementColors::encode(ElementColors::decode(raw));
                mime->setText(colors.join('\n'));
                if(colors.size()==1)mime->setColorData(ElementColors::decode(next.values.first()));
            }
            elementClipboard=std::move(next);QApplication::clipboard()->setMimeData(mime);
        }
        if(cut && elementClipboard.active())deleteElementRows(clicked);
        return true;
    }
    void pasteElementRows(QTreeWidgetItem *item){
        if(!item || pasteSelectedColors(item,true))return;
        if(elementClipboard.active()){
            if(!elementClipboard.valueKind){
                LinkTarget target;
                if(linkTarget(item,target) && clipboardFitsLink(target,elementClipboard))
                    editLink(target,LinkOp::Paste,tr("Paste"));
                else statusBar()->showMessage(tr("Choose a compatible element destination."),4000);
                return;
            }
            const auto &values=elementClipboard.values;
            ArrayTarget target;
            if(arrayTarget(item,target) && (target.key.index<0 || values.size()>1)){
                if(target.type-14!=elementClipboard.valueKind || values.size()>INT_MAX-target.count){
                    statusBar()->showMessage(tr("Choose an array of the copied value type."),4000);return;
                }
                auto error=changeArray(target,target.key.index<0?ArrayOp::Append:ArrayOp::Insert,
                                       tr("Paste Values"),int(target.count+values.size()),{},values);
                if(!error.isEmpty())QMessageBox::warning(this,tr("Paste Values"),error);
                return;
            }
            if(values.size()>1){statusBar()->showMessage(tr("Select a compatible array for multiple values."),4000);return;}
        }
        FieldKey key;FieldChange cell;
        auto data=QApplication::clipboard()->mimeData();
        if(!data || !fieldFor(item,key,cell))return;
        if(cell.kind()==8){
            auto color=ElementColors::read(data);
            if(color.isValid())submitField(key,ElementColors::bytes(color));
            else statusBar()->showMessage(tr("The clipboard does not contain a valid color."),4000);
        }else if(data->hasText())submitField(key,data->text());
    }
