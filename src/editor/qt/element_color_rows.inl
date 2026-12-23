// Keep the visual order for clipboard mapping. A shared element can be
// expanded under multiple parents, but its property must be written once.
struct ColorRows {
    QVector<FieldKey> keys;
    QVector<FieldChange> fields;
    QVector<QColor> colors;
};
ColorRows colorRows(QTreeWidgetItem *clicked,bool requireAll=false){
    ColorRows result;
    auto add=[&](QTreeWidgetItem *row){
        FieldKey key;FieldChange field;
        if(!fieldFor(row,key,field) || field.kind()!=8)return false;
        result.keys.append(key);result.fields.append(field);
        result.colors.append(ElementColors::decode(field.value));
        return true;
    };
    if(!clicked->isSelected() || elements->selectedItems().size()<2){add(clicked);return result;}
    QMap<FieldKey,bool> seen;
    for(QTreeWidgetItemIterator it(elements,QTreeWidgetItemIterator::Selected);*it;++it){
        if(!add(*it)){result={};if(!requireAll)add(clicked);break;}
        auto key=result.keys.last();
        if(seen.contains(key)){
            result.keys.removeLast();result.fields.removeLast();result.colors.removeLast();
        }else seen.insert(key,true);
    }
    return result;
}
void applyColorRows(ColorRows rows,const QVector<QColor> &values){
    if(values.size()!=rows.keys.size() || values.isEmpty())return;
    QVector<int> dirty;
    auto next=rows.fields;
    for(int i=0;i<values.size();++i){
        auto &key=rows.keys[i];
        FieldChange now;
        if(!values[i].isValid() || !fieldRead(-1,key,now) || now.type!=rows.fields[i].type ||
           now.value!=rows.fields[i].value || (!materialOwners.contains(key.guid) && !originalOwner(key.guid))){
            statusBar()->showMessage(tr("A selected color changed or is no longer editable. Reopen the selection."),5000);return;
        }
        auto c=values[i];
        auto &v=next[i].value;
        v[0]=char(c.red());v[1]=char(c.green());v[2]=char(c.blue());v[3]=char(c.alpha());
        if(v!=now.value)dirty.append(i);
    }
    if(dirty.isEmpty())return;
    int applied=0;
    for(int i:dirty){
        if(!applyField(rows.keys[i],next[i])){
            applyField(rows.keys[i],rows.fields[i]);
            while(applied>0){
                int j=dirty[--applied];applyField(rows.keys[j],rows.fields[j]);
            }
            statusBar()->showMessage(tr("The data model rejected a selected color."),5000);return;
        }
        ++applied;
    }
    history.beginMacro(tr("Edit %1 colors").arg(dirty.size()));
    for(int i:dirty)history.push(new FieldCommand(rows.keys[i],rows.fields[i],next[i]));
    history.endMacro();
}
void editColorRows(const ColorRows &rows){
    if(rows.colors.isEmpty())return;
    ElementColors::ColorEditor dlg(this,ElementColors::average(rows.colors),
        tr("Edit %1 Colors").arg(rows.colors.size()),true,-1,10000,rows.colors);
    if(dlg.exec()==QDialog::Accepted)applyColorRows(rows,dlg.resultSet());
}

// External swatches replace values. Whole arrays and internal row moves
// still use the structural clipboard and its insertion semantics.
void orderColorRows(QList<QTreeWidgetItem*> &rows){
    if(rows.size()<2)return;
    for(auto item:rows)if(!item->data(1,Qt::DecorationRole).isValid())return;
    QList<QTreeWidgetItem*> ordered;
    for(QTreeWidgetItemIterator it(elements,QTreeWidgetItemIterator::Selected);*it;++it)ordered.append(*it);
    if(ordered.size()==rows.size())rows=ordered;
}
QTreeWidgetItem *colorDropRow(QPoint point){
    const auto idx=elementData->indexAt(point);
    return idx.isValid() && idx.column()==1?elements->itemFromIndex(idx):nullptr;
}
bool canReceiveColors()const{
    return !movie && !openRequested && !take && !inGame && !scriptRunning && shown==s.frame;
}
bool pasteSelectedColors(QTreeWidgetItem *row,bool execute){
    if(!row || !canReceiveColors())return false;
    auto rows=colorRows(row,true);
    if(rows.keys.isEmpty())return false;
    if(elementClipboard.active() && (elementClipboard.valueKind!=8 ||
       (rows.keys.size()==1 && rows.keys.first().index>=0 && elementClipboard.values.size()>1)))return false;
    auto source=ElementColors::readSet(QApplication::clipboard()->mimeData());
    if(source.isEmpty())return false;
    if(execute){
        pause();
        applyColorRows(rows,ElementColors::blendSets(rows.colors,source,100));
    }
    return true;
}
bool colorDrop(QTreeWidgetItem *row,QDropEvent *event,bool commit,QString &label){
    if(!row || !canReceiveColors() || !(event->possibleActions()&Qt::CopyAction))return false;
    FieldKey key;FieldChange field;
    if(!fieldFor(row,key,field) || field.kind()!=8)return false;
    auto source=ElementColors::readSet(event->mimeData());
    if(source.isEmpty())return false;
    auto rows=colorRows(row,true);
    if(rows.keys.isEmpty())return false;
    label=rows.keys.size()==1?tr("Set color"):tr("Set %1 colors").arg(rows.keys.size());
    if(commit){
        auto values=ElementColors::blendSets(rows.colors,source,100);
        // A refresh can destroy the target row. Keep only stable identities.
        QTimer::singleShot(0,this,[this,rows,values]{
            if(!canReceiveColors())return;
            pause();applyColorRows(rows,values);
        });
    }
    event->setDropAction(Qt::CopyAction);event->accept();
    return true;
}
