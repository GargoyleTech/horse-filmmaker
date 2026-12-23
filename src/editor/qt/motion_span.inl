// A split inside a native spline changes its neighbors even when every
// original control point stays put. Find independent seams on either side,
// retain the untouched controls beyond them, and reconstruct the intervening
// playback from the original session before publishing any drag preview.
static bool prepareMotionSpan(const QtLog &log,int width,Samples &keys,int lo,int hi,SampleMask &mask,int &budget){
    if(lo>hi || lo<=INT_MIN+1 || hi>=INT_MAX-1 || budget<0)return false;
    const bool curved=log.sampleCurve || log.sampleTransform;
    if(!curved && keys.isEmpty() && !log.below)return true;
    struct Span {
        const QtLog &log;
        const Samples &raw;
        int width;
        Samples data;
        int limit;
        bool sample(int t,PoseKey &p)const{
            p={};p.tick=t;
            if(log.below && (raw.isEmpty() || t<raw.first().tick || t>raw.last().tick)){
                if(!log.below(log,t,p.v))return false;
            }else if(log.sampleCurve)p.v[0]=log.sampleCurve(log,t);
            else if(log.sampleTransform){
                if(!log.sampleTransform(log,t,p.v)){
                    // A quaternion without an explicit left edge has no
                    // valid rotation before its first authored sample.
                    if(log.validLeftEdge || raw.isEmpty() || t>=raw.first().tick)return false;
                    p=raw.first();p.tick=t;
                }
            }else p=Procedural::sample(raw,width,t);
            p.curve=log.sampleCurve || log.sampleTransform?0x0606:0;
            for(int i=0;i<width;++i)if(!qIsFinite(p.v[i]))return false;
            return width!=4 || qAbs(TransformGraph::rotation(p).lengthSquared()-1.f)<.02f;
        }
        bool push(const PoseKey &p){
            if(data.size()>=limit)return false;
            data.append(p);return true;
        }
    } span{log,keys,width,{},int(qMin<qint64>(INT_MAX,qint64(keys.size())+budget))};
    auto code=[&](int i){return keys.at(i).curve?keys.at(i).curve:log.defaultCurve;};
    auto spline=[&](int side){
        return width!=4 && (side<=1 || side==5 || (side>=7 && side<=9) || (side>=11 && side<=13));
    };
    auto dependent=[&](int i){
        if(!curved || i<0 || i+1>=keys.size())return false;
        int x=code(i)&255,y=code(i+1)>>8;
        return x!=15 && y!=15 && (spline(x) || spline(y));
    };
    auto same=[&](int i){
        PoseKey v;
        if(!span.sample(keys.at(i).tick,v))return false;
        for(int j=0;j<width;++j)if(qAbs(double(v.v[j])-keys.at(i).v[j])>1.e-7)return false;
        return true;
    };
    int a=lo-1,z=hi+1;
    int left=-1,right=keys.size();
    for(int i=0;i<keys.size();++i){
        int t=keys.at(i).tick;
        if(t<lo)left=i;
        if(t>hi){right=i;break;}
    }
    if(curved){
        while(left>0 && (dependent(left-1) || !same(left)))--left;
        while(right+1<keys.size() && (dependent(right) || !same(right)))++right;
        if(left>=0)a=keys.at(left).tick;
        if(right<keys.size())z=keys.at(right).tick;
        if(!log.below){
            if(left<=0 && log.validLeftEdge && a>0)a=0;
            if(right>=keys.size()-1 && log.curveRightTick>z)z=log.curveRightTick;
        }
    }
    // Extending a finite top layer across an empty gap must keep the
    // underlying animation visible up to the start of the edit.
    if(log.below && !keys.isEmpty()){
        if(hi<keys.first().tick)z=keys.first().tick;
        if(lo>keys.last().tick)a=keys.last().tick;
    }
    QVector<int> ticks;
    auto guard=[&](int t){
        if(t<a || t>z)return;
        ticks<<t;
        if(t>a)ticks<<t-1;
        if(t<z)ticks<<t+1;
    };
    ticks<<a<<lo-1<<lo<<hi<<hi+1<<z;
    if(curved){guard(0);if(log.curveRightTick)guard(log.curveRightTick);}
    for(const auto &k:keys)if(k.tick>=a && k.tick<=z){
        if(curved)guard(k.tick);else ticks<<k.tick;
    }
    if(log.below){
        auto lower=exposedTicks(log,a,z,keys.isEmpty()?1:keys.first().tick,keys.isEmpty()?0:keys.last().tick);
        for(int t:lower)guard(t);
    }
    std::sort(ticks.begin(),ticks.end());
    ticks.erase(std::unique(ticks.begin(),ticks.end()),ticks.end());
    if(ticks.size()>span.limit){budget=-1;return false;}
    PoseKey p;
    if(!span.sample(a,p) || !span.push(p))return false;
    for(int i=1;i<ticks.size();++i){
        PoseKey next;
        if(!span.sample(ticks[i],next))return false;
        bool ok=width==1?sampleFloatInterval(span,p,next):
                         AnimationFile::sampleTransformInterval(span,p,next,width);
        if(!ok){budget=-1;return false;}
        p=next;
    }
    // At a stable seam, the untouched half of the interpolation word
    // still controls the segment on the far side.
    if(curved && left>=0 && a==keys.at(left).tick)
        span.data.first().curve=(code(left)&0xff00)|6;
    if(curved && right<keys.size() && z==keys.at(right).tick)
        span.data.last().curve=(code(right)&255)|0x0600;
    Samples result;
    int j=0;
    while(j<keys.size() && keys.at(j).tick<a)result.append(keys.at(j++));
    for(const auto &v:span.data){
        if(j<keys.size() && keys.at(j).tick==v.tick)++j;
        else{
            if(--budget<0)return false;
            mask.insert(v.tick);
        }
        result.append(v);
    }
    while(j<keys.size())result.append(keys.at(j++));
    keys.swap(result);return true;
}

static bool prepareMotionSpan(const QtLog &log,Keys &values,int lo,int hi,SampleMask &mask,int &budget){
    Samples data=Procedural::scalar(values);
    if(!prepareMotionSpan(log,1,data,lo,hi,mask,budget))return false;
    values.clear();
    for(const auto &k:data){
        values.insert(k.tick,k.v[0]);
        if(log.sampleCurve)values.words[k.tick]=k.curve;
    }
    return true;
}
