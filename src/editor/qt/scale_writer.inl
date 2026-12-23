// Finish the model and rig first, then append scale controls once per
// animation set. A recorded model can lack an animation set altogether.
// AddScaleControl_8e800 files the new control in the control group that
// refers to the dag's transform control. Returns -1 when there is none.
static int scaleControlGroup(const dmx::Document &src,int set,int transform){
    const int count=int(src.nodes.size());
    int control=-1;
    for(int c:src[set].refs("controls")){
        if(c<0 || c>=count || src[c].type!="DmeTransformControl")continue;
        for(auto field:{"positionChannel","orientationChannel"}){
            int ch=src[c].ref(field);
            if(ch>=0 && ch<count && src[ch].ref("toElement")==transform){control=c;break;}
        }
        if(control>=0)break;
    }
    if(control<0)return -1;
    for(int g=0;g<count;++g){
        if(src[g].type!="DmeControlGroup")continue;
        for(int c:src[g].refs("controls"))if(c==control)return g;
    }
    return -1;
}
// FindChannelsClip: the channels clip in the shot's track groups that
// already carries one of the set's control channels. -1 when none does.
static int scaleChannelsClip(const dmx::Document &src,int shot,int set){
    const int count=int(src.nodes.size());
    QSet<int> owned;
    for(int c:src[set].refs("controls")){
        if(c<0 || c>=count)continue;
        for(auto field:{"positionChannel","orientationChannel","channel","leftvaluechannel","rightvaluechannel"}){
            int ch=src[c].ref(field);
            if(ch>=0 && ch<count)owned.insert(ch);
        }
    }
    if(owned.isEmpty())return -1;
    for(int g:src[shot].refs("trackGroups")){
        if(g<0 || g>=count)continue;
        for(int t:src[g].refs("tracks")){
            if(t<0 || t>=count)continue;
            for(int clip:src[t].refs("children")){
                if(clip<0 || clip>=count || src[clip].type!="DmeChannelsClip")continue;
                for(int ch:src[clip].refs("channels"))if(owned.contains(ch))return clip;
            }
        }
    }
    return -1;
}
// DmeTimeFrame::ToChildMediaTime without clamping: (t - start) * scale + offset.
struct ScaleClipClock {
    qint64 start=0,offset=0;double scale=1;
    bool map(qint64 t,int &out)const{
        const double v=std::floor(double(t-start)*scale+.5)+double(offset);
        if(!(v>-INT_MAX && v<INT_MAX))return false;
        out=int(v);return true;
    }
    // Rewrite a count-prefixed tick list. Times must stay strictly ordered.
    bool remap(QByteArray &list)const{
        if(list.size()<4)return true;
        int n=0;memcpy(&n,list.constData(),4);
        if(n<0 || list.size()!=4+qint64(n)*4)return false;
        QByteArray next=list.left(4);
        qint64 previous=qint64(INT_MIN)-1;
        for(int i=0;i<n;++i){
            int t=0,v=0;memcpy(&t,list.constData()+4+i*4,4);
            if(!map(t,v) || v<=previous)return false;
            previous=v;next+=SessionFile::word(v);
        }
        list=next;return true;
    }
};
static QByteArray writeScales(const QByteArray &bytes){
    if(ScaleControls::active.isEmpty())return bytes;
    using namespace SessionFile;
    dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
    DmxWriter doc;doc.import(src,bytes);
    QMap<QString,int> index;
    for(int i=0;i<int(src.nodes.size());++i){
        auto &e=src[i];
        if(e.type=="DmeGameModel" || e.type=="DmeFilmClip")index[clipGuid(e.guid.data())]=i;
    }
    QMap<int,QStringList> targets;
    for(auto id:ScaleControls::active.keys())targets[transforms.value(id).model]<<id;
    QMap<int,QVector<int>> tracks,sets,clipChannels;
    for(int handle:targets.keys()){
        auto ids=targets.value(handle);
        auto first=transforms.value(ids.first());
        int model=index.value(s.uid(handle),-1),shot=index.value(s.uid(first.shot),-1);
        if(model<0 || shot<0)throw std::runtime_error("Scale control model or shot missing.");
        int set=-1;
        for(int j:src[shot].refs("animationSets"))if(j>=0 && src[j].ref("gameModel")==model){set=j;break;}
        auto name=QByteArray(src[model].name.data(),int(src[model].name.size()));
        // AddScaleControl_8e800 writes into the set's existing channels
        // clip. The live logs use the shot's media time, so convert them to
        // that clip's clock. Use a separate clip if the clock cannot hold
        // every key in order.
        int existing=set<0?-1:scaleChannelsClip(src,shot,set);
        ScaleClipClock clipClock;
        if(existing>=0){
            const int tf=src[existing].ref("timeFrame");
            if(tf<0 || src[tf].type!="DmeTimeFrame")existing=-1;
            else{
                clipClock.start=qint64(src.num(tf,"start"));clipClock.offset=qint64(src.num(tf,"offset"));
                clipClock.scale=double(float(src.num(tf,"scale",1.)));
                if(!(clipClock.scale>0 && qIsFinite(clipClock.scale)))existing=-1;
            }
            for(auto id:ids){
                if(existing<0)break;
                const auto &c=curves[ScaleControls::active[id].scalars.first()];
                qint64 previous=qint64(INT_MIN)-1;
                for(auto i=c.keys.constBegin();i!=c.keys.constEnd();++i){
                    int v=0;
                    if(!clipClock.map(i.key(),v) || v<=previous){existing=-1;break;}
                    previous=v;
                }
            }
        }
        ChannelWriter writer(doc,name+"_scale");
        QMap<int,QVector<int>> homes;QVector<int> loose;
        for(auto id:ids){
            auto &live=ScaleControls::active[id];
            auto &c=curves[live.scalars.first()];
            auto label=c.name.toUtf8();
            int i=transforms.value(id).bone;
            auto &bones=src[model].refs("bones");
            int t=i==-1?src[model].ref("transform"):i>=0 && i<int(bones.size())?bones[i]:-1;
            if(t<0 || src[t].find("scale"))throw std::runtime_error("Missing or conflicting scale target.");
            auto value=c.keys.isEmpty()?.1f:c.keys.constBegin().value();
            doc.set(t,"scale",3,real(10*value));
            int op=doc.add("DmeExpressionOperator",label+"_rescale");writer.operators<<op;
            doc.set(op,"expr",5,doc.text("lerp(value, lo, hi)"));doc.set(op,"result",3,real(10*value));
            doc.set(op,"lo",3,real(0));doc.set(op,"hi",3,real(10));doc.set(op,"value",3,real(value));
            live.write(writer);
            if(existing>=0){
                auto &data=writer.samples[label];
                if(!clipClock.remap(data.times) || !clipClock.remap(data.anchors[0]))
                    throw std::runtime_error("Scale control times do not fit the channels clip.");
            }
            writer.scalar(op,"value",label,.1f,value);
            int home=set<0?-1:scaleControlGroup(src,set,t);
            if(home>=0)homes[home]<<writer.controls.last();else loose<<writer.controls.last();
            // AddFloatControlToAnimationSet names the pass-through channel
            // "scaled_%s_channel" after the control.
            int ch=doc.add("DmeChannel","scaled_"+label+"_channel");writer.channels<<ch;
            doc.set(ch,"fromElement",1,word(op));doc.set(ch,"fromAttribute",5,doc.text("result"));
            doc.set(ch,"toElement",1,word(t));doc.set(ch,"toAttribute",5,doc.text("scale"));
            doc.set(ch,"fromIndex",2,word(0));doc.set(ch,"toIndex",2,word(0));doc.set(ch,"mode",2,word(1));
        }
        auto &clock=ScaleControls::active[ids.first()].channels;
        int clip;
        if(set<0){
            set=doc.add("DmeAnimationSet",name);sets[shot]<<set;
            doc.set(set,"gameModel",1,word(model));
            clip=writer.finish(set,clock.start,clock.duration,clock.start);
        }else{
            doc.appendRefs(src,set,"controls",writer.controls);doc.appendRefs(src,set,"operators",writer.operators);
            for(auto it=homes.constBegin();it!=homes.constEnd();++it)doc.appendRefs(src,it.key(),"controls",it.value());
            // x64 fallback for a transform without a grouped transform control.
            int root=src[set].ref("rootControlGroup");
            if(root>=0 && !loose.isEmpty()){
                int group=doc.add("DmeControlGroup","Scale");
                doc.set(group,"controls",15,indexList(loose));doc.set(group,"children",15,refs({}));
                for(auto field:{"visible","selectable","snappable"})doc.set(group,field,4,flag(true));
                doc.appendRefs(src,root,"children",QVector<int>()<<group);
            }
            if(existing>=0){
                // Two sets may share one clip; append each clip only once.
                if(!writer.samples.isEmpty())throw std::runtime_error("Unbound animation channel.");
                clipChannels[existing]+=writer.channels;continue;
            }
            clip=writer.channelClip(clock.start,clock.duration,clock.start);
        }
        tracks[shot]<<channelTrack(doc,QVector<int>()<<clip);
    }
    for(auto it=clipChannels.constBegin();it!=clipChannels.constEnd();++it)
        doc.appendRefs(src,it.key(),"channels",it.value());
    for(int shot:sets.keys())doc.appendRefs(src,shot,"animationSets",sets[shot]);
    for(int shot:tracks.keys())doc.appendRefs(src,shot,"trackGroups",tracks[shot]);
    return doc.encode();
}
