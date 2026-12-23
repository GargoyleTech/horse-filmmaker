// Defined in shot_presets.inl, after the shared work camera state.
static bool shotWorkCamera(CameraPose &pose);
namespace SessionFile {
// MakeElementNameUnique (datamodel/dmelement.cpp) through
// V_GenerateUniqueNameIndex: strip trailing digits, then take one past the
// highest case-insensitive "base" (counted as 1) or "baseN" sibling, never
// below the original suffix. A bare unused base keeps its name.
static QString uniqueClipName(const QString &name,const QStringList &siblings){
    int cut=name.size();
    while(cut>0 && name.at(cut-1)>=QLatin1Char('0') && name.at(cut-1)<=QLatin1Char('9'))--cut;
    const QString base=name.left(cut);
    auto index=[](const QString &text){
        const QByteArray bytes=text.toLatin1();
        const long long value=std::strtoll(bytes.constData(),nullptr,10);
        return int(std::min<long long>(std::max<long long>(value,INT_MIN),INT_MAX-1));
    };
    int next=cut<name.size()?index(name.mid(cut)):0;
    for(const auto &sibling:siblings){
        if(!sibling.startsWith(base,Qt::CaseInsensitive))continue;
        const int found=sibling.size()==base.size()?1:index(sibling.mid(base.size()));
        if(found>=next)next=found+1;
    }
    return next<=0?base:base+QString::number(next);
}
// Take only the first shot's graph from a new session. Rebuild the symbol
// and node references against the destination, leaving its settings, sound
// tracks, overlay tracks and all existing element indices intact.
static int appendBlankShot(DmxWriter &out,const QString &name,int start,int duration){
    CameraPose camera={-140,0,38,0,0,0,65,140};
    if(s.map=="afd_warehouse")camera={302,348,165,5,-168,0,65,180};
    // Retail AddNewFilmClip (0x17e9e0) and AddNewFilmClipToSequence
    // (0x16c590) copy the work camera's world transform into camera1. The
    // template scene root is the identity, so the world pose is local.
    CameraPose work;
    if(shotWorkCamera(work)){
        camera.x=work.x;camera.y=work.y;camera.z=work.z;
        camera.pitch=work.pitch;camera.yaw=work.yaw;camera.roll=work.roll;
    }
    auto bytes=build("template",s.map,float(s.fps),1,camera);
    dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
    int film=src[0].ref("activeClip"),group=src[film].ref("subClipTrackGroup");
    int track=src[group].refs("tracks").at(0),shot=src[track].refs("children").at(0);
    int timing=src[shot].ref("timeFrame");
    auto string=[](dmx::View v){return QByteArray(v.data(),int(v.size()));};
    QMap<int,int> remap;
    QList<int> pending;pending<<shot;
    while(!pending.isEmpty()){
        int i=pending.takeLast();
        if(remap.contains(i))continue;
        auto &node=src[i];
        if(i==0 || i==film || i==track || i==group)
            throw std::runtime_error("The new shot refers to its template session.");
        remap[i]=out.add(string(node.type),i==shot?name.toUtf8():string(node.name));
        for(auto &a:node.attrs)for(int ref:a.refs)if(ref>=0)pending<<ref;
    }
    for(auto it=remap.constBegin();it!=remap.constEnd();++it){
        auto &node=src[it.key()];
        for(auto &a:node.attrs){
            QByteArray value;
            if(a.base()==1){
                if(a.kind==15)value=word(int(a.count));
                for(int ref:a.refs){
                    if(ref<-1)throw std::runtime_error("External reference in shot template.");
                    value+=word(ref<0?-1:remap.value(ref));
                }
            }else if(a.kind==5)value=out.text(string(a.strings.at(0)));
            else if(it.key()==timing && a.name=="start")value=word(start);
            // Camera channel clips use shot-local time and span the new shot.
            else if(node.type=="DmeTimeFrame" && a.name=="duration")value=word(duration);
            else{
                auto next=&a+1;
                int end=next==node.attrs.data()+node.attrs.size()?int(node.end):
                        int(next->data)-5-(next->kind>14?4:0);
                int begin=int(a.data)-(a.kind>14?4:0);
                value=bytes.mid(begin,end-begin);
            }
            out.set(it.value(),string(a.name),a.kind,value);
        }
    }
    return remap.value(shot);
}
}

static QString insertShot(QByteArray &data,const Clip &c,bool before,bool duplicate,int frames,QMap<int,int> &duplicates){
    using namespace SessionFile;
    try{
        if(c.lane || c.added)return QObject::tr("Select a shot on the film track.");
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        int film=src[0].ref("activeClip"),group=src[film].ref("subClipTrackGroup");
        int movieTime=src[film].ref("timeFrame"),track=-1;
        for(int id:src[group].refs("tracks"))if(id>=0 && src.num(id,"clipType")==3){
            if(track>=0)return QObject::tr("The movie has multiple picture tracks.");
            track=id;
        }
        if(track<0 || clipGuid(src[track].guid.data())!=c.trackId)
            return QObject::tr("Cannot find the selected film track.");
        if(src.num(movieTime,"scale",1)!=1)
            return QObject::tr("Shot insertion requires a movie time scale of 1.");
        auto tick=[&](int tf,const char *field){
            auto attr=src[tf].find(field);
            if(src[tf].type!="DmeTimeFrame" || !attr || attr->kind!=7)
                throw std::runtime_error("Unsupported shot timing.");
            return qint64(src.number(*attr));
        };
        qint64 length=tick(movieTime,"duration"),offset=qint64(src.num(movieTime,"offset"));
        qint64 previous=INT_MIN;
        int selected=-1;
        QSet<QString> names;
        QStringList siblings;
        QSet<int> times;times.insert(movieTime);
        auto &children=src[track].refs("children");
        for(int id:children){
            if(id<0 || src[id].type!="DmeFilmClip")return QObject::tr("Unsupported item on the film track.");
            int tf=src[id].ref("timeFrame");
            qint64 start=tick(tf,"start"),duration=tick(tf,"duration");
            if(start<previous || duration<=0 || times.contains(tf))
                return QObject::tr("The film track has overlapping, unordered or shared shot timing.");
            previous=start+duration;times.insert(tf);
            siblings<<QString::fromUtf8(src[id].name.data(),int(src[id].name.size()));
            names.insert(siblings.last().toLower());
            if(clipGuid(src[id].guid.data())==c.id)selected=id;
        }
        if(selected<0)return QObject::tr("Cannot find the selected shot.");
        // Changing a shared time frame would move a sound or nested channel.
        QSet<int> owners;
        for(auto &node:src.nodes){
            int ref=node.ref("timeFrame");
            if(!times.contains(ref))continue;
            if(owners.contains(ref))return QObject::tr("A shot shares its timing with another clip.");
            owners.insert(ref);
        }
        int tf=src[selected].ref("timeFrame");
        qint64 span=tick(tf,"duration"),at=tick(tf,"start")+(before?0:span);
        if(at<offset || at>offset+length)return QObject::tr("This insertion point lies outside the movie.");
        if(!duplicate){
            if(frames<1 || !qIsFinite(s.fps) || s.fps<=0 || s.fps>10000)
                return QObject::tr("Choose a positive shot length in frames.");
            // Compute the absolute frame boundary once. A previous trim may
            // put the insertion point between samples. Keep that native cut.
            qint64 first=c.frameAt(int(at));
            double ticks=10000./s.fps;
            if((first+frames)*ticks>=INT_MAX)return QObject::tr("The requested shot is too long.");
            qint64 lo=qRound64((first+frames-1)*ticks)+1+offset-at;
            qint64 hi=qRound64((first+frames)*ticks)+offset-at;
            span=qBound(lo,qint64(std::floor(frames*ticks)),hi);
        }
        if(span<=0 || span>=INT_MAX || length+span>=INT_MAX || offset+length+span>=INT_MAX ||
           tick(movieTime,"start")+length+span>=INT_MAX || previous+span>=INT_MAX)
            return QObject::tr("The new movie would exceed the session time limit.");
        // Retail DuplicateFilmClipAndInsert always calls AssignShotName on
        // the copy. AddNewFilmClipToSequence names a new clip "shot1" and
        // AddMovieClip renames it only when a track clip has that name.
        QString name=duplicate?QString::fromUtf8(src[selected].name.data(),int(src[selected].name.size())):"shot1";
        if(duplicate || names.contains(name.toLower()))name=uniqueClipName(name,siblings);
        DmxWriter out;out.import(src,data);
        int added;
        QMap<int,int> copies;
        if(duplicate){
            copies=out.copyClip(src,selected,track,name.toUtf8());
            added=copies.value(selected,-1);
            out.setTick(src,tf,copies.value(tf,-1),"start",int(at));
        }else added=appendBlankShot(out,name,int(at),int(span));
        QVector<int> order;
        for(int id:children){
            int time=src[id].ref("timeFrame");
            auto start=tick(time,"start");
            if(start>=at)out.setTick(src,time,time,"start",int(start+span));
            if(id==selected && before)order<<added;
            order<<id;
            if(id==selected && !before)order<<added;
        }
        TrackOwners(src).shiftSynced(out,src,film,at,span);
        out.replaceField(src,track,"children",15,indexList(order));
        out.setTick(src,movieTime,movieTime,"duration",int(length+span));
        auto result=out.encode();
        data.swap(result);duplicates.swap(copies);
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
