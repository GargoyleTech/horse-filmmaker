import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
# Round 319: scrub afd_E in mtt_heavy.dmx and verify shots still render identically (leaked particles regression).
hook=r"""
    static int stage319=0;
    auto path319=qEnvironmentVariable("SFM_TEST319");
    if(!path319.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path319+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        if(!window->probe319(stage319,report))return false;
        ++stage319;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host319.lib")
 assert src.count('    window->tick();')==1
 Path('round319.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe319(int stage,std::function<void(QString)> report){
        struct Shot{QString name;int begin,end;QImage before;};
        static int phase=0,next=0,pass=0,seeks=0,failed=0;static qint64 key=0;
        static QElapsedTimer still,limit;static QList<Shot> shots;static int battle=-1;
        const QString dir=qEnvironmentVariable("SFM_TEST319");
        const int passes=qMax(1,qEnvironmentVariableIntValue("SFM_TEST319_PASSES")?qEnvironmentVariableIntValue("SFM_TEST319_PASSES"):12);
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto settled=[&]{
            if(!limit.isValid())limit.start();
            const auto a=viewport->frame.cacheKey();
            if(a!=key || !still.isValid()){key=a;still.start();}
            if(still.elapsed()<1500 && limit.elapsed()<15000)return false;
            still.invalidate();limit.invalidate();return true;
        };
        // Share of the picture whose pixels clearly changed. Particles and ragdolls may settle
        // differently after a scrub; a missing prop, wall or character changes far more.
        auto changed=[](const QImage &left,const QImage &right){
            if(left.isNull() || left.size()!=right.size())return 1.;
            const QImage a=left.convertToFormat(QImage::Format_RGB888),b=right.convertToFormat(QImage::Format_RGB888);
            qint64 count=0;
            for(int y=0;y<a.height();++y){
                const uchar *p=a.constScanLine(y),*q=b.constScanLine(y);
                for(int x=0;x<a.width();++x)if(qAbs(p[3*x]-q[3*x])+qAbs(p[3*x+1]-q[3*x+1])+qAbs(p[3*x+2]-q[3*x+2])>48)++count;
            }
            return double(count)/(double(a.width())*a.height());
        };
        auto middle=[&](const Shot &shot){return shot.begin+(shot.end-shot.begin)/2;};
        if(phase==0){
            pause();
            for(const auto &c:s.clips)if(!c.lane && c.end>c.begin)shots.append({c.name,c.begin,c.end,QImage()});
            std::sort(shots.begin(),shots.end(),[](const Shot &a,const Shot &b){return a.begin<b.begin;});
            for(int i=0;i<shots.size();++i){
                report(QString("INFO shot %1 [%2,%3)").arg(shots[i].name).arg(shots[i].begin).arg(shots[i].end));
                if(shots[i].name.compare("afd_E",Qt::CaseInsensitive)==0)battle=i;
            }
            report(QString("CHECK battle_found: %1").arg(verdict(battle>=0)));
            if(battle<0){report("DONE");return false;}
            seek(middle(shots[0]));phase=1;return true;
        }
        if(phase==1 || phase==3){ // A picture of every shot, before and after.
            if(!settled())return true;
            auto &shot=shots[next];const QImage image=viewport->frame.copy();
            image.save(QString("%1/%2-%3-%4.png").arg(dir).arg(next,2,10,QChar('0')).arg(shot.name,phase==1?"before":"after"));
            if(phase==1){ // A flat picture would match a flat picture later. Only the title cards are flat.
                shot.before=image;const QImage grey=image.convertToFormat(QImage::Format_Grayscale8);
                int low=255,high=0;
                for(int y=0;y<grey.height();y+=4)for(int x=0;x<grey.width();x+=4){const int v=grey.constScanLine(y)[x];low=qMin(low,v);high=qMax(high,v);}
                if(high-low<16 && shot.name.startsWith("afd_")){++failed;report(QString("CHECK shot_drawn: FAIL %1 values=%2..%3").arg(shot.name).arg(low).arg(high));}
            }
            else{
                const double share=changed(shot.before,image);const bool ok=share<(next==battle?.1:.02);
                if(!ok)++failed;
                report(QString("INFO %1 frame=%2 changed=%3%4").arg(shot.name).arg(s.frame).arg(share).arg(ok?"":" DIFFERENT"));
            }
            if(++next<shots.size()){seek(middle(shots[next]));return true;}
            next=0;
            if(phase==1){report("INFO scrubbing");seek(shots[battle].begin);phase=2;return true;}
            report(QString("CHECK props_still_drawn: %1 %2 of %3 shots changed after %4 seeks").arg(verdict(!failed)).arg(failed).arg(shots.size()).arg(seeks));
            report("DONE");return false;
        }
        if(phase==2){ // Drag the playhead: uneven steps, forward on even passes and back on odd ones.
            static const int steps[]={7,18,3,29,11,46,5,22};
            const auto &shot=shots[battle];const bool back=pass&1;
            const int at=s.frame+(back?-1:1)*steps[seeks%8];
            ++seeks;
            if(at>=shot.end || at<shot.begin){
                report(QString("INFO pass %1 seeks=%2").arg(++pass).arg(seeks));
                if(pass>=passes){seek(middle(shots[0]));phase=3;return true;}
                seek(back?shot.begin:shot.end-1);return true;
            }
            seek(at);return true;
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round319.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host319.lib').replace('qt_shell.obj','round319.obj').replace('sfm_widgets.dll','round319.dll').replace('sfm_widgets.map','round319.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round319.cpp > round319-build.log 2>&1 && link @round319.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round319.dll',dest)
  return True
 stage.modules=probe
 out=d/('round319-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST319']=str(out)
 fixture=Path(os.environ['FRAME319'])
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','420']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round319.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
