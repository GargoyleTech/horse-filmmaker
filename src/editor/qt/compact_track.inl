namespace SessionFile {
// 0x17c8c0 sorts the film track and keeps the first clip's start.
// Adjacent audio, channel and FX tracks are deliberately untouched.
static QByteArray compactPicture(const QByteArray &before,const QString &groupId){
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    int movie=src[0].ref("activeClip"),group=movie<0?-1:src[movie].ref("subClipTrackGroup");
    if(group<0 || clipGuid(src[group].guid.data())!=groupId)
        throw std::runtime_error("The picture group has changed.");
    int track=-1;
    for(int t:src[group].refs("tracks"))if(t>=0 && src.num(t,"clipType")==3){track=t;break;}
    if(track<0 || src[track].refs("children").size()<2)return before;
    QMap<int,int> uses;
    for(const auto &node:src.nodes){
        if(node.type=="DmeTrack")for(int c:node.refs("children"))++uses[c];
        if(int tf=node.ref("timeFrame");tf>=0)++uses[tf];
    }
    QVector<int> order;
    for(int c:src[track].refs("children")){
        if(c<0 || src[c].type!="DmeFilmClip" || uses.value(c)!=1 || uses.value(src[c].ref("timeFrame"))!=1)
            throw std::runtime_error("Cannot compact missing or shared film clips.");
        order<<c;
    }
    auto start=[&](int c){return ClipPaste::tick(src,src[c].ref("timeFrame"),"start");};
    std::stable_sort(order.begin(),order.end(),[&](int a,int b){return start(a)<start(b);});
    DmxWriter out;out.import(src,before);
    out.replaceField(src,track,"children",15,indexList(order));
    qint64 next=start(order.first());
    for(int c:order){
        int tf=src[c].ref("timeFrame");
        int length=ClipPaste::tick(src,tf,"duration");
        if(length<0 || next<=INT_MIN || next+length>=INT_MAX)
            throw std::runtime_error("Compacted clips exceed the available time range.");
        if(start(c)!=next)out.replaceField(src,tf,"start",7,word(int(next)));
        next+=length;
    }
    return out.encode();
}
}
