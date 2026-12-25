import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage284=0;
    static QString id284;
    static int depth284=0;
    auto path284=qEnvironmentVariable("SFM_TEST284");
    if(!path284.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path284+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe284(stage284,report))return false;
        ++stage284;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host284.lib")
 assert src.count('    window->tick();')==1
 Path('round284.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe284(int stage,std::function<void(QString)> report){
        static int phase=0;
        static QElapsedTimer clock;
        static QString base,aName,bName,oldUndo;
        static int aBegin=-1,aEnd=-1,bBegin=-1,bEnd=-1,conv0=-1,cmd0=-1,echo0=-1;
        static void *oldFilm=nullptr;
        static const char *probeVar="sfm_soundpreloadtime";
        static const QString probeValue="7.5",marker="probe284_shot_command";
        // Dismiss any modal or popup left open so --silent never blocks.
        auto dismiss=[&](const QString &where){
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){report("MODAL "+where+": popup "+m->title());m->close();}
            if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){report("MODAL "+where+": dialog "+d->windowTitle());d->reject();}
            if(auto w=QApplication::activeModalWidget())if(!qobject_cast<QDialog*>(w)){report("MODAL "+where+": widget "+w->windowTitle());w->close();}
        };
        // Returns true once at least minMs passed and either done or maxMs passed.
        auto waited=[&](int minMs,int maxMs,bool done)->bool{
            if(!clock.isValid())clock.start();
            const qint64 e=clock.elapsed();
            if(e<minMs || (!done && e<maxMs))return false;
            clock.invalidate();return true;
        };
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
        auto consoleText=[&]()->QString{
            if(consoleFlush)consoleFlush();
            return console && console->output?console->output->toPlainText():QString();
        };
        auto afterMarker=[&](const QString &mark,int lines)->QString{
            const QString t=consoleText();
            const int i=t.lastIndexOf(mark);
            if(i<0)return QString("<marker not found>");
            QStringList out;
            for(const auto &x:t.mid(i).split(QChar(10))){
                if(x.trimmed().isEmpty())continue;
                out<<x.trimmed();
                if(out.size()>=lines)break;
            }
            return out.join(" | ");
        };
        auto echoCount=[&]()->int{
            int n=0;
            for(const auto &x:consoleText().split(QChar(10)))if(x.trimmed()==marker)++n;
            return n;
        };
        // Shot attribute counts through the element viewer reader (element_host.inl InspectElement).
        auto counts=[&](int handle,int &conv,int &cmd){
            conv=cmd=-1;
            if(!inspectRead || handle<0)return;
            struct C{int conv=-1,cmd=-1;};
            C c;
            inspectRead(handle,nullptr,0,[](void *ctx,const char *name,const char *,const char *,int,const void *,int count){
                auto c=static_cast<C*>(ctx);if(!name)return;
                if(!_stricmp(name,"convars"))c->conv=count;
                if(!_stricmp(name,"concommands"))c->cmd=count;
            },&c);
            conv=c.conv;cmd=c.cmd;
        };
        auto entries=[&](int handle,const char *array)->QString{
            QStringList list;
            if(inspectRead && handle>=0)inspectRead(handle,array,0,[](void *ctx,const char *,const char *,const char *value,int,const void *,int){
                static_cast<QStringList*>(ctx)->append(QString::fromLocal8Bit(value?value:""));
            },&list);
            return "["+list.join(" ; ")+"]";
        };
        // Append one string to a shot string array through the element viewer edit path
        // (element_arrays.inl changeArray, ArrayOp::Append, label "Add Item").
        auto appendShot=[&](const char *array,const QByteArray &value)->QString{
            int conv=-1,cmd=-1;counts(s.shotId,conv,cmd);
            const int count=!_stricmp(array,"convars")?conv:cmd;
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
        auto seekShot=[&](int begin,int end){seek(begin+qMax(0,(end-begin)/2));};
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        dismiss(QString("phase%1").arg(phase));
        if(phase==0){
            pause();
            QStringList all;
            const Clip *a=nullptr,*b=nullptr;
            for(const auto &c:s.clips)if(!c.lane && c.end>c.begin){
                all<<QString("%1[%2,%3) h=%4").arg(c.name).arg(c.begin).arg(c.end).arg(c.elementHandle);
                if(c.begin<=s.frame && s.frame<c.end)a=&c;
            }
            if(!a)for(const auto &c:s.clips)if(!c.lane && c.end>c.begin){a=&c;break;}
            if(a){
                for(const auto &c:s.clips)if(!c.lane && c.end>c.begin && &c!=a && c.begin>=a->end && (!b || c.begin<b->begin))b=&c;
                if(!b)for(const auto &c:s.clips)if(!c.lane && c.end>c.begin && &c!=a){b=&c;break;}
            }
            if(a){aName=a->name;aBegin=a->begin;aEnd=a->end;}
            if(b){bName=b->name;bBegin=b->begin;bEnd=b->end;}
            report(QString("INFO frame=%1 shot='%2' shotId=%3 shots: %4").arg(s.frame).arg(s.shot).arg(s.shotId).arg(all.join(", ")));
            report(QString("INFO target A='%1' [%2,%3) other B='%4' [%5,%6)").arg(aName).arg(aBegin).arg(aEnd).arg(bName).arg(bBegin).arg(bEnd));
            report(QString("CHECK console_bridge: %1 submit=%2 complete=%3 flush=%4").arg(verdict(consoleService.submit && consoleService.complete))
                   .arg(int(consoleService.submit!=nullptr)).arg(int(consoleService.complete!=nullptr)).arg(int(consoleFlush!=nullptr)));
            QStringList reg;bool allFound=true;
            for(auto n:{"sfm_diagnostics","sfm_printDependencies","sfm_watchfile_add","sfm_soundpreloadtime","sfm_preloadmodels","sfm_prefetchsounds","sfm_drawstereofrustrum","ifm_snapanimtime"}){
                QString v=readVar(n);if(v.startsWith("<missing")||v.startsWith("<no "))allFound=false;
                reg<<QString("%1=%2").arg(n).arg(v);
            }
            report("CHECK registered_entries: "+verdict(allFound)+" "+reg.join(", "));
            base=readVar(probeVar);
            report(QString("INFO baseline %1=%2").arg(probeVar).arg(base));
            if(aBegin<0){report("CHECK shots_found: FAIL no shot clips");phase=6;return true;}
            report(QString("CHECK shots_found: %1 A='%2' B='%3'").arg(verdict(bBegin>=0)).arg(aName).arg(bName.isEmpty()?QString("<none>"):bName));
            seekShot(aBegin,aEnd);phase=1;return true;
        }
        if(phase==1){
            if(!waited(1000,1000,true))return true;
            counts(s.shotId,conv0,cmd0);
            report(QString("INFO in A: shot='%1' shotId=%2 frame=%3 convars=%4 %5 concommands=%6 %7")
                   .arg(s.shot).arg(s.shotId).arg(s.frame).arg(conv0).arg(entries(s.shotId,"convars")).arg(cmd0).arg(entries(s.shotId,"concommands")));
            report(QString("INFO in A before edit %1=%2 (baseline %3)").arg(probeVar).arg(readVar(probeVar)).arg(base));
            oldFilm=s.film;oldUndo=undoClipAction?undoClipAction->text():QString();
            const QString error=appendShot("convars",QByteArray(probeVar)+" "+probeValue.toLatin1());
            report(QString("CHECK add_shot_convar_call: %1 error='%2'").arg(verdict(error.isEmpty())).arg(error));
            phase=2;return true;
        }
        if(phase==2){
            if(!waited(1200,5000,s.film!=oldFilm || (undoClipAction && undoClipAction->text()!=oldUndo)))return true;
            int conv=-1,cmd=-1;counts(s.shotId,conv,cmd);
            const QString list=entries(s.shotId,"convars");
            report(QString("CHECK shot_convar_stored: %1 convars %2->%3 %4 undo='%5' filmChanged=%6 shot='%7'")
                   .arg(verdict(conv==conv0+1 && list.contains(QString(probeVar)+" "+probeValue))).arg(conv0).arg(conv).arg(list)
                   .arg(undoClipAction?undoClipAction->text():QString()).arg(int(s.film!=oldFilm)).arg(s.shot));
            oldFilm=s.film;oldUndo=undoClipAction?undoClipAction->text():QString();
            const QString error=appendShot("concommands",QByteArray("echo ")+marker.toLatin1());
            report(QString("CHECK add_shot_concommand_call: %1 error='%2'").arg(verdict(error.isEmpty())).arg(error));
            phase=3;return true;
        }
        if(phase==3){
            if(!waited(1200,5000,s.film!=oldFilm || (undoClipAction && undoClipAction->text()!=oldUndo)))return true;
            int conv=-1,cmd=-1;counts(s.shotId,conv,cmd);
            const QString list=entries(s.shotId,"concommands");
            report(QString("CHECK shot_concommand_stored: %1 concommands %2->%3 %4 undo='%5'")
                   .arg(verdict(cmd==cmd0+1 && list.contains("echo "+marker))).arg(cmd0).arg(cmd).arg(list).arg(undoClipAction?undoClipAction->text():QString()));
            const QString v=readVar(probeVar);
            report(QString("INFO in A after edits (reload may or may not reapply) %1=%2 shot='%3'").arg(probeVar).arg(v).arg(s.shot));
            echo0=echoCount();
            report(QString("INFO echo lines so far=%1").arg(echo0));
            if(bBegin<0){report("CHECK shot_restore_on_leave: SKIP only one shot; leaving into a gap stalls the probe hook (shotId==-1)");phase=6;return true;}
            seekShot(bBegin,bEnd);phase=4;return true;
        }
        if(phase==4){
            if(!waited(1500,1500,true))return true;
            const QString v=readVar(probeVar);
            report(QString("CHECK shot_restore_on_leave: %1 in B shot='%2' %3=%4 expected baseline %5").arg(verdict(v==base)).arg(s.shot).arg(probeVar).arg(v).arg(base));
            echo0=echoCount();
            seekShot(aBegin,aEnd);phase=5;return true;
        }
        if(phase==5){
            if(!waited(1500,1500,true))return true;
            const QString v=readVar(probeVar);
            report(QString("CHECK shot_convar_apply_on_enter: %1 in A shot='%2' %3=%4 expected %5").arg(verdict(v==probeValue || v.toDouble()==probeValue.toDouble())).arg(s.shot).arg(probeVar).arg(v).arg(probeValue));
            const int n=echoCount();
            report(QString("CHECK shot_concommand_runs_on_enter: %1 echo lines %2->%3 tail=%4").arg(verdict(n>echo0)).arg(echo0).arg(n).arg(afterMarker(marker,2)));
            seekShot(bBegin,bEnd);phase=6;return true;
        }
        if(phase==6){
            if(!waited(1500,1500,true))return true;
            if(bBegin>=0){
                const QString v=readVar(probeVar);
                report(QString("CHECK shot_restore_on_leave_again: %1 shot='%2' %3=%4 expected baseline %5").arg(verdict(v==base)).arg(s.shot).arg(probeVar).arg(v).arg(base));
            }
            if(consoleService.submit)consoleService.submit("sfm_diagnostics");
            else report("CHECK sfm_diagnostics: FAIL no submit bridge");
            phase=7;return true;
        }
        if(phase==7){
            if(!waited(1500,1500,true))return true;
            const QString out=afterMarker("> sfm_diagnostics",14);
            report(QString("CHECK sfm_diagnostics: %1 first lines: %2").arg(verdict(out.contains("DIAGNOSTICS Source Filmmaker") && out.contains("Executable"))).arg(out));
            const QString full=afterMarker("> sfm_diagnostics",60);
            const int m=full.indexOf("map: ");
            report("INFO diagnostics map line: "+(m<0?QString("<none>"):full.mid(m).section(" | ",0,0))+" ; tail has 'No Steam Connection.'="+QString::number(full.contains("No Steam Connection.")));
            if(consoleService.submit)consoleService.submit("sfm_printDependencies");
            else report("CHECK sfm_printDependencies: FAIL no submit bridge");
            phase=8;return true;
        }
        if(phase==8){
            if(!waited(1500,1500,true))return true;
            const QString out=afterMarker("> sfm_printDependencies",12);
            const QString full=afterMarker("> sfm_printDependencies",400);
            QStringList heads;for(const auto &x:full.split(" | "))if(x.startsWith("# "))heads<<x;
            report(QString("CHECK sfm_printDependencies: %1 headers=%2 first lines: %3").arg(verdict(heads.size()==7 && heads.first().endsWith("maps:"))).arg(heads.join(" ; ")).arg(out));
            oldFilm=s.film;oldUndo=undoClipAction?undoClipAction->text():QString();
            if(undoClipAction)undoClipAction->trigger();
            phase=9;return true;
        }
        if(phase==9){
            if(!waited(1200,5000,s.film!=oldFilm || (undoClipAction && undoClipAction->text()!=oldUndo)))return true;
            int convA=-1,cmdA=-1;
            // The edited shot may not be current; look it up by name for the counts.
            int handle=-1;for(const auto &c:s.clips)if(!c.lane && c.name==aName && c.elementHandle>=0)handle=c.elementHandle;
            if(handle<0 && s.shot==aName)handle=s.shotId;
            counts(handle,convA,cmdA);
            report(QString("CHECK undo_concommand: %1 undo now='%2' A handle=%3 concommands=%4 (orig %5) convars=%6 (orig %7)")
                   .arg(handle<0?QString("SKIP(no handle)"):verdict(cmdA==cmd0)).arg(undoClipAction?undoClipAction->text():QString()).arg(handle).arg(cmdA).arg(cmd0).arg(convA).arg(conv0));
            oldFilm=s.film;oldUndo=undoClipAction?undoClipAction->text():QString();
            if(undoClipAction)undoClipAction->trigger();
            phase=10;return true;
        }
        if(phase==10){
            if(!waited(1200,5000,s.film!=oldFilm || (undoClipAction && undoClipAction->text()!=oldUndo)))return true;
            int convA=-1,cmdA=-1;
            int handle=-1;for(const auto &c:s.clips)if(!c.lane && c.name==aName && c.elementHandle>=0)handle=c.elementHandle;
            if(handle<0 && s.shot==aName)handle=s.shotId;
            counts(handle,convA,cmdA);
            const QString v=readVar(probeVar);
            report(QString("CHECK undo_convar: %1 undo now='%2' A handle=%3 convars=%4 (orig %5) shot='%6' %7=%8 (baseline %9)")
                   .arg(handle<0?QString("SKIP(no handle) value=")+verdict(v==base):verdict(convA==conv0 && v==base)).arg(undoClipAction?undoClipAction->text():QString()).arg(handle).arg(convA).arg(conv0)
                   .arg(s.shot).arg(probeVar).arg(v).arg(base));
            dismiss("end");
            report(QString("CHECK no_modal_left: %1").arg(verdict(!QApplication::activeModalWidget() && !QApplication::activePopupWidget())));
            report("DONE");
            return false;
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round284.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host284.lib').replace('qt_shell.obj','round284.obj').replace('sfm_widgets.dll','round284.dll').replace('sfm_widgets.map','round284.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round284.cpp > round284-build.log 2>&1 && link @round284.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round284.dll',dest)
  return True
 stage.modules=probe
 out=d/('round284-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST284']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH284']=width
 os.environ['PY284']=sys.executable
 fixture=Path(os.getenv('FRAME284',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','65']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round284.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
