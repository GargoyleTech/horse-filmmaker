        RowDrag dragRows;
        QRect indicator,badge;
        QString dropLabel;
        void mark(QRect box={},QString label={}){
            if(box==indicator && label==dropLabel)return;
            viewport()->update(indicator);viewport()->update(badge);
            indicator=box;dropLabel=label;badge={};
            if(!box.isEmpty()){
                int h=fontMetrics().height()+6,w=fontMetrics().horizontalAdvance(label)+14;
                int y=box.top()>h+4?box.top()-h-3:box.bottom()+3;
                // A whole-viewport outline (Make Root) keeps its badge inside.
                y=qMax(0,qMin(y,viewport()->height()-h));
                badge=QRect(qMax(0,viewport()->width()-w-8),y,w,h);
                viewport()->update(badge);viewport()->update(indicator);
            }
        }
        void startDrag(Qt::DropActions)override{
            cancelInlinePending();
            auto row=currentItem();
            RowDrag source;
            if(!row || !row->isSelected() || !editor->collectRowDrag(source))return;
            dragRows=std::move(source);
            auto mime=new QMimeData;mime->setData("application/x-sfm-drag-element",dragRows.clip.id);
            if(dragRows.clip.valueKind==8){
                QVector<QColor> colors;
                for(const auto &raw:dragRows.clip.values)colors.append(ElementColors::decode(raw));
                mime->setText(ElementColors::encodeSet(colors));
                if(colors.size()==1)mime->setColorData(colors.first());
            }
            if(!dragRows.clip.roots.isEmpty()){
                QByteArray ids;
                for(const auto &root:dragRows.clip.roots)ids+=root;
                mime->setData("application/x-sfm-clip-bin-links",ids);
                if(dragRows.size()==1 && ids.size()==16){
                    mime->setData("application/x-sfm-element-ref",ids);
                    auto id=clipGuid(ids.constData());
                    if(dragRows.clip.types.value(0)=="DmeFilmClip")
                        mime->setData("application/x-sfm-root-sequence",ids);
                    // Animation sets and their target DAGs are both valid
                    // viewport sources. Resolve by identity, never by name.
                    for(auto it=editor->sceneRows.cbegin();it!=editor->sceneRows.cend();++it)
                        if(it.value()->data(0,SceneTree::SetElementRole).toString()==id){id=it.key();break;}
                    mime->setData("application/x-sfm-view-object",id.toLatin1());
                }
            }
            QDrag drag(this);drag.setMimeData(mime);
            // Retail DragPixmap_136870: the translucent button label
            // (DragLabelPixmap 0xb4560) of one selected row's name (the Data
            // text unless it is an element), else "%1 items".
            const auto picked=selectedItems();
            QString text;
            if(picked.size()==1){
                auto one=picked.first();
                text=QByteArray::fromHex(one->data(0,GuidRole).toString().toLatin1()).size()==16?
                    one->text(0):one->text(1);
            }
            drag.setPixmap(AnimationTree::dragLabelPixmap(text,qMax(1,int(picked.size()))));
            // Retail CollectDragRefs_136660: Move by default when every
            // dragged row is in one array attribute, else Link.
            bool sameArray=false;
            const auto &links=dragRows.links;const auto &fields=dragRows.fields;
            if(!links.isEmpty() && fields.isEmpty()){
                sameArray=true;
                for(const auto &l:links)
                    if(!l.array || l.key.guid!=links.first().key.guid || l.key.name!=links.first().key.name){sameArray=false;break;}
            }else if(!fields.isEmpty() && links.isEmpty()){
                sameArray=true;
                for(const auto &f:fields)
                    if(f.type<=14 || f.owner!=fields.first().owner || f.name!=fields.first().name){sameArray=false;break;}
            }
            drag.exec(Qt::LinkAction|Qt::CopyAction|Qt::MoveAction,sameArray?Qt::MoveAction:Qt::LinkAction);
            dragRows={};mark();
        }
        void dragEnterEvent(QDragEnterEvent *e)override{
            if(e->source()==this && dragRows.size())e->acceptProposedAction();
            else if(e->source()!=this && (e->possibleActions()&Qt::CopyAction) &&
                    !ElementColors::readSet(e->mimeData()).isEmpty()){
                e->setDropAction(Qt::CopyAction);e->accept();
            }else if(e->source() && e->source()!=this && (e->possibleActions()&(Qt::CopyAction|Qt::LinkAction)) &&
                     e->mimeData()->data("application/x-sfm-element-ref").size()==16){
                // Retail HandleDragDrop_137ba0 accepts any in-process data
                // reference. Classification happens on each move.
                e->setDropAction(e->possibleActions()&Qt::LinkAction?Qt::LinkAction:Qt::CopyAction);e->accept();
            }else e->ignore();
        }
        void dragLeaveEvent(QDragLeaveEvent *e)override{mark();e->accept();}
        void handleDrop(QDropEvent *e,bool commit,bool dataPane=false){
            e->ignore();mark();
            auto point=e->position().toPoint();auto row=itemAt(dataPane?QPoint(1,point.y()):point);
            if(e->source()!=this){
                auto colorRow=dataPane?editor->colorDropRow(point):row;
                QString label;
                if(editor->colorDrop(colorRow,e,commit,label)){
                    if(!commit)mark(visualItemRect(colorRow),label);
                    return;
                }
                // One element from the ASE tree, storyboard or another property tree.
                RowDrag outside;
                if(!e->source() || !editor->externalRowDrag(e->mimeData(),outside))return;
                dropRows(e,commit,outside,row,point,true);
                return;
            }
            if(!dragRows.size() || (row && row->isSelected()))return;
            dropRows(e,commit,dragRows,row,point,false);
        }
        void dropRows(QDropEvent *e,bool commit,RowDrag &rows,QTreeWidgetItem *row,QPoint point,bool external){
            // Retail ClassifyDrop_132c20 kind 7 and the empty-viewport branch
            // of HandleDragDrop_137ba0: a single element that cannot link
            // here becomes the displayed root (Slot95 Make Root).
            auto makeRoot=[&]{
                if(rows.whole || rows.size()!=1 || rows.clip.valueKind || rows.clip.roots.size()!=1)return;
                const auto id=rows.clip.roots.first();
                if(!editor->dropRootCandidate(id))return;
                e->setDropAction(external && !(e->possibleActions()&Qt::LinkAction)?Qt::CopyAction:Qt::LinkAction);
                e->accept();
                if(!commit){mark(viewport()->rect().adjusted(0,0,-1,-1),tr("Make Root"));return;}
                // Let Qt finish the drag before the tree is rebuilt.
                QTimer::singleShot(0,editor,[owner=editor,id]{
                    ElementPlace place;place.id=id;owner->navigateElement(place);
                });
            };
            if(!row)return makeRoot();
            LinkTarget to;SessionFile::DeleteField target{};
            auto mod=e->modifiers();Qt::DropAction action;
            bool cell=false;
            // Even a one-entry header is a list. Do not overwrite a cell with it.
            const bool list=rows.whole || rows.size()>1;
            if(rows.clip.valueKind){
                FieldChange v;
                if(!editor->dragValue(row,target,v,true) ||
                   (target.type>14?target.type-14:target.type)!=rows.clip.valueKind ||
                   (target.type<=14 && list))return makeRoot();
                for(auto &raw:rows.clip.values){
                    v.type=target.type;v.value=raw;
                    if(!validField(FieldKey{target.owner,target.name,target.index},v))return makeRoot();
                }
                cell=target.index>=0;
                action=rows.canMove && !mod.testFlag(Qt::ControlModifier)?Qt::MoveAction:Qt::CopyAction;
            }else{
                if(!editor->linkTarget(row,to) || (!to.array && list) || (to.header() && !to.nullable))return makeRoot();
                if(list){
                    if(!editor->clipboardFitsLink(to,rows.clip))return makeRoot();
                }else if(!editor->linkInfo(to,rows.clip.id))return makeRoot();
                cell=to.array && !to.header();
                action=mod.testFlag(Qt::AltModifier)?Qt::LinkAction:mod.testFlag(Qt::ControlModifier)?Qt::CopyAction:
                    mod.testFlag(Qt::ShiftModifier) && rows.canMove && to.array?Qt::MoveAction:Qt::LinkAction;
            }
            int edge=0;QRect box=visualItemRect(row);
            if(cell){
                int margin=qMax(2,box.height()/4);
                if(list)edge=point.y()<=box.center().y()?-1:1;
                else if(point.y()<box.top()+margin)edge=-1;
                else if(point.y()>box.bottom()-margin)edge=1;
                if(edge)box=QRect(box.left(),edge<0?box.top():box.bottom()-1,box.width(),2);
            }
            // An outside source may offer only Copy. The edit keeps the
            // retail action; the event reports one the source allows.
            e->setDropAction(e->possibleActions()&action?action:Qt::CopyAction);e->accept();
            if(!commit){
                auto operation=action==Qt::MoveAction?tr("Move"):action==Qt::CopyAction?tr("Copy"):tr("Link");
                bool replace=rows.clip.valueKind?target.type<=14:!to.array;
                if(cell && !edge)replace=true;
                mark(box,replace?tr("%1 and replace").arg(operation):tr("%1 %2").arg(operation).arg(rows.size()));
                return;
            }
            QTimer::singleShot(0,editor,[owner=editor,data=rows,to,target,action,edge]()mutable{
                auto error=owner->applyRowDrop(data,to,target,action,edge);
                if(!error.isEmpty())QMessageBox::warning(owner,tr("Drop"),error);
            });
        }
