// Graph editor curve list (retail CGraphEditorOutliner / CGEOutliner2): one
// top-level row per control currently being edited. Scalar controls are a
// single row; a transform is a group of position/rotation axis rows. Row
// colors match the graph's row colors. Clicking rows drives the graph's
// active curves (retail SetActiveChannels) and the focused curve, and the
// graph's active curves are marked back into the tree (retail
// UpdateSelectionFromActiveCurves).
GraphCurveTree *graphOutliner=nullptr;
bool graphOutlinerVisible=false;
bool graphOutlinerSyncing=false;
quint64 graphTreeGeneration=0;
int graphTreeShot=-1;
QStringList graphTreeDrivers;
// The slider bank is refreshed after edits, seeks and undo. Remember the
// narrower outliner selection by ID, never by UI item or log pointer.
using GraphFilter=ClipHistory::GraphFilter;
GraphFilter graphFilter,pendingGraphFilter;
ClipHistory::GraphView pendingGraphView;
void resumeGraphView(){
    auto v=std::exchange(pendingGraphView,ClipHistory::GraphView{});
    auto &t=*timeline;
    if(!v.span || t.mode!=2 || !t.curve || s.count<1 ||
       s.uid(s.shotId)!=ClipHistory::journal.basis.selection)return;
    // The normal outliner filter must be rebound first. Keep the full
    // selection behind the isolated axis for the next double-click.
    if(t.multi() && t.rows.contains(v.isolated)){
        t.isolatedGraphRow=v.isolated;
        t.graphRowBeforeIsolation=t.rows.contains(v.beforeIsolation)?v.beforeIsolation:t.curve->id;
        t.setGraphRows(t.graphSelectedScalars,t.graphSelectedParts);
        focusRestoredGraphRow();
    }
    const auto rows=t.graphActiveRows();
    // The time view is shared with the clip editor (CQTimeHelper): use its
    // own bounds, never the old per-movie clamps, so fit margins and views
    // past a movie end survive.
    t.span=t.boundSpan(v.span);
    t.left=t.boundLeft(v.left,t.span);
    if(rows==v.rows && t.normalizeGraph==v.normalized){t.low=v.low;t.high=v.high;}
    // Only reselect ticks on the same layer. A replacement layer may
    // have unrelated keys at exactly the same times.
    t.clearKeys();
    if(t.multi())for(const auto &id:rows)t.chosenRows[id]=v.selected.value(id);
    t.picked=v.selected.value(t.curve->id);
    t.key=v.key;
    t.syncSelection();
    for(const auto &id:rows){
        const auto selected=t.multi()?t.chosenRows.value(id):t.picked;
        const auto handles=v.handles.value(id);
        for(auto it=handles.cbegin();it!=handles.cend();++it)
            if(selected.contains(it.key()))t.handleSelection[id][it.key()]=it.value();
    }
    t.lastHeadFrame=s.frame;
    t.update();
    refreshGraphNumbers();
}
void captureGraphFilter(ClipHistory::Change &step,const QMap<QString,QString> &mapped){
    if(timeline->mode!=2)return;
    auto &t=*timeline;
    if(t.curve){
        auto &v=step.from.graphView;
        v.rows=t.graphActiveRows();v.left=t.left;v.span=t.span;
        v.low=t.low;v.high=t.high;v.normalized=t.normalizeGraph;v.key=t.key;
        if(t.multi())v.selected=t.chosenRows;
        else v.selected[t.curve->id]=t.picked;
        v.handles=t.handleSelection;
        v.isolated=t.isolatedGraphRow;
        v.beforeIsolation=t.graphRowBeforeIsolation;
        auto &nextView=step.to.graphView;
        nextView=v;
        // Follow a replaced layer for navigation only. Key and handle
        // selections remain tied to the actual layer on which they were made.
        auto remapRow=[&](const QString &id){
            const auto layer=id.section('~',0,0);
            return mapped.value(layer,layer)+id.mid(layer.size());
        };
        if(!v.isolated.isEmpty()){
            nextView.isolated=remapRow(v.isolated);
            nextView.beforeIsolation=remapRow(v.beforeIsolation);
        }
    }
    if(graphFilter.shot!=s.shotId ||
       selectedScalars!=graphFilter.sourceScalars || selectedParts!=graphFilter.sourceParts)return;
    step.from.graph=step.to.graph=graphFilter;
    auto &next=step.to.graph;
    if(next.axis<0)next.focus=mapped.value(next.focus,next.focus);
    auto remap=[&](QSet<QString> &ids){
        QSet<QString> result;
        for(const auto &id:std::as_const(ids))result.insert(mapped.value(id,id));
        ids=result;
    };
    remap(next.sourceScalars);remap(next.scalars);
}
void resumeGraphFilter(){
    if(pendingGraphFilter.shot<0)return;
    auto restored=std::exchange(pendingGraphFilter,GraphFilter{});
    if(timeline->mode!=2 || s.uid(s.shotId)!=ClipHistory::journal.basis.selection)return;
    restored.shot=s.shotId;
    graphFilter=restored;
    bankId.clear();
}
void focusRestoredGraphRow(){
    if(!graphOutliner || !timeline->curve)return;
    for(QTreeWidgetItemIterator it(graphOutliner);*it;++it){
        auto row=*it;
        if(!row->childCount() && row->data(0,Qt::UserRole).toString()==timeline->curve->id){
            graphOutliner->setCurrentItem(row,0,QItemSelectionModel::NoUpdate);
            graphOutliner->scrollToItem(row);break;
        }
    }
}

// Rebinding the underlying control first would clear isolated keys and
// handles on every seek. Revalidate the visible row against live drivers.
bool refreshIsolatedGraph(const QSet<QString> &items,const QMap<QString,int> &parts){
    auto &t=*timeline;
    if(t.mode!=2 || t.isolatedGraphRow.isEmpty() || !t.curve)return false;
    if(sender()==axisMenu){t.clearGraphIsolation();return false;}
    if(items!=t.graphSelectedScalars || parts!=t.graphSelectedParts)return false;
    t.setGraphRows(items,parts);
    return !t.isolatedGraphRow.isEmpty();
}
bool restoreGraphFilter(){
    auto &f=graphFilter;
    if(timeline->mode!=2 || s.shotId!=f.shot || selectedScalars!=f.sourceScalars ||
       selectedParts!=f.sourceParts || sender()==axisMenu || !bankId.isEmpty())return false;
    if(refreshIsolatedGraph(f.scalars,f.parts))return true;
    if(f.focus.isEmpty())timeline->setCurve(nullptr);
    else if(f.axis<0){
        auto c=curveFor(f.focus);
        if(!c || c->shot!=s.shotId)return false;
        timeline->setCurve(c);
    }else{
        auto t=transforms.constFind(f.focus);
        if(t==transforms.constEnd() || t->shot!=s.shotId)return false;
        auto m=t->part(f.axis/3);
        if(!m || !m->animated)return false;
        const QSignalBlocker blocked(axisMenu);
        axisMenu->setCurrentIndex(f.axis);
        timeline->transformAxis(m,f.axis);
    }
    timeline->setGraphRows(f.scalars,f.parts);
    return true;
}
// Retain channel colours when the platform style substitutes highlighted text.
struct GraphRowDelegate final : QStyledItemDelegate {
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *p,const QStyleOptionViewItem &o,const QModelIndex &index)const override{
        if(!(o.state & QStyle::State_Enabled)){QStyledItemDelegate::paint(p,o,index);return;}
        QStyleOptionViewItem opt(o);
        initStyleOption(&opt,index);
        // Keep the exact curve hue at the row edge. Pure blue text nearly
        // disappears against the recovered gray selection brush.
        const QColor ink=opt.palette.color(QPalette::Text);
        if(ink.saturation()>80){
            const int mix=(o.state & QStyle::State_Selected)?54:36;
            auto tint=[mix](int v){return v+(255-v)*mix/100;};
            QColor readable(tint(ink.red()),tint(ink.green()),tint(ink.blue()));
            opt.palette.setColor(QPalette::Text,readable);
            opt.palette.setColor(QPalette::HighlightedText,readable);
        }else opt.palette.setColor(QPalette::HighlightedText,ink);
        auto style=opt.widget?opt.widget->style():QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem,&opt,p,opt.widget);
        if(ink.saturation()>80)p->fillRect(QRect(opt.rect.right()-2,opt.rect.top()+2,3,opt.rect.height()-4),ink);
        // Use two contrasting strokes so selection remains visible regardless
        // of the curve hue and the current platform selection color.
        if(o.state & QStyle::State_Selected){
            p->save();
            p->setBrush(Qt::NoBrush);
            p->setPen(Qt::black);p->drawRect(opt.rect.adjusted(0,0,-1,-1));
            p->setPen(Qt::white);p->drawRect(opt.rect.adjusted(1,1,-2,-2));
            p->restore();
        }
    }
};
enum { GraphLabelRole=Qt::UserRole+3 };
// SelectItemOrParent and UpdateChannelColors in rebuildtree_24a4c0.cpp.
// A fully active group is selected once, with stars on its active leaves.
void syncGraphOutlinerSelection(){
    if(!graphOutliner || graphOutlinerSyncing || timeline->mode!=2)return;
    graphOutlinerSyncing=true;
    auto ids=timeline->graphActiveRows();
    const QSet<QString> active(ids.cbegin(),ids.cend());
    auto mark=[](QTreeWidgetItem *row,bool on,bool select){
        row->setText(0,(on?QStringLiteral("* "):QString())+row->data(0,GraphLabelRole).toString());
        row->setSelected(select);
    };
    for(int n=0;n<graphOutliner->topLevelItemCount();++n){
        auto parent=graphOutliner->topLevelItem(n);
        if(!parent->childCount()){
            bool on=active.contains(parent->data(0,Qt::UserRole).toString());
            mark(parent,on,on);continue;
        }
        int count=0,enabled=0;
        for(int j=0;j<parent->childCount();++j){
            auto row=parent->child(j);
            if(row->isDisabled())continue;
            ++enabled;
            if(active.contains(row->data(0,Qt::UserRole).toString()))++count;
        }
        bool all=count && count==enabled;
        mark(parent,count>0,all);
        for(int j=0;j<parent->childCount();++j){
            auto row=parent->child(j);
            bool on=!row->isDisabled() && active.contains(row->data(0,Qt::UserRole).toString());
            mark(row,on,on && !all);
        }
    }
    graphOutlinerSyncing=false;
}
void refreshGraphOutliner(){
    if(!graphOutliner || timeline->mode!=2)return;
    // A seek can cross an animation clip boundary, changing the active
    // position or orientation driver without changing the control bank.
    // Otherwise retain the existing Qt selection anchor and scroll state.
    QStringList drivers;
    for(auto i=selectedParts.cbegin();i!=selectedParts.cend();++i){
        auto t=transforms.constFind(i.key());
        for(int part=0;part<2;++part){
            auto m=t==transforms.cend()?nullptr:t->part(part);
            drivers.append(m?m->id:QString());
        }
    }
    if(graphTreeGeneration==bankGeneration && graphTreeShot==s.shotId && graphTreeDrivers==drivers){
        syncGraphOutlinerSelection();return;
    }
    graphTreeGeneration=bankGeneration;graphTreeShot=s.shotId;graphTreeDrivers=drivers;
    graphOutlinerSyncing=true;
    graphOutliner->resetPending();
    QMap<QString,bool> expanded;
    for(int i=0;i<graphOutliner->topLevelItemCount();++i){
        auto it=graphOutliner->topLevelItem(i);
        if(it->childCount())expanded.insert(it->data(0,Qt::UserRole).toString(),it->isExpanded());
    }
    int scroll=graphOutliner->verticalScrollBar()->value();
    graphOutliner->setUpdatesEnabled(false);
    graphOutliner->clear();
    QMap<QString,QTreeWidgetItem*> groups;
    auto add=[&](QTreeWidgetItem *parent,QString label,QString id,int kind,int axis=-1){
        auto row=parent?new QTreeWidgetItem(parent):new QTreeWidgetItem;
        if(!parent)groups.insert(id,row);
        row->setData(0,Qt::UserRole,id);
        row->setData(0,Qt::UserRole+1,kind);
        row->setData(0,GraphLabelRole,label);
        row->setText(0,label);
        static const QColor colors[]={QColor(255,64,64),QColor(64,255,64),QColor(64,72,255)};
        row->setForeground(0,axis<0?QColor(224,224,224):colors[axis%3]);
        return row;
    };
    auto owner=[&](int model){
        auto root=models.value(model);
        return root?root->text(0):QString();
    };
    for(const auto &id:selectedScalars){
        auto c=curveFor(id);
        if(!c || c->shot!=s.shotId)continue;
        auto peer=stereoPeer(id);
        if(!peer.isEmpty() && selectedScalars.contains(peer)){
            if(!stereoLeft(id))continue;
            auto parent=add(nullptr,stereoName(id),id,1);
            parent->setToolTip(0,c->group);
            add(parent,tr("Left"),id,0)->setToolTip(0,c->name);
            add(parent,tr("Right"),peer,0)->setToolTip(0,curveFor(peer)->name);
        }else add(nullptr,c->name,id,0)->setToolTip(0,c->group);
    }
    const QStringList labels={tr("Position X"),tr("Position Y"),tr("Position Z"),
                              tr("Rotation X"),tr("Rotation Y"),tr("Rotation Z")};
    const QStringList angles={tr("Roll"),tr("Pitch"),tr("Yaw")};
    for(auto i=selectedParts.constBegin();i!=selectedParts.constEnd();++i){
        auto pose=transforms.constFind(i.key());
        if(pose==transforms.constEnd() || pose->shot!=s.shotId)continue;
        auto control=bankItems.value(i.key());
        auto label=control && pose->bone>=0?control->text(0):pose->graphName();
        auto item=add(nullptr,label,i.key(),1);
        auto name=bankOwners.value(i.key(),owner(pose->model));
        item->setToolTip(0,name.isEmpty()?pose->graphName():name+" / "+pose->graphName());
        bool editable=false;
        for(int r=0;r<2;++r){
            auto m=pose->part(r);
            if(!m)continue;
            editable|=m->animated;
            for(int a=0;a<3;++a){
                int native=r*3+a,channel=componentAxis(native);
                auto row=add(item,labels[native],graphAxisId(m->id,channel%3),2,native);
                row->setData(0,Qt::UserRole+2,channel);
                auto tip=item->toolTip(0)+" / "+(r?angles[a]:labels[native]);
                if(!m->animated){
                    row->setDisabled(true);
                    tip+=tr("\nStatic transform. No animation channel.");
                }
                row->setToolTip(0,tip);
            }
        }
        if(!item->childCount()){groups.remove(i.key());delete item;}
        else if(!editable)item->setDisabled(true);
    }
    // Use the same traversal as the sliders. GUID ordering scrambles a skeleton.
    QList<QTreeWidgetItem*> ordered;
    for(const auto &id:bankControlOrder)if(auto group=groups.take(id))ordered.append(group);
    ordered.append(groups.values());
    // Preserve the control and channel IDs. Qualify only labels shared
    // across multiple owners and leave single-set names unchanged.
    QHash<QString,QSet<QString>> sources;
    for(auto row:ordered){
        auto ownerName=bankOwners.value(row->data(0,Qt::UserRole).toString());
        if(!ownerName.isEmpty())sources[row->text(0).toCaseFolded()].insert(ownerName);
    }
    for(auto row:ordered){
        auto ownerName=bankOwners.value(row->data(0,Qt::UserRole).toString());
        if(ownerName.isEmpty())continue;
        QString text=row->text(0);
        auto full=ownerName+" / "+text;
        row->setToolTip(0,full);
        if(sources.value(text.toCaseFolded()).size()>1){
            row->setData(0,GraphLabelRole,full);
            row->setText(0,full);
        }
    }
    // Mixed selections can include different depths. Put the active layer
    // on each leaf so a combined caption does not imply one shared stack.
    auto labelLayer=[&](QTreeWidgetItem *row){
        const auto id=row->data(0,Qt::UserRole).toString();
        int count=0;
        if(row->data(0,Qt::UserRole+1).toInt()==2){
            auto motion=motions.constFind(id.left(id.size()-2));
            if(motion!=motions.cend())count=motion->log.layerCount;
        }else if(auto c=curveFor(id))count=c->b.layerCount;
        if(count<2)return;
        auto label=row->data(0,GraphLabelRole).toString()+tr("  [L%1]").arg(count);
        row->setData(0,GraphLabelRole,label);row->setText(0,label);
        row->setToolTip(0,row->toolTip(0)+tr("\nEditing layer %1. Use Edit Lower Layers to inspect the stack.").arg(count));
    };
    for(auto row:ordered){
        if(!row->childCount())labelLayer(row);
        for(int j=0;j<row->childCount();++j)labelLayer(row->child(j));
    }
    graphOutliner->setTextElideMode(bankOwners.isEmpty()?Qt::ElideRight:Qt::ElideMiddle);
    graphOutliner->addTopLevelItems(ordered);
    timeline->hasGraphChoices=std::any_of(ordered.cbegin(),ordered.cend(),[](QTreeWidgetItem *item){return !item->isDisabled();});
    int total=graphOutliner->topLevelItemCount();
    for(int i=0;i<total;++i){
        auto row=graphOutliner->topLevelItem(i);
        row->setExpanded(expanded.value(row->data(0,Qt::UserRole).toString(),true));
    }
    graphOutlinerSyncing=false;
    syncGraphOutlinerSelection();
    graphOutliner->setUpdatesEnabled(true);
    graphOutliner->verticalScrollBar()->setValue(scroll);
}
// Retail UpdateTreeSelection: the tree selection drives the graph's active
// curves; the last-clicked row becomes the focused curve.
void graphOutlinerPicked(){
    if(!graphOutliner || graphOutlinerSyncing || timeline->mode!=2)return;
    graphOutlinerSyncing=true;
    QSet<QTreeWidgetItem*> items;
    for(auto it:graphOutliner->selectedItems()){
        // Selecting a control selects its listed channels (retail
        // SelectItemOrParent).
        if(it->isDisabled())continue;
        if(it->childCount()>0){
            for(int n=0;n<it->childCount();++n)if(!it->child(n)->isDisabled())items<<it->child(n);
        }else items<<it;
    }
    QSet<QString> scalars;
    QMap<QString,int> parts;
    for(auto it:items){
        if(it->data(0,Qt::UserRole+1).toInt()==0){
            scalars.insert(it->data(0,Qt::UserRole).toString());
        }else if(auto parent=it->parent()){
            // Convert graph Pitch/Yaw/Roll back to the ASE's Y/Z/X bits.
            int axis=it->data(0,Qt::UserRole+2).toInt();
            int native=axis<3?axis:3+(axis-2)%3;
            parts[parent->data(0,Qt::UserRole).toString()]|=2<<native;
        }
    }
    // Filtering curves must leave the Animation Set Editor selection intact.
    auto focus=graphOutliner->currentItem();
    if(!items.contains(focus)){
        auto group=focus;
        focus=nullptr;
        if(group)for(int j=0;j<group->childCount();++j)
            if(items.contains(group->child(j))){focus=group->child(j);break;}
        if(!focus)for(QTreeWidgetItemIterator it(graphOutliner);*it;++it)
            if(items.contains(*it)){focus=*it;break;}
    }
    bankId.clear();
    graphFilter=GraphFilter();
    graphFilter.shot=s.shotId;
    graphFilter.sourceScalars=selectedScalars;graphFilter.sourceParts=selectedParts;
    graphFilter.scalars=scalars;graphFilter.parts=parts;
    if(!focus)timeline->setCurve(nullptr);
    if(focus){
        if(focus->data(0,Qt::UserRole+1).toInt()==0){
            graphFilter.focus=focus->data(0,Qt::UserRole).toString();
            if(auto c=curveFor(graphFilter.focus))timeline->setCurve(c);
        }else if(auto t=transforms.constFind(focus->parent()->data(0,Qt::UserRole).toString()); t!=transforms.constEnd()){
            int channel=focus->data(0,Qt::UserRole+2).toInt();
            graphFilter.focus=t->id;graphFilter.axis=channel;
            if(auto m=t->part(channel/3)){
                const QSignalBlocker block(axisMenu);
                axisMenu->setCurrentIndex(channel);
                timeline->transformAxis(m,channel);
            }
        }
    }
    timeline->setGraphRows(scalars,parts);
    graphOutlinerSyncing=false;
    syncGraphOutlinerSelection();
    refreshOutlinerCaption();
    refreshGraphNumbers();
    insertKey->setEnabled(timeline->curve!=nullptr);
    for(auto b:graphShapes)b->setEnabled(timeline->curve!=nullptr);
    stripControls->showAxis=graphFilter.axis>=0;stripControls->arrange();
}
// Retail Qt 0xd73a0: a fixed 200 px outliner between the upper and lower
// time strips, which run the full width (0xd74d0); the view's time mapping
// starts at its right edge, or at 0 when hidden. The tree stays a sibling
// overlay of the timeline so its keys never propagate into the graph.
void placeGraphOutliner(){
    if(!graphOutliner || !timeline)return;
    const int outlinerWidth=200;
    const bool shown=timeline->mode==2 && graphOutlinerVisible;
    timeline->setOutlinerInset(shown?outlinerWidth:0);
    if(shown){
        const QRect g=timeline->geometry();
        const int top=timeline->graphTop();
        graphOutliner->setGeometry(g.x(),g.y()+top,qMax(0,qMin(outlinerWidth,g.width())),
                                   qMax(0,timeline->graphBottom()-top));
        graphOutliner->raise();
    }
    graphOutliner->setVisible(shown);
}
void setGraphOutlinerShown(bool v){
    graphOutlinerVisible=v;
    placeGraphOutliner();
    settings.setValue("GraphEditor/ShowOutliner",v);
    settings.sync();
}

// Resolve the clicked row independently of the active curve. All three
// position axes share one stack, and all three rotation axes share another.
void graphLayerMenu(QMenu &menu,QTreeWidgetItem *target,GraphCurveTree::RowCommands &commands){
    if(timeline->mode!=2 || !s.film || openRequested)return;
    const auto film=s.film;
    const int shot=s.shotId;
    QSet<QString> seen;
    auto addTrack=[&](QTreeWidgetItem *row){
        if(!row || row->isDisabled())return;
        QString id=row->data(0,Qt::UserRole).toString();
        const bool transform=row->data(0,Qt::UserRole+1).toInt()==2;
        int depth=0;bool curved=false;
        QString title;
        if(transform){
            id.chop(2);
            auto m=motions.constFind(id);
            if(m==motions.cend() || !m->animated || m->generated)return;
            depth=m->log.layerCount;curved=m->curved;
            title=m->rotation?tr("Rotation"):tr("Position");
        }else{
            auto c=curveFor(id);
            if(!c || c->generated || c->shot!=shot)return;
            depth=c->b.layerCount;curved=c->b.writeCurve!=nullptr;
            title=row->data(0,GraphLabelRole).toString().section("  [L",0,0);
        }
        if(seen.contains(id))return;
        seen.insert(id);
        title=tr("%1 - Layer %2").arg(title).arg(qMax(1,depth)).replace("&","&&");
        QMenu *group=&menu;
        if(target->childCount())group=menu.addMenu(title);
        else{
            // The Valve Qt style renders section headers as plain separators.
            auto heading=menu.addAction(title);
            heading->setEnabled(false);
            auto font=menu.font();font.setBold(true);heading->setFont(font);
        }
        auto action=[&](QString label,std::function<void()> perform){
            commands.insert(group->addAction(label),[this,film,shot,perform]{
                if(!openRequested && film==s.film && shot==s.shotId && timeline->mode==2)perform();
            });
        };
        if(depth>1)action(tr("Edit Lower Layers..."),[this,id]{emit timeline->editLowerLayers(id);});
        action(tr("Add Animation Layer"),[this,id]{editLogLayer(id,true);});
        if(depth>1){
            action(tr("Remove Top Layer..."),[this,id]{editLogLayer(id,false);});
            action(tr("Flatten Animation Layers..."),[this,id,depth]{flattenSelectedLayers({id},depth);});
        }
        if(!curved)action(tr("Enable Key Interpolation"),[this,id]{enableInterpolation(id);});
    };
    if(!target->childCount())addTrack(target);
    else for(int i=0;i<target->childCount();++i)addTrack(target->child(i));
}
void refreshOutlinerCaption(){
    if(timeline->mode!=2)return;
    auto c=timeline->curve;
    QString text;
    if(c){
        const int curves=timeline->graphRowCount();
        text=c->component || c->group.isEmpty()?c->name:c->group+" / "+c->name;
        if(curves>1)text=tr("%1 curves   /   %2").arg(curves).arg(text);
        if(c->b.layerCount>1)text+=tr("   /   Editing layer %1").arg(c->b.layerCount);
        if(curves==1){
            const auto mask=timeline->sampleMask();
            const int total=int(c->keys.size());
            const int authored=qMax(0,total-int(mask.size()));
            text+=tr("   /   %1 keys").arg(authored);
            if(authored!=total)text+=tr("   /   %1 samples").arg(total);
        }
    }
    curveName->setText(text);curveName->setToolTip(text);
}
// AnimSetAttributeSliderPanel 1196-1232: in Graph mode a preset drag over
// selected keys blends those keys ("Blend Keys") instead of keying the head.
// Resolve the same targets PresetBlend::begin uses. False keeps the head path.
bool beginGraphKeyBlend(const FacePose &pose){
    timeline->endKeyBlend();
    if(timeline->mode!=2 || !timeline->hasGraphSelection())return false;
    QMap<QString,float> scalars,gains;
    for(auto it=pose.targets.constBegin();it!=pose.targets.constEnd();++it){
        auto c=curveFor(it.key());
        if(!c || c->shot!=s.shotId)continue;
        float value=it.value();
        if(c->model==-1 && !scenePresetValue(*c,value,value))continue;
        const float gain=FaceBlend::sideGain(*c,balance->value());
        if(gain<=0)continue;
        scalars[c->id]=value;gains[c->id]=gain;
    }
    QMap<QString,PoseKey> poses;
    QMap<QString,int> parts;
    for(int r=0;r<2;++r)for(auto it=pose.bones[r].constBegin();it!=pose.bones[r].constEnd();++it){
        auto t=transforms.constFind(it.key());
        if(t==transforms.constEnd() || t->shot!=s.shotId || currentLink(t->id).flags)continue;
        auto m=t->part(r);
        if(!m || !m->animated)continue;
        poses[m->id]=it.value();parts[m->id]=pose.parts.value(t->id,0x7e);
    }
    return timeline->beginKeyBlend(scalars,gains,poses,parts);
}
