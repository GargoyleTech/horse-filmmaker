import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage291=0;
    static QString id291;
    static int depth291=0;
    auto path291=qEnvironmentVariable("SFM_TEST291");
    if(!path291.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path291+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe291(stage291,report))return false;
        ++stage291;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host291.lib")
 assert src.count('    window->tick();')==1
 Path('round291.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe291(int stage,std::function<void(QString)> report){
        // Round 291: Element Viewer (element_viewer.inl, element_slots.inl, element_arrays.inl,
        // element_names.inl, element_links.inl, element_asset_editors.inl).
        // Add Attribute type menu, Add Attribute int_array/binary with retail undo labels and undo,
        // Rename Attribute duplicate guard, element attribute row layout, VMatrix label editor.
        static int phase=0;
        static bool busy=false,skipAdd=false;
        static QElapsedTimer clock;
        static QString oldUndo,undo0;
        static void *oldFilm=nullptr;
        static const QByteArray intName("probe291_ints"),blobName("probe291_blob");
        if(busy)return true;
        const QString logPath=qEnvironmentVariable("SFM_TEST291");
        // Timer callbacks outlive this call: log through a by-value path.
        auto late=[logPath](QString text){QFile log(logPath+"/report.log");if(log.open(QIODevice::Append))log.write((text+QChar(10)).toUtf8());};
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto clean=[](const QString &t){return QString(t).remove('&').section(QChar(9),0,0);};
        // Dismiss any modal or popup left open so --silent never blocks.
        auto dismiss=[&](const QString &where){
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){report("MODAL "+where+": popup menu "+m->title());m->close();}
            if(auto d=qobject_cast<QDialog*>(QApplication::activePopupWidget())){report("MODAL "+where+": popup dialog "+d->objectName());d->reject();}
            if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                QString text;if(auto box=qobject_cast<QMessageBox*>(d))text=box->text();
                report("MODAL "+where+": dialog "+d->windowTitle()+" "+text);d->reject();
            }
            if(auto w=QApplication::activeModalWidget())if(!qobject_cast<QDialog*>(w)){report("MODAL "+where+": widget "+w->windowTitle());w->close();}
        };
        // Watch for the next popup/modal; hand it to onOpen (or log it as unexpected), then close it.
        // Set *stop once the synchronous call returned so a later, unrelated window is not touched.
        auto guard=[this,late](QString name,std::function<void(QWidget*)> onOpen)->std::shared_ptr<bool>{
            auto stop=std::make_shared<bool>(false);
            auto tries=std::make_shared<int>(0);
            auto tick=std::make_shared<std::function<void()>>();
            *tick=[=]{
                if(*stop)return;
                QWidget *w=QApplication::activePopupWidget();
                if(!w)w=QApplication::activeModalWidget();
                if(w){
                    if(onOpen)onOpen(w);
                    else{
                        QString text;if(auto box=qobject_cast<QMessageBox*>(w))text=box->text();
                        late("UNEXPECTED MODAL "+name+": "+QString::fromLatin1(w->metaObject()->className())+" '"+w->windowTitle()+"' "+text);
                    }
                    if(auto d=qobject_cast<QDialog*>(w))d->reject();else w->close();
                    return;
                }
                if(++*tries<60)QTimer::singleShot(50,this,*tick);
                else if(onOpen)late("INFO "+name+": nothing opened");
            };
            QTimer::singleShot(50,this,*tick);
            return stop;
        };
        auto waited=[&](int minMs,int maxMs,bool done)->bool{
            if(!clock.isValid())clock.start();
            const qint64 e=clock.elapsed();
            if(e<minMs || (!done && e<maxMs))return false;
            clock.invalidate();return true;
        };
        auto undoText=[&]()->QString{refreshEditMenu();return undoClipAction?undoClipAction->text():QString();};
        auto redoText=[&]()->QString{refreshEditMenu();return redoClipAction?redoClipAction->text():QString();};
        auto changed=[&]{return s.film!=oldFilm || undoText()!=oldUndo;};
        auto mark=[&]{oldFilm=s.film;oldUndo=undoText();};
        const QString addLabel=QString("Undo 'Add Attribute'");
        struct Attr{QString name,type;int count;bool linked;};
        auto attrs=[&](int handle){
            QVector<Attr> out;
            if(inspectRead && handle>=0)inspectRead(handle,nullptr,0,[](void *ctx,const char *n,const char *t,const char *,int h,const void *g,int c){
                Attr a;a.name=QString::fromUtf8(n?n:"");a.type=QString::fromUtf8(t?t:"");a.count=c;a.linked=g!=nullptr || h!=-1;
                static_cast<QVector<Attr>*>(ctx)->append(a);
            },&out);
            return out;
        };
        auto findAttr=[](const QVector<Attr> &list,const QByteArray &name)->int{
            for(int i=0;i<list.size();++i)if(list[i].name==QString::fromUtf8(name))return i;
            return -1;
        };
        auto describe=[&](const QVector<Attr> &list,const QByteArray &name)->QString{
            const int i=findAttr(list,name);
            if(i<0)return QString("%1=<absent>").arg(QString::fromUtf8(name));
            return QString("%1=%2/count %3").arg(list[i].name,list[i].type).arg(list[i].count);
        };
        auto columns=[](QTreeWidgetItem *row)->QString{
            if(!row)return QString("<none>");
            return QString("['%1' | '%2' | '%3' | '%4'] label='%5' class='%6' name='%7'").arg(row->text(0),row->text(1),row->text(2),row->text(3))
                .arg(rowLabel(row),rowClass(row),rowName(row));
        };
        // Current-shot root of the Element Viewer, freshly refreshed.
        auto rootRow=[&]()->QTreeWidgetItem*{
            showElements();
            if(inspectSource->currentIndex()!=0)inspectSource->setCurrentIndex(0);
            fieldFilter->clear();
            refreshElements();
            auto root=elements->topLevelItem(0);
            if(root)root->setExpanded(true);
            return root;
        };
        auto childRow=[&](QTreeWidgetItem *parent,const QString &label)->QTreeWidgetItem*{
            if(!parent)return nullptr;
            inspectBranch(parent);
            for(int i=0;i<parent->childCount();++i)if(rowLabel(parent->child(i))==label)return parent->child(i);
            return nullptr;
        };
        // Opens the element context menu on row and returns the Add Attribute submenu state.
        struct MenuState{bool opened=false;int enabled=-1;QStringList types;QString top;};
        auto openMenu=[&](QTreeWidgetItem *row,const QString &name)->MenuState{
            auto state=std::make_shared<MenuState>();
            if(!row)return *state;
            for(auto p=row->parent();p;p=p->parent())p->setExpanded(true);
            elements->scrollToItem(row);
            elements->setCurrentItem(row,0,QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
            const QRect rect=elements->visualItemRect(row);
            if(!rect.isValid()){report("INFO "+name+": row rect invalid (panel hidden?)");return *state;}
            busy=true;
            auto stop=guard(name,[state,clean](QWidget *w){
                auto m=qobject_cast<QMenu*>(w);if(!m)return;
                state->opened=true;
                QStringList top;
                for(auto a:m->actions()){
                    if(!a->isVisible() || a->isSeparator())continue;
                    const QString t=clean(a->text());
                    top<<t+(a->isEnabled()?QString():QString("(x)"));
                    if(a->menu() && t==QLatin1String("Add Attribute")){
                        state->enabled=a->isEnabled()?1:0;
                        for(auto b:a->menu()->actions())if(!b->isSeparator())state->types<<clean(b->text());
                    }
                }
                state->top=top.join(" / ");
            });
            elementMenu(rect.center());
            *stop=true;busy=false;
            return *state;
        };
        auto finish=[&]{
            dismiss("end");
            report(QString("CHECK no_modal_left: %1").arg(verdict(!QApplication::activeModalWidget() && !QApplication::activePopupWidget())));
            report("DONE");
            return false;
        };
        dismiss(QString("phase%1").arg(phase));

        // Phase 0: baseline, Add Attribute type menu on the root and on a scalar row.
        if(phase==0){
            pause();
            auto root=rootRow();
            report(QString("INFO frame=%1 shot='%2' shotId=%3 inspectRead=%4 root=%5").arg(s.frame).arg(s.shot).arg(s.shotId)
                   .arg(int(inspectRead!=nullptr)).arg(columns(root)));
            if(!root){report("CHECK element_root: FAIL no Element Viewer root for the current shot");return finish();}
            const auto list=attrs(s.shotId);
            QStringList names;for(const auto &a:list)names<<a.name+":"+a.type;
            report(QString("INFO shot attributes(%1): %2").arg(list.size()).arg(names.join(", ")));
            skipAdd=findAttr(list,intName)>=0 || findAttr(list,blobName)>=0;
            if(skipAdd)report("INFO probe attributes already exist in the fixture; add/undo checks will SKIP");
            undo0=undoText();
            report(QString("INFO baseline undo='%1' redo='%2' hist=%3/%4").arg(undo0,redoText()).arg(history.index()).arg(history.count()));

            // M1/M2: root (element) row lists every attribute type, enabled.
            const auto rootMenu=openMenu(root,"ROOT_MENU");
            report(QString("INFO root menu opened=%1: %2").arg(int(rootMenu.opened)).arg(rootMenu.top));
            QStringList expected;for(int t=1;t<=28;++t)expected<<attributeTypeName(t);
            const QStringList must={"binary","int_array","float_array","bool_array","string_array","binary_array","time_array",
                                    "color_array","vector3_array","quaternion_array","matrix_array","element_array"};
            QStringList missing;for(const auto &m:must)if(!rootMenu.types.contains(m))missing<<m;
            report(QString("CHECK add_attribute_types: %1 count=%2 (expect 28) missing=[%3] order_matches_retail=%4 list=[%5]")
                   .arg(verdict(rootMenu.types.size()==28 && missing.isEmpty() && rootMenu.types==expected))
                   .arg(rootMenu.types.size()).arg(missing.join(",")).arg(int(rootMenu.types==expected)).arg(rootMenu.types.join(", ")));
            report(QString("CHECK add_attribute_enabled_on_element_row: %1 enabled=%2 (expect 1)").arg(verdict(rootMenu.enabled==1)).arg(rootMenu.enabled));

            // M3: a scalar value attribute row keeps the submenu disabled (propeditor_menu_r16.cpp).
            QTreeWidgetItem *scalar=childRow(root,"name");
            if(!scalar || scalar->data(0,ArrayRole).isValid() || !scalar->data(0,FieldRole).isValid()){
                scalar=nullptr;
                for(int i=0;i<root->childCount() && !scalar;++i){
                    auto c=root->child(i);
                    if(c->data(0,FieldRole).isValid() && !c->data(0,ArrayRole).isValid() && c->text(3)!=QLatin1String("element"))scalar=c;
                }
            }
            if(!scalar)report("CHECK add_attribute_disabled_on_value_row: SKIP no scalar attribute row on the shot");
            else{
                const auto rowMenu=openMenu(scalar,"VALUE_MENU");
                report(QString("CHECK add_attribute_disabled_on_value_row: %1 row=%2 opened=%3 enabled=%4 types=%5 (expect opened 1, enabled 0, 28 types)")
                       .arg(verdict(rowMenu.opened && rowMenu.enabled==0)).arg(columns(scalar)).arg(int(rowMenu.opened)).arg(rowMenu.enabled).arg(rowMenu.types.size()));
            }
            phase=1;return true;
        }

        // Phase 1: element attribute row layout, element array item layout, VMatrix label editor.
        if(phase==1){
            auto root=rootRow();
            if(!root){report("CHECK element_row_layout: FAIL root vanished");return finish();}
            QTreeWidgetItem *link=childRow(root,"camera");
            if(link && !(link->text(3)==QLatin1String("element") && link->data(0,GuidRole).isValid()))link=nullptr;
            for(int i=0;i<root->childCount() && !link;++i){
                auto c=root->child(i);
                if(!c->data(0,ArrayRole).isValid() && c->text(3)==QLatin1String("element") && c->data(0,GuidRole).isValid())link=c;
            }
            if(!link)report("CHECK element_row_layout: SKIP no linked single-element attribute on the shot");
            else{
                // Retail slot44_12e8b0 / getname_12c9d0 / slot46_12dfb0: Tree=attribute name, Data=element class,
                // Unique Id=element id, Type='element'.
                const bool ok=link->text(0)==rowLabel(link) && !rowClass(link).isEmpty() && link->text(1)==rowClass(link) &&
                              link->text(3)==QLatin1String("element") && !link->text(2).isEmpty() && !rowName(link).isEmpty();
                report(QString("CHECK element_row_layout: %1 %2 tooltip1='%3' (expect Tree=attribute name, Data=class, Type='element', Id non-empty)")
                       .arg(verdict(ok)).arg(columns(link)).arg(link->toolTip(1)));
            }
            QTreeWidgetItem *array=nullptr;
            for(int i=0;i<root->childCount() && !array;++i){
                auto c=root->child(i);
                if(c->data(0,ArrayRole).isValid() && c->data(0,SizeRole).toInt()>0 && c->text(3)==QLatin1String("element_array"))array=c;
            }
            if(!array)report("CHECK element_array_item_layout: SKIP no non-empty element_array on the shot");
            else{
                inspectBranch(array);
                auto item=array->childCount()?array->child(0):nullptr;
                const bool ok=item && item->text(0)==rowName(item) && item->text(3)==QLatin1String("element") && item->text(1)==rowClass(item);
                report(QString("CHECK element_array_item_layout: %1 header=%2 item=%3 (expect Tree=element name or <null>, Data=class, Type='element')")
                       .arg(verdict(ok)).arg(columns(array)).arg(columns(item)));
            }

            // VMatrix label editor (retail delegate creator 14, CQVMatrixLabel / CQVMatrixDialog).
            auto findMatrix=[&](QTreeWidgetItem *top)->QTreeWidgetItem*{
                QList<QPair<QTreeWidgetItem*,int>> queue;queue<<qMakePair(top,0);
                int seen=0;
                while(!queue.isEmpty() && seen<3000){
                    auto next=queue.takeFirst();auto row=next.first;++seen;
                    if(row!=top && row->text(3)==QLatin1String("matrix") && assetEditorFor(row)==AssetEditor::Matrix)return row;
                    if(next.second<5 && row->data(0,HandleRole).isValid()){
                        inspectBranch(row);
                        for(int i=0;i<row->childCount();++i)queue<<qMakePair(row->child(i),next.second+1);
                    }
                }
                return nullptr;
            };
            QTreeWidgetItem *matrix=findMatrix(root);
            QString source="Current shot";
            if(!matrix){
                showElements();inspectSource->setCurrentIndex(3);refreshElements();
                if(auto top=elements->topLevelItem(0)){matrix=findMatrix(top);source="Session";}
            }
            if(!matrix)report("CHECK vmatrix_label_editor: SKIP no matrix attribute within 5 levels of the shot or session root");
            else{
                for(auto p=matrix->parent();p;p=p->parent())p->setExpanded(true);
                elements->scrollToItem(matrix);
                struct MatrixState{bool opened=false,popup=false;QString object;int edits=0;QString values;};
                auto state=std::make_shared<MatrixState>();
                const int index0=history.index();const QString undoBefore=undoText();
                busy=true;
                auto stop=guard("VMATRIX",[state](QWidget *w){
                    auto d=qobject_cast<QDialog*>(w);if(!d)return;
                    state->opened=true;state->object=d->objectName();
                    state->popup=(d->windowFlags() & Qt::Popup)==Qt::Popup;
                    QStringList values;
                    for(int r=0;r<4;++r)for(int c=0;c<4;++c)
                        if(auto e=d->findChild<QLineEdit*>(QString("m_floatEdit%1%2").arg(r).arg(c))){++state->edits;values<<e->text();}
                    state->values=values.join(" ");
                });
                editMatrixField(matrix);
                *stop=true;busy=false;
                report(QString("CHECK vmatrix_label_editor: %1 source=%2 row=%3 opened=%4 object='%5' popup=%6 edits=%7 values=[%8] status='%9'")
                       .arg(verdict(state->opened && state->object=="VMatrixDialog" && state->popup && state->edits==16 && history.index()==index0 && undoText()==undoBefore))
                       .arg(source,columns(matrix)).arg(int(state->opened)).arg(state->object).arg(int(state->popup)).arg(state->edits).arg(state->values)
                       .arg(statusBar()->currentMessage()));
            }
            if(inspectSource->currentIndex()!=0){inspectSource->setCurrentIndex(0);refreshElements();}
            phase=skipAdd?9:2;return true;
        }

        // Phase 2: Add Attribute int_array (2 items) on the current shot through createArray.
        if(phase==2){
            pause();
            const int owner=s.shotId;
            mark();
            guard("ADD_INT_ARRAY",{});
            const QString error=createArray(owner,intName,2,2,QString("0"));
            report(QString("CHECK add_int_array_call: %1 owner=%2 error='%3'").arg(verdict(error.isEmpty())).arg(owner).arg(error));
            if(!error.isEmpty())return finish();
            phase=3;return true;
        }

        // Phase 3: int_array stored with the retail undo label; then Add Attribute binary.
        if(phase==3){
            if(!waited(1200,8000,changed()))return true;
            const auto list=attrs(s.shotId);
            const int i=findAttr(list,intName);
            report(QString("CHECK int_array_added: %1 %2 filmChanged=%3 (expect int_array/count 2)")
                   .arg(verdict(i>=0 && list[i].type=="int_array" && list[i].count==2)).arg(describe(list,intName)).arg(int(s.film!=oldFilm)));
            report(QString("CHECK undo_label_int_array: %1 undo='%2' (expect %3)").arg(verdict(undoText()==addLabel)).arg(undoText(),addLabel));
            auto root=rootRow();
            report(QString("INFO int_array row %1").arg(columns(childRow(root,QString::fromUtf8(intName)))));
            if(i<0 || !undoText().contains("'Add Attribute'")){
                if(undoText()==addLabel){mark();guard("UNDO_INT_ARRAY",{});undoEdit();phase=6;return true;}
                return finish();
            }
            pause();
            mark();
            guard("ADD_BINARY",{});
            const QString error=createBinaryField(s.shotId,blobName,-1);
            report(QString("CHECK add_binary_call: %1 owner=%2 error='%3'").arg(verdict(error.isEmpty())).arg(s.shotId).arg(error));
            if(!error.isEmpty()){mark();guard("UNDO_INT_ARRAY",{});undoEdit();phase=6;return true;}
            phase=4;return true;
        }

        // Phase 4: binary stored; Rename Attribute OK disabled on a duplicate name; then undo the binary add.
        if(phase==4){
            if(!waited(1200,8000,changed()))return true;
            const int owner=s.shotId;
            const auto list=attrs(owner);
            const int b=findAttr(list,blobName);
            report(QString("CHECK binary_added: %1 %2 %3 filmChanged=%4 (expect binary, no count)")
                   .arg(verdict(b>=0 && list[b].type=="binary" && list[b].count<0)).arg(describe(list,blobName),describe(list,intName)).arg(int(s.film!=oldFilm)));
            report(QString("CHECK undo_label_binary: %1 undo='%2' (expect %3)").arg(verdict(undoText()==addLabel)).arg(undoText(),addLabel));
            auto root=rootRow();
            auto blobRow=childRow(root,QString::fromUtf8(blobName));
            report(QString("INFO binary row %1 assetEditor=%2 (Binary=%3)").arg(columns(blobRow)).arg(int(assetEditorFor(blobRow))).arg(int(AssetEditor::Binary)));

            // Rename Attribute popup (element_links.inl renamePopup, OnRenameDialogTextValueChanged).
            QString dup="name";
            if(findAttr(list,dup.toUtf8())<0){
                dup.clear();
                for(const auto &a:list)if(!a.linked && a.count<0 && a.type!="binary" && a.name!=QString::fromUtf8(intName)){dup=a.name;break;}
            }
            if(dup.isEmpty())report("CHECK rename_ok_disabled_on_duplicate: SKIP no other scalar attribute on the shot");
            else{
                struct RenameState{bool opened=false;QString title,label;int initial=-1,duplicate=-1,binary=-1,unused=-1,original=-1;};
                auto state=std::make_shared<RenameState>();
                const QString oldName=QString::fromUtf8(intName),blob=QString::fromUtf8(blobName);
                busy=true;
                auto stop=guard("RENAME",[state,dup,blob,oldName](QWidget *w){
                    auto in=qobject_cast<QInputDialog*>(w);if(!in)return;
                    state->opened=true;state->title=in->windowTitle();state->label=in->labelText();
                    auto button=[in]()->int{
                        auto box=in->findChild<QDialogButtonBox*>();auto ok=box?box->button(QDialogButtonBox::Ok):nullptr;
                        return ok?(ok->isEnabled()?1:0):-1;
                    };
                    state->initial=button();
                    in->setTextValue(dup);state->duplicate=button();
                    in->setTextValue(blob);state->binary=button();
                    in->setTextValue("probe291_unused");state->unused=button();
                    in->setTextValue(oldName);state->original=button();
                });
                const int index0=history.index();const QString undoBefore=undoText();
                bool accepted=false;
                renamePopup(true,oldName,QPoint(),&accepted,owner);
                *stop=true;busy=false;
                report(QString("CHECK rename_ok_disabled_on_duplicate: %1 opened=%2 title='%3' label='%4' OK: initial=%5 dup('%6')=%7 unused=%8 original=%9")
                       .arg(verdict(state->opened && state->duplicate==0 && state->unused==1 && state->initial==1 && state->original==1 && !accepted &&
                                    history.index()==index0 && undoText()==undoBefore))
                       .arg(int(state->opened)).arg(state->title,state->label).arg(state->initial).arg(dup).arg(state->duplicate).arg(state->unused).arg(state->original)
                       + QString(" binaryDup=%1 accepted=%2 (expect title 'Rename Attribute', OK 1/0/1/1)").arg(state->binary).arg(int(accepted)));
            }
            if(undoText()!=addLabel){report("CHECK undo_binary: FAIL top undo is not our Add Attribute: '"+undoText()+"'");return finish();}
            mark();
            guard("UNDO_BINARY",{});
            undoEdit();
            phase=5;return true;
        }

        // Phase 5: binary removed, int_array still there; then undo the int_array add.
        if(phase==5){
            if(!waited(1200,8000,changed()))return true;
            const auto list=attrs(s.shotId);
            report(QString("CHECK undo_binary: %1 %2 %3 undo now='%4' redo='%5' (expect blob absent, int_array kept, redo Redo 'Add Attribute')")
                   .arg(verdict(findAttr(list,blobName)<0 && findAttr(list,intName)>=0 && redoText()==QString("Redo 'Add Attribute'")))
                   .arg(describe(list,blobName),describe(list,intName),undoText(),redoText()));
            if(undoText()!=addLabel || findAttr(list,intName)<0){report("CHECK undo_int_array: SKIP top undo is not the int_array Add Attribute: '"+undoText()+"'");return finish();}
            mark();
            guard("UNDO_INT_ARRAY",{});
            undoEdit();
            phase=6;return true;
        }

        // Phase 6: both probe attributes gone and the undo stack back at its baseline.
        if(phase==6){
            if(!waited(1200,8000,changed()))return true;
            const auto list=attrs(s.shotId);
            report(QString("CHECK undo_int_array: %1 %2 %3 undo now='%4' (baseline '%5') redo='%6'")
                   .arg(verdict(findAttr(list,intName)<0 && findAttr(list,blobName)<0 && undoText()==undo0))
                   .arg(describe(list,intName),describe(list,blobName),undoText(),undo0,redoText()));
            return finish();
        }

        if(phase==9){
            report("CHECK add_int_array_call: SKIP probe attributes already in the fixture");
            return finish();
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round291.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host291.lib').replace('qt_shell.obj','round291.obj').replace('sfm_widgets.dll','round291.dll').replace('sfm_widgets.map','round291.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round291.cpp > round291-build.log 2>&1 && link @round291.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round291.dll',dest)
  return True
 stage.modules=probe
 out=d/('round291-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST291']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH291']=width
 os.environ['PY291']=sys.executable
 fixture=Path(os.getenv('FRAME291',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','65']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round291.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
