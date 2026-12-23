    // Offset mode changes the authored graph without discarding recorded
    // detail between its keys. See ifm/grapheditor/curve_genvalues.cpp,
    // GenerateOffsetSampleValues and InterleaveGlobalSampleTimes.
    bool graphOffset=false;
    int newKeyMode=0;
    int pasteMode=2; // Retail default is overwrite; merge keeps, insert shifts.
    bool pasteConnect=false;
    bool graphToolbar=true;
bool graphOutliner=true;
    struct OffsetGuide {
        GraphBlock::Entry a,b;
        GraphBezier::Curve shape;
        int hold; // outgoing hold, or the native incoming hold extension
        double duration()const{return double(b.tick)-a.tick;}
        double value(int tick)const{
            if(tick<=a.tick)return a.value;
            if(tick>=b.tick)return b.value;
            if(hold)return hold&1?a.value:b.value;
            return a.value+shape.value((double(tick)-a.tick)/duration(),double(b.value)-a.value);
        }
        int timeAt(int t,const OffsetGuide &from)const{
            // Work in double before subtracting preroll from positive ticks.
            return int(a.tick+qRound64((double(t)-from.a.tick)*duration()/from.duration()));
        }
    };
    OffsetGuide originalGuide(const GraphBlock::Entry &a,const GraphBlock::Entry &b)const{
        Tangent segment={a,b,{0,0},1};
        auto state=graphTangentState.value(curve->id).value(a.tick);
        // A free tangent edit can intentionally leave a hold in the log
        // while replacing its guide, or select Step without changing the log.
        int hold=state.outMode==3?1:state.outTime>0?0:heldHandles(a,b);
        return {a,b,fitSegment(segment,curve->keys),hold};
    }
    double offsetPlayback(int t)const{
        double value=curve->sample(t);
        if(keyType()==2 && !nativeInterpolation(curve)){
            // A plain quaternion layer plays through slerp. Choose the
            // angle branch closest to the unwrapped graph coordinate.
            double raw=graph.component(graph.sample(graph.source,t));
            value=raw+360.*std::round((value-raw)/360.);
        }
        return value;
    }
    bool bakeOffset(GraphChange &edit,const OffsetGuide &from,const OffsetGuide &to,const QMap<int,OffsetGuide> *oldSegments=nullptr)const{
        const int lo=to.a.tick,hi=to.b.tick;
        if(lo>=hi || from.a.tick>=from.b.tick)return false;
        const auto &data=curve->keys;
        bool native=nativeInterpolation(curve);
        if(native){
            // Only change the two sides we are replacing. A zero word
            // alone means use the log-wide default on both sides.
            int a=edit.values.words.value(lo),b=edit.values.words.value(hi);
            edit.values.words[lo]=((a?a:curve->b.defaultCurve)&0xff00)|6;
            edit.values.words[hi]=((b?b:curve->b.defaultCurve)&255)|0x0600;
        }
        if(to.duration()<=1)return true;
        SampleMask samples;
        auto include=[&](int t){if(t>lo && t<hi)samples.insert(t);};
        // Retain source sample times, including fractional frames, in the
        // new interval. Also keep the destination's vector sample times.
        for(auto it=data.upperBound(from.a.tick);it!=data.constEnd() && it.key()<from.b.tick;++it)
            include(to.timeAt(it.key(),from));
        if(keyType())for(auto it=data.upperBound(lo);it!=data.constEnd() && it.key()<hi;++it)
            samples.insert(it.key());
        // A previously prepared drag can have already placed one-tick
        // cuts and compressed runs. Never overwrite an intervening key.
        const auto &dest=edit.values;
        for(auto it=dest.upperBound(lo);it!=dest.constEnd() && it.key()<hi;++it){
            if(!edit.generated.contains(it.key()))return false;
            samples.insert(it.key());
        }
        if(native){
            // Protect subframe cuts on sibling axes before linearizing a
            // shared interpolation word, even on a very short segment.
            auto it=data.lowerBound(lo);
            if(it!=data.constBegin())--it;
            for(;it!=data.constEnd() && it.key()<hi;++it){
                auto next=it+1;if(next==data.constEnd())break;
                int left=data.words.value(it.key()),right=data.words.value(next.key());
                if(!left)left=curve->b.defaultCurve;
                if(!right)right=curve->b.defaultCurve;
                int side=QtHeldSide(left,right);
                if(side)include(side<0?next.key()-1:it.key()+1);
                else if((left&255)!=6 || (right>>8)!=6){
                    for(int i=1;i<4;++i)include(int(std::round(it.key()+(double(next.key())-it.key())*(i*.25))));
                }
            }
        }
        // Retail UpdateEditLayer uses twice the movie frame rate. Include
        // the extra half-intervals near the endpoints and the last tick.
        double a=to.a.frame,b=to.b.frame;
        if(!qIsFinite(a) || !qIsFinite(b) || b<a || a<=INT_MIN+2. || b>=INT_MAX-2.)return false;
        double firstSample=(std::floor(a*2)+1)*.5;
        double early=firstSample-a>.25?firstSample-.25:firstSample+.25;
        if(early<b)include(graphTick(early,true));
        // Skip duplicate subframes when the clip maps many frames to one tick.
        if((b-a)*2>to.duration()){
            for(int t=lo+1;t<hi;++t)samples.insert(t);
        }else{
            for(double f=firstSample;f<b;f+=.5)include(graphTick(f,true));
        }
        if(b-.25>a)include(graphTick(b-.25,true));
        include(hi-1);
        if(to.hold&2)include(lo+1);
        for(int t:samples){
            int prev=from.timeAt(t,to);
            double baseline=from.value(prev);
            if(oldSegments){
                auto it=oldSegments->upperBound(prev);
                if(it!=oldSegments->cbegin())baseline=(--it)->value(prev);
            }
            double value=to.value(t)+(offsetPlayback(prev)-baseline);
            if(!qIsFinite(value) || !allowed(float(value)))return false;
            if(keyType() && curve->b.sampleTransform){
                PoseKey pose;
                if(!graph.motion->evaluate(t,pose))return false;
                edit.bakeBase[t]=pose;
            }
            edit.poses.remove(t);
            edit.values[t]=float(value);edit.generated.insert(t);
            if(native)edit.values.words[t]=0x0606;
        }
        return true;
    }
    // Paste changes the ordering of knots. Like the reordered branch
    // of GenerateCurveSamples (0x73ffe0), evaluate the previous guide
    // piecewise when a replacement crosses deleted destination keys.
    bool offsetPastedKeys(GraphChange &edit)const{
        using Entry=GraphBlock::Entry;
        const auto hidden=sampleMask();
        const auto saved=graphTangentState.value(curve->id);
        const auto &data=curve->keys;
        QVector<Entry> knots;
        Keys baseline=data;
        QSet<int> split;
        for(auto it=edit.values.cbegin();it!=edit.values.cend();++it){
            int t=it.key();
            if(edit.generated.contains(t))continue;
            knots.append(Entry{t,curve->frame(t),it.value(),{},false});
            if(!data.contains(t) || hidden.contains(t)){
                split.insert(t);
                baseline[t]=evaluatedGraphValue(curve,t);
            }
        }
        auto pasted=[&](int t){return edit.selection.contains(t);};
        auto style=[&](int t){
            return edit.styles.value(t,pasted(t)?TangentState{}:saved.value(t));
        };
        for(int i=0;i+1<knots.size();++i){
            auto a=knots[i],b=knots[i+1];
            if(!pasted(a.tick) && !pasted(b.tick))continue;
            QMap<int,OffsetGuide> old;
            auto prev=a;prev.value=baseline.value(a.tick);
            for(auto it=baseline.upperBound(a.tick);it!=baseline.cend() && it.key()<=b.tick;++it){
                if(it.key()!=b.tick && hidden.contains(it.key()))continue;
                Entry next={it.key(),curve->frame(it.key()),it.value(),{},false};
                if(split.contains(prev.tick) || split.contains(next.tick)){
                    Tangent seg={prev,next,{0,0},1};
                    old.insert(prev.tick,{prev,next,fittedShape(seg,baseline,curve->id,nullptr),heldHandles(prev,next)});
                }else old.insert(prev.tick,originalGuide(prev,next));
                prev=next;
            }
            if(old.isEmpty())return false;
            double span=double(b.tick)-a.tick,delta=double(b.value)-a.value;
            GraphBezier::Curve shape={delta,delta};
            auto side=[&](int j,bool incoming,double &m,double &w){
                auto state=style(knots[j].tick);
                int mode=incoming?state.inMode:state.outMode;
                int duration=incoming?state.inTime:state.outTime;
                if(mode==2 && j && j+1<knots.size()){
                    auto &l=knots[j-1],&r=knots[j+1];
                    if(splineTriple(l.value,knots[j].value,r.value))
                        m=(double(r.value)-l.value)*span/(double(r.tick)-l.tick);
                }else if(mode==0 && duration>0){
                    m=(incoming?-state.inDelta:state.outDelta)*span/duration;
                    if(state.flags&4)w=qMin(.999,duration/span);
                }
            };
            side(i,false,shape.m0,shape.w0);
            side(i+1,true,shape.m1,shape.w1);
            int hold=style(a.tick).outMode==3?1:0;
            if(nativeInterpolation(curve)){
                int l=edit.values.words.value(a.tick),r=edit.values.words.value(b.tick);
                if(((l?l:curve->b.defaultCurve)&255)==15)hold|=1;
                if(((r?r:curve->b.defaultCurve)>>8)==15)hold|=2;
            }
            OffsetGuide to={a,b,shape,hold};
            if(!bakeOffset(edit,to,to,&old))return false;
            edit.styles[a.tick]=style(a.tick);edit.styles[b.tick]=style(b.tick);
            rememberSegment(edit,a,b,shape);
        }
        if(!data.isEmpty() && !knots.isEmpty()){
            int firstKey=knots.first().tick,lastKey=knots.last().tick;
            if(pasted(firstKey) && !offsetTail(edit,firstKey,firstKey,true))return false;
            if(pasted(lastKey) && !offsetTail(edit,lastKey,lastKey,false))return false;
        }
        return true;
    }
    bool offsetSegment(GraphChange &edit,const GraphBlock::Entry &a,const GraphBlock::Entry &b,
                       int mode,double m0,double m1,double w0,double w1)const{
        GraphBezier::Curve shape={m0,m1,w0,w1};
        if(mode==Linear)shape={double(b.value)-a.value,double(b.value)-a.value};
        return bakeOffset(edit,originalGuide(a,b),OffsetGuide{a,b,shape,mode==Stepped?1:0});
    }
    // The first/last key may sit inside a longer layer. Translate the
    // neighboring unkeyed lead-in or tail along with that endpoint, even
    // when this component has just one authored key. Other components
    // still sample the unchanged layer at the destination time.
    bool offsetTail(GraphChange &edit,int src,int dst,bool lead)const{
        const auto &data=curve->keys;
        int bound=lead?data.constBegin().key():(data.constEnd()-1).key();
        if(bound==src)return true;
        qint64 dt=qint64(dst)-src;
        double dv=double(edit.values.value(dst))-(data.contains(src)?data.value(src):offsetPlayback(src));
        auto outside=[&](int t){return lead?t<dst:t>dst;};
        auto first=lead?data.constBegin():data.upperBound(src);
        auto end=lead?data.lowerBound(src):data.constEnd();
        SampleMask ticks;
        for(auto it=first;it!=end;++it){
            qint64 shifted=qint64(it.key())+dt;
            if(shifted<=INT_MIN || shifted>=INT_MAX)return false;
            ticks.insert(int(shifted));
        }
        if(dt){
            // Keep available sibling sample times and include a quarter
            // frame grid as in UpdateEditLayer_7414a0's outer ranges.
            for(auto it=data.constBegin();it!=data.constEnd();++it)if(outside(it.key()))ticks.insert(it.key());
            int lo=lead?qMin(bound,int(bound+dt)):dst;
            int hi=lead?dst:qMax(bound,int(bound+dt));
            double a=qMax(double(this->first),curve->frame(lo)),b=qMin(double(last),curve->frame(hi));
            for(double f=std::floor(a*4)*.25+.25;f<b;f+=.25){
                int t=graphTick(f,true);if(t>lo && t<hi)ticks.insert(t);
            }
        }
        for(int t:ticks){
            if(edit.values.contains(t) && !edit.generated.contains(t))continue;
            int old=int(qBound(qint64(qMin(src,bound)),qint64(t)-dt,qint64(qMax(src,bound))));
            double v=(dt?offsetPlayback(old):data.value(old))+dv;
            if(!qIsFinite(v) || !allowed(float(v)))return false;
            edit.values[t]=float(v);edit.generated.insert(t);
            if(dt && nativeInterpolation(curve))edit.values.words[t]=0x0606;
        }
        return true;
    }
    bool offsetMovedKeys(GraphChange &edit,const QMap<int,int> &target,KeyOperation op,double valueScale=1)const{
        if(target.isEmpty() || op==PasteKeys || op==ReverseKeys)return true;
        auto hidden=sampleMask();
        const auto &data=curve->keys;
        const auto states=graphTangentState.value(curve->id);
        // A directly selected playback sample is itself the desired edit.
        // It has no separate guide key from which to derive another offset.
        for(auto i=target.constBegin();i!=target.constEnd();++i)if(hidden.contains(i.key()))return true;

        struct Knot {
            GraphBlock::Entry before,after;
            TangentState state;
            bool changed()const{return before.tick!=after.tick || before.value!=after.value;}
        };
        QVector<Knot> knots;
        for(auto it=data.constBegin();it!=data.constEnd();++it){
            int src=it.key();if(hidden.contains(src))continue;
            int dst=target.value(src,src);
            // A crossing destroys the old adjacency. Keep the already
            // prepared sample edit instead of rescaling the wrong interval.
            if(!knots.isEmpty() && knots.last().after.tick>=dst)return true;
            if(!edit.values.contains(dst))return false;
            knots.append(Knot{{src,curve->frame(src),it.value(),{},false},
                              {dst,curve->frame(dst),edit.values.value(dst),{},false},states.value(src)});
        }
        if(knots.isEmpty())return true;
        if(knots.first().changed() && !offsetTail(edit,knots.first().before.tick,knots.first().after.tick,true))return false;
        if(knots.last().changed() && !offsetTail(edit,knots.last().before.tick,knots.last().after.tick,false))return false;
        for(int i=0;i+1<knots.size();++i){
            const auto &left=knots.at(i),&right=knots.at(i+1);
            if(!left.changed() && !right.changed() && (valueScale==1 || (!target.contains(left.before.tick) && !target.contains(right.before.tick))))continue;
            auto from=originalGuide(left.before,right.before);
            OffsetGuide to={left.after,right.after,from.shape,from.hold};
            double length=to.duration();
            if(length>1 && !to.hold){
                // Manual controls move with their key. Weighted handles
                // keep their duration. Unweighted handles keep their slope.
                auto adjust=[&](int j,int mode,double &m,double &w){
                    if(mode==1 || mode==2){
                        int a=i,b=i+1;
                        if(mode==2 && j>0 && j+1<knots.size() &&
                           splineTriple(knots.at(j-1).after.value,knots.at(j).after.value,knots.at(j+1).after.value)){
                            a=j-1;b=j+1;
                        }
                        const auto &p=knots.at(a).after,&q=knots.at(b).after;
                        m=(double(q.value)-p.value)*length/(double(q.tick)-p.tick);
                        w=GraphBezier::normal;
                    }else if(op==ScaleKeys && target.contains(knots.at(j).before.tick)){
                        m*=valueScale;
                    }else if(knots.at(j).state.flags&4){
                        double newWeight=qBound(1.,w*from.duration(),length-1)/length;
                        m*=w/newWeight;w=newWeight;
                    }else if(!(knots.at(j).state.flags&4)){
                        w=GraphBezier::normal;m*=length/from.duration();
                    }
                };
                adjust(i,left.state.outMode,to.shape.m0,to.shape.w0);
                adjust(i+1,right.state.inMode,to.shape.m1,to.shape.w1);
            }
            if(!bakeOffset(edit,from,to))return false;
            if(length<=1)continue;
            // Persist the guide, not a fit to the newly offset playback.
            for(const auto *k:{&left,&right}){
                int t=k->after.tick;
                if(!edit.styles.contains(t))edit.styles[t]=k->state;
                if(k->changed() || (valueScale!=1 && target.contains(k->before.tick)))edit.styles[t].flags|=1;
            }
            if(to.hold&1)edit.styles[to.a.tick].outMode=3;
            else rememberSegment(edit,to.a,to.b,to.shape);
        }
        return true;
    }
