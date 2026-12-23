import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
# Round 318 (64-final): the right-click menus of shots, sounds, effects or channel
# clips, the clip browser and the film track. Reads every submenu, checks that each
# command appears exactly once, then picks commands in the real popup and checks the
# edit and its undo. Uses mtt_heavy, which has many adjacent shots.
hook=r"""
    static int stage318=0;
    auto path318=qEnvironmentVariable("SFM_TEST318");
    // Removing the shot under the playhead leaves it in a gap, without a shot.
    if(!path318.isEmpty() && !window->openRequested && s.film && (stage318 || (window->shown==s.frame && s.shotId!=-1))){
        auto report=[&](QString text){QFile log(path318+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        if(!window->probe318(stage318,report))return false;
        ++stage318;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host318.lib")
 assert src.count('    window->tick();')==1
 Path('round318.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe318(int stage,std::function<void(QString)> report){
        // Every structural edit reloads the session into a new Editor, so done
        // gets the current one and must not capture this.
        struct Pick {QString name,target;QStringList path;std::function<bool(Editor&)> done;};
        static int phase=0,at=0,rows=0,missing=0;
        static bool pending=false,record=false,undoing=false;
        static QPointer<QMenu> last;static QTimer *watch=nullptr;
        static QStringList want,leaves;static QMap<QString,bool> tree;
        static QElapsedTimer clock;static QList<Pick> picks;
        static QString first,second,sound,aux,state;static int auxLane=-1,auxAt=-1,head=0,films=0;
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto t=timeline;
        auto clipOf=[](const QString &id)->const Clip*{int i=-1;for(int k=0;k<s.clips.size();++k)if(s.clips[k].id==id)i=k;return i<0?nullptr:&s.clips.at(i);};
        auto filmIds=[]{
            QList<const Clip*> list;for(const auto &c:s.clips)if(!c.lane)list<<&c;
            std::sort(list.begin(),list.end(),[](const Clip *a,const Clip *b){return a->begin<b->begin;});
            QStringList ids;for(auto c:list)ids<<c->id;return ids;
        };
        // Everything the picked commands can change, to compare after undo.
        auto snapshot=[&]{
            QStringList out;
            for(const auto &c:s.clips)out<<QString("%1/%2/%3/%4/%5/%6").arg(c.id).arg(c.lane).arg(c.begin).arg(c.end).arg(int(c.state.muted)).arg(int(c.state.trackMuted));
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)for(const auto &c:it->elements)out<<c.id+"/"+QString::number(int(c.state.muted));
            out.sort();return out.join(" ");
        };
        static auto caption=[](const QAction *a){return a->text().section(QChar(9),0,0).replace("&&","&");};
        if(!watch){
            watch=new QTimer(QCoreApplication::instance());watch->setInterval(30);
            QObject::connect(watch,&QTimer::timeout,watch,[]{
                auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget());
                if(!m || m==last)return;
                last=m;
                if(record){
                    record=false;tree.clear();leaves.clear();rows=0;
                    std::function<void(QMenu*,QString)> read=[&](QMenu *menu,QString prefix){
                        for(auto a:menu->actions()){
                            if(a->isSeparator())continue;
                            if(prefix.isEmpty())++rows;
                            const auto path=prefix+caption(a);
                            tree[path]=a->isEnabled();
                            if(a->menu())read(a->menu(),path+" > ");else leaves<<path;
                        }
                    };
                    read(m,{});
                    static int shots=0;
                    m->grab().save(qEnvironmentVariable("SFM_TEST318")+QString("/menu%1.png").arg(++shots));
                }
                if(want.isEmpty()){m->close();return;}
                for(auto a:m->actions())if(!a->isSeparator() && caption(a)==want.first() && a->isEnabled()){
                    want.removeFirst();
                    m->setActiveAction(a);
                    if(!a->menu()){
                        QKeyEvent key(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);
                        QCoreApplication::sendEvent(m,&key);
                    }
                    return;
                }
                ++missing;want.clear();m->close();
            });
            watch->start();
        }
        // The popup runs its own event loop, so open it from a fresh turn.
        auto open=[&](QString target,QStringList path){
            want=path;record=path.isEmpty();last=nullptr;missing=0;pending=true;
            QTimer::singleShot(150,QCoreApplication::instance(),[w=QPointer<Editor>(this),target]{
                if(w){
                    auto t=w->timeline;
                    const QPoint pos=t->mapToGlobal(QPoint(t->width()/2,t->height()/3));
                    if(target=="track")t->gapMenu(0,0,pos);
                    else if(target=="aux"){
                        // Rows of a shot's own tracks are only shown inside that shot.
                        if(!t->inClipLane(auxLane))t->enterShot(t->clipIndexOf(t->groupInfo(s.tracks.value(auxLane).groupKey).parent));
                        t->setClipIds({aux});t->auxClipMenu(auxLane,auxAt,pos);
                    }
                    else if(target=="browser"){t->setClipIds({first});w->browserOpenMenu(t->clipIndexOf(first),pos,{first});}
                    else{
                        const QString id=target=="sound"?sound:first;
                        t->setClipIds(target=="multi"?QStringList{first,second}:target=="mixed"?QStringList{sound,first}:QStringList{id});
                        t->clipMenu(t->clipIndexOf(id),pos);
                    }
                }
                pending=false;
            });
        };
        auto check=[&](QString name,int most,const QStringList &expected,const QStringList &absent={}){
            QStringList lost,extra,twice;QMap<QString,int> seen;
            for(const auto &p:expected)if(!tree.contains(p))lost<<p;
            for(const auto &p:absent)if(tree.contains(p))extra<<p;
            for(const auto &p:leaves)if(++seen[p.section(" > ",-1)]==2)twice<<p;
            report("INFO "+name+" ["+leaves.join(" | ")+"]");
            report(QString("CHECK %1: %2 rows=%3 (at most %4) commands=%5 missing=[%6] unexpected=[%7] repeated=[%8]")
                .arg(name,verdict(rows>5 && rows<=most && lost.isEmpty() && extra.isEmpty() && twice.isEmpty()))
                .arg(rows).arg(most).arg(leaves.size()).arg(lost.join(", "),extra.join(", "),twice.join(", ")));
        };
        auto under=[](const QString &menu,const QStringList &items){QStringList out;for(const auto &i:items)out<<menu+" > "+i;return out;};
        if(pending)return true;
        const QStringList basics={"Cut","Copy","Paste","Blade at Playhead","Show in Element Viewer"};
        const QStringList positions={"Stick In Position","Roll In Position","Stick Out Position","Roll Out Position",
            "Stick In Position Sequence","Roll In Position Sequence","Stick Out Position Sequence","Roll Out Position Sequence","Blade and Bake Offset"};
        const QStringList labels={"Set Clip Name","Set Clip Color","Set Clip Text","Set Time Scale","Bake Time Scale","Bake Time Scale Recursively",
            "Set Time Offset","Bake Time Offset","Set Clip Overlay Alpha","Set Clip Overlay","Set Fade Times"};
        const QStringList thumbs={"Re-create Thumbnail","Re-create Thumbnails Now"};
        const QStringList film=basics+QStringList{"Delete (Close Gap)","Duplicate"}+under("Trim",positions)+under("Clip Settings",labels+thumbs)+
            under("Insert & Arrange",{"Delete and Leave Gap","Replace with Black"})+
            under("Animation & Sound",{"Import Animations","Export Animation","Reattach To Model","Bake Static Transforms","Mute Sounds and Copy to Sequence"})+
            under("Cleanup",{"Trim Handles","Resample Logs","Remove Invisible Objects","Remove Muted Sounds","Remove Orphaned ChannelsClips","Remove Redundant Keys in Logs"})+
            under("Select",{"All Clips","Select Synched Clips Overlapping Shots","Select and Blade Synched Clips Overlapping Shots"})+
            under("Export & Session",{"Export Film Clips to File","Export Sounds to Final Cut Pro XML...","Add to Clip Bin","Add Particle to Load On Startup"})+
            QStringList{"Change Shot Level"};
        const QStringList singleShot=QStringList{"Enter Shot","Shot Properties...","Mute Shot","Cleanup > Manage Takes"}+
            under("Trim",{"Trim Start to Playhead","Trim End to Playhead","Ripple Trim Start to Playhead","Ripple Trim End to Playhead","Slip Media by Frames..."})+
            under("Insert & Arrange",{"Insert Shot Before...","Insert Shot After...","Paste Before","Paste After","Move Shot Earlier","Move Shot Later"})+
            under("Clip Settings",{"Shot Material Overlay...","Remove Shot Overlay"})+
            under("Go To",{"Go to Start","Go to Last Frame","Frame Clips","Zoom to Clip"})+
            under("Export & Session",{"Split at Playhead to New Session...","Set Active Movie"});
        if(phase==0){
            pause();if(t->mode)restoreMode(0);if(t->insideClip())t->leaveShot();
            const auto ids=filmIds();films=ids.size();
            for(int i=1;i+2<ids.size() && first.isEmpty();++i){
                auto a=clipOf(ids[i]),b=clipOf(ids[i+1]);
                if(a->end-a->begin>=30 && b->end-b->begin>=10 && a->end==b->begin && !a->state.muted && !b->state.muted){first=a->id;second=b->id;}
            }
            for(const auto &c:s.clips)if(c.lane && s.tracks.value(c.lane).kind==1){sound=c.id;break;}
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend() && aux.isEmpty();++it)
                if(it->kind!=1 && !it->elements.isEmpty()){aux=it->elements.first().id;auxLane=it.key();auxAt=0;}
            if(first.isEmpty()){report("CHECK setup: FAIL no two adjacent shots");report("DONE");return false;}
            head=(clipOf(first)->begin+clipOf(first)->end)/2;seek(head);state=snapshot();
            report(QString("INFO films=%1 head=%2 sound=%3 aux=%4").arg(films).arg(head).arg(sound,aux));
            open("shot",{});phase=1;return true;
        }
        if(phase==1){
            check("shot_menu",20,film+singleShot,{"Merge Clips","Insert & Arrange > Merge Clips","Mute Clips","Unmute Clips"});
            open("multi",{});phase=2;return true;
        }
        if(phase==2){
            check("multi_shot_menu",18,film+QStringList{"Mute Clips","Frame Clips","Insert & Arrange > Merge Clips"},singleShot);
            if(sound.isEmpty()){report("CHECK sound_menu: SKIP no sound");phase=4;return true;}
            open("sound",{});phase=3;return true;
        }
        if(phase==3){
            check("sound_menu",20,basics+QStringList{"Sound Properties...","Delete","Preview Sound Clips"}+
                under("Trim",positions+QStringList{"Trim Start to Playhead","Trim End to Playhead","Slip Media by Frames..."})+under("Clip Settings",labels)+
                under("Sound",{"Set Volume","Change Sound","Extract Phonemes...","Recalculate Waveform","Play Sound","Open Sound File in Explorer","Mute Sounds and Copy to Sequence"})+
                under("Track",{"Move to Track","Create Group...","Paste Before","Paste After","Add Sound at Playhead...","Record Narration..."})+
                under("Go To",{"Go to Start","Go to Last Frame","Frame Clips","Zoom to Clip"})+
                under("Export & Session",{"Export Sound Clips to File","Export Sounds to Final Cut Pro XML...","Add to Clip Bin","Split at Playhead to New Session..."}),
                {"Clip Settings > Re-create Thumbnail","Animation & Sound","Cleanup"});
            open("mixed",{});phase=30;return true;
        }
        if(phase==30){
            check("mixed_menu",19,film+under("Selected Sounds",{"Preview Sound Clips","Set Volume","Change Sound","Play Sound"})+
                QStringList{"Export & Session > Export Sound Clips to File","Export & Session > Set Active Movie"},{"Enter Shot"});
            phase=4;return true;
        }
        if(phase==4){
            if(aux.isEmpty()){report("CHECK aux_menu: SKIP no channel or effects clip");phase=6;return true;}
            open("aux",{});phase=5;return true;
        }
        if(phase==5){
            report(QString("CHECK aux_selected: %1 selection=%2").arg(verdict(t->clipIds==QStringList{aux})).arg(t->clipIds.size()));
            if(t->insideClip())t->leaveShot();
            check("aux_menu",20,basics+QStringList{"Delete","Duplicate","Add to Clip Bin"}+under("Trim",positions)+under("Clip Settings",labels)+
                under("Track",{"Move to Track","Create Group..."})+under("Go To",{"Go to Start","Go to Last Frame","Frame Clips","Zoom to Clip"}));
            phase=6;return true;
        }
        if(phase==6){open("browser",{});phase=7;return true;}
        if(phase==7){
            check("browser_menu",15,QStringList{"Go to Start","Shot Properties...","Cut","Copy","Paste","Delete (Close Gap)","Delete and Leave Gap","Duplicate","Change Shot Level","Show in Element Viewer"}+
                under("Thumbnail",thumbs+QStringList{"Set Thumbnail from Current Frame"})+under("Export & Session",{"Export Film Clips to File","Add to Clip Bin","Set Active Movie"}));
            open("track",{});phase=8;return true;
        }
        if(phase==8){
            report(QString("CHECK film_track_mute: %1 [%2]").arg(verdict(tree.value("Mute Track")),leaves.join(" | ")));
            const int begin=clipOf(first)->begin,end=clipOf(first)->end,next=clipOf(second)->end-clipOf(second)->begin;
            picks={
                {"go_to_last_frame","shot",{"Go To","Go to Last Frame"},[end](Editor &){return s.frame==end-1;}},
                {"enter_shot","shot",{"Enter Shot"},[](Editor &w){return w.timeline->insideClip() && w.timeline->clipParent()==first;}},
                {"mute_shot","shot",{"Mute Shot"},[clipOf](Editor &){auto c=clipOf(first);return c && c->state.muted;}},
                {"mute_two_shots","multi",{"Mute Clips"},[clipOf](Editor &){auto a=clipOf(first),b=clipOf(second);return a && b && a->state.muted && b->state.muted;}},
                {"mute_film_track","track",{"Mute Track"},[](Editor &){return std::all_of(s.clips.cbegin(),s.clips.cend(),[](const Clip &c){return c.lane || c.state.trackMuted;});}},
                {"trim_end","shot",{"Trim","Trim End to Playhead"},[end,clipOf](Editor &){auto c=clipOf(first),n=clipOf(second);return c && n && c->end==head+1 && n->begin==end;}},
                {"ripple_trim_end","shot",{"Trim","Ripple Trim End to Playhead"},[clipOf](Editor &){auto c=clipOf(first),n=clipOf(second);return c && n && c->end==head+1 && n->begin==head+1;}},
                {"ripple_trim_start","shot",{"Trim","Ripple Trim Start to Playhead"},[begin,end,clipOf](Editor &){auto c=clipOf(first);return c && c->begin==begin && c->end==end-(head-begin);}},
                {"stick_out","shot",{"Trim","Stick Out Position"},[clipOf](Editor &){auto c=clipOf(first),n=clipOf(second);return c && n && c->end==head && n->begin==head;}},
                {"blade","shot",{"Blade at Playhead"},[filmIds](Editor &){return filmIds().size()==films+1;}},
                {"move_later","shot",{"Insert & Arrange","Move Shot Later"},[begin,next,clipOf](Editor &){auto c=clipOf(first),n=clipOf(second);return c && n && n->begin==begin && c->begin==begin+next;}},
                {"leave_gap","shot",{"Insert & Arrange","Delete and Leave Gap"},[end,clipOf](Editor &){auto n=clipOf(second);return !clipOf(first) && n && n->begin==end;}},
                {"duplicate","shot",{"Duplicate"},[filmIds](Editor &){return filmIds().size()==films+1;}},
                {"delete_shot","shot",{"Delete (Close Gap)"},[begin,clipOf](Editor &){auto n=clipOf(second);return !clipOf(first) && n && n->begin==begin;}},
                {"delete_two_shots","multi",{"Delete (Close Gap)"},[clipOf,filmIds](Editor &){return !clipOf(first) && !clipOf(second) && filmIds().size()==films-2;}},
            };
            if(!sound.isEmpty())picks<<Pick{"mute_sound","sound",{"Mute Sound"},[clipOf](Editor &){auto c=clipOf(sound);return c && c->state.muted;}};
            if(!aux.isEmpty()){
                const bool muted=timeline->auxById(aux)->state.muted;
                picks<<Pick{"toggle_aux_mute","aux",{muted?"Unmute Clip":"Mute Clip"},[muted](Editor &w){auto c=w.timeline->auxById(aux);return c && c->state.muted!=muted;}};
            }
            at=-1;phase=9;return true;
        }
        if(phase==9){ // Next command.
            if(++at>=picks.size()){watch->stop();report("DONE");return false;}
            if(s.frame!=head)seek(head);
            open(picks[at].target,picks[at].path);clock.start();undoing=false;phase=10;return true;
        }
        if(phase==10){
            const auto &p=picks[at];
            if(!undoing){
                const bool ok=p.done(*this);
                if(!ok && !missing && clock.elapsed()<12000)return true;
                report(QString("CHECK pick_%1: %2 path=[%3] found=%4 undo='%5' ms=%6").arg(p.name,verdict(ok && !missing),p.path.join(" > ")).arg(int(!missing)).arg(history.undoText()).arg(clock.elapsed()));
                if(t->insideClip())t->leaveShot();
                if(snapshot()==state){phase=9;return true;}
                undoEdit();undoing=true;clock.start();return true;
            }
            const bool back=snapshot()==state;
            if(!back && clock.elapsed()<12000)return true;
            report(QString("CHECK undo_%1: %2 ms=%3").arg(p.name,verdict(back)).arg(clock.elapsed()));
            if(!back)state=snapshot();
            phase=9;return true;
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round318.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host318.lib').replace('qt_shell.obj','round318.obj').replace('sfm_widgets.dll','round318.dll').replace('sfm_widgets.map','round318.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round318.cpp > round318-build.log 2>&1 && link @round318.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round318.dll',dest)
  return True
 stage.modules=probe
 out=d/('round318-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST318']=str(out)
 fixture=Path(os.getenv('FRAME318',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start',os.getenv('START318','1650'),'--silent','--timeout','90']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round318.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
