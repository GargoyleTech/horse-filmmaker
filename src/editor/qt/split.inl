static QString splitSession(QByteArray &data,const Clip &c,QMap<int,int> &duplicates){
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        int clip=-1,track=-1;
        for(int i=0;i<int(src.nodes.size());++i){
            auto &e=src[i];
            if(e.type=="DmeTrack" && clipGuid(e.guid.data())==c.trackId)track=i;
            if((e.type=="DmeFilmClip" || e.type=="DmeSoundClip") && clipGuid(e.guid.data())==c.id)clip=i;
        }
        if(clip<0 || track<0)return QObject::tr("Could not locate the source clip.");
        int tf=src[clip].ref("timeFrame");
        int cut=c.filmTime(s.frame),delta=cut-c.state.start;
        auto a=c.state;
        if(s.frame<=c.begin || s.frame>=c.end || delta<=0 || delta>=a.duration ||
           qint64(a.offset)+delta>INT_MAX || src.num(tf,"start")!=a.start || src.num(tf,"duration")!=a.duration ||
           src.num(tf,"offset")!=a.offset)return QObject::tr("Move the playhead inside the clip.");
        if(src.num(clip,"fadeIn")>delta || src.num(clip,"fadeOut")>a.duration-delta)
            return QObject::tr("Choose a cut outside the fade region.");
        QSet<QString> names;
        for(int i:src[track].refs("children"))if(i>=0)names.insert(QString::fromUtf8(src[i].name.data(),int(src[i].name.size())).toLower());
        int n=2;while(names.contains(c.name.toLower()+"_"+QString::number(n)))++n;
        DmxWriter out;out.import(src,data);
        auto copies=out.copyClip(src,clip,track,(c.name+"_"+QString::number(n)).toUtf8());
        out.setTick(src,tf,tf,"duration",delta);
        out.setTick(src,tf,copies[tf],"start",cut);
        out.setTick(src,tf,copies[tf],"duration",a.duration-delta);
        out.setTick(src,tf,copies[tf],"offset",a.offset+delta);
        if(src.num(clip,"fadeIn"))out.setTick(src,clip,copies[clip],"fadeIn",0);
        if(src.num(clip,"fadeOut"))out.setTick(src,clip,clip,"fadeOut",0);
        out.insertAfter(src,track,clip,copies[clip]);
        duplicates=copies;data=out.encode();return {};
    }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
}
