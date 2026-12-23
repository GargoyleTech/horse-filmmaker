// Wave tags, filter windows and the graph all use 1/10000 second ticks.
// Keep tags in the sound's own media clock until the clip has been trimmed.
struct Phone {QString name;int start,end;};
using Phones=QVector<Phone>;
static Phones wavePhones(const Pcm &wave,QString *transcript=nullptr){
    Phones phones;
    bool words=false,text=false;
    for(auto line:wave.sentence.split('\n')){
        line=line.simplified();
        if(line=="PLAINTEXT"){text=true;continue;}
        if(line=="WORDS"){words=true;continue;}
        if(line=="EMPHASIS" || line=="OPTIONS")break;
        if(line=="{" || line.isEmpty())continue;
        if(line=="}"){text=false;continue;}
        if(text && transcript){*transcript+=QString::fromUtf8(line)+" ";continue;}
        if(!words || line.startsWith("WORD "))continue;
        auto pieces=line.split(' ');if(pieces.size()<4)continue;
        bool code=false,first=false,last=false;
        pieces[0].toInt(&code);
        double a=pieces[2].toDouble(&first),b=pieces[3].toDouble(&last);
        if(code && first && last && a>=0 && b>a && b<=1+wave.count()/double(wave.rate)){
            auto label=QString::fromLatin1(pieces[1]).toLower();
            phones.append({label,qRound(a*10000),qRound(b*10000)});
        }
    }
    if(transcript)*transcript=transcript->simplified();
    return phones;
}
static QString analyzeSpeech(const Pcm &wave,const QString &hint,Phones &phones,QProgressDialog *progress){
    // The helper only sees a temporary mono stream and the optional line
    // of dialogue. Align the full recording so slip edits can reuse tags.
    int samples=int(qint64(wave.count())*16000/wave.rate);
    if(samples<800 || samples>16000*600)return QObject::tr("Use a recording between 50 ms and 10 minutes for offline analysis.");
    QTemporaryFile file;
    if(!file.open())return file.errorString();
    auto name=file.fileName();
    auto text=hint.simplified().toUtf8()+"\n";
    if(file.write(text)!=text.size())return file.errorString();
    QVector<qint16> pcm(samples);
    double step=wave.rate/16000.;
    for(int i=0;i<samples;++i){
        // Integrate over each output interval when downsampling.
        double a=i*step,end=qMin((i+1)*step,double(wave.count())),v=0;
        for(int j=int(a);j<end;++j){
            double w=qMin(end,j+1.)-qMax(a,double(j));
            v+=w*(wave.sample(j,0)+wave.sample(j,1))*.5;
        }
        pcm[i]=qint16(qBound(-32768,qRound(v/step),32767));
    }
    if(file.write((const char*)pcm.constData(),samples*2)!=samples*2 || !file.flush())return file.errorString();
    file.close();
    auto python=QString::fromLocal8Bit(qgetenv("SFM_QT_PYTHON"));
    if(python.isEmpty())python="python.exe";
    auto helper=QDir::cleanPath(QCoreApplication::applicationDirPath()+"/speech/align_speech.py");
    if(!QFileInfo(helper).exists())helper=QDir::cleanPath(QDir::currentPath()+"/speech/align_speech.py");
    QProcess task;task.start(python,QStringList()<<"-I"<<"-S"<<helper<<name);
    if(!task.waitForStarted(5000))return task.errorString();
    QElapsedTimer timer;timer.start();
    while(!task.waitForFinished(60) && task.state()!=QProcess::NotRunning){
        if(progress){
            QApplication::processEvents();
            if(progress->wasCanceled()){task.kill();task.waitForFinished();return QObject::tr("Canceled.");}
        }
        if(timer.elapsed()>180000){task.kill();task.waitForFinished();return QObject::tr("Speech analysis timed out.");}
    }
    if(task.exitStatus()!=QProcess::NormalExit || task.exitCode()){
        auto reason=QString::fromLocal8Bit(task.readAllStandardError()).trimmed();
        return reason.isEmpty()?QObject::tr("The offline speech process stopped."):reason.right(500);
    }
    for(auto line:task.readAllStandardOutput().split('\n')){
        auto parts=line.trimmed().split(' ');if(parts.size()!=3)continue;
        int first=parts[1].toInt(),last=parts[2].toInt();
        if(first>=0 && last>first)phones.append({QString::fromLatin1(parts[0]),first,last});
    }
    return phones.isEmpty()?QObject::tr("No speech was detected. Try entering a transcript."):QString();
}
struct SpeechSpan {
    int clip=-1;
    int first=0,last=0; // inclusive/exclusive in the film track's clock
    int mediaStart=0,mediaEnd=0;
    Phones phones;
    // The graphs and bookmarks are in film ticks. A recorded voice has
    // one extra shot time frame between its sound track and the film.
    int toFilm(int tick)const{
        const auto &r=s.clips[clip].ref;
        if(!r.ownerShot)return tick;
        auto &movie=s.trackHost.prototype.base;
        return movie.tick(movie.film,r.global(r.film,tick));
    }
    int local(int tick)const{
        const auto &r=s.clips[clip].ref;
        if(!r.ownerShot)return tick;
        auto &movie=s.trackHost.prototype.base;
        return r.tick(r.film,movie.global(movie.film,tick));
    }
    int film(int time)const{
        auto &c=s.clips[clip];
        double tick=double(c.state.start)-c.state.offset+time/(double(c.ref.scale)*c.ref.pitch);
        return toFilm(qRound(qBound(double(INT_MIN+1),tick,double(INT_MAX-1))));
    }
    bool bind(int index,const Clip &shot){
        clip=index;
        auto &c=s.clips[index];auto w=waves.constFind(c.wave);
        if(c.ref.ownerShot && (c.ref.ownerShot!=shot.ref.clip || s.pictureGroupMuted || shot.state.muted || shot.state.trackMuted))return false;
        double rate=double(c.ref.scale)*c.ref.pitch;
        if(!c.lane || s.excludedBySolo(c) || c.state.muted || c.state.trackMuted || c.ref.volume<=0 ||
           !qIsFinite(rate) || rate<=0 || w==waves.constEnd())return false;
        int duration=qRound(w->count()*10000./w->rate);
        first=qMax(qMax(shot.state.start,toFilm(c.state.start)),film(0));
        last=qMin(qMin(shot.state.end(),toFilm(c.state.end())),film(duration));
        if(last<=first)return false;
        auto media=[&](int tick){
            double pos=(double(local(tick))-c.state.start+c.state.offset)*rate;
            return qRound(qBound(0.,pos,double(duration)));
        };
        mediaStart=media(first);mediaEnd=media(last);
        return mediaEnd>mediaStart;
    }
};
static const Clip *speechShot(){
    auto id=s.uid(s.shotId);
    for(auto &c:s.clips)if(!c.lane && c.id==id)return &c;
    return nullptr;
}
// The retail extractor accumulates each phoneme's displacement from the
// control default. A fixed-width sample looks forward into the recording.
// CQExtractPhonemesDialog::OnReapply reuses the "results" stored on each game
// sound. Keep the last applied timing per sound for this editor session.
// It is a fallback for clips whose settings could not be saved.
static QHash<QString,Phones> speechResults;
// Per clip id: the newest timing whose settings were not saved. It wins over
// the older stored results until a later extraction of that clip is saved.
static QHash<QString,Phones> speechUnsaved;
// CDmeGameSound::FindOrAddPhonemeExtractionSettings (dmesound.cpp:83-95):
// a "PhonemeExtractionSettings" DmElement holding the transcript "text",
// "duration" and "results", an array of elements named by phoneme with
// "start" and "end" in seconds of the sound (extractphonemes_extract.cpp).
struct StoredExtraction {
    bool found=false;
    QString text;
    float duration=0;
    Phones results;
};
static StoredExtraction readExtraction(const Clip &clip){
    StoredExtraction out;
    enum {Element=1,Float=3,String=5,ElementArray=15};
    const auto guid=QByteArray::fromHex(clip.id.toLatin1());
    FieldData c={},sound={},set={},v={};
    if(!s.film || guid.size()!=16 || !QtScriptValue(s.film,-1,guid.constData(),nullptr,-1,c) || !c.id)return out;
    if(!QtScriptValue(s.film,c.handle,nullptr,"sound",-1,sound) || !sound.id || !sound.owner || strcmp(sound.owner,"DmeGameSound"))return out;
    if(!QtScriptValue(s.film,sound.handle,nullptr,"PhonemeExtractionSettings",-1,set) || !set.id || set.type!=Element)return out;
    out.found=true;
    if(QtScriptValue(s.film,set.handle,nullptr,"text",-1,v) && v.type==String && v.value)
        out.text=QString::fromUtf8(static_cast<const char*>(v.value));
    v={};
    if(QtScriptValue(s.film,set.handle,nullptr,"duration",-1,v) && v.type==Float && v.value)
        out.duration=*static_cast<const float*>(v.value);
    FieldData list={};
    if(!QtScriptValue(s.film,set.handle,nullptr,"results",-1,list) || list.type!=ElementArray)return out;
    for(int i=0;i<qMin(list.handle,100000);++i){
        FieldData tag={},name={},a={},b={};
        if(!QtScriptValue(s.film,set.handle,nullptr,"results",i,tag) || !tag.id)continue;
        if(!QtScriptValue(s.film,tag.handle,nullptr,"name",-1,name) || name.type!=String || !name.value)continue;
        if(!QtScriptValue(s.film,tag.handle,nullptr,"start",-1,a) || a.type!=Float || !a.value)continue;
        if(!QtScriptValue(s.film,tag.handle,nullptr,"end",-1,b) || b.type!=Float || !b.value)continue;
        const double first=*static_cast<const float*>(a.value),last=*static_cast<const float*>(b.value);
        if(!qIsFinite(first) || !qIsFinite(last) || first<0 || last<=first || last>36000)continue;
        const auto label=QString::fromUtf8(static_cast<const char*>(name.value)).toLower();
        if(!label.isEmpty())out.results.append({label,qRound(first*10000),qRound(last*10000)});
    }
    return out;
}
struct SpeechOptions {
    int filter=0,width=800,wipe=0;
    double rate=20;
    bool bookmarks=true;
    float intensity=1;
};
struct SpeechBake {
    using Weights=QMap<int,float>;
    using Stamps=QMap<int,Weights>;
    struct Rendered {int first,last;Stamps stamps;};
    QMap<QString,int> lookup;
    QMap<QString,QString> remap;
    QVector<FacePose> poses;
    QSet<QString> controls;
    QVector<Rendered> regions;
    QVector<Mark> marks;
    int mapped=0,unmapped=0;
    int index(QString code)const{
        code=code.toLower();
        QString key=remap.value(code,"p_"+code).toLower();
        if(lookup.contains(key))return lookup.value(key);
        if(lookup.contains(code))return lookup.value(code);
        static const char *equivalents[][2]={
            {"k","c"},{"ng","nx"},{"h","hh"},{"d2","d"},{"g2","g"},{"l2","l"},{"hh2","hh"},
            {"ih2","ih"},{"aa2","aa"},{"ax2","ax"},{"ay","aa"},{"aw","aa"},{"oy","ow"},
            {"ax","ah"},{"zh","sh"},{"dx","d"},{"el","l"},{"en","n"},{"nx","ng"},{"c","k"}};
        for(auto &pair:equivalents)if(code==pair[0])return lookup.value("p_"+QString::fromLatin1(pair[1]),-1);
        return -1;
    }
    bool bind(const FaceLibrary &lib){
        int group=lib.groupIndex("phoneme");
        if(group<0)group=lib.groupIndex("phonemes");
        if(group<0)return false;
        poses=lib.groups[group].poses;
        QtSpeechMap(cameraGroups.value(s.uid(lib.shot)).host.shot,lib.model,this,
            [](void *p,const char *raw,const char *name){
                if(raw && *raw && name && *name)static_cast<SpeechBake*>(p)->remap[utf(raw).toLower()]=utf(name);
            });
        for(int n=0;n<poses.size();++n){
            lookup[poses[n].name.toLower()]=n;
            auto &targets=poses[n].targets;
            for(auto i=targets.constBegin();i!=targets.constEnd();++i)if(auto c=curveFor(i.key()))
                if(fabs(i.value()-c->neutral)>.00001f)controls.insert(i.key());
        }
        return !controls.isEmpty();
    }
    void bookmark(int begin,int end,QString text){
        auto t=markTracks.constFind(s.uid(s.shotId));
        auto shot=speechShot();
        if(!shot || t==markTracks.constEnd())return;
        auto local=[&](int film){
            return t->host.convert(t->host,shot->ref.global(shot->ref.film,film),false);
        };
        int a=local(begin),b=local(end);
        marks.append({QUuid::createUuid().toRfc4122(),a,qMax(0,b-a),text});
    }
    QString render(const SpeechSpan &span,const SpeechOptions &settings){
        Rendered out={span.first,span.last,{}};
        auto &samples=out.stamps;
        struct Segment {int start,end,pose;};
        QVector<Segment> seq;
        int matches=0;
        if(settings.bookmarks)bookmark(span.first,span.first,"start");
        for(auto &phone:span.phones){
            int a=qMax(phone.start,span.mediaStart),b=qMin(phone.end,span.mediaEnd);
            if(b<=a)continue;
            int pose=index(phone.name);
            if(pose<0){++unmapped;continue;}
            ++matches;seq.append({a,b,pose});
            if(settings.bookmarks)bookmark(qMax(span.first,span.film(a)),qMin(span.last,span.film(b)),phone.name);
        }
        if(!matches)return QObject::tr("No matching phonemes in the audible part of %1.").arg(s.clips[span.clip].wave);
        mapped+=matches;
        if(settings.bookmarks)bookmark(span.last,span.last,"end");
        std::stable_sort(seq.begin(),seq.end(),[](const Segment &a,const Segment &b){return a.start<b.start;});
        samples[span.first]=Weights();
        if(!settings.filter){
            int cursor=0;
            for(int n=0;;++n){
                int t=span.mediaStart+qRound(n*10000./settings.rate);
                if(t>=span.mediaEnd)break;
                int tick=qBound(span.first,span.film(t),span.last-1);
                Weights weights;
                while(cursor<seq.size() && seq[cursor].end<=t)++cursor;
                for(int i=cursor;i<seq.size() && seq[i].start<t+settings.width;++i){
                    int overlap=qMin(t+settings.width,seq[i].end)-qMax(t,seq[i].start);
                    if(overlap>0)weights[seq[i].pose]+=float(overlap)/settings.width;
                }
                samples[tick]=weights;
            }
        }else{
            Weights previous;
            for(auto &item:seq){
                int at=qBound(span.first,span.film(item.start),span.last-1);
                if(settings.filter==2 && at>span.first)samples[at-1]=previous;
                previous.clear();previous[item.pose]=1;samples[at]=previous;
            }
            if(settings.filter==2){
                int end=qBound(span.first+1,span.film(seq.last().end),span.last);
                samples[end-1]=previous;
                if(end<span.last)samples[end]=Weights();
            }
        }
        regions.append(out);return QString();
    }
    QString apply(QUndoStack &history,const SpeechOptions &settings,const QString &actor,bool reapply=false){
        auto shot=speechShot();
        if(!shot || regions.isEmpty() || controls.isEmpty())return QObject::tr("No phoneme animation was generated.");
        std::sort(regions.begin(),regions.end(),[](const Rendered &a,const Rendered &b){return a.first<b.first;});
        for(int i=1;i<regions.size();++i)if(regions[i].first<regions[i-1].last)
            return QObject::tr("Choose non-overlapping dialogue clips for this character.");
        if(settings.wipe){
            Rendered merged={settings.wipe==2?shot->state.start:regions.first().first,
                             settings.wipe==2?shot->state.end():regions.last().last,{}};
            merged.stamps[merged.first]=Weights();
            for(const auto &r:regions){
                if(r.first>merged.first)merged.stamps[r.first-1]=Weights();
                for(auto it=r.stamps.constBegin();it!=r.stamps.constEnd();++it)merged.stamps[it.key()]=it.value();
                if(r.last<merged.last)merged.stamps[r.last]=Weights();
            }
            if(!merged.stamps.contains(merged.last-1))merged.stamps[merged.last-1]=Weights();
            regions.clear();regions.append(merged);
        }
        FaceState before,after;
        for(auto id:controls){
            auto c=curveFor(id);if(!c || c->shot!=s.shotId)return QObject::tr("A facial animation channel is missing.");
            auto next=c->keys;
            for(const auto &r:regions){
                int lo=QtSpeechTick(c->b,r.first),hi=QtSpeechTick(c->b,r.last);
                if(lo<=INT_MIN+1 || hi<=lo || hi>=INT_MAX-1)return QObject::tr("Unsupported facial channel time scale.");
                float left=c->sample(lo-1,c->keys),right=c->sample(hi,c->keys);
                for(auto j=next.lowerBound(lo);j!=next.end() && j.key()<hi;)j=next.erase(j);
                if(!next.contains(lo-1))next[lo-1]=left;
                if(!next.contains(hi))next[hi]=right;
                for(auto j=r.stamps.constBegin();j!=r.stamps.constEnd();++j){
                    float value=c->neutral;
                    for(auto w=j->constBegin();w!=j->constEnd();++w)
                        value+=settings.intensity*w.value()*(poses[w.key()].targets.value(id,c->neutral)-c->neutral);
                    next[qBound(lo,QtSpeechTick(c->b,j.key()),hi-1)]=qBound(0.f,value,1.f);
                }
            }
            before.keys[id]=c->keys;after.keys[id]=next;
            auto mask=generatedTicks.value(id);before.masks[id]=mask;
            for(auto tick:before.masks[id])if(!next.contains(tick) || next.value(tick)!=c->keys.value(tick))mask.remove(tick);
            after.masks[id]=mask;
            before.overrides[c->flex()]=s.get(c->flex(),-1);after.overrides[c->flex()]=-1;
        }
        QString label=(reapply?QObject::tr("Re-apply phonemes for %1"):QObject::tr("Extract phonemes for %1")).arg(actor);
        history.beginMacro(label);
        history.push(new FaceCommand(nextGesture(),label,before,after));
        auto track=markTracks.find(s.uid(s.shotId));
        if(settings.bookmarks && !marks.isEmpty() && track!=markTracks.end()){
            // Retail "Create bookmarks at phoneme start times" removes the
            // active set's bookmarks before adding the phoneme bookmarks.
            auto list=track->list;
            std::stable_sort(marks.begin(),marks.end(),[](const Mark &a,const Mark &b){return a.tick<b.tick;});
            list.ensure()=marks;
            history.push(new MarkEdit(&track.value(),list,label));
        }
        history.endMacro();return QString();
    }
};
