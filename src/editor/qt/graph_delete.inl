    // Retail 0x73f200 operates on ordered graph keys. Remove Keys only
    // changes bookmarks and tangent state. Delete Keys rebuilds playback
    // across each gap, including the generated samples on either side.
    bool prepareKeyDeletion(GraphChange &edit,bool remove)const{
        const auto &data=curve->keys;
        edit.values=data;
        const auto hidden=sampleMask();
        edit.generated=hidden;
        const auto styles=graphTangentState.value(curve->id);
        QVector<GraphBlock::Entry> keep;
        SampleMask gaps;
        bool gap=false;
        for(auto i=data.constBegin();i!=data.constEnd();++i){
            int t=i.key();
            if(picked.contains(t)){
                if(remove)edit.generated.insert(t);
                else{edit.values.remove(t);edit.generated.remove(t);}
                if(!hidden.contains(t))gap=true;
                continue;
            }
            if(hidden.contains(t))continue;
            if(gap)gaps.insert(keep.size());
            gap=false;
            keep.append({t,curve->frame(t),i.value(),{},false});
        }
        if(gap)gaps.insert(keep.size());
        if(remove){
            for(int i:gaps){
                auto reset=[&](int t,bool incoming){
                    if(!styles.contains(t))return;
                    auto state=edit.styles.value(t,styles.value(t));
                    if(incoming){state.inTime=0;state.inDelta=0;}
                    else{state.outTime=0;state.outDelta=0;}
                    edit.styles[t]=state;
                };
                if(i)reset(keep[i-1].tick,false);
                if(i<keep.size())reset(keep[i].tick,true);
            }
            return true;
        }
        for(int i:gaps){
            // Trim orphaned lead-in and tail samples. A surviving adjacent
            // segment with no graph handles uses the log's interpolation.
            auto it=i?data.upperBound(keep[i-1].tick):data.constBegin();
            for(;it!=data.constEnd() && (i==keep.size() || it.key()<keep[i].tick);++it){
                edit.values.remove(it.key());edit.generated.remove(it.key());
            }
            if(!i || i==keep.size())continue;
            const auto &a=keep[i-1],&b=keep[i];
            auto left=styles.value(a.tick),right=styles.value(b.tick);
            if(!styles.contains(a.tick) && !styles.contains(b.tick))continue;
            const double duration=double(b.tick)-a.tick;
            const double delta=double(b.value)-a.value;
            auto slope=[&](int j,int mode,int time,float value){
                if(mode==2 && j>0 && j+1<keep.size()){
                    const auto &p=keep[j-1],&n=keep[j+1];
                    return (double(n.value)-p.value)*duration/(double(n.tick)-p.tick);
                }
                if(mode==1 || mode==2 || time<=0)return delta;
                return double(value)*duration/time;
            };
            auto weight=[&](int flags,int mode,int time){
                return (flags&4) && !mode && time>0?qMin(.999,double(time)/duration):GraphBezier::normal;
            };
            int kind=left.outMode==3?Stepped:left.outMode==1 && right.inMode==1?Linear:Spline;
            if(!buildSegment(edit,a,b,kind,slope(i-1,left.outMode,left.outTime,left.outDelta),
                             slope(i,right.inMode,right.inTime,-right.inDelta),
                             weight(left.flags,left.outMode,left.outTime),weight(right.flags,right.inMode,right.inTime)))return false;
            // A shared transform sample may be reinserted by buildSegment
            // to carry other components. It is no longer an authored key.
            if(keyType())for(auto j=edit.values.upperBound(a.tick);j!=edit.values.end() && j.key()<b.tick;++j)
                edit.generated.insert(j.key());
        }
        return !edit.values.isEmpty() || curve->allowEmpty();
    }
