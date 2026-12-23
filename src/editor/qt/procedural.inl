// IDs match movieobjects/proceduralpresets.h. The temporary result for a
// gesture is always computed from the initial keys, even after many previews.
namespace Procedural {
enum Type {None,Default,Zero,Half,One,Playhead,In,Out,Paste,Drop,Jitter,Smooth,Stagger,Hold,Release,Steady,Ramp,Spline,Round};
static const char *names[]={"","Default","Zero","Half","One","Playhead","In","Out","Paste","Drop","Jitter","Smooth","Stagger","Hold","Release","Steady","Ramp","Spline","Round"};
static const char *help[]={"","Blend towards the default control value or reference pose.","Blend values and local positions to zero and rotations to identity. Includes locked offsets.","Blend scalar controls to 0.5.","Blend scalar controls to one.",
    "Hold the pose under the playhead.","Use the pose at the start of the hold region.","Use the pose at the end of the hold region.",
    "Fit copied motion to this selection.","Blend back to the motion beneath the floating layer.",
    "Add random motion.","Average neighbouring samples.","Randomly offset timing within the available falloff.",
    "Pull motion towards the hold region.","Push motion towards the outer falloff edges.","Even out speed along the motion path.",
    "Interpolate between the two inner handles.","Fit a spline through the active shot bookmarks.","Round sharp changes in the motion."};
struct State:FaceState {
    QMap<QString,Samples> poses;
    void setMasks(const QString &id,const SampleMask *hidden){
        const auto shared=hidden[0]&hidden[1]&hidden[2];
        masks[id]=shared;
        for(int axis=0;axis<3;++axis){
            auto key=graphAxisId(id,axis);
            if(hidden[axis]==shared)masks.remove(key);else masks[key]=hidden[axis];
        }
    }
    void publish()const{
        for(auto it=poses.constBegin();it!=poses.constEnd();++it)if(motions.contains(it.key())){
            auto shared=masks.value(it.key());
            setMask(it.key(),shared);
            for(int axis=0;axis<3;++axis)setAxisMask(it.key(),axis,masks.value(graphAxisId(it.key(),axis),shared));
            motions[it.key()].apply(it.value());
        }
        FaceState::apply();
    }
};
struct Command:QUndoCommand {
    int gesture;
    State before,after;
    Command(int g,int type,const State &a,const State &b):gesture(g),before(a),after(b){
        // CQMotionEditorController slot 15 (0x11b400) undo scope name.
        setText(QObject::tr("Apply '%1' Preset").arg(names[type]));
    }
    int id()const{return 534;}
    bool mergeWith(const QUndoCommand *cmd){
        auto other=static_cast<const Command*>(cmd);
        if(other->gesture!=gesture)return false;
        after=other->after;return true;
    }
    void undo(){before.publish();}
    void redo(){after.publish();}
};
static PoseKey blend(PoseKey a,const PoseKey &b,int width,float w){
    if(w<=0)return a;
    if(width==4){
        auto q=TransformGraph::rotation(a).normalized(),r=TransformGraph::rotation(b).normalized();
        TransformGraph::store(a,QQuaternion::slerp(q,r,qMin(w,1.f)).normalized());
    }else for(int i=0;i<width;++i)a.v[i]+=qMin(w,1.f)*(b.v[i]-a.v[i]);
    return a;
}
static PoseKey sample(const Samples &data,int width,int tick,const PoseKey &fallback={}){
    auto i=std::lower_bound(data.constBegin(),data.constEnd(),tick,[](const PoseKey &k,int t){return k.tick<t;});
    PoseKey k;
    if(data.isEmpty())k=fallback;
    else if(i==data.constEnd())k=data.last();
    else if(i->tick==tick || i==data.constBegin())k=*i;
    else{
        int side=QtHeldSide((i-1)->curve,i->curve);
        k=side<0?*(i-1):side>0?*i:blend(*(i-1),*i,width,float((double(tick)-(i-1)->tick)/(double(i->tick)-(i-1)->tick)));
    }
    if(k.tick!=tick)k.curve=0;
    k.tick=tick;return k;
}
static Samples scalar(const Keys &keys){
    Samples data;data.reserve(keys.size());
    for(auto it=keys.constBegin();it!=keys.constEnd();++it)data.append(PoseKey{it.key(),{it.value(),0,0,0},keys.words.value(it.key())});
    return data;
}
struct Copy {
    QString id,label;
    int width=0,parts=0x7e;
    int componentBits()const{return width==3?0x0e:width==4?0x70:0;}
    bool partial()const{return (parts&componentBits())!=componentBits();}
    int edge[4]={};
    Samples keys;
    int leftAnchor=-INT_MAX;
    float low=0,scale=1;
};
struct Channel:Copy {
    float gain=1;
    QtLog log={};
    PoseKey neutral={};
    QString overrideKey;
    Samples target;
    QVector<int> grid;
    int tick(int f)const{return log.tick(log,f);}
    // The native layer changes during a slider drag. Keep each source
    // sample from the first pass, before the preview is published.
    mutable QMap<int,PoseKey> originals;
    PoseKey at(int t)const{
        if(log.below && (keys.isEmpty() || t<keys.first().tick || t>keys.last().tick)){
            PoseKey k={};k.tick=t;
            if(log.below(log,t,k.v))return k;
        }
        PoseKey k=sample(keys,width,t,neutral);
        if(log.sampleCurve || log.sampleTransform){
            auto i=originals.constFind(t);
            if(i!=originals.constEnd())return i.value();
            if(log.sampleCurve)k.v[0]=log.sampleCurve(log,t);
            else log.sampleTransform(log,t,k.v);
            originals.insert(t,k);
        }
        return k;
    }
    QVector<int> exposed(bool bridge=false)const{
        return exposedTicks(log,edge[0],edge[3],keys.isEmpty()?1:keys.first().tick,keys.isEmpty()?0:keys.last().tick,bridge);
    }
    // Capture_11abc0 copies the authored layer including missing finite
    // endpoints. Keep an absolute clock even when pasting on another shot.
    bool clipboard(Copy &copy,int &budget)const{
        if(keys.isEmpty())return true;
        auto range=motionDefaults.selection;
        copy=*this;copy.keys.clear();
        copy.leftAnchor=Floating::anchor(range,s.frame);
        if(copy.leftAnchor==INT_MIN || !log.frame || !(log.fps>0))return false;
        if(width==1 && !lensScaleFor(*curveFor(id),copy.low,copy.scale))return false;
        auto append=[&](PoseKey k){
            double movie=log.frame(log,k.tick)*10000./log.fps;
            if(!qIsFinite(movie) || movie<=-INT_MAX+.5 || movie>=INT_MAX-.5 || --budget<0)return false;
            k.tick=qRound(movie);k.curve=0;
            if(!copy.keys.isEmpty() && k.tick<copy.keys.last().tick)return false;
            if(!copy.keys.isEmpty() && k.tick==copy.keys.last().tick)copy.keys.last()=k;
            else copy.keys.append(k);
            return true;
        };
        int lo=INT_MIN,hi=INT_MAX;
        if(copy.leftAnchor!=-INT_MAX){
            int shot;
            if(!QtMotionShotTick(log,copy.leftAnchor,false,shot) || !QtMotionLayerTick(log,shot,lo) || !append(at(lo)))return false;
        }
        if(range.ticks[3]!=INT_MAX){
            auto right=range.ticks[3]+(range.relative?qRound64(s.frame*10000./s.fps):0);
            int shot;
            if(right<=-INT_MAX || right>=INT_MAX || !QtMotionShotTick(log,int(right),false,shot) ||
               !QtMotionLayerTick(log,shot,hi) || hi<lo)return false;
        }
        for(const auto &k:keys)if(k.tick>lo && k.tick<hi && !append(k))return false;
        return hi==INT_MAX || hi==lo || append(at(hi));
    }
    Samples selection(int limit)const{
        Samples result;
        if(log.sampleCurve || log.sampleTransform){
            // Copy the evaluated motion. The clipboard has no owning DMX
            // curveInfo, and raw key values alone lose interpolation.
            struct Sink {
                const Channel &ch;
                Samples &data;
                int limit;
                bool sample(int t,PoseKey &p)const{
                    p=ch.at(t);p.curve=0;
                    for(int i=0;i<ch.width;++i)if(!qIsFinite(p.v[i]))return false;
                    return ch.width!=4 || qAbs(TransformGraph::rotation(p).lengthSquared()-1.f)<.02f;
                }
                bool push(const PoseKey &p){
                    if(data.size()>=limit)return false;
                    data.append(p);return true;
                }
            } sink{*this,result,limit};
            QVector<int> ticks=exposed();
            ticks<<edge[0]<<edge[3];
            auto add=[&](int t){
                if(t<edge[0] || t>edge[3])return;
                if(t>edge[0])ticks<<t-1;
                ticks<<t;
                if(t<edge[3])ticks<<t+1;
            };
            add(0);if(log.curveRightTick)add(log.curveRightTick);
            for(const auto &k:keys)add(k.tick);
            std::sort(ticks.begin(),ticks.end());
            ticks.erase(std::unique(ticks.begin(),ticks.end()),ticks.end());
            PoseKey prev={};
            if(!sink.sample(ticks.first(),prev) || !sink.push(prev))return {};
            for(int j=1;j<ticks.size();++j){
                PoseKey next={};
                if(!sink.sample(ticks[j],next))return {};
                bool ok=width==1?sampleFloatInterval(sink,prev,next):
                    AnimationFile::sampleTransformInterval(sink,prev,next,width);
                if(!ok)return {};
                prev=next;
            }
            return result;
        }
        for(auto t:exposed())if(t>edge[0] && t<edge[3])result.append(at(t));
        for(auto &k:keys)if(k.tick>edge[0] && k.tick<edge[3])result.append(k);
        result.append(at(edge[0]));if(edge[3]>edge[0])result.append(at(edge[3]));
        std::sort(result.begin(),result.end(),[](const PoseKey &a,const PoseKey &b){return a.tick<b.tick;});
        return result;
    }
    Samples outside;
    bool bind(const QString &key,const int *bounds,bool zero){
        id=key;
        if(auto c=curveFor(id)){
            if(c->shot!=s.shotId)return false;
            width=1;neutral.v[0]=c->neutral;keys=scalar(c->keys);log=c->b;
            label=c->name.toLower();
            if(c->model!=-1)overrideKey=c->flex();
            if(!c->camera.isEmpty() && c->camera==cameraGroups.value(s.uid(s.shotId)).selected){
                if(c->attribute=="fieldofview")overrideKey=lensKey("fov");
                if(c->attribute=="tonemapscale")overrideKey=lensKey("tone");
            }
        }else{
            auto it=motions.constFind(id);
            if(it==motions.constEnd() || !it->animated)return false;
            auto &t=transforms[it->target];
            if(t.shot!=s.shotId || (!zero && currentLink(t.id).flags) || t.drivers[it->rotation].size()!=1 ||
                !it->active(it->log,bounds[0]) || !it->active(it->log,bounds[3]))return false;
            width=it->rotation?4:3;log=it->log;keys=it->keys;
            label=AnimationFile::simple(t.name);
            neutral=motions[staticId(t.id,it->rotation)].base.first();
        }
        for(int i=0;i<4;++i){
            edge[i]=tick(bounds[i]);
            if(edge[i]<=INT_MIN+1 || edge[i]>=INT_MAX-1 || (i && edge[i]<edge[i-1]))return false;
        }
        return qint64(edge[3])-edge[0]<INT_MAX;
    }
    bool bindSelection(const QString &key,const int *bounds,bool zero){
        return bind(key,bounds,zero) && motionLayerEdges(log,bounds,edge);
    }
    void save(State &state)const{
        if(width==1)state.keys[id]=curveFor(id)->keys;else state.poses[id]=keys;
        state.masks[id]=generatedTicks.value(id);
        if(width!=1)for(int axis=0;axis<3;++axis){
            auto key=graphAxisId(id,axis);
            if(generatedTicks.contains(key))state.masks[key]=generatedTicks.value(key);
            else state.masks.remove(key);
        }
        if(!overrideKey.isEmpty())state.overrides[overrideKey]=s.get(overrideKey,-1);
    }
    float weight(int t)const{
        // BlendTowardsPastedSamples uses GetFractionOfTimeBetween on
        // either ramp even if a nonlinear interpolator is selected.
        if(operation!=Paste && operation!=Drop)return motionWeight(t,edge);
        if(t<edge[1])return float(t-edge[0])/float(edge[1]-edge[0]);
        if(t>edge[2])return float(edge[3]-t)/float(edge[3]-edge[2]);
        return 1;
    }
    int operation=0;
    bool timing()const{return operation>=Stagger && operation<=Steady;}
    Samples support;
    SampleMask supportMask;
    QVector<Samples> passes;
    QVector<int> sourceTimes;
    bool prepare(int op,int seed,bool singleTarget,const QVector<Copy> &clipboard,const State &drop,const MotionRecipe &cfg,int &budget,int head=s.frame){
        if(op>=Half && op<=One && width!=1)return false;
        if((op==Hold || op==Release || op==Stagger) && edge[0]==edge[1] && edge[2]==edge[3])return false;
        operation=op;
        const Copy *src=nullptr;
        if(op==Paste){
            for(auto &c:clipboard)if(c.width==width && c.id==id){src=&c;break;}
            if(!src)for(auto &c:clipboard)if(c.width==width && c.label==label){
                if(src)return false;
                src=&c;
            }
            // A single destination can accept another control of the same
            // type. Never broadcast a lone source over an entire group.
            if(!src && singleTarget)for(auto &c:clipboard)if(c.width==width){
                if(src)return false;
                src=&c;
            }
            if(!src)return false;
            // A partial copy can be pasted on a whole transform without
            // silently replacing components that were never copied.
            if(width!=1){
                parts&=src->parts;
                if(!(parts&componentBits()))return false;
            }
        }
        MotionFilter f={};
        for(int i=0;i<2;++i)f.falloff[i]=cfg.falloff[i];f.seed=seed;f.preset=op;f.scale=1;f.iterations=1;
        int frame=qMax(1,tick(head+1)-tick(head));
        f.frame=frame;double rate=qBound(.001,frame*s.fps/10000.,1000.);
        f.interval=qBound(2,qRound(qBound(2,cfg.interval,10000)*rate),1000000);
        f.stagger=qRound(qBound(0,cfg.stagger,100000)*rate);
        if(op==Jitter || op==Smooth){
            f.iterations=qBound(1,op==Jitter?cfg.jitterPasses:cfg.smoothPasses,32);
            f.scale=op==Jitter?(width==3?cfg.positionJitter:cfg.jitter):(width==3?cfg.positionSmooth:cfg.smooth);
            if(!qIsFinite(f.scale) || f.scale<=0)return false;
            f.scale=qMin(f.scale,100.f);
        }
        for(int i=0;i<4;++i){f.edge[i]=edge[i];grid.append(edge[i]);}
        support=keys;supportMask=generatedTicks.value(id);
        const bool prepared=log.sampleCurve || log.sampleTransform || nonlinearFalloff();
        if(prepared && !prepareMotionSpan(log,width,support,edge[0],edge[3],supportMask,budget))return false;
        // The filter uses its own sample rate. Additional playback and
        // boundary keys must not change its random stream or smoothing.
        if(op==Stagger || op==Steady)
            for(const auto &k:keys)if(k.tick>=edge[0] && k.tick<=edge[3])grid.append(k.tick);
        int now=tick(head);
        if(op>Drop && now>=edge[0] && now<=edge[3])grid.append(now);
        for(int t:exposed(!prepared)){
            if(t>=edge[0] && t<=edge[3]){
                if(op<=Drop || op==Stagger || op==Steady)grid.append(t);
            }else if(!prepared && (t<edge[0]-1 || t>edge[3]+1))outside.append(at(t));
        }
        budget-=outside.size();if(budget<0)return false;
        QVector<int> marks;
        if(op==Spline){
            auto track=markTracks.constFind(s.uid(s.shotId));
            if(track!=markTracks.constEnd())for(auto &m:track->marks()){
                int time=QtAnimationTick(log,m.tick,true);
                if(time>=edge[0] && time<=edge[3])marks<<time;
            }
            std::sort(marks.begin(),marks.end());marks.erase(std::unique(marks.begin(),marks.end()),marks.end());
            if(marks.size()<2)return false;
            grid+=marks;
        }
        if(op>=Paste && op!=Drop && op!=Stagger && op!=Steady){
            if((edge[3]-edge[0])/f.interval>budget){budget=-1;return false;}
            for(qint64 t=qint64(edge[0])+f.interval;t<edge[3];t+=f.interval)grid.append(int(t));
        }
        if(op==Drop){
            if(width==1 && drop.keys.contains(id))target=scalar(drop.keys[id]);
            else if(drop.poses.contains(id))target=drop.poses[id];else return false;
            for(auto &k:target){
                k.curve=0;
                if(k.tick>=edge[0] && k.tick<=edge[3])grid.append(k.tick);
            }
            if(target.isEmpty())target<<neutral;
        }
        std::sort(grid.begin(),grid.end());grid.erase(std::unique(grid.begin(),grid.end()),grid.end());
        if(op>Drop){
            if(qint64(grid.size())*f.iterations>budget){budget=-1;return false;}
            budget-=grid.size()*f.iterations;
            sourceTimes=grid;
            Samples source;source.reserve(grid.size());
            for(int t:grid)source.append(at(t));
            int steps=f.iterations;f.iterations=1;
            for(int i=0;i<steps;++i){
                target.clear();
                if(!QtFilterMotion(log,f,width,source.constData(),source.size(),marks.constData(),marks.size(),&target,
                        [](void *data,const PoseKey &k){static_cast<Samples*>(data)->append(k);}) ||
                    target.size()!=source.size())return false;
                if(op==Smooth || op==Jitter)passes.append(target);
                source=target;
            }
        }
        for(const auto &k:support)if(k.tick>=edge[0] && k.tick<=edge[3])grid.append(k.tick);
        // Stamp copied breakpoints too, including sub-frame peaks which
        // would otherwise fall between the regular paste samples.
        if(src){
            if(src->keys.size()>budget){budget=-1;return false;}
            budget-=int(src->keys.size());
            int anchor=Floating::anchor(cfg.selection,head);
            if(anchor==INT_MIN)return false;
            qint64 offset=anchor==-INT_MAX || src->leftAnchor==-INT_MAX?0:qint64(anchor)-src->leftAnchor;
            float lo=0,span=1;
            if(width==1 && !lensScaleFor(*curveFor(id),lo,span))return false;
            Floating::PasteClock clock;
            QVector<int> knots;
            if(!clock.prepare(log,knots,budget))return false;
            for(int t:knots)if(t>=edge[0] && t<=edge[3])grid.append(t);
            for(auto k:src->keys){
                auto movie=k.tick+offset;
                int shot;
                if(movie<=-INT_MAX || movie>=INT_MAX || !QtMotionShotTick(log,int(movie),false,shot) ||
                   !clock.layer(log,shot,k.tick))return false;
                if(width==1 && (lo!=src->low || span!=src->scale))
                    k.v[0]=(src->low+src->scale*k.v[0]-lo)/span;
                if(!target.isEmpty() && k.tick<target.last().tick)return false;
                if(!target.isEmpty() && k.tick==target.last().tick)target.last()=k;
                else target.append(k);
                if(k.tick>=edge[0] && k.tick<=edge[3])grid.append(k.tick);
            }
        }
        // The product of a moving pose and a changing influence is not
        // linear, even between two originally linear samples.
        grid+=falloffTicks(edge);
        int step=prepared?qMin(f.interval,20):frame;
        // Slerping two masked quaternions can move the unselected Euler
        // components between sparse keys. Keep a playback grid in the hold
        // region as well, without changing the filter's own input stream.
        if(width==4 && partial()){
            if((edge[2]-edge[1])/step>budget){budget=-1;return false;}
            for(qint64 t=qint64(edge[1])+step;t<edge[2];t+=step)grid.append(int(t));
        }
        for(int i:{0,2}){
            if((edge[i+1]-edge[i])/step>budget){budget=-1;return false;}
            for(qint64 t=qint64(edge[i])+step;t<edge[i+1];t+=step)grid.append(int(t));
        }
        std::sort(grid.begin(),grid.end());grid.erase(std::unique(grid.begin(),grid.end()),grid.end());
        budget-=grid.size();if(budget<0)return false;
        if(timing() && partial()){
            // A partial retime keeps both old and moved key times.
            budget-=grid.size();if(budget<0)return false;
        }
        if(!src && op<Drop){
            PoseKey value=neutral;
            if(op==Zero)value={0,{0,0,0,width==4?1.f:0.f}};
            else if(op==Half || op==One)value.v[0]=.5f*(op-Zero);
            if(op>=Playhead)value=at(op==Playhead?tick(head):op==In?edge[1]:edge[2]);
            target.append(value);
        }
        return !target.isEmpty();
    }
    // Retiming moves the original sample. Interpolate the time mapping for
    // the sub-frame support samples between consecutive filter inputs.
    int mappedTick(int t)const{
        auto it=std::lower_bound(sourceTimes.constBegin(),sourceTimes.constEnd(),t);
        int i=int(it-sourceTimes.constBegin());
        if(it==sourceTimes.constEnd())return target.last().tick;
        if(!i || *it==t)return target.at(i).tick;
        double fraction=double(t-sourceTimes.at(i-1))/(*it-sourceTimes.at(i-1));
        return target.at(i-1).tick+qRound(fraction*(target.at(i).tick-target.at(i-1).tick));
    }
    bool render(State &state,float amount,bool *invalid=nullptr)const{
        Samples next;next.reserve(grid.size()+support.size()+2);
        auto mask=supportMask;
        for(int t:supportMask)if(t>=edge[0] && t<=edge[3])mask.remove(t);
        for(const auto &k:support)if(k.tick<edge[0])next.append(k);
        int left=edge[0]-1,right=edge[3]+1;
        if(next.isEmpty() || next.last().tick!=left){next.append(at(left));mask.insert(left);}
        auto c=width==1?curveFor(id):nullptr;
        bool changed=false;
        auto previous=keys.constBegin();
        QMap<int,PoseKey> moved;
        Samples unshifted;
        // Rebuild bookmarks from the gesture's initial axes. Selected
        // components follow the time mapping, others keep their old peaks.
        const int selected=(parts>>(width==4?4:1))&7;
        SampleMask prior[3],anchors[3];
        bool independent=width!=1 && partial();
        if(width!=1)for(int axis=0;axis<3;++axis){
            auto key=graphAxisId(id,axis);
            prior[axis]=state.masks.value(key,state.masks.value(id));
            independent|=state.masks.contains(key);
        }
        if(independent)for(int axis=0;axis<3;++axis)for(const auto &k:keys){
            if((selected&(1<<axis)) && k.tick>=edge[0] && k.tick<=edge[3])continue;
            if(!prior[axis].contains(k.tick))anchors[axis].insert(k.tick);
        }
        bool partialTiming=partial() && timing();
        if(partialTiming)unshifted.reserve(grid.size());
        amount=qBound(0.f,amount,1.f);
        float pass=amount*passes.size();
        for(int t:grid){
            auto old=at(t),v=old;
            float strength=weight(t);
            if(timing()){
                if(operation==Hold || operation==Release)strength=1;
                v.tick=t+qRound(double(mappedTick(t)-t)*amount*strength);
                changed|=v.tick!=t;
                if(partialTiming)unshifted.append(old);
            }else if(!passes.isEmpty()){
                int i=qMin(int(pass),passes.size()-1);
                auto a=i?sample(passes.at(i-1),width,t):old;
                auto b=sample(passes.at(i),width,t);
                v=blend(old,blend(a,b,width,pass-i),width,strength);
            }else{
                if(operation==Round)strength=1;
                v=blend(old,sample(target,width,t),width,amount*strength);
            }
            if(partial() && !timing())maskTransform(v,old,width==4,parts);
            if(c && !timing() && strength>0){
                if(c->model!=-1)v.v[0]=qBound(qMin(old.v[0],c->sliderLow),v.v[0],qMax(old.v[0],c->sliderHigh));
                if(c->lensOperator==-1 && (c->attribute=="fieldofview" || c->attribute.endsWith("fov")))
                    v.v[0]=qBound(.001f,v.v[0],179.999f);
            }
            for(int i=0;i<width;++i){
                if(!qIsFinite(v.v[i])){if(invalid)*invalid=true;return false;}
                if(qAbs(v.v[i]-old.v[i])>.0000001f)changed=true;
            }
            if(log.sampleCurve || log.sampleTransform)v.curve=0x0606;
            if(timing())moved.insert(v.tick,v);else next.append(v);
            while(previous!=keys.constEnd() && previous->tick<t)++previous;
            bool anchor=t==edge[0] || t==edge[1] || t==edge[2] || t==edge[3];
            bool authored=anchor || (previous!=keys.constEnd() && previous->tick==t && !supportMask.contains(t));
            if(authored)mask.remove(v.tick);else mask.insert(v.tick);
            if(independent && authored)for(int axis=0;axis<3;++axis)
                if((selected&(1<<axis)) && (anchor || !prior[axis].contains(t)))anchors[axis].insert(v.tick);
        }
        if(!changed)return false;
        if(partialTiming){
            // CDmeTypedLog::BlendTimesUsingTimeSelection masks at the new
            // times and also stamps the original peaks. A vector/quaternion
            // log has only one clock for all three components. Reconstruct
            // its union from the two immutable curves for every preview.
            Samples shifted;shifted.reserve(moved.size());
            for(const auto &k:moved)shifted.append(k);
            auto a=unshifted.constBegin(),b=shifted.constBegin();
            changed=false;
            while(a!=unshifted.constEnd() || b!=shifted.constEnd()){
                bool leftOnly=b==shifted.constEnd() || (a!=unshifted.constEnd() && a->tick<b->tick);
                int t=leftOnly?a->tick:b->tick;
                auto old=sample(unshifted,width,t),v=sample(shifted,width,t);
                maskTransform(v,old,width==4,parts);
                for(int i=0;i<width;++i){
                    if(!qIsFinite(v.v[i])){if(invalid)*invalid=true;return false;}
                    if(qAbs(v.v[i]-old.v[i])>1.e-7f)changed=true;
                }
                if(log.sampleTransform)v.curve=0x0606;
                next.append(v);
                if(a!=unshifted.constEnd() && a->tick==t){
                    if(leftOnly)mask.insert(t);
                    ++a;
                }
                if(!leftOnly)++b;
            }
            if(!changed)return false;
            for(const auto &k:keys)if(k.tick>=edge[0] && k.tick<=edge[3] && !supportMask.contains(k.tick))
                mask.remove(k.tick);
            for(int t:edge)mask.remove(t);
        }else for(const auto &k:moved)next.append(k);
        for(const auto &k:support)if(k.tick>edge[3]){
            if(next.last().tick<right && k.tick!=right){next.append(at(right));mask.insert(right);}
            next.append(k);
        }
        if(next.last().tick<right){next.append(at(right));mask.insert(right);}
        if(!outside.isEmpty()){
            for(const auto &k:outside){next.append(k);mask.insert(k.tick);}
            std::sort(next.begin(),next.end(),[](const PoseKey &a,const PoseKey &b){return a.tick<b.tick;});
        }
        if(c){
            Keys values;
            for(auto &k:next){
                values[k.tick]=k.v[0];
                if(log.sampleCurve)values.words[k.tick]=k.curve;
            }
            state.keys[id]=values;
            if(!overrideKey.isEmpty())state.overrides[overrideKey]=-1;
        }else state.poses[id]=next;
        if(independent){
            const auto all=asSet(graphTimes(next));
            SampleMask hidden[3];
            for(int axis=0;axis<3;++axis)hidden[axis]=all-anchors[axis];
            state.setMasks(id,hidden);
        }else state.masks[id]=mask;
        return true;
    }
};
struct Gesture {
    QVector<Channel> channels;
    State base;
    int type=0,id=0,shot=-1;
    bool modified=false;
    void update(QUndoStack &history,float amount){
        if(!id || shot!=s.shotId || channels.isEmpty())return;
        State after=base;
        bool changed=false;
        if(amount>0)for(auto &c:channels)changed|=c.render(after,amount*c.gain);
        if(!modified && !changed)return;
        history.push(new Command(id,type,base,after));modified=true;
    }
};
} // namespace Procedural
