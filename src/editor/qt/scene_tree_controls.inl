    SceneTree::Graph hierarchy;
    QString focusObject;
    QMap<QString,QTreeWidgetItem*> sceneRows;
    static QString objectId(QTreeWidgetItem *row){
        return row?row->data(0,SceneTree::TargetRole).toString():QString();
    }
    static QString rowIdentity(QTreeWidgetItem *row){
        if(!row)return {};
        if(row->data(0,Qt::UserRole+22).toBool())return "container/"+row->text(0);
        int part=row->data(0,ComponentRole).toInt();
        if(part)return rowIdentity(transformRow(row))+"/"+QString::number(part);
        auto id=objectId(row);if(!id.isEmpty())return "set/"+id;
        auto set=row->data(0,SceneTree::SetElementRole).toString();
        if(!set.isEmpty())return "animset/"+set;
        for(int role:{8,2,12,1})if(row->data(0,Qt::UserRole+role).isValid())
            return QString::number(role)+"/"+row->data(0,Qt::UserRole+role).toString();
        if(row->data(0,Qt::UserRole+3).isValid())return rowIdentity(row->parent())+"/"+row->text(0);
        return {};
    }
    void putObject(QTreeWidgetItem *item,QString id){
        if(id.isEmpty() || !hierarchy.nodes.contains(id))return;
        item->setData(0,SceneTree::TargetRole,id);
        sceneRows[id]=item;
    }
    QAction *sceneHierarchy,*hiddenControls;
    int sceneFieldRevision=-1;
    QMap<QByteArray,bool> groupVisibility;
    QString pendingExpandedShot;
    QSet<QString> savedOpenControls,pendingExpandedRows;
    QString savedCurrentControl;
    QSet<QString> pendingControlSelection;
    void initSceneViews(QMenu *menu){
        hiddenControls=menu->addAction(tr("Show Hidden Controls"));
        sceneHierarchy=menu->addAction(tr("Show Scene Hierarchy"));
        for(auto action:{hiddenControls,sceneHierarchy})action->setCheckable(true);
        sceneHierarchy->setChecked(settings.value("AnimationSetEditor/ShowSceneHierarchy",false).toBool());
        for(auto action:{hiddenControls,sceneHierarchy})connect(action,SIGNAL(toggled(bool)),this,SLOT(changeSceneView()));
    }
    static bool controlSuppressed(QTreeWidgetItem *row){
        return row && row->data(0,TreeGroups::SuppressedRole).toBool();
    }
    void saveSceneView(){
        if(lastShot!=s.shotId || !focusObject.isEmpty() || !pickModel.isEmpty())return;
        // A Ctrl-click can leave focus on a deselected row. Never
        // resurrect it when the shot's controls have to be rebuilt.
        auto current=sets->currentItem();
        if(!current || !current->isSelected()){
            auto rows=rememberedControls();current=rows.isEmpty()?nullptr:rows.last();
        }
        savedCurrentControl=rowIdentity(current);
        savedOpenControls.clear();
        for(QTreeWidgetItemIterator iter(sets);*iter;++iter)
            if(unfilteredOpen(*iter))savedOpenControls.insert(rowIdentity(*iter));
        savedOpenControls.remove(QString());
    }
    void updateSceneView(){
        settings.setValue("AnimationSetEditor/ShowSceneHierarchy",sceneHierarchy->isChecked());
        lastItems.clear();populate();refreshHandles();
    }
    bool sceneViewChanged(){
        // Element Viewer edits, undo and redo can change a control group's
        // visible flag. Model render visibility has separate UI and storage.
        if(sceneFieldRevision==fieldRevision)return false;
        sceneFieldRevision=fieldRevision;
        QMap<QByteArray,bool> next;
        for(auto it=fieldEdits.constBegin();it!=fieldEdits.constEnd();++it)
            if(it.key().name=="visible" && it->type==4 && it->value.size()==1 &&
               TreeGroups::visibilityOwners.contains(it.key().guid))
                next.insert(it.key().guid,it->value.at(0)!=0);
        if(next==groupVisibility)return false;
        groupVisibility=next;return true;
    }
    void restoreSceneView(){
        if(!pendingExpandedRows.isEmpty()){
            if(pendingExpandedShot==s.uid(s.shotId))savedOpenControls.unite(pendingExpandedRows);
            pendingExpandedRows.clear();
        }
        if(!savedCurrentControl.isEmpty() || !savedOpenControls.isEmpty()){
            for(QTreeWidgetItemIterator iter(sets);*iter;++iter){
                auto row=*iter;
                auto id=rowIdentity(row);
                if(id.isEmpty())continue;
                if(savedOpenControls.contains(id))row->setExpanded(true);
                if(savedCurrentControl==id)restoreSelection=row;
            }
            savedOpenControls.clear();savedCurrentControl.clear();
        }
        // Hiding a group clears its selection (0x91e20). Selecting its
        // parent instead would apply the next edit to the entire branch.
        if(controlSuppressed(restoreSelection))restoreSelection=nullptr;
    }
    // Traverse by original set index and full group path. Synthetic folders
    // inherit their parent; their names alone cannot match another set.
    bool markControlVisibility(QTreeWidgetItem *row,int set,QString path,bool visible){
        auto object=objectId(row);
        auto folder=row->data(0,Qt::UserRole+3).toString();
        bool container=row->data(0,SceneTree::GroupRole).toBool() || row->data(0,Qt::UserRole+22).toBool();
        if(!object.isEmpty()){
            set=hierarchy.nodes.value(object).set;path.clear();visible=true;
        }else if(!folder.isEmpty()){
            if(!path.isEmpty())path+=QChar(31);
            path+=folder;
        }
        if(set>=0 && (!folder.isEmpty() || !object.isEmpty())){
            auto group=TreeGroups::groups.value(set).value(path);
            if(!group.visibility.isEmpty()){
                row->setData(0,TreeGroups::VisibilityIdRole,group.visibility);
                row->setData(0,TreeGroups::ParentHiddenRole,!visible);
            }
            visible=visible && TreeGroups::visible(group);
        }
        bool hasVisibleChild=false;
        for(int i=0;i<row->childCount();++i)
            if(markControlVisibility(row->child(i),set,path,visible))hasVisibleChild=true;
        if(container)visible=hasVisibleChild;
        if(!visible){
            row->setData(0,TreeGroups::HiddenRole,true);
            if(!hiddenControls->isChecked()){
                row->setData(0,TreeGroups::SuppressedRole,true);
                row->setHidden(true);
            }
        }
        return visible;
    }
    // CQAnimationSetControlTree::AddHiddenAction (0x85e80). The flag
    // belongs to the DmeControlGroup, independent of scene visibility.
    QAction *hiddenGroupAction(QMenu &menu,QTreeWidgetItem *item,QSet<QByteArray> &ids){
        if(!item->data(0,TreeGroups::VisibilityIdRole).isValid())return nullptr;
        auto action=menu.addAction(tr("Hidden"));
        action->setCheckable(true);
        action->setChecked(item->data(0,TreeGroups::HiddenRole).toBool());
        // CollectSelectedNodes (0x919b0) stops at each selected group.
        // Keep child flags intact when the parent is shown again.
        for(auto row:sets->selectedItems()){
            auto id=row->data(0,TreeGroups::VisibilityIdRole).toByteArray();
            if(id.isEmpty())continue;
            for(auto p=row->parent();p;p=p->parent())
                if(p->isSelected() && p->data(0,TreeGroups::VisibilityIdRole).isValid()){
                    id.clear();break;
                }
            if(!id.isEmpty())ids.insert(id);
        }
        action->setEnabled(!ids.isEmpty() && !item->data(0,TreeGroups::ParentHiddenRole).toBool());
        menu.addSeparator();
        return action;
    }
    void hideControlGroups(const QSet<QByteArray> &ids,bool hidden){
        editControlGroupFlags(ids,false,!hidden);
    }
    void editControlGroupFlags(const QSet<QByteArray> &ids,bool selectable,bool enabled,bool dagBranch=false){
        // A modal menu can outlive the rows that opened it. Resolve by
        // persistent id again and publish one undo step for all groups.
        struct Change {FieldKey key;FieldChange before,after;};
        QList<Change> edits;
        auto fail=[&](){statusBar()->showMessage(tr("Could not edit all selected control groups."),5000);};
        const QByteArray value(1,enabled?1:0);
        const auto &owners=selectable?TreeGroups::selectableOwners:TreeGroups::visibilityOwners;
        for(const auto &id:ids){
            FieldKey key{id,selectable?"selectable":"visible"};
            FieldChange old;
            if(!owners.contains(id) || !originalOwner(id)){fail();return;}
            if(!fieldRead(-1,key,old) || old.type!=4 || old.value.size()!=1){fail();return;}
            if(old.value==value)continue;
            auto next=old;next.value=value;
            edits.append(Change{key,old,next});
        }
        if(edits.isEmpty())return;
        for(int i=0;i<edits.size();++i){
            if(applyField(edits[i].key,edits[i].after))continue;
            for(int j=i;j>=0;--j)applyField(edits[j].key,edits[j].before);
            fail();return;
        }
        // Retail setdata.cpp:72-97: a group or set row uses the singular label; a DAG
        // node goes through SetGroupsSelectableUndo (control_tree_item_r12.cpp:227-231).
        auto label=selectable?(dagBranch?(enabled?tr("Set Control Groups Selectable"):tr("Set Control Groups Unselectable")):
            (enabled?tr("Set Control Group Selectable"):tr("Set Control Group Unselectable"))):
            (enabled?tr("Set Control Groups Visible"):tr("Set Control Groups Hidden"));
        history.beginMacro(label);
        for(const auto &edit:edits)history.push(new FieldCommand(edit.key,edit.before,edit.after));
        history.endMacro();
        if(selectable)static_cast<AnimationTree*>(sets)->refreshSelectability();
        else populate();
        refreshHandles();
    }
    void arrangeObjects(QString keep,const QSet<QString> &open){
        using namespace SceneTree;
        bool nested=sceneHierarchy->isChecked();
        if(nested)for(auto it=hierarchy.nodes.constBegin();it!=hierarchy.nodes.constEnd();++it){
            // A DAG animation set already has an object row with controls.
            if(!it->visible || !it->folder || it.key()==hierarchy.root || sceneRows.contains(it.key()))continue;
            auto item=new QTreeWidgetItem(sets,QStringList()<<it->label);
            item->setData(0,GroupRole,true);
            item->setIcon(0,style()->standardIcon(QStyle::SP_DirIcon));
            putObject(item,it.key());
        }
        for(auto id:sceneRows.keys()){
            auto item=sceneRows.value(id);
            auto n=hierarchy.nodes.value(id);
            if(!n.label.isEmpty())item->setText(0,n.label);
            if(!nested || !n.folder)continue;
            for(auto child:n.children)if(auto row=sceneRows.value(child)){
                if(row==item || hierarchy.nodes.value(child).parent!=id)continue;
                if(auto parent=row->parent())parent->removeChild(row);
                else sets->takeTopLevelItem(sets->indexOfTopLevelItem(row));
                item->addChild(row);
            }
        }
        // Hierarchy order follows scene.children. Flat order comes from the
        // shot's animationSets array. Preserve the x64 virtual containers
        // for ungrouped recordings and particles outside both lists.
        auto list=nested?hierarchy.nodes.value(hierarchy.root).children:TreeGroups::shotOrder.value(s.uid(s.shotId));
        int pos=0;
        QSet<QString> placed;
        for(const auto &id:list){
            auto item=sceneRows.value(id);
            if(!item || item->parent() || placed.contains(id))continue;
            int index=sets->indexOfTopLevelItem(item);
            if(index<0)continue;
            if(index!=pos){
                sets->takeTopLevelItem(index);sets->insertTopLevelItem(pos,item);
            }
            placed.insert(id);++pos;
        }
        // Recorded models and particles have virtual containers when
        // ungrouped. Hide the container if all its rows moved to DAGs.
        for(int i=0;i<sets->topLevelItemCount();++i){
            auto row=sets->topLevelItem(i);
            if(row->data(0,Qt::UserRole+22).toBool() && !row->childCount())delete sets->takeTopLevelItem(i--);
        }
        for(int i=0;i<sets->topLevelItemCount();++i)
            markControlVisibility(sets->topLevelItem(i),-1,QString(),true);
        for(auto id:open)if(auto item=sceneRows.value(id))item->setExpanded(true);
        if(!restoreSelection && sceneRows.contains(keep))restoreSelection=sceneRows.value(keep);
        if(auto item=sceneRows.value(focusObject)){
            restoreSelection=item;if(item->data(0,GroupRole).toBool())item->setExpanded(true);
        }
        focusObject.clear();
    }
    bool commitTree(QString title,const SceneTree::State &next,QString focus){
        auto shot=s.uid(s.shotId);
        auto test=SceneTree::base.value(shot);
        if(!next.apply(shot,test)){statusBar()->showMessage(tr("Cannot change this hierarchy."),5000);return false;}
        // A newly created group needs its own row even if the command
        // originated in the flat list. Keep existing group edits available.
        if(test.nodes.value(focus).folder && !test.nodes.value(focus).dagSet && !sceneHierarchy->isChecked()){
            bool blocked=sceneHierarchy->blockSignals(true);
            sceneHierarchy->setChecked(true);sceneHierarchy->blockSignals(blocked);
            settings.setValue("AnimationSetEditor/ShowSceneHierarchy",true);
        }
        focusObject=focus;
        history.push(new SceneTree::Command(title,next));
        populate();return true;
    }
    void renameObject(QString id){
        auto node=hierarchy.nodes.value(id);
        bool set=node.set!=-1;
        auto title=set?tr("Rename AnimationSet"):tr("Rename Dag");
        // 0x1d6930/0x1d74c0: a name taken by a sibling DAG (or another set
        // in the shot) becomes <base><unique index> and is offered again.
        QStringList taken;
        if(set){
            for(auto it=hierarchy.nodes.cbegin();it!=hierarchy.nodes.cend();++it)
                if(it.key()!=id && it->set!=-1)taken<<it->label;
        }else for(const auto &child:hierarchy.nodes.value(node.parent).children)
            if(child!=id)taken<<hierarchy.nodes.value(child).label;
        QString label=node.label;
        for(int attempt=0;;++attempt){
            bool ok=false;
            auto text=QInputDialog::getText(this,title,tr("New Name:"),QLineEdit::Normal,label,&ok).trimmed();
            if(!ok || text.isEmpty() || text==node.label)return;
            if(!SceneTree::validName(text)){statusBar()->showMessage(tr("Enter a name up to 128 characters."),5000);return;}
            if(!taken.contains(text)){label=text;break;}
            if(attempt>=100)return;
            QString base;int start=SceneTree::splitNameSuffix(text,base);
            label=base+QString::number(SceneTree::uniqueNameIndex(base,taken+QStringList{node.label},start));
        }
        auto next=SceneTree::edits;next.names[id]=label;
        if(set){
            // 0x3a3240: the set's group DAG is the target's single-child
            // parent below the scene root. Models and particles always
            // rename it; other targets only when it carried the set name.
            auto parent=hierarchy.nodes.value(node.parent);
            if(!node.parent.isEmpty() && !parent.parent.isEmpty() && parent.folder && parent.set==-1 &&
               parent.children.size()==1 && (node.renamesGroup || parent.label==node.label))
                next.names[node.parent]=label;
        }
        commitTree(title,next,id);
    }
    // SoftAnimSetNode::GetDag_8d220: an animation set row stands for its
    // single-child parent DAG when that parent carries the set's name.
    QString groupingDag(const QString &id)const{
        auto node=hierarchy.nodes.value(id);
        if(node.set<0 || node.parent.isEmpty() || node.parent==hierarchy.root)return id;
        auto parent=hierarchy.nodes.value(node.parent);
        bool wrapper=parent.folder && parent.children.size()==1 && parent.children.first()==id && parent.label==node.label;
        return wrapper?node.parent:id;
    }
    void groupObjects(QString id,QStringList selected){
        id=groupingDag(id);
        auto parent=hierarchy.nodes.value(id).parent;
        if(parent.isEmpty())return;
        SceneTree::Operation op;
        op.shot=s.uid(s.shotId);op.anchor=parent;op.id=QUuid::createUuid().toRfc4122().toHex();
        op.members<<id;
        for(auto child:selected){
            child=groupingDag(child);
            if(child!=id && !op.members.contains(child) && hierarchy.nodes.value(child).parent==parent)op.members<<child;
        }
        // MakeElementNameUnique (0x8ed10): "group" plus one more than the
        // highest matching sibling index, not the first unused number.
        QStringList names;
        for(const auto &child:hierarchy.nodes.value(parent).children)names<<hierarchy.nodes.value(child).label;
        op.label="group"+QString::number(SceneTree::uniqueNameIndex("group",names,1));
        auto next=SceneTree::edits;next.ops<<op;
        commitTree(tr("Group Selected Dags"),next,op.id);
    }
    void removeGroup(QString id){
        auto n=hierarchy.nodes.value(id);
        if(!n.folder || n.parent.isEmpty() || !n.plain)return;
        SceneTree::Operation op;op.shot=s.uid(s.shotId);op.id=id;
        auto next=SceneTree::edits;next.ops<<op;next.names.remove(id);
        commitTree(n.children.isEmpty()?tr("Delete Empty Dag"):tr("Ungroup"),next,n.children.value(0,n.parent));
    }
