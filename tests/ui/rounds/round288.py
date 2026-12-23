import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage288=0;
    static QString id288;
    static int depth288=0;
    auto path288=qEnvironmentVariable("SFM_TEST288");
    if(!path288.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path288+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe288(stage288,report))return false;
        ++stage288;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host288.lib")
 assert src.count('    window->tick();')==1
 Path('round288.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe288(int stage,std::function<void(QString)> report){
        // Round 288: per-shot convar apply on enter and restore on leave
        // (CMovieDoc::RunConCommands; movieConsole.shotChanged in movie.cpp / console_host.inl).
        static int phase=0;
        static QElapsedTimer clock;
        static QString base,aId,aName,oldUndo,shot0Id;
        static int aBegin=-1,aEnd=-1,bBegin=-1,bEnd=-1,conv0=-1,shots0=-1,splitAt=900;
        static void *oldFilm=nullptr;
        static const char *probeVar="sfm_soundpreloadtime";
        static const QString probeValue="7.5";
        const QString logPath=qEnvironmentVariable("SFM_TEST288");
        // Timer callbacks outlive this call: log through a by-value path.
        auto late=[logPath](QString text){QFile log(logPath+"/report.log");if(log.open(QIODevice::Append))log.write((text+QChar(10)).toUtf8());};
        // Dismiss any modal or popup left open so --silent never blocks.
        auto dismiss=[&](const QString &where){
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){report("MODAL "+where+": popup "+m->title());m->close();}
            if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                QString text;if(auto box=qobject_cast<QMessageBox*>(d))text=box->text();
                report("MODAL "+where+": dialog "+d->windowTitle()+" "+text);d->reject();
            }
            if(auto w=QApplication::activeModalWidget())if(!qobject_cast<QDialog*>(w)){report("MODAL "+where+": widget "+w->windowTitle());w->close();}
        };
        // Reject a modal opened synchronously inside an action (e.g. the blade's QMessageBox::warning).
        auto guardModal=[this,late](QString name){
            auto tries=std::make_shared<int>(0);
            auto tick=std::make_shared<std::function<void()>>();
            *tick=[=]{
                if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){late("UNEXPECTED POPUP "+name+": "+m->title());m->close();return;}
                if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                    QString text;if(auto box=qobject_cast<QMessageBox*>(d))text=box->text();
                    late("UNEXPECTED MODAL "+name+": "+d->windowTitle()+" "+text);d->reject();return;
                }
                if(++*tries<60)QTimer::singleShot(50,this,*tick);
            };
            QTimer::singleShot(50,this,*tick);
        };
        // Returns true once at least minMs passed and either done or maxMs passed.
        auto waited=[&](int minMs,int maxMs,bool done)->bool{
            if(!clock.isValid())clock.start();
            const qint64 e=clock.elapsed();
            if(e<minMs || (!done && e<maxMs))return false;
            clock.invalidate();return true;
        };
        auto undoText=[&]()->QString{refreshEditMenu();return undoClipAction?undoClipAction->text():QString();};
        auto changed=[&]{return s.film!=oldFilm || undoText()!=oldUndo;};
        auto mark=[&]{oldFilm=s.film;oldUndo=undoText();};
        auto steps=[&]{auto &j=ClipHistory::journal;return QString("hist=%1/%2 back=%3 fwd=%4 open=%5").arg(history.index()).arg(history.count())
            .arg(j.back.size()).arg(j.forward.size()).arg(openRequested?1:0);};
        // Editor-side bridge to the engine ICvar: ConsoleService::complete (console_host.inl).
        auto readVar=[&](const char *name)->QString{
            if(!consoleService.complete)return QString("<no console service>");
            struct R{QByteArray n;QString v;bool found=false;};
            R r;r.n=name;
            consoleService.complete(name,[](void *ctx,const char *n,const char *v,const char *){
                auto r=static_cast<R*>(ctx);
                if(!r->found && n && !_stricmp(n,r->n.constData())){r->found=true;r->v=v?QString::fromLocal8Bit(v):QString("<command>");}
            },&r);
            return r.found?r.v:QString("<missing>");
        };
        auto same=[](const QString &v,const QString &want){bool a=false,b=false;const double x=v.toDouble(&a),y=want.toDouble(&b);return v==want || (a && b && x==y);};
        // Shot convars count through the element viewer reader (element_host.inl InspectElement).
        auto convCount=[&](int handle)->int{
            if(!inspectRead || handle<0)return -1;
            int conv=-1;
            inspectRead(handle,nullptr,0,[](void *ctx,const char *name,const char *,const char *,int,const void *,int count){
                if(name && !_stricmp(name,"convars"))*static_cast<int*>(ctx)=count;
            },&conv);
            return conv;
        };
        auto entries=[&](int handle,const char *array)->QString{
            QStringList list;
            if(inspectRead && handle>=0)inspectRead(handle,array,0,[](void *ctx,const char *,const char *,const char *value,int,const void *,int){
                static_cast<QStringList*>(ctx)->append(QString::fromLocal8Bit(value?value:""));
            },&list);
            return "["+list.join(" ; ")+"]";
        };
        auto shotList=[&](QVector<const Clip*> &out)->QString{
            out.clear();QStringList all;
            for(const auto &c:s.clips)if(!c.lane && c.end>c.begin)out<<&c;
            std::sort(out.begin(),out.end(),[](const Clip *a,const Clip *b){return a->begin<b->begin;});
            for(auto c:out)all<<QString("'%1'[%2,%3) id=%4 h=%5").arg(c->name).arg(c->begin).arg(c->end).arg(c->id).arg(c->elementHandle);
            return all.join(", ");
        };
        // Append one string to the current shot's string array through the element viewer edit path
        // (element_arrays.inl changeArray, ArrayOp::Append, label "Add Item"), as round 288.
        auto appendShot=[&](const char *array,const QByteArray &value)->QString{
            const int count=convCount(s.shotId);
            FieldData info={};
            if(!QtResizableArray(s.film,s.shotId,array,info) || !info.id)
                return QString("QtResizableArray refused '%1' on shot handle %2").arg(array).arg(s.shotId);
            if(count<0)return QString("attribute '%1' not listed on shot").arg(array);
            ArrayTarget target;
            target.owner=s.shotId;target.type=info.type;target.count=count;
            target.key.guid=QByteArray(static_cast<const char*>(info.id),16);
            target.key.name=QByteArray(array);target.key.index=-1;
            report(QString("INFO append %1 type=%2 owner=%3 count=%4 value='%5'").arg(array).arg(info.type).arg(QString::fromLatin1(info.owner?info.owner:"?")).arg(count).arg(QString::fromLocal8Bit(value)));
            return changeArray(target,ArrayOp::Append,tr("Add Item"),count+1,value);
        };
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto inA=[&]{return aBegin<=s.frame && s.frame<aEnd;};
        auto inB=[&]{return bBegin<=s.frame && s.frame<bEnd;};
        auto finish=[&]{
            dismiss("end");
            report(QString("CHECK no_modal_left: %1").arg(verdict(!QApplication::activeModalWidget() && !QApplication::activePopupWidget())));
            report("DONE");
            return false;
        };
        dismiss(QString("phase%1").arg(phase));

        // Phase 0: baseline, find the single shot, select it and park the head on the cut frame.
        if(phase==0){
            pause();
            if(timeline->mode)restoreMode(0);
            QVector<const Clip*> shots;
            const QString all=shotList(shots);
            shots0=shots.size();
            report(QString("INFO frame=%1 shot='%2' shotId=%3 count=%4 shots(%5): %6").arg(s.frame).arg(s.shot).arg(s.shotId).arg(s.count).arg(shots0).arg(all));
            report(QString("CHECK console_bridge: %1 submit=%2 complete=%3").arg(verdict(consoleService.submit && consoleService.complete))
                   .arg(int(consoleService.submit!=nullptr)).arg(int(consoleService.complete!=nullptr)));
            base=readVar(probeVar);
            report(QString("INFO baseline %1=%2 (expected 1)").arg(probeVar).arg(base));
            const Clip *target=nullptr;
            for(auto c:shots)if(c->begin<splitAt && splitAt<c->end){target=c;break;}
            if(!target){report(QString("CHECK split_target: FAIL no shot spans frame %1").arg(splitAt));return finish();}
            report(QString("CHECK split_target: %1 '%2' [%3,%4) (expect one shot 'Scout test' [0,1800))")
                   .arg(verdict(shots0==1)).arg(target->name).arg(target->begin).arg(target->end));
            shot0Id=target->id;
            timeline->setClipIds({shot0Id});
            seek(splitAt);
            phase=1;return true;
        }

        // Phase 1: Blade Clips (Clip Editor action BladeClips, Shift+B) with the head inside the selected shot.
        if(phase==1){
            if(!waited(500,500,true))return true;
            auto blade=timeline->clipBindings.actions.value(ClipBindings::Blade);
            if(timeline->clipIds!=QStringList{shot0Id})timeline->setClipIds({shot0Id});
            const QString before=steps();
            mark();
            statusBar()->clearMessage();
            guardModal("BLADE");
            if(blade && blade->isEnabled())blade->trigger();
            else timeline->runClipCommand(ClipBindings::Blade);
            report(QString("CHECK blade_issued: %1 action=%2 enabled=%3 frame=%4 selected=[%5] steps %6 -> %7 status='%8'")
                   .arg(verdict(openRequested || changed())).arg(blade?blade->objectName():QString("<none>")).arg(blade && blade->isEnabled())
                   .arg(s.frame).arg(timeline->clipIds.join(",")).arg(before,steps(),statusBar()->currentMessage()));
            phase=2;return true;
        }

        // Phase 2: after the reload there are two shots split at frame 900; head into shot 1.
        if(phase==2){
            if(!waited(1200,8000,changed()))return true;
            QVector<const Clip*> shots;
            const QString all=shotList(shots);
            const bool ok=shots.size()==2 && shots[0]->begin==0 && shots[0]->end==splitAt && shots[1]->begin==splitAt && shots[1]->end==1800;
            report(QString("CHECK blade_split: %1 shots(%2): %3 undo='%4' filmChanged=%5")
                   .arg(verdict(ok)).arg(shots.size()).arg(all).arg(undoText()).arg(int(s.film!=oldFilm)));
            if(shots.size()<2){
                report("CHECK shot_convar_apply_restore: SKIP blade did not produce two shots");
                // Undo only our own blade step, never an older fixture step.
                if(undoText().contains("Split Clips")){phase=9;mark();undoEdit();return true;}
                return finish();
            }
            aId=shots[0]->id;aName=shots[0]->name;aBegin=shots[0]->begin;aEnd=shots[0]->end;
            bBegin=shots[1]->begin;bEnd=shots[1]->end;
            seek(aBegin+(aEnd-aBegin)/2);
            phase=3;return true;
        }

        // Phase 3: in shot 1, add 'sfm_soundpreloadtime 7.5' to its convars.
        if(phase==3){
            if(!waited(1000,1000,true))return true;
            conv0=convCount(s.shotId);
            report(QString("INFO in shot 1: shot='%1' shotId=%2 frame=%3 inA=%4 convars=%5 %6 %7=%8")
                   .arg(s.shot).arg(s.shotId).arg(s.frame).arg(int(inA())).arg(conv0).arg(entries(s.shotId,"convars")).arg(probeVar).arg(readVar(probeVar)));
            if(!inA()){report("CHECK add_shot_convar_call: FAIL head is not in shot 1");phase=9;mark();undoEdit();return true;}
            mark();
            guardModal("ADD_CONVAR");
            const QString error=appendShot("convars",QByteArray(probeVar)+" "+probeValue.toLatin1());
            report(QString("CHECK add_shot_convar_call: %1 error='%2'").arg(verdict(error.isEmpty())).arg(error));
            if(!error.isEmpty()){phase=9;mark();undoEdit();return true;}
            phase=4;return true;
        }

        // Phase 4: stored; then move the head to another frame of shot 1.
        if(phase==4){
            if(!waited(1200,5000,changed()))return true;
            const int conv=convCount(s.shotId);
            const QString list=entries(s.shotId,"convars");
            report(QString("CHECK shot_convar_stored: %1 convars %2->%3 %4 undo='%5' filmChanged=%6 shot='%7'")
                   .arg(verdict(conv==conv0+1 && list.contains(QString(probeVar)+" "+probeValue))).arg(conv0).arg(conv).arg(list)
                   .arg(undoText()).arg(int(s.film!=oldFilm)).arg(s.shot));
            seek(aBegin+(aEnd-aBegin)/4);
            phase=5;return true;
        }

        // Phase 5: head in shot 1 -> 7.5; then into shot 2.
        if(phase==5){
            if(!waited(1500,1500,true))return true;
            const QString v=readVar(probeVar);
            report(QString("CHECK apply_in_shot1: %1 frame=%2 shot='%3' %4=%5 expected %6")
                   .arg(verdict(inA() && same(v,probeValue))).arg(s.frame).arg(s.shot).arg(probeVar).arg(v).arg(probeValue));
            seek(bBegin+(bEnd-bBegin)/2);
            phase=6;return true;
        }

        // Phase 6: head in shot 2 -> restored to baseline; then back into shot 1.
        if(phase==6){
            if(!waited(1500,1500,true))return true;
            const QString v=readVar(probeVar);
            report(QString("CHECK restore_in_shot2: %1 frame=%2 shot='%3' %4=%5 expected baseline %6 (retail default 1)")
                   .arg(verdict(inB() && same(v,base))).arg(s.frame).arg(s.shot).arg(probeVar).arg(v).arg(base));
            seek(aBegin+(aEnd-aBegin)/2);
            phase=7;return true;
        }

        // Phase 7: head back in shot 1 -> 7.5 again; then undo the convar edit.
        if(phase==7){
            if(!waited(1500,1500,true))return true;
            const QString v=readVar(probeVar);
            report(QString("CHECK reapply_in_shot1: %1 frame=%2 shot='%3' %4=%5 expected %6")
                   .arg(verdict(inA() && same(v,probeValue))).arg(s.frame).arg(s.shot).arg(probeVar).arg(v).arg(probeValue));
            mark();
            guardModal("UNDO_CONVAR");
            undoEdit();
            phase=8;return true;
        }

        // Phase 8: convar edit undone (value back to baseline in shot 1); then undo the blade.
        if(phase==8){
            if(!waited(1200,5000,changed()))return true;
            int handle=-1;for(const auto &c:s.clips)if(!c.lane && c.id==aId && c.elementHandle>=0)handle=c.elementHandle;
            if(handle<0 && inA())handle=s.shotId;
            const int conv=convCount(handle);
            const QString v=readVar(probeVar);
            if(conv0>=0)report(QString("CHECK undo_convar: %1 undo now='%2' shot1 handle=%3 convars=%4 (orig %5) shot='%6' %7=%8 (baseline %9)")
                   .arg(verdict(conv==conv0 && same(v,base))).arg(undoText()).arg(handle).arg(conv).arg(conv0).arg(s.shot).arg(probeVar).arg(v).arg(base));
            mark();
            guardModal("UNDO_BLADE");
            undoEdit();
            phase=9;return true;
        }

        // Phase 9: blade undone, one shot [0,1800) again.
        if(phase==9){
            if(!waited(1200,8000,changed()))return true;
            QVector<const Clip*> shots;
            const QString all=shotList(shots);
            const bool ok=shots.size()==shots0 && shots.size()==1 && shots[0]->begin==0 && shots[0]->end==1800;
            report(QString("CHECK undo_blade: %1 shots(%2): %3 undo now='%4' %5=%6 (baseline %7) %8")
                   .arg(verdict(ok)).arg(shots.size()).arg(all).arg(undoText()).arg(probeVar).arg(readVar(probeVar)).arg(base).arg(steps()));
            return finish();
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round288.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host288.lib').replace('qt_shell.obj','round288.obj').replace('sfm_widgets.dll','round288.dll').replace('sfm_widgets.map','round288.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round288.cpp > round288-build.log 2>&1 && link @round288.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round288.dll',dest)
  return True
 stage.modules=probe
 out=d/('round288-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST288']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH288']=width
 os.environ['PY288']=sys.executable
 fixture=Path(os.getenv('FRAME288',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','65']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round288.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
