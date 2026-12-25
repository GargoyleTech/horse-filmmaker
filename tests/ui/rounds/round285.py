import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage285=0;
    static QString id285;
    static int depth285=0;
    auto path285=qEnvironmentVariable("SFM_TEST285");
    if(!path285.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path285+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe285(stage285,report))return false;
        ++stage285;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host285.lib")
 assert src.count('    window->tick();')==1
 Path('round285.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe285(int stage,std::function<void(QString)> report){
        static int phase=0;
        static QString boneKey,boneLabel,undo0;
        static void *film0=nullptr;
        static QElapsedTimer clock;
        static bool constrainedOk=false;
        auto clean=[](QAction *a){return QString(a->text()).remove('&').section('\\t',0,0);};
        std::function<QString(QMenu*,int)> menuText=[&](QMenu *menu,int depth)->QString{
            QStringList out;
            for(auto a:menu->actions()){
                if(!a->isVisible())continue;
                if(a->isSeparator()){out<<"|";continue;}
                QString t=clean(a);
                if(!a->isEnabled())t+="(x)";
                if(a->menu() && depth<2)t+=" {"+menuText(a->menu(),depth+1)+"}";
                out<<t;
            }
            return out.join(" / ");
        };
        auto items=[](QMenu *menu){QList<QAction*> l;for(auto a:menu->actions())if(a->isVisible() && !a->isSeparator())l<<a;return l;};
        auto find=[&](QMenu *menu,QString text)->QAction*{
            for(auto a:menu->actions())if(a->isVisible() && !a->isSeparator() && clean(a)==text)return a;
            return nullptr;
        };
        std::function<bool(QMenu*,QString,int)> anywhere=[&](QMenu *menu,QString text,int depth)->bool{
            for(auto a:menu->actions()){
                if(!a->isVisible() || a->isSeparator())continue;
                if(clean(a)==text)return true;
                if(a->menu() && depth<3 && anywhere(a->menu(),text,depth+1))return true;
            }
            return false;
        };
        auto verdict=[](bool ok){return QString(ok?"PASS ":"FAIL ");};
        // kind: scout1 (game model set row), camera1 (camera set row), bone
        // (transform row of scout1), constrained (bone after a point
        // constraint), undone (the same bone after undo).
        auto analyze=[&](QString name,QString kind,QMenu *m){
            report("MENU "+name+": "+menuText(m,0));
            auto top=items(m);
            auto index=[&](QAction *a){return a?int(top.indexOf(a)):-1;};
            const bool setRow=kind=="scout1" || kind=="camera1";
            const bool boneRow=kind=="bone" || kind=="constrained" || kind=="undone";
            // 1. Rig submenu: flat scripts, no Rig Scripts cascade, Load Rig Script only on the model set.
            if(kind=="scout1" || kind=="camera1" || kind=="bone"){
                auto rig=find(m,"Rig");
                bool cascade=anywhere(m,"Rig Scripts",0);
                if(!rig || !rig->menu()){
                    report(verdict(kind=="bone" && !cascade)+name+" rig: no Rig submenu (expected "+(kind=="bone"?"absent":"present")+") rigScriptsCascade="+QString::number(cascade));
                }else{
                    QStringList scripts,subs,order;bool load=false;
                    for(auto a:rig->menu()->actions()){
                        if(!a->isVisible())continue;
                        if(a->isSeparator()){order<<"|";continue;}
                        order<<clean(a)+(a->isEnabled()?"":"(x)");
                        if(a->menu() && clean(a)!="Detach Rig")subs<<clean(a);
                        if(a->data().toString().endsWith(".py",Qt::CaseInsensitive))scripts<<clean(a);
                        if(clean(a)=="Load Rig Script")load=true;
                    }
                    const bool flat=!cascade && subs.isEmpty() && scripts.contains("rig_biped_simple");  // retail: V_FileBase of the lower-cased path
                    report(verdict(flat)+name+" rig flat: scripts=["+scripts.join(",")+"] extraSubmenus=["+subs.join(",")+"] rigScriptsCascade="+QString::number(cascade)+" order="+order.join(" / "));
                    const bool wantLoad=kind=="scout1";
                    const bool firstLoad=!wantLoad || (!order.isEmpty() && order.first()=="Load Rig Script");
                    report(verdict(load==wantLoad && firstLoad)+name+" load rig script: present="+QString::number(load)+" expected="+QString::number(wantLoad)+" first="+(order.isEmpty()?QString():order.first()));
                }
            }
            // 2. DAG Utilities Menu only on the transform row, right after Add Scale Control To Transforms.
            {
                auto dag=find(m,"DAG Utilities Menu");
                auto scale=find(m,"Add Scale Control To Transforms");
                auto lockTo=find(m,"Lock To...");
                bool oldCascade=anywhere(m,"DAG Scripts",0);
                QString sub;if(dag && dag->menu())sub=menuText(dag->menu(),1);
                if(kind=="bone"){
                    bool ok=dag && dag->menu() && !oldCascade && (!scale || index(dag)==index(scale)+1) && (!lockTo || index(dag)>index(lockTo));
                    report(verdict(ok)+name+QString(" dag utilities: present=%1 idx=%2 scaleIdx=%3 lockToIdx=%4 oldDagScripts=%5 sub={%6}")
                        .arg(dag!=nullptr).arg(index(dag)).arg(index(scale)).arg(index(lockTo)).arg(oldCascade).arg(sub));
                    report(verdict(scale!=nullptr)+name+" add scale control to transforms always listed (retail 459-463) present="+QString::number(scale!=nullptr)+(scale?QString(" enabled=%1").arg(scale->isEnabled()):QString()));
                }else if(setRow){
                    report(verdict(!dag && !oldCascade)+name+QString(" dag utilities absent on set row: present=%1 idx=%2 oldDagScripts=%3 sub={%4}")
                        .arg(dag!=nullptr).arg(index(dag)).arg(oldCascade).arg(sub));
                }
            }
            // 3. Mocap block: disabled Start Mocap (0x1c1) plus the retail disabled no-controllers row, before Hidden, set rows only.
            if(kind=="scout1" || kind=="camera1" || kind=="bone"){
                auto mocap=find(m,"Start Mocap");
                auto none=find(m,"No Sixense controllers enabled, turn one on and try again");
                auto hidden=find(m,"Hidden");
                bool stop=anywhere(m,"Stop Mocap",0);
                if(setRow){
                    bool ok=mocap && !mocap->isEnabled() && mocap->objectName()=="0x1c1" && none && !none->isEnabled() &&
                        index(none)==index(mocap)+1 && hidden && index(hidden)>index(none) && !stop;
                    report(verdict(ok)+name+QString(" mocap: start=%1 enabled=%2 objectName=%3 noSixense=%4 enabled=%5 idx=%6/%7 hiddenIdx=%8 stop=%9")
                        .arg(mocap!=nullptr).arg(mocap?mocap->isEnabled():false).arg(mocap?mocap->objectName():QString())
                        .arg(none!=nullptr).arg(none?none->isEnabled():false).arg(index(mocap)).arg(index(none)).arg(index(hidden)).arg(stop));
                }else{
                    report(verdict(!mocap && !none && !stop)+name+QString(" mocap absent on transform row: start=%1 noSixense=%2 stop=%3").arg(mocap!=nullptr).arg(none!=nullptr).arg(stop));
                }
            }
            // 4. Constraints submenu only when a selected DAG is constrained.
            {
                auto c=find(m,"Constraints");
                auto preset=find(m,"Create Preset");
                auto create=find(m,"Create Animation Set");
                QString sub;if(c && c->menu())sub=menuText(c->menu(),1);
                if(kind=="constrained"){
                    bool ok=c && c->menu() && sub=="Remove Constraints / Bake Constraints" && index(c)>index(preset) && (!create || index(c)<index(create));
                    report(verdict(ok)+name+QString(" constraints present: present=%1 sub={%2} idx=%3 presetIdx=%4 createIdx=%5")
                        .arg(c!=nullptr).arg(sub).arg(index(c)).arg(index(preset)).arg(index(create)));
                    constrainedOk=ok;
                }else{
                    // contextmenuevent.cpp:513-538 walks every selected control
                    // record, so a set row shows Constraints whenever any DAG of
                    // the set is already constrained.
                    int held=0;
                    if(setRow)for(const auto &dagId:scriptDags()){
                        auto guid=QByteArray::fromHex(dagId.toLatin1());
                        if(guid.size()==16 && QtScriptHasConstraint(QtScriptDagById(s.film,guid.constData())))++held;
                    }
                    const bool want=held>0;
                    const bool ok=want?(c && c->menu() && sub=="Remove Constraints / Bake Constraints"):!c;
                    report(verdict(ok)+name+QString(" constraints %1: present=%2 sub={%3} constrainedDags=%4")
                        .arg(want?"present (set holds constrained DAGs)":"absent (unconstrained)").arg(c!=nullptr).arg(sub).arg(held));
                }
            }
            (void)boneRow;
        };
        // Open the sets-tree context menu exactly like the editor does
        // (customContextMenuRequested -> setMenu), dump it, close it.
        auto open=[&](QTreeWidgetItem *row,QString name,QString kind){
            if(!row){report("FAIL "+name+": row not found");return;}
            for(auto p=row->parent();p;p=p->parent())p->setExpanded(true);
            sets->clearSelection();sets->setCurrentItem(row);row->setSelected(true);
            sets->scrollToItem(row);
            auto point=sets->visualItemRect(row).center();
            if(sets->itemAt(point)!=row){report(QString("FAIL %1: itemAt mismatch at %2,%3").arg(name).arg(point.x()).arg(point.y()));return;}
            auto alive=std::make_shared<bool>(true);auto seen=std::make_shared<bool>(false);
            auto tries=std::make_shared<int>(0);
            auto tick=std::make_shared<std::function<void()>>();
            *tick=[this,alive,seen,tries,tick,name,kind,report,&analyze]{
                if(!*alive)return;
                if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){*seen=true;analyze(name,kind,m);m->close();return;}
                if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){report("FAIL "+name+" unexpected dialog: "+d->windowTitle());d->reject();return;}
                if(++*tries<40)QTimer::singleShot(50,this,*tick);
            };
            QTimer::singleShot(50,this,*tick);
            setMenu(point);
            *alive=false;
            if(!*seen)report("FAIL "+name+": context menu did not open");
        };
        auto rowFor=[&](QString text)->QTreeWidgetItem*{
            for(QTreeWidgetItemIterator it(sets);*it;++it)if(!objectId(*it).isEmpty() && (*it)->text(0)==text)return *it;
            for(QTreeWidgetItemIterator it(sets);*it;++it)if(!objectId(*it).isEmpty() && (*it)->text(0).startsWith(text,Qt::CaseInsensitive))return *it;
            return nullptr;
        };
        auto boneRows=[&](QTreeWidgetItem *set){
            QList<QTreeWidgetItem*> out;
            if(!set)return out;
            std::function<void(QTreeWidgetItem*)> walk=[&](QTreeWidgetItem *r){
                for(int i=0;i<r->childCount();++i){
                    auto c=r->child(i);
                    if(!objectId(c).isEmpty())continue;
                    auto key=c->data(0,Qt::UserRole+8).toString();
                    if(!c->isHidden() && !c->data(0,ComponentRole).isValid() && !c->data(0,SceneTree::GroupRole).toBool() &&
                       controlLabels.contains(key) && transforms.contains(key) && transforms.value(key).bone>=0)out<<c;
                    walk(c);
                }
            };
            walk(set);
            return out;
        };
        auto findBone=[&](){
            QTreeWidgetItem *row=nullptr;
            for(QTreeWidgetItemIterator it(sets);*it && !row;++it)
                if((*it)->data(0,Qt::UserRole+8).toString()==boneKey && !(*it)->data(0,ComponentRole).isValid())row=*it;
            if(!row)for(auto r:boneRows(rowFor("scout1")))if(r->text(0)==boneLabel){row=r;break;}
            return row;
        };
        auto constrained=[&](QTreeWidgetItem *row)->QString{
            if(!row)return "row missing";
            sets->clearSelection();sets->setCurrentItem(row);row->setSelected(true);
            auto ids=scriptDags();
            if(ids.size()!=1)return QString("dags=%1").arg(ids.size());
            auto guid=QByteArray::fromHex(ids.first().toLatin1());
            auto dag=QtScriptDagById(s.film,guid.constData());
            return QString("dag=%1 constrained=%2").arg(dag!=nullptr).arg(dag && QtScriptHasConstraint(dag));
        };
        auto outputTail=[&]{QString t;if(scripts)for(auto e:scripts->findChildren<QPlainTextEdit*>())if(e->isReadOnly())t=e->toPlainText().right(1500);return t.replace(QChar(10),QString(" | "));};
        if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){report("FAIL stray modal at phase "+QString::number(phase)+": "+d->windowTitle());d->reject();}
        if(phase==0){
            pause();
            auto scout=rowFor("scout1"),camera=rowFor("camera1");
            auto bones=boneRows(scout);
            QTreeWidgetItem *bone=nullptr;
            for(auto r:bones)if(r->text(0).contains("head",Qt::CaseInsensitive)){bone=r;break;}
            if(!bone && !bones.isEmpty())bone=bones.first();
            report(QString("INFO rows: scout1=%1 (model=%2) camera1=%3 bones=%4 bone=%5 key=%6")
                .arg(scout?scout->text(0):QString("-")).arg(scout && models.contains(scout->data(0,Qt::UserRole).toInt()))
                .arg(camera?camera->text(0):QString("-")).arg(bones.size()).arg(bone?bone->text(0):QString("-"))
                .arg(bone?bone->data(0,Qt::UserRole+8).toString():QString()));
            open(scout,"scout1 set menu","scout1");
            open(camera,"camera1 set menu","camera1");
            open(bone,"scout1 transform menu","bone");
            phase=1;return true;
        }
        if(phase==1){
            // Constrain one scout1 bone to another with the stock point
            // constraint script, so the Constraints submenu has to appear.
            auto bones=boneRows(rowFor("scout1"));
            QTreeWidgetItem *target=nullptr,*slave=nullptr;
            for(auto r:bones)if(r->text(0).contains("head",Qt::CaseInsensitive)){slave=r;break;}
            for(auto r:bones)if(r!=slave && r->text(0).contains("hand",Qt::CaseInsensitive)){target=r;break;}
            if(!slave && !bones.isEmpty())slave=bones.first();
            if(!target)for(auto r:bones)if(r!=slave){target=r;break;}
            const QString path=QDir::cleanPath(QCoreApplication::applicationDirPath()+"/platform/scripts/sfm/dag/multi/constraint_point.py");
            if(!slave || !target || !QFileInfo::exists(path)){
                report(QString("SKIP constraint phase: slave=%1 target=%2 script=%3 %4").arg(slave!=nullptr).arg(target!=nullptr).arg(QFileInfo::exists(path)).arg(path));
                phase=5;return true;
            }
            for(auto r:{target,slave})for(auto p=r->parent();p;p=p->parent())p->setExpanded(true);
            sets->clearSelection();
            target->setSelected(true);slave->setSelected(true);
            sets->setCurrentItem(slave,0,QItemSelectionModel::NoUpdate);
            auto dags=scriptDags();
            boneKey=slave->data(0,Qt::UserRole+8).toString();boneLabel=slave->text(0);
            undo0=undoClipAction->text();film0=s.film;
            report(QString("INFO constraint setup: target=%1 slave=%2 dags=%3 undo=%4").arg(target->text(0),slave->text(0)).arg(dags.size()).arg(undo0));
            if(dags.size()!=2){report("SKIP constraint phase: selection did not give two DAGs");phase=5;return true;}
            // Reject any modal the script raises instead of hanging.
            auto alive=std::make_shared<bool>(true);
            auto guard=std::make_shared<std::function<void()>>();
            *guard=[this,alive,guard,report]{
                if(!*alive)return;
                if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){report("FAIL constraint script modal: "+d->windowTitle());d->reject();}
                QTimer::singleShot(100,this,*guard);
            };
            QTimer::singleShot(100,this,*guard);
            executeMenuScript(path);
            *alive=false;
            clock.start();phase=2;return true;
        }
        if(phase==2){
            if((scriptRunning || !deferredScript.isEmpty() || s.film==film0) && clock.elapsed()<8000)return true;
            const QString undo1=undoClipAction->text();
            report(QString("INFO after constraint script: reloaded=%1 waited=%2ms undo=%3").arg(s.film!=film0).arg(clock.elapsed()).arg(undo1));
            auto row=findBone();
            auto state=constrained(row);
            report(verdict(state.endsWith("constrained=1"))+"constraint applied to "+boneLabel+": "+state+(state.endsWith("constrained=1")?QString():" output: "+outputTail()));
            open(row,"constrained transform menu","constrained");
            if(undo1!=undo0){undoClipAction->trigger();film0=s.film;clock.restart();phase=3;return true;}
            report("SKIP undo check: the constraint script added no undo step");
            phase=5;return true;
        }
        if(phase==3){
            if((s.film==film0) && clock.elapsed()<8000)return true;
            report(QString("INFO after undo: reloaded=%1 waited=%2ms undo=%3").arg(s.film!=film0).arg(clock.elapsed()).arg(undoClipAction->text()));
            auto row=findBone();
            auto state=constrained(row);
            report(verdict(state.endsWith("constrained=0"))+"constraint removed by undo on "+boneLabel+": "+state+" undoRestored="+QString::number(undoClipAction->text()==undo0));
            open(row,"undone transform menu","undone");
            phase=5;return true;
        }
        if(phase==5){
            auto popup=QApplication::activePopupWidget();auto modal=QApplication::activeModalWidget();
            report(verdict(!popup && !modal)+QString("no popup/modal left open: popup=%1 modal=%2").arg(popup?popup->metaObject()->className():"none").arg(modal?modal->windowTitle():QString("none")));
            if(popup)popup->close();
            if(auto d=qobject_cast<QDialog*>(modal))d->reject();
            report("DONE");
            return false;
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round285.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host285.lib').replace('qt_shell.obj','round285.obj').replace('sfm_widgets.dll','round285.dll').replace('sfm_widgets.map','round285.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round285.cpp > round285-build.log 2>&1 && link @round285.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round285.dll',dest)
  return True
 stage.modules=probe
 out=d/('round285-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST285']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH285']=width
 os.environ['PY285']=sys.executable
 fixture=Path(os.getenv('FRAME285',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','65']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round285.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
