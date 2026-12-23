void Editor::inspectChildren(QTreeWidgetItem *item){inspectBranch(item);filterFields();}
void Editor::inspectValue(){
    auto it=elements->currentItem();FieldKey key;FieldChange value;
    bool editable=fieldFor(it,key,value);
    QString text=editable?fieldText(value):it?rowName(it):QString();
    inspectedValue->setReadOnly(!editable);
    inspectedValue->setText(text);inspectedValue->setCursorPosition(0);
    inspectedValue->setToolTip(!editable?tr("Read only"):value.kind()==7?tr("Time in seconds"):value.kind()==8?
        tr("Red green blue alpha, from 0 to 255"):tr("Edit the value and press Enter to apply. Separate components with spaces."));
    fieldApply->setEnabled(editable);
    fieldRevert->setText(value.added?tr("Remove"):tr("Reset"));
    fieldRevert->setEnabled(editable && fieldEdits.contains(key));
}
void Editor::applyInspected(){
    FieldKey key;FieldChange current;
    if(fieldFor(elements->currentItem(),key,current))submitField(key,inspectedValue->text());
}
void Editor::revertInspected(){
    FieldKey key;FieldChange current;
    if(fieldFor(elements->currentItem(),key,current))submitField(key,QString(),true);
}
void Editor::editInspected(QTreeWidgetItem *item,int column){
    // A tree-column double-click on an element link only expands it.
    if(column==0 && assetEditorFor(item)==AssetEditor::Element)return;
    editFieldDialog(item);
}
void Editor::filterFields(){
        if(!cellActive)closeCell();
        if(auto root=elements->topLevelItem(0))filterField(root,fieldFilter->text());
    }
void Editor::refreshElements(){
        int index=inspectSource->currentIndex();
        int id=index==0?s.shotId:index==1?inspectCamera:index==2?inspectFilm:index==3?inspectRoot:-1;
        ElementPlace place;
        if(index==4)place.id=elementPinned;
        if(!lookupElement(place,id)){id=-1;place={};}
        bool same=!place.id.isEmpty() && elementDisplayed==place.id;
        elementDisplayed=place.id;
        updateElementNavigation(place,id);
        QString title=index==0?s.shot:index==1?s.camera:index==2?QFileInfo(s.file).fileName():index==3?tr("Session"):place.name;
        QSet<QString> expanded;
        auto path=[](QTreeWidgetItem *item){
            QStringList fields;while(item->parent()){fields.prepend(rowLabel(item));item=item->parent();}
            return fields.join(QChar(31));
        };
        if(same)for(QTreeWidgetItemIterator it(elements);*it;++it)if((*it)->isExpanded())expanded.insert(path(*it));
        viewedRevision=fieldRevision;
        auto current=elements->currentItem();
        bool restoreCurrent=same && current;
        QString selection=restoreCurrent?path(current):QString();
        QSet<QString> selectedPaths;
        if(same)for(auto row:elements->selectedItems())selectedPaths.insert(path(row));
        int scroll=same?elements->verticalScrollBar()->value():0;
        elements->blockSignals(true);elements->clear();inspectedValue->clear();
        if(id!=-1 && inspectRead){
            // Retail slot44_12e8b0: the root's Data column shows its type.
            auto root=new QTreeWidgetItem(elements,QStringList()<<(title.isEmpty()?place.type:title)
                <<place.type<<displayUniqueId(place.id.constData())<<place.type);
            root->setData(0,ClassRole,place.type);root->setData(0,NameRole,place.name);
            root->setData(0,GuidRole,QString::fromLatin1(place.id.toHex()));
            root->setData(0,HandleRole,id);inspectBranch(root);root->setExpanded(true);
            for(QTreeWidgetItemIterator it(elements);*it;++it)if(*it!=root && expanded.contains(path(*it))){
                inspectBranch(*it);(*it)->setExpanded(true);
            }
            if(same && (restoreCurrent || !selectedPaths.isEmpty()))for(QTreeWidgetItemIterator it(elements);*it;++it){
                auto key=path(*it);
                if(restoreCurrent && key==selection)elements->setCurrentItem(*it,0,QItemSelectionModel::NoUpdate);
                if(selectedPaths.contains(key))(*it)->setSelected(true);
            }
            filterFields();
        }
        elements->blockSignals(false);
        elements->doItemsLayout();elementData->doItemsLayout();
        elements->verticalScrollBar()->setValue(scroll);inspectValue();
    }
void Editor::elementMenu(QPoint point){
        pause();
        QTreeView *menuView=sender()==elementData?static_cast<QTreeView*>(elementData):elements;
        auto item=elements->itemFromIndex(menuView->indexAt(point));if(!item)return;
        QString guid=item->data(0,GuidRole).toString();
        QMenu menu;
        FieldKey key;FieldChange field;
        bool canEdit=fieldFor(item,key,field);
        // Retail OnCustomContextMenuRequested (propeditor_r9.cpp:432-466)
        // opens with a CQMenuTitleAction (propeditor_r8.cpp:127-170) and
        // Make Root, then the clipboard, attribute and kind-specific groups.
        {
            LinkTarget linkRow;ArrayTarget arrayRow;QString heading;
            if(linkTarget(item,linkRow))heading=linkRow.header()?tr("Element Array Operations"):
                linkRow.key.index>=0?tr("Element Item Operations"):tr("Element Attribute Operations");
            else if(arrayTarget(item,arrayRow))heading=arrayRow.key.index<0?tr("Array Operations"):tr("Item Operations");
            else if(item->parent() && item->data(0,FieldRole).isValid())heading=tr("Attribute Operations");
            if(!heading.isEmpty()){
                auto label=new QLabel(heading);
                QFont bold=label->font();bold.setBold(true);label->setFont(bold);
                label->setContentsMargins(8,4,8,4);
                auto title=new QWidgetAction(&menu);title->setDefaultWidget(label);
                menu.addAction(title);
            }
        }
        auto pin=menu.addAction(tr("Make Root"));pin->setEnabled(!guid.isEmpty() && item->parent());
        menu.addSeparator();
        if(canEdit && field.kind()==8 && menuView==elementData && menuView->indexAt(point).column()==1){
            const auto rows=colorRows(item);
            auto color=ElementColors::average(rows.colors);
            const auto source=ElementColors::readSet(QApplication::clipboard()->mimeData());
            auto targetColor=ElementColors::average(source);
            auto select=menu.addAction(QIcon(ElementColors::sample(color,16,16)),rows.colors.size()>1?
                tr("Edit %1 Colors...").arg(rows.colors.size()):tr("Edit Color..."));
            connect(select,&QAction::triggered,this,[this,item]{editFieldDialog(item);});
            auto copyColor=menu.addAction(QIcon(ElementColors::sample(color,16,16)),tr("&Copy"));
            connect(copyColor,&QAction::triggered,this,[rows]{
                auto data=new QMimeData;data->setText(ElementColors::encodeSet(rows.colors));
                if(rows.colors.size()==1)data->setColorData(rows.colors.first());
                QApplication::clipboard()->setMimeData(data);
            });
            auto insert=menu.addAction(source.size()>1?tr("&Paste (%1)").arg(source.size()):tr("&Paste"));
            auto blend=menu.addAction(tr("&Paste Special..."));
            insert->setEnabled(!source.isEmpty());blend->setEnabled(!source.isEmpty());
            if(!source.isEmpty()){
                insert->setIcon(QIcon(ElementColors::sample(targetColor,16,16)));
                connect(insert,&QAction::triggered,this,[this,rows,source]{
                    applyColorRows(rows,ElementColors::blendSets(rows.colors,source,100));
                });
                connect(blend,&QAction::triggered,this,[this,rows,source,color,targetColor]{
                    int amount=0;
                    auto result=ElementColors::special(this,color,targetColor,&amount);
                    if(result.isValid())applyColorRows(rows,ElementColors::blendSets(rows.colors,source,amount));
                });
            }
            menu.addSeparator();
        }
        auto target=item;
        while(target && (!target->data(0,HandleRole).isValid() || target->data(0,ArrayRole).isValid()))target=target->parent();
        bool multiple=item->isSelected() && elements->selectedItems().size()>1;
        ArrayTarget source;
        bool header=!multiple && clipboardArray(item,source);
        LinkTarget linkRow;
        // Element rows use the element Cut/Copy/Paste set only (retail has
        // a single clipboard group); array headers keep Copy Array Contents.
        const bool elementRow=!multiple && !header && linkTarget(item,linkRow);
        // Clipboard group: Cut, Copy, Paste, Paste Special, Delete.
        QAction *cutRows=nullptr;
        if(multiple){
            cutRows=menu.addAction(tr("Cut Selected Rows\tCtrl+X"));
            connect(cutRows,&QAction::triggered,this,[this]{copyElementRows(true);});
        }else if(header){
            QVector<SessionFile::DeleteField> fields;
            cutRows=menu.addAction(tr("Cut Array Contents\tCtrl+X"));
            cutRows->setEnabled(elementDeleteSelection(item,fields));
            connect(cutRows,&QAction::triggered,this,[this,item]{copyElementRows(true,item);});
        }
        auto value=menu.addAction(tr("Copy value"));
        auto paste=menu.addAction(tr("Paste value"));paste->setEnabled(canEdit && QApplication::clipboard()->mimeData() && QApplication::clipboard()->mimeData()->hasText());
        if(multiple){
            value->setText(tr("Copy Selected Rows\tCtrl+C"));
            bool colorPaste=menuView!=elementData && pasteSelectedColors(item,false);
            paste->setVisible(colorPaste);paste->setEnabled(colorPaste);
            if(colorPaste)paste->setText(tr("Paste Colors\tCtrl+V"));
        }else{
            if(header)value->setText(tr("Copy Array Contents\tCtrl+C"));
            if(canEdit)value->setText(tr("Copy Value"));
            if(elementClipboard.active()){
                ArrayTarget dst;
                bool array=arrayTarget(item,dst);
                paste->setEnabled(elementClipboard.valueKind &&
                    ((array && dst.type-14==elementClipboard.valueKind) || (canEdit && elementClipboard.values.size()==1)));
                if(array)paste->setText(tr("Paste Values"));
                else if(canEdit && field.kind()==8)paste->setEnabled(pasteSelectedColors(item,false));
            }
            if(elementRow){value->setVisible(false);paste->setVisible(false);}
            addLinkCommands(menu,item,0);
        }
        QVector<SessionFile::DeleteField> requests;
        auto remove=menu.addAction(multiple?tr("Delete Selected Rows\tDel"):tr("Delete\tDel"));
        remove->setEnabled(elementDeleteSelection(item,requests));
        if(remove->isEnabled() && requests.size()==1 && requests.first().index<0 && requests.first().count>0)
            remove->setText(tr("Clear Array\tDel"));
        else if(remove->isEnabled() && requests.size()==1 && requests.first().index<0 && requests.first().count==0)
            remove->setText(tr("Remove Empty Array Attribute\tDel"));
        if(!multiple){
            // Attribute group: Rename..., Add Attribute, Remove Attribute.
            // Retail always shows them and drives setEnabled
            // (propeditor_menu_r16.cpp:40-65).
            menu.addSeparator();
            const int first=int(menu.actions().size());
            bool renamable=addValueAttributeCommands(menu,item);
            if(addLinkCommands(menu,item,1))renamable=true;
            if(!renamable && item->parent()){
                menu.addAction(tr("Rename Attribute..."))->setEnabled(false);
                menu.addAction(tr("Remove Attribute"))->setEnabled(false);
            }
            // Retail CreateAddAttributeMenu_12f150 lists every attribute type
            // (AT_FIRST_VALUE_TYPE..AT_TYPE_COUNT) and propeditor_menu_r16.cpp
            // enables it only on element rows: the root, a linked element
            // attribute and an element array item.
            auto types=new QMenu(tr("Add Attribute"),&menu);
            types->setEnabled(target!=nullptr && target==item);
            if(target){
                const int owner=target->data(0,HandleRole).toInt();
                const QPoint at=elementRowPopup(item);
                for(int type=1;type<=28;++type)
                    types->addAction(attributeTypeName(type),this,[this,owner,type,at]{
                        addFieldDialog(owner,type,at);
                    });
            }
            QAction *removeAttribute=nullptr;
            const auto added=menu.actions();
            for(int i=first;i<added.size();++i)if(added[i]->text()==tr("Remove Attribute"))removeAttribute=added[i];
            if(removeAttribute)menu.insertMenu(removeAttribute,types);
            else menu.addMenu(types);
            // Kind-specific group.
            addArrayCommands(menu,item);
            menu.addSeparator();
            addLinkCommands(menu,item,2);
        }
        // Delegate items.
        menu.addSeparator();
        addParticleExportCommand(menu,item);
        addReplaceCommand(menu,item);
        addCleanupCommands(menu,item);
        addConstantCommand(menu,item);
        addBakeCommand(menu,item);
        addAdoptCommand(menu,item);
        addIlluminationCommand(menu,item);
        if(!multiple){
            addFireWeaponCommands(menu,item);
            addInstanceCommand(menu,item);
            addMakeSetCommand(menu,item);
            addRotationGenerator(menu,item);
            addPhonemeCommands(menu,item);
            addCameraParentCommand(menu,item);
        }
        // Retail 0x145c40: Filter Log, Show Channel Graph, Dump float log.
        addLogFilterCommand(menu,item);
        addChannelCommands(menu,item);
        addCompressionCommands(menu,item);
        if(!multiple)addExplorerCommands(menu,item);
        // x64 extras.
        menu.addSeparator();
        auto edit=menu.addAction(tr("Edit value..."));edit->setEnabled(canEdit);
        auto reset=menu.addAction(tr("Restore original value"));
        reset->setVisible(!field.added);reset->setEnabled(canEdit && fieldEdits.contains(key));
        auto group=menu.addAction(tr("Group\tG"));
        group->setEnabled(!elementGroupSelection(item).isEmpty());
        QAction *toggle=nullptr,*show=nullptr,*hide=nullptr;
        if(!guid.isEmpty() || item->data(0,ArrayRole).isValid()){
            toggle=menu.addAction(tr("Toggle Visibility\tV"));
            show=menu.addAction(tr("Show Elements"));
            hide=menu.addAction(tr("Hide Elements"));
        }
        if(!guid.isEmpty() && item->data(0,HandleRole).toInt()!=inspectRoot){
            auto parents=menu.addMenu(tr("Up"));
            QVector<ElementPlace> list;
            bool all=QtElementReferrers(s.film,item->data(0,HandleRole).toInt(),collectParent,&list);
            fillParentMenu(parents,list,all);
            parents->setEnabled(!list.isEmpty());
        }
        auto copyId=menu.addAction(tr("Copy element ID"));copyId->setEnabled(!guid.isEmpty());
        auto select=menu.addAction(tr("Find in Animation Set Editor"));select->setEnabled(!guid.isEmpty());
        auto action=menu.exec(menuView->viewport()->mapToGlobal(point));
        if(!action)return;
        if(action==remove){deleteElementRows(item);return;}
        if(action==group){groupElementRows(item);return;}
        if(action==toggle){toggleElementVisibility(item);return;}
        if(action==show){toggleElementVisibility(item,1);return;}
        if(action==hide){toggleElementVisibility(item,0);return;}
        if(action==edit){editFieldDialog(item);return;}
        if(action==reset){submitField(key,QString(),true);return;}
        if(action==paste){pasteElementRows(item);return;}
        if(action==value){
            if(multiple || header || (canEdit && item->isSelected()))copyElementRows(false,item);
            else QApplication::clipboard()->setText(canEdit?fieldText(field):rowName(item));
            return;
        }
        if(action==copyId)QApplication::clipboard()->setText(item->text(2));
        if(action==pin)pinElement(item->data(0,HandleRole).toInt(),rowName(item));
        if(action==select)selectElementControl(guid);
    }
void Editor::setMenu(QPoint point){
        pause();
        auto item=sets->itemAt(point);int id=-1;QString title,system;
        auto object=objectId(item);
        QMenu menu;
        // The shared create entries follow OnAboutToShowPlusMenu here too.
        for(auto action:aseCreateMenu->actions()){if(action->isSeparator())break;action->setEnabled(s.shotId!=-1);}
        if(!item){
            // Empty-space menu (0x87a60) shares the creation and view
            // actions with the upper bar, including their checked states.
            for(auto action:aseCreateMenu->actions()){
                if(action->isSeparator())break;
                menu.addAction(action);
            }
            menu.addSeparator();
            menu.addAction(pasteSetsAction);
            if(Transfer::buffer.sets())menu.addAction(tr("Paste Animation Set(s) Aligned to Playhead"),this,SLOT(pasteSetsAligned()));
            menu.addSeparator();
            for(auto action:{hiddenControls,sceneHierarchy,showVis,showSelect})menu.addAction(action);
            menu.exec(sets->viewport()->mapToGlobal(point));return;
        }
        sets->setCurrentItem(item,0,item->isSelected()?QItemSelectionModel::NoUpdate:QItemSelectionModel::ClearAndSelect);
        const auto lockTarget=object.isEmpty() && !item->data(0,ComponentRole).isValid() &&
            item->data(0,Qt::UserRole+8).isValid()?dagForItem(item):QString();
        const auto lockTargetName=item->text(0);
        const auto lightRow=item->data(0,Qt::UserRole+9).toString();
        auto elementId=item->data(0,SceneTree::SetElementRole).toString();
        if(elementId.isEmpty())elementId=item->data(0,Qt::UserRole+12).toString();
        QSet<QByteArray> visibilityIds;
        // Retail (contextmenuevent.cpp:149) puts a set's Hidden entry after
        // Rename/Copy/Delete. Control groups and folders keep it on top.
        QAction *hiddenAction=nullptr;
        const auto hiddenRow=item;
        if(object.isEmpty())hiddenAction=hiddenGroupAction(menu,item,visibilityIds);
        QStringList targets;
        bool wholeSelection=true;
        for(auto row:sets->selectedItems()){
            if(!objectId(row).isEmpty())targets<<objectId(row);
            if(!transferableSetRow(row))wholeSelection=false;
        }
        if(item)system=item->data(0,Qt::UserRole+12).toString();
        if(item && item->parent() && system.isEmpty())system=item->parent()->data(0,Qt::UserRole+12).toString();
        if(particles.contains(system)){id=particles[system].handle;title=particles[system].name;item=nullptr;}
        while(item){
            if(item->data(0,Qt::UserRole).isValid())id=item->data(0,Qt::UserRole).toInt();
            QString light=item->data(0,Qt::UserRole+9).toString();
            if(lights.contains(light))id=lights[light].handle;
            if(id==-1 && !objectId(item).isEmpty()){
                const auto &cameras=cameraGroups.value(s.uid(s.shotId)).cameras;
                if(cameras.contains(objectId(item)))id=cameras.value(objectId(item)).handle;
                else if(hierarchy.nodes.value(objectId(item)).dagSet)id=s.ids.key(objectId(item),-1);
            }
            if(id!=-1){title=item->text(0);break;}
            item=item->parent();
        }
        QString lightId;
        for(auto &l:lights)if(l.handle==id && l.shot==s.uid(s.shotId)){lightId=l.id;break;}
        QAction *gobo=nullptr,*shadows=nullptr,*lightEdit=nullptr;
        QMap<QAction*,QPair<QByteArray,bool>> lightOptions;
        FieldChange texture;
        bool hasTexture=false;
        if(!lightId.isEmpty()){FieldKey key;hasTexture=lightOption(lights[lightId],"texture",key,texture);}
        // Retail contextmenuevent.cpp:360-388 adds the light items after the
        // model block (Export/Import/Utilities, Rig); see addLightItems below.
        auto addLightItems=[&]{
            if(lightId.isEmpty())return;
            const auto &l=lights[lightId];
            menu.addSeparator();
            // Retail lists Set Light Gobo Texture, the frustum, shadow and
            // volumetric toggles on every light set, all enabled. x64 keeps
            // them listed and disables a toggle it cannot apply.
            gobo=menu.addAction(tr("Set Light Gobo Texture"));
            if(!hasTexture)gobo->setStatusTip(tr("This light's texture attribute cannot be read."));
            auto toggle=[&](QByteArray attr,QString on,QString off){
                FieldKey key;FieldChange field;
                if(!lightOption(l,attr,key,field) || field.value.isEmpty()){
                    auto action=menu.addAction(on);action->setEnabled(false);
                    action->setStatusTip(tr("This light's %1 attribute cannot be read.").arg(QString::fromUtf8(attr)));
                    return;
                }
                bool active=field.value.at(0)!=0;
                lightOptions[menu.addAction(active?off:on)]=qMakePair(attr,!active);
            };
            toggle("drawShadowFrustum",tr("Enable Light Frustum"),tr("Disable Light Frustum"));
            shadows=menu.addAction(l.state.shadows?tr("Disable Shadows"):tr("Enable Shadows"));
            if(l.driven&DriveShadow){
                shadows->setEnabled(false);
                shadows->setStatusTip(tr("Shadows are driven by an animation channel."));
            }
            toggle("volumetric",tr("Enable Volumetrics"),tr("Disable Volumetrics"));
            // x64 light items after the retail four.
            toggle("uberlight",tr("Enable Uberlight"),tr("Disable Uberlight"));
            lightEdit=menu.addAction(tr("Light Properties..."));
            if(lightRow==lightId || object==lightId){
                auto repair=menu.addAction(tr("Reattach Color Controls"),this,[this,lightId]{
                    auto error=reattachLightColor(lightId);
                    if(!error.isEmpty())QMessageBox::warning(this,tr("Reattach Color Controls"),error);
                });
                repair->setStatusTip(tr("Reconnect RGBA sliders and keep their animation keys."));
            }
        };
        QAction *rename=nullptr,*group=nullptr,*ungroup=nullptr,*deleteEmpty=nullptr;
        QAction *cloneSet=nullptr,*deleteSet=nullptr,*copySet=nullptr,*activateCamera=nullptr,*makeCameraSet=nullptr,*previewLight=nullptr;
        const auto &shotCameras=cameraGroups.value(s.uid(s.shotId));
        bool cameraObject=shotCameras.cameras.contains(object);
        if(!object.isEmpty()){
            auto n=hierarchy.nodes.value(object);
            const bool setRow=n.set!=-1;
            rename=menu.addAction(setRow?tr("Rename AnimationSet"):tr("Rename Dag"));
            // contextmenuevent.cpp:127-148: every animation-set row (models,
            // lights, cameras and particle systems alike) lists Rename
            // AnimationSet, Copy AnimationSet(s), Delete AnimationSet(s), all
            // enabled, then Group Selected Dags only in Show Scene Hierarchy
            // mode (m_b88). x64 extras (Duplicate, Cut, Paste) follow.
            if(setRow){
                copySet=menu.addAction(tr("Copy AnimationSet(s)\tCtrl+C"));
                deleteSet=menu.addAction(tr("Delete AnimationSet(s)\tDel"));
                if(sceneHierarchy->isChecked() && !n.parent.isEmpty())group=menu.addAction(tr("Group Selected Dags"));
            }
            // contextmenuevent.cpp:110 always lists Delete Empty Dag on a DAG
            // row and enables it only when the DAG has no children. x64 can
            // remove only an unreferenced plain group (removeGroup).
            if(n.set==-1 && !n.parent.isEmpty()){
                deleteEmpty=menu.addAction(tr("Delete Empty Dag"));
                deleteEmpty->setEnabled(n.children.isEmpty() && n.plain);
            }
            if(targets.size()==1 && !n.groupOnly()){
                bool model=models.contains(id) && s.uid(id)==object;
                if(cameraObject){
                    activateCamera=menu.addAction(tr("Set as Scene Camera"));
                    if(n.set==-1)makeCameraSet=menu.addAction(tr("Create Animation Set for Camera"));
                }
                if(lights.contains(object))previewLight=menu.addAction(tr("Look Through Light"));
                if(wholeSelection && (n.dagSet || model || cameraObject || lights.contains(object) || particles.contains(object)))
                    cloneSet=menu.addAction(cameraObject?tr("Duplicate Camera\tCtrl+D"):tr("Duplicate Animation Set\tCtrl+D"));
                // x64: a camera DAG without a set can still be deleted.
                if(!setRow && wholeSelection && (n.dagSet || model || lights.contains(object) || cameraObject))
                    deleteSet=menu.addAction(tr("Delete AnimationSet(s)\tDel"));
            }
            if(wholeSelection && targets.size()>1)
                cloneSet=menu.addAction(tr("Duplicate Animation Sets\tCtrl+D"));
            if(!setRow && !n.parent.isEmpty())group=menu.addAction(tr("Group Selected Dags"));
            // x64 extra: dissolve a non-empty plain group into its parent.
            if(n.groupOnly() && n.plain && !n.children.isEmpty())ungroup=menu.addAction(tr("Ungroup"));
            menu.addSeparator();
        }
        if(wholeSelection && !targets.isEmpty()){
            if(!copySet)menu.addAction(tr("Copy AnimationSet(s)\tCtrl+C"),this,SLOT(copySets()));
            menu.addAction(tr("Cut AnimationSet(s)\tCtrl+X"),this,SLOT(cutSets()));
            if(targets.size()>1 && !deleteSet)menu.addAction(tr("Delete AnimationSet(s)\tDel"),this,SLOT(deleteSets()));
        }
        menu.addAction(pasteSetsAction);
        if(Transfer::buffer.sets())menu.addAction(tr("Paste Animation Set(s) Aligned to Playhead"),this,SLOT(pasteSetsAligned()));
        // Retail AddMocapActions_85f90 (contextmenuevent.cpp:149) puts the
        // mocap block on a set row just before the Hidden entry: Start Mocap
        // (0x1c1), one Start Mocap Sixense %d (0x1c2) per free controller, or
        // a disabled status row, and Stop Mocap (0x1c3) while the set is
        // captured. x64 has no mocap or Sixense support, so it shows Start
        // Mocap disabled with retail's no-controllers row; Stop never applies.
        if(!object.isEmpty() && hierarchy.nodes.value(object).set!=-1){
            menu.addSeparator();
            auto mocap=menu.addAction(tr("Start Mocap"));
            mocap->setObjectName("0x1c1");mocap->setEnabled(false);
            mocap->setStatusTip(tr("Motion capture devices are not supported in the 64-bit editor."));
            menu.addAction(tr("No Sixense controllers enabled, turn one on and try again"))->setEnabled(false);
        }
        menu.addSeparator();
        if(!object.isEmpty())hiddenAction=hiddenGroupAction(menu,hiddenRow,visibilityIds);
        const auto elementGuid=QByteArray::fromHex(elementId.toLatin1());
        if(inspectRead && elementGuid.size()==16){
            QVector<ElementPlace> destinations;
            QtAnimationSetElements(s.shotId,elementGuid.constData(),collectParent,&destinations);
            if(!destinations.isEmpty()){
                auto viewer=menu.addMenu(tr("Show in Element Viewer"));
                for(const auto &place:destinations)
                    viewer->addAction(place.field,this,[this,place]{navigateElement(place);});
            }
        }
        bool modelRows=sets->currentItem() && sets->currentItem()->data(0,Qt::UserRole).isValid();
        const auto owner=animationOwner(sets->itemAt(point));
        const bool partial=object.isEmpty() && !modelRows && !owner.isEmpty();
        // contextmenuevent.cpp:164 puts Show Game Model in Explorer right
        // after the Element Viewer menu on a game model's set row.
        AppearanceMenu appearance;
        if(models.contains(id) && !partial)addGameModelExplorer(menu,id,appearance);
        // Retail adds Show Overlay Material in Explorer (0x1d8580) right after
        // the Element Viewer menu; the light's overlay is its current gobo.
        // contextmenuevent.cpp:179 lists it on every light set; 0x1d8580 does
        // nothing when the light has no texture.
        if(!lightId.isEmpty() && lightRow==lightId){
            const auto name=hasTexture?texture.value:QByteArray();
            menu.addAction(tr("Show Overlay Material in Explorer"),this,[this,name]{
                if(name.trimmed().isEmpty()){statusBar()->showMessage(tr("This light has no gobo texture."),5000);return;}
                showOverlayMaterialInExplorer(QString::fromUtf8(name));
            })->setStatusTip(QString::fromUtf8(name));
        }
        QString dag=selectedDag();QAction *follow=nullptr,*lockTo=nullptr;
        if(sets->itemAt(point) && !dag.isEmpty() && object.isEmpty()){
            // CQAnimationSetControlTree::contextMenuEvent starts the transform
            // block with a separator before Set Work Camera Lock. Set rows
            // take the animation-set branch (goto finish) and never get it.
            menu.addSeparator();
            // contextmenuevent.cpp:442-452 enables both entries. attachWork
            // reports a DAG it cannot lock to; Clear without a lock is a no-op.
            follow=menu.addAction(tr("Set Work Camera Lock"));
            if(!worldHandles.contains(dag))follow->setStatusTip(tr("This transform has no world handle to lock to."));
            menu.addAction(tr("Clear Work Camera Lock"),this,[this]{clearWorkLock();})->setStatusTip(releaseWork->toolTip());
            lockTo=menu.addAction(tr("Lock To..."),this,SLOT(lockControl()));
            int parts=AnimationTree::lockParts(sets->currentItem()),locked=currentLink(dag).flags;
            if(locked&parts){
                menu.addAction(tr("Unlock"),this,SLOT(unlockControl()));
                if(!(locked&~parts))menu.addAction(tr("Unlock at Current Pose (Replace Motion)"),this,SLOT(unlockStill()));
                menu.addAction(tr("Select Lock Parent"),this,SLOT(lockParent()))->setEnabled(controlLabels.contains(currentLink(dag).parent));
            }
        }
        QAction *materialsAction=nullptr,*tfAction=nullptr,*unlockSet=nullptr,*scaleAction=nullptr;
        QSet<QString> controls,componentControls;
        QStringList unlockIds,scaleIds;
        // Generate Samples writes position only if pos is fully selected and
        // rotation only if rot is (ComponentRole bits; a transform is 0x7e).
        QHash<QString,int> sampleParts;
        if(sets->itemAt(point))for(auto row:sets->selectedItems()){
            {
                QSet<QString> full;collectTransforms(row,full);
                for(const auto &key:full)sampleParts[key]|=0x7e;
                controls|=full;
            }
            if(row->data(0,ComponentRole).isValid()){
                auto target=dagForItem(row);
                if(!target.isEmpty()){
                    componentControls.insert(target);
                    sampleParts[target]|=row->data(0,ComponentRole).toInt()&0x7e;
                }
                continue;
            }
            auto target=dagForItem(row);
            if(modelRows==row->data(0,Qt::UserRole).isValid() && !target.isEmpty() &&
                ScaleControls::candidate(transforms.value(target)) && !scaleIds.contains(target))scaleIds<<target;
        }
        const auto lockControls=controls|componentControls;
        QSet<QString> candidates;
        for(const auto &id:lockControls)if(canAnimateStatic(id))candidates.insert(id);
        if(!candidates.isEmpty())menu.addAction(tr("Create Animation Channels"),this,[this,candidates]{animateStaticTransforms(candidates);});
        if(!lockTarget.isEmpty()){
            // Retail shows the submenu on any transform row, right after
            // Set/Clear Work Camera Lock.
            auto samples=new QMenu(tr("Generate Samples"),&menu);
            if(lockTo)menu.insertMenu(lockTo,samples);else menu.addMenu(samples);
            QString name=QString(lockTargetName).replace("&","&&");
            auto operation=[&](QString label,int mode){
                auto action=samples->addAction(label,this,[this,sampleParts,lockTarget,mode]{
                    auto message=generateSamples(sampleParts,lockTarget,mode);
                    if(!message.isEmpty())statusBar()->showMessage(message,8500);
                });
                // Match generateSamples: the target is dropped and a row
                // counts only if its pos (or, outside Move, rot) is full.
                bool usable=mode==3;
                for(auto it=sampleParts.cbegin();!usable && it!=sampleParts.cend();++it)
                    usable=it.key()!=lockTarget && ((it.value()&0x0e)==0x0e || (mode!=1 && (it.value()&0x70)==0x70));
                action->setEnabled(usable && (mode==1 || timeline->mode==1));
                action->setStatusTip(mode==1?tr("Offset selected transforms' position animation to the target over the time selection."):
                    tr("Bake position and rotation over the Motion Editor time selection."));
            };
            operation(tr("Attach selected to %1").arg(name),0);
            operation(tr("Move selected to %1").arg(name),1);
            operation(tr("Lock selected to %1").arg(name),2);
            operation(tr("Attach selected to view"),3);
        }
        if(!lockTarget.isEmpty() && lockControls.size()>1){
            auto name=QString(lockTargetName).replace("&","&&");
            menu.addAction(tr("Lock Transforms To '%1'").arg(name),this,[this,lockControls,lockTarget,lockTargetName]{
                lockTransformsTo(lockControls,lockTarget,lockTargetName);
            });
        }
        for(auto key:controls)if(currentLink(key).flags)unlockIds<<key;
        // Unlock Transforms is added after the Export/Import block below.
        QAction *reattach=nullptr,*regroup=nullptr,*facial=nullptr,*taunt=nullptr,*batchIn=nullptr,*batchOut=nullptr;
        // contextmenuevent.cpp:459-463 lists Add Scale Control To Transforms on
        // every transform-control row; x64 greys it out without a candidate.
        {
            const bool scaleUsable=(!modelRows || !models.contains(id)) && !scaleIds.isEmpty();
            if(scaleUsable || (sets->itemAt(point) && !dag.isEmpty() && object.isEmpty())){
                auto scale=menu.addAction(tr("Add Scale Control To Transforms"));
                if(scaleUsable)scaleAction=scale;
                else{scale->setEnabled(false);scale->setStatusTip(tr("No selected transform can take another scale control."));}
            }
        }
        // contextmenuevent.cpp:463 ends the transform-control block with
        // AddTransformItems (0x87810): the DAG Utilities Menu. Set rows take
        // the animation-set branch (goto finish) and never reach it.
        if(sets->itemAt(point) && !dag.isEmpty() && object.isEmpty())addDagScripts(menu);
        QMap<QAction*,int> fxActions;
        QMap<QAction*,QStringList> detachRigs;
        QAction *detachAll=nullptr,*loadRig=nullptr;
        QString nativeDetach;
        QSet<QAction*> bakeRigs;
        bool blocked=false,rigLocks=false;
        if(models.contains(id))for(const auto &t:transforms){
            if(t.shot!=s.shotId || t.model!=id)continue;
            if(currentLink(t.id).flags)rigLocks=true;
            if(rigLocks || t.blocked[0] || t.blocked[1])blocked=true;
        }
        QAction *partialImport=nullptr,*partialExport=nullptr,*partialSequence=nullptr;
        bool phonemes=false;
        // Retail ImportExportAnimations_95750 also accepts whole non-model
        // sets. The active camera keeps its dedicated take/reimport dialogs.
        // contextmenuevent.cpp:251-262 gives every non-model set flat Export
        // Animation then Import Animation. The active camera keeps its take
        // dialog behind the same labels; Reimport Animation... is x64.
        const bool activeCamera=!partial && id!=-1 && id==inspectCamera && !models.contains(id);
        const bool wholeSet=!activeCamera && !object.isEmpty() && !owner.isEmpty() && !modelRows &&
            (lights.contains(object) || particles.contains(object) || hierarchy.nodes.value(object).dagSet ||
             (cameraObject && id!=inspectCamera && hierarchy.nodes.value(object).set>=0));
        if(activeCamera){
            menu.addSeparator();
            if(targets.size()>1){
                batchOut=menu.addAction(tr("Export Animation"));
                batchIn=menu.addAction(tr("Import Animation"));
            }else{
                menu.addAction(tr("Export Animation"),this,SLOT(exportCameraAnimation()));
                menu.addAction(tr("Import Animation"),this,SLOT(importCameraAnimation()));
            }
            if(lastTake.contains(takeKey(true)))menu.addAction(tr("Reimport Animation..."),this,SLOT(repeatCameraAnimation()));
        }
        if(partial || wholeSet){
            auto selection=selectedAnimationChannels();
            bool available=selection.owners.size()>1 || !blocked;
            menu.addSeparator();
            partialExport=menu.addAction(tr("Export Animation"));partialExport->setEnabled(available);
            // contextmenuevent.cpp:469-507: a control or control-group row of any
            // set lists all five entries; x64 greys out the model-only ones.
            const bool modelSet=models.contains(id);
            if(modelSet || partial){
                taunt=menu.addAction(tr("Export Taunt Animation"));taunt->setEnabled(modelSet && !blocked);
                taunt->setStatusTip(modelSet?tr("Export the entire model's taunt animation."):
                    tr("Taunt animations can only be exported from a game model's animation set."));
            }
            partialImport=menu.addAction(tr("Import Animation"));partialImport->setEnabled(available);
            if(modelSet || partial){
                partialSequence=menu.addAction(tr("Import Sequence"));
                partialSequence->setEnabled(modelSet && !blocked && !selection.parts.isEmpty());
                if(!modelSet)partialSequence->setStatusTip(tr("Sequences can only be imported onto a game model's animation set."));
                menu.addAction(tr("Extract Phonemes"),this,[this,id]{extractDialog(-1,true,id);});phonemes=true;
            }
        }
        if(models.contains(id) && !partial){
            auto out=menu.addMenu(tr("Export"));
            facial=out->addAction(tr("Facial Animation"));
            QAction *animation=nullptr;
            if(targets.size()>1)animation=batchOut=out->addAction(tr("Animation"));
            else animation=out->addAction(tr("Animation"),this,SLOT(exportModelAnimation()));
            animation->setEnabled(!blocked || targets.size()>1);
            taunt=out->addAction(tr("Taunt Animation"));
            taunt->setEnabled(!blocked && targets.size()<=1);
            auto in=menu.addMenu(tr("Import"));
            QAction *importAnimation=nullptr;
            if(targets.size()>1)importAnimation=batchIn=in->addAction(tr("Animation"));
            else importAnimation=in->addAction(tr("Animation"),this,SLOT(importModelAnimation()));
            importAnimation->setEnabled(!blocked || targets.size()>1);
            if(lastTake.contains(takeKey(false)))in->addAction(tr("Reimport Animation..."),this,SLOT(repeatModelAnimation()))->setEnabled(!blocked);
            in->addAction(tr("Sequence"),this,SLOT(importSequence()))->setEnabled(!blocked);
            if(!object.isEmpty() && !hierarchy.nodes.value(object).folder){
                const bool editable=UserPresets::models.contains(s.uid(id)) || addedModels.contains(s.uid(id));
                in->addAction(tr("Faceposer Phonemes"),this,[this,id]{importFaceposer(id,true);})->setEnabled(editable);
                in->addAction(tr("Faceposer Expressions"),this,[this,id]{importFaceposer(id,false);})->setEnabled(editable);
            }
            auto utilities=menu.addMenu(tr("Utilities"));
            if(targets.isEmpty())targets<<s.uid(id);
            reattach=utilities->addAction(tr("Reattach To Model"));
            regroup=utilities->addAction(tr("Rebuild Control Groups"));
            regroup->setStatusTip(tr("Reset this model's control folders, order, colors and flags to the mounted defaults."));
            // contextmenuevent.cpp:228-244 always lists one of Bake/Enable
            // Procedural Bones (by ShouldEvaluateProceduralBones) and Add
            // Scale Control To Models. x64 greys out what it cannot apply.
            int helpers[256];bool automatic=false;
            const int procedural=QtProceduralBones(id,helpers,256,automatic);
            auto bones=automatic?utilities->addAction(tr("Bake Procedural Bones"),this,SLOT(bakeProcedures())):
                utilities->addAction(tr("Enable Procedural Bones"),this,SLOT(enableProcedures()));
            if(procedural<1){bones->setEnabled(false);bones->setStatusTip(tr("This model has no procedural helper bones."));}
            auto modelScale=utilities->addAction(tr("Add Scale Control To Models"));
            if(modelRows && !scaleIds.isEmpty())scaleAction=modelScale;
            else{modelScale->setEnabled(false);modelScale->setStatusTip(tr("No selected model row has a transform that can take a scale control."));}
            // contextmenuevent.cpp:245-249: Extract Phonemes follows Utilities
            // on every game-model set, before Unlock Transforms and Rig.
            if(!phonemes)menu.addAction(tr("Extract Phonemes"),this,[this,id]{extractDialog(-1,true,id);});
        }
        // contextmenuevent.cpp:262-267 and 480-485 add Unlock Transforms after
        // the Export/Import (and Extract Phonemes) items, before the Rig menu.
        if(!unlockIds.isEmpty() && (controls.size()>1 || dag.isEmpty()))unlockSet=menu.addAction(tr("Unlock Transforms"));
        // Retail 0x87a60 adds the Rig menu (AddAnimationSetItems 0x871c0)
        // before the game model's skin, body, item, material and weapon items.
        const bool modelRig=models.contains(id) && !partial;
        const bool otherRig=!object.isEmpty() && !partial && hierarchy.nodes.value(object).set>=0 &&
            !hierarchy.nodes.value(object).groupOnly() && scriptObject()==object;
        if(modelRig || otherRig){
            if(!modelRig){
                // Include filtered descendants, but stop at nested sets.
                std::function<bool(QTreeWidgetItem*)> locked=[&](QTreeWidgetItem *row){
                    auto target=objectId(row);
                    if(!target.isEmpty() && target!=object)return false;
                    auto key=row->data(0,Qt::UserRole+8).toString();
                    if(!key.isEmpty() && currentLink(key).flags)return true;
                    for(int i=0;i<row->childCount();++i)if(locked(row->child(i)))return true;
                    return false;
                };
                rigLocks=locked(sets->currentItem());
            }
            auto rigMenu=menu.addMenu(tr("Rig"));
            if(rigLocks){
                rigMenu->addAction(tr("Remove transform locks before attaching/detaching rig"))->setEnabled(false);
            }else{
                // addanimationsetitems_871c0.cpp:32-40: only game-model sets
                // get Load Rig Script; Detach Rig and the scripts always show.
                if(modelRig)loadRig=rigMenu->addAction(tr("Load Rig Script"));
                auto detach=rigMenu->addMenu(tr("Detach Rig"));
                bool applied=modelRig && Biped::known(s.uid(id)),hasRig=applied;
                if(modelRig)for(const auto &t:transforms)if(t.model==id && t.bone==-3 && t.shot==s.shotId){hasRig=true;break;}
                auto connected=attachedScriptRigs(modelRig?s.uid(id):object);
                auto saved=Biped::savedRigs.constFind(s.uid(id));
                if(modelRig && saved!=Biped::savedRigs.constEnd())connected.remove(saved->rigGuid);
                for(auto it=connected.constBegin();it!=connected.constEnd();++it){
                    auto action=detach->addAction(QString(it.value()).replace("&","&&"));
                    action->setStatusTip(tr("Remove this rig and restore original motion"));
                    detachRigs.insert(action,QStringList{it.key()});
                }
                // Stock rig_biped_simple.py:165 names the rig 'rig_biped_' plus
                // the animation set name; Detach Rig lists that rig name.
                if(applied){
                    auto row=models.value(id);
                    QString rigName="rig_biped_"+(row?row->text(0):QString());
                    detach->addAction(rigName.replace("&","&&"),this,SLOT(removeBiped()));
                }
                detach->setEnabled(applied || !connected.isEmpty());
                if(applied || !connected.isEmpty()){
                    detach->addSeparator();
                    if(!connected.isEmpty()){
                        if(applied)nativeDetach=s.uid(id);
                        detachAll=detach->addAction(tr("Detach All"));
                        detachRigs.insert(detachAll,connected.keys());
                        detachAll->setStatusTip(tr("Remove attached rigs and restore original motion"));
                    }else detach->addAction(tr("Detach All"),this,SLOT(removeBiped()));
                }
                rigMenu->addSeparator();
                addAnimSetScripts(rigMenu);
                // x64 native biped builder, after the retail script entries.
                if(modelRig){
                    auto native=rigMenu->addAction(tr("rig_biped_simple (built-in)"),this,SLOT(applyBiped()));
                    native->setEnabled(!hasRig);
                    native->setStatusTip(tr("Build the biped rig natively instead of running the mounted Python script"));
                }
                for(auto it=connected.constBegin();it!=connected.constEnd();++it){
                    auto label=QString(it.value()).replace("&","&&");
                    auto bake=rigMenu->addAction(tr("Bake Motion and Remove %1").arg(label));
                    detachRigs.insert(bake,QStringList{it.key()});bakeRigs<<bake;
                    auto action=rigMenu->addAction(tr("Remove %1 and Restore Original Motion").arg(label));
                    detachRigs.insert(action,QStringList{it.key()});
                }
                if(applied)rigMenu->addAction(tr("Bake Motion and Remove Rig"),this,SLOT(bakeBiped()));
                if(applied)rigMenu->addAction(tr("Remove Rig and Restore Original Motion"),this,SLOT(removeBiped()));
            }
        }
        if(models.contains(id) && !partial){
            // contextmenuevent.cpp: separator, Set Skin, Set Body Groups, Add
            // Team Fortress Item, Add/Remove Override Materials, then Add Fire
            // Weapon Effects. x64 model items follow.
            menu.addSeparator();
            addAppearanceMenu(menu,id,appearance);
            if(!TFItems::player(id).isEmpty())tfAction=menu.addAction(tr("Add Team Fortress Item"));
            int materialCount=QtGetMaterials(id,nullptr,0);
            if(materialCount>=0)materialsAction=menu.addAction(materialCount?tr("Remove Override Materials"):tr("Add Override Materials"));
            if(QtModelAttachmentPose(id,"muzzle_flash",nullptr) || QtModelAttachmentPose(id,"muzzle",nullptr))
                fxActions[menu.addAction(tr("Add Fire Weapon Effects"))]=0;
            else if(QtModelAttachmentPose(id,"muzzle_flash_l",nullptr)){
                fxActions[menu.addAction(tr("Add Fire Weapon Effects (Left)"))]=-1;
                fxActions[menu.addAction(tr("Add Fire Weapon Effects (Right)"))]=1;
            }
            menu.addAction(tr("Set Skin and Body Groups..."),this,SLOT(modelAppearance()));
            for(const auto &c:curves)if(c.shot==s.shotId && c.model==id){
                menu.addAction(tr("Facial Presets"),this,SLOT(showFacePresets()));break;
            }
            if(!eyeTransform(id).isEmpty())menu.addAction(tr("Select View Target"),this,SLOT(viewTarget()));
            else if((eyePoints.contains(id) || !worldHandles.size()) && eyeCandidate(s.uid(id)))menu.addAction(tr("Create View Target"),this,SLOT(viewTarget()));
            if(transforms.contains(currentTransform) && transforms[currentTransform].bone==-2)
                menu.addAction(tr("Move View Target to Camera"),this,SLOT(lookAtCamera()));
        }
        addLightItems();
        QAction *instance=nullptr;
        QMap<QAction*,int> definitions;
        if(particles.contains(system)){
            auto &p=particles[system];
            // Retail contextmenuevent.cpp:390-405 always lists both, enabled, after a
            // separator. editParticle and freezeParticles report unsupported layouts.
            menu.addSeparator();
            menu.addAction(tr("Edit Particle System Start/Stop/End Times"),this,SLOT(editSelectedParticle()));
            menu.addAction(tr("Freeze Particle Systems"),this,SLOT(freezeParticles()));
            if(p.valid(p.current))menu.addAction(tr("Go to Start"),this,SLOT(jumpToParticle()));
            auto def=ParticleDefs::get(system);
            if(def.bytes.isEmpty()){
                instance=menu.addAction(tr("Instance Particle System"));
                instance->setEnabled(ParticleDefs::client && !p.type.isEmpty());
            }else{
                auto submenu=menu.addMenu(tr("Edit Particle System Definition"));
                dmx::Document doc(dmx::Bytes(def.bytes.begin(),def.bytes.end()));
                for(int i=0;i<int(doc.nodes.size());++i)if(doc[i].type=="DmeParticleSystemDefinition"){
                    QString name=QString::fromUtf8(ParticleDefs::raw(doc[i].name));
                    definitions[submenu->addAction(name.replace("&","&&"))]=i;
                }
            }
            menu.addAction(tr("Export Particle System Definition"),this,[this,system]{
                exportParticleDefinitions({QByteArray::fromHex(system.toLatin1())});
            });
            // x64 alias for rows below the set; the set row has retail's
            // Delete AnimationSet(s) above.
            if(!deleteSet)menu.addAction(tr("Delete Particle System"),this,SLOT(deleteParticle()));
        }
        if(!currentTransform.isEmpty() && sets->itemAt(point)){
            menu.addSeparator();
            menu.addAction(tr("Set Transform Key"),this,SLOT(setTransformKey()))->setEnabled(keyPose->isEnabled());
            menu.addAction(tr("Remove Transform Key"),this,SLOT(removeTransformKey()))->setEnabled(unkeyPose->isEnabled());
        }
        if(sets->itemAt(point) && canFrameControls()){
            menu.addAction(tr("Frame Selected Controls"),this,SLOT(frameHandle()));
        }
        menu.addSeparator();
        // CQAnimationSetControlTree 0x87a60 uses the editor's +0x54 action,
        // then a separator and the Constraints submenu (lines 513-538).
        menu.addAction(createPresetAction);
        // contextmenuevent.cpp:513-538: a separator and Constraints only when
        // some selected DAG has constraints.
        if(sets->itemAt(point)){
            const auto ids=scriptDags();
            for(const auto &dagId:ids){
                auto guid=QByteArray::fromHex(dagId.toLatin1());
                if(guid.size()!=16 || !QtScriptHasConstraint(QtScriptDagById(s.film,guid.constData())))continue;
                menu.addSeparator();
                auto constraints=menu.addMenu(tr("Constraints"));
                constraints->addAction(tr("Remove Constraints"),this,SLOT(removeDagConstraints()));
                constraints->addAction(tr("Bake Constraints"),this,[this,ids]{
                    auto error=bakeDagConstraints(ids,chooseConstraintBake());
                    if(!error.isEmpty())QMessageBox::warning(this,tr("Bake Constraints"),error);
                });
                break;
            }
            menu.addSeparator();
        }
        auto create=menu.addMenu(tr("Create Animation Set"));
        for(auto entry:aseCreateMenu->actions()){
            if(entry->isSeparator())break;
            create->addAction(entry);
        }
        // Detaching reselects the set row (resolved before rows can rebuild).
        QString rigSet=object;
        for(auto row=sets->itemAt(point);rigSet.isEmpty() && row;row=row->parent())rigSet=objectId(row);
        auto action=menu.exec(sets->viewport()->mapToGlobal(point));
        if(action && action==hiddenAction){hideControlGroups(visibilityIds,hiddenAction->isChecked());return;}
        if(fxActions.contains(action)){
            int side=fxActions.value(action);
            menu.setParent(nullptr);
            addAseFx(id,appearance.model.path,side);return;
        }
        if(action && action==loadRig){loadRigScript(modelRig?appearance.model.path:QString());return;}
        if(detachRigs.contains(action)){
            auto error=detachScriptRigs(detachRigs.value(action),bakeRigs.contains(action),action==detachAll,
                                        action==detachAll?nativeDetach:QString(),rigSet);
            if(!error.isEmpty())QMessageBox::warning(this,tr("Remove Rig"),error);
            return;
        }
        if(dispatchAppearance(action,appearance))return;
        if(action && action==instance){instanceParticle(system);return;}
        if(definitions.contains(action)){editDefinition(system,definitions.value(action));return;}
        if(action && action==gobo){
            // Retail always lists the item; x64 cannot write a light whose
            // texture attribute it cannot read, so say so before the picker.
            if(!hasTexture){statusBar()->showMessage(tr("Unable to change the light texture."),5000);return;}
            GoboPicker picker(this,QString::fromUtf8(texture.value));
            if(picker.exec()!=QDialog::Accepted)return;
            // OnSetLightTexture (0x84a30) applies to every selected light in one undo.
            QStringList ids{lightId};
            for(auto row:sets->selectedItems()){
                auto other=row->data(0,Qt::UserRole+9).toString();
                if(lights.contains(other) && lights[other].shot==s.uid(s.shotId) && !ids.contains(other))ids<<other;
            }
            bool ok=true;
            history.beginMacro(tr("Set Light Texture"));
            for(const auto &other:ids)ok=changeLightOption(lights.value(other),"texture",picker.value().toUtf8()) && ok;
            history.endMacro();
            if(!ok)statusBar()->showMessage(tr("Unable to change the light texture."),5000);
            return;
        }
        if(action && action==lightEdit){selectedLight=lightId;lightDialog(false);return;}
        if(action && action==shadows){
            auto l=lights.value(lightId);l.state.shadows=!l.state.shadows;history.push(new LightChange(l));return;
        }
        if(lightOptions.contains(action)){
            auto option=lightOptions.value(action);
            if(!changeLightOption(lights.value(lightId),option.first,SessionFile::flag(option.second)))
                statusBar()->showMessage(tr("Unable to change the light option."),5000);
            return;
        }
        if(action && action==follow){
            attachWork(dag,secondary->isVisible() && secondary->useWork && !viewport->useWork?secondary:viewport);return;
        }
        if(action && (action==activateCamera || action==previewLight)){viewObjectIn(viewport,object);return;}
        if(action && action==makeCameraSet){attachCameraSet(object,tr("CreateAnimationSet"));return;}
        if(action && action==cloneSet){duplicateSets();return;}
        if(action && action==copySet){copySets();return;}
        if(action && action==deleteSet){
            // Retail DeleteAnimationSets_8e570 deletes every selected set.
            if(targets.size()>1)deleteSets();
            else if(particles.contains(object))deleteParticle();
            else runSetCommand(object,false);
            return;
        }
        if(action && action==rename){renameObject(object);return;}
        if(action && action==group){groupObjects(object,targets);return;}
        if(action && (action==ungroup || action==deleteEmpty)){removeGroup(object);return;}
        if(action && (action==partialImport || action==partialExport)){
            const auto selection=selectedAnimationChannels();
            if(!selection.owners.contains(owner))return;
            bool camera=shotCameras.selected==owner && shotCameras.cameras.contains(owner);
            if(selection.owners.size()==1 && (models.contains(id) || camera))
                animationDialog(action==partialImport,camera,false,&selection);
            else filmAnimations({s.uid(s.shotId)},action==partialExport,selection.owners,&selection);
            return;
        }
        if(action && action==partialSequence){importSelectedSequence(true);return;}
        if(action && action==taunt){exportTaunt(id);return;}
        if(action && action==facial){exportFacialAnimation(id);return;}
        if(action && (action==batchIn || action==batchOut)){
            menu.setParent(nullptr);filmAnimations({s.uid(s.shotId)},action==batchOut,targets);return;
        }
        if(action && action==regroup){
            menu.setParent(nullptr);cleanTimeline({s.uid(s.shotId)},"groups",{},{s.uid(id)});return;
        }
        if(action && action==reattach){
            menu.setParent(nullptr);
            cleanTimeline({s.uid(s.shotId)},"reattach",{},targets);return;
        }
        if(action && action==scaleAction){addScales(scaleIds);return;}
        if(action && action==unlockSet){unlockSelection(unlockIds);return;}
        if(action && action==tfAction){
            auto player=TFItems::player(id);
            if(TFItems::lookup(player).isEmpty()){
                QMessageBox::warning(this,tr("Item Chooser"),tr("No items for this class were found in scripts/items/items_game.txt."));return;
            }
            TFItemPicker picker(this,player);
            while(picker.exec()==QDialog::Accepted && picker.selected()){
                auto error=TFItems::add(id,*picker.selected(),history,pickModel);
                if(error.isEmpty()){filter->clear();showSets();break;}
                QMessageBox::warning(this,tr("Item Chooser"),error);
            }
            return;
        }
        if(action && action==materialsAction){
            auto error=MaterialSets::toggle(s.uid(id),history);
            if(!error.isEmpty()){statusBar()->showMessage(error,6000);return;}
            if(QtGetMaterials(id,nullptr,0)>0){
                pinElement(id,title);
                if(auto root=elements->topLevelItem(0))for(int i=0;i<root->childCount();++i){
                    auto row=root->child(i);if(row->text(0)!="materials")continue;
                    row->setExpanded(true);elements->setCurrentItem(row);elements->scrollToItem(row);break;
                }
            }else refreshElements();
            return;
        }
    }

void Editor::inspectClip(int i){
    if(i<0 || i>=s.clips.size())return;
    const auto &c=s.clips[i];
    FieldData data={};
    if(fieldAccess && fieldAccess(s.film,-1,QByteArray::fromHex(c.id.toLatin1()).constData(),
                                  "color",-1,data,8,nullptr))pinElement(data.handle,c.name);
}
static void updateShotTint(QPushButton *b,QColor color){
    b->setProperty("color",color);
    QPixmap swatch(32,14);swatch.fill(color.alpha()?color:QColor(65,78,131));
    b->setIcon(swatch);b->setText(color.alpha()?color.name():QObject::tr("Default"));
}
void Editor::chooseTint(){
    auto button=static_cast<QPushButton*>(sender());
    QColor initial=button->property("color").value<QColor>();
    auto color=ElementColors::choose(initial.alpha()?initial:QColor(65,78,131),this,tr("Shot color"),false);
    if(color.isValid())updateShotTint(button,color);
}
void Editor::shotProperties(int i){
    if(i<0 || i>=s.clips.size() || s.clips[i].lane)return;
    pause();
    const auto c=s.clips[i];
    auto guid=QByteArray::fromHex(c.id.toLatin1());
    QDialog dlg(this);dlg.setWindowTitle(tr("Shot properties"));dlg.setMinimumWidth(380);
    QFormLayout form(&dlg);
    QLineEdit name(c.name);form.addRow(tr("Name"),&name);
    QPushButton tint;updateShotTint(&tint,c.tint.isValid()?c.tint:QColor(0,0,0,0));
    connect(&tint,SIGNAL(clicked()),this,SLOT(chooseTint()));
    QCheckBox standard(tr("Use default color"));
    form.addRow(tr("Color"),&tint);form.addRow(QString(),&standard);
    QPlainTextEdit note(c.note);note.setMaximumHeight(125);form.addRow(tr("Notes"),&note);
    QLabel times(tr("%1 to %2    (%3 frames)").arg(s.time(c.begin),s.time(c.end-1)).arg(c.end-c.begin));
    form.addRow(tr("Range"),&times);
    QDoubleSpinBox fadeIn,fadeOut;
    auto fadeControl=[&](QDoubleSpinBox &spin,const char *attr,QString label){
        FieldKey key{guid,attr};FieldChange field;field.type=7;
        if(!fieldRead(-1,key,field)){spin.hide();return 0.;}
        spin.setDecimals(4);spin.setRange(0.,(INT_MAX-1)/10000.);
        spin.setSuffix(tr(" s"));spin.setSingleStep(1./s.fps);
        spin.setValue(fieldText(field).toDouble());
        form.addRow(label,&spin);return spin.value();
    };
    const double initialIn=fadeControl(fadeIn,"fadeIn",tr("Fade in from black"));
    const double initialOut=fadeControl(fadeOut,"fadeOut",tr("Fade out to black"));
    const auto alignment=clipFrameAlignment(c);
    QLabel timing(alignment);timing.setWordWrap(true);
    if(!alignment.isEmpty())form.addRow(tr("Off-frame cuts"),&timing);
    QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    connect(&buttons,SIGNAL(accepted()),&dlg,SLOT(accept()));
    connect(&buttons,SIGNAL(rejected()),&dlg,SLOT(reject()));form.addRow(&buttons);
    if(!dlg.exec())return;
    if(name.text().trimmed().isEmpty()){statusBar()->showMessage(tr("A shot needs a name."),5000);return;}
    auto color=standard.isChecked()?QColor(0,0,0,0):tint.property("color").value<QColor>();
    if(c.name==name.text().trimmed() && note.toPlainText()==c.note && color==c.tint &&
       fadeIn.value()==initialIn && fadeOut.value()==initialOut)return;
    history.beginMacro(tr("Shot properties"));
    if(fadeIn.value()!=initialIn)submitField({guid,"fadeIn"},QString::number(fadeIn.value(),'f',4));
    if(fadeOut.value()!=initialOut)submitField({guid,"fadeOut"},QString::number(fadeOut.value(),'f',4));
    if(c.name!=name.text().trimmed())submitField({guid,"name"},name.text().trimmed());
    if(c.note!=note.toPlainText())submitField({guid,"text"},note.toPlainText());
    if(c.tint!=color)submitField({guid,"color"},QString("%1 %2 %3 %4").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha()));
    history.endMacro();
}
