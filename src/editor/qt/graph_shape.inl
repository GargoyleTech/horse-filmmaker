    // 0x744ea0 defers to 0x744200 for nearly constant triples.
    static bool splineTriple(float a,float b,float c){
        return qMax(a,qMax(b,c))-qMin(a,qMin(b,c))>=1.e-5f;
    }
    // The action IDs match graphShapes. Retail applies a preset to a
    // key's handles, including a single selected key between two neighbors.
    enum Shape { Linear, Spline, Flat, Stepped, Unified, Isometric, Weighted, Unweighted, Reevaluate };
    bool deferTangents=false;
    bool shapeKeys(int mode){
        if(!curve || this->mode!=2 || drag || box)return false;
        emit editing();syncSelection();
        if(multi())return shapeRows(mode);
        if(picked.isEmpty()){graphNotice(tr("Select a key or tangent handle."));return false;}
        GraphChange edit;
        if(!makeShape(mode,edit)){graphNotice(tr("Curve exceeds the valid range of this control."));return false;}
        applyKeys(edit);
        return true;
    }
    // In a stepped interval, changing the opposite handle must not
    // smooth out the cut. Recognize native Hold and the baked one-tick
    // transition used in an ordinary log.
    int heldHandles(const GraphBlock::Entry &a,const GraphBlock::Entry &b)const{
        const auto &data=curve->keys;
        int held=0;
        if(nativeInterpolation(curve)){
            int left=data.words.value(a.tick),right=data.words.value(b.tick);
            if(((left?left:curve->b.defaultCurve)&255)==15)held|=1;
            if(((right?right:curve->b.defaultCurve)>>8)==15)held|=2;
        }
        if(a.value==b.value || double(b.tick)-a.tick<=1)return held;
        bool left=data.contains(b.tick-1),right=data.contains(a.tick+1);
        for(auto it=data.upperBound(a.tick);(left || right) && it!=data.constEnd() && it.key()<b.tick;++it){
            left=left && it.value()==a.value;
            right=right && it.value()==b.value;
        }
        return held|(left?1:0)|(right?2:0);
    }
    // Work in the current graph aspect as in SetTangentsUnified_745400
    // and SetTangentsIsometric_744500. Store each slope in its own
    // interval's normalized units, even when the intervals differ in length.
    void pairHandles(int mode,int sides,double inFrames,double outFrames,
                     GraphBezier::Curve &in,GraphBezier::Curve &out)const{
        if(inFrames<=0 || outFrames<=0 || high<=low)return;
        const double scaleX=double(timeWidth())/qMax(1,span);
        const double scaleY=double(graphScaleHeight())/nativeDelta(curve,high-low);
        const double left=inFrames*scaleX,right=outFrames*scaleX;
        double ix=left*in.w1,iy=in.m1*in.w1*scaleY;
        double ox=right*out.w0,oy=out.m0*out.w0*scaleY;
        double il=hypot(ix,iy),ol=hypot(ox,oy);
        if(mode==Unified){
            // A single selected handle follows the unselected one.
            double dx=sides==3?ix+ox:sides==1?ox:ix;
            double dy=sides==3?iy+oy:sides==1?oy:iy;
            double c=dx/hypot(dx,dy),slope=dy/dx/scaleY;
            if(sides&1){in.m1=slope*left;in.w1=qBound(.04,c*il/left,.96);}
            if(sides&2){out.m0=slope*right;out.w0=qBound(.04,c*ol/right,.96);}
        }else{
            double length=sides==3?(il+ol)*.5:sides==1?ol:il;
            if(sides&1)in.w1=qBound(.04,in.w1*length/il,.96);
            if(sides&2)out.w0=qBound(.04,out.w0*length/ol,.96);
        }
    }
    bool makeShape(int mode,GraphChange &edit)const{
        edit.values=curve->keys;edit.generated=sampleMask();edit.selection=picked;
        if(mode==Weighted)return true; // Weighting enables free handle lengths without reshaping.
        // The spline uses actual adjacent authored keys. A disjoint
        // selection must never erase or skip the keys between its members.
        QVector<GraphBlock::Entry> knots;
        QVector<int> sides;
        bool samplesOnly=(picked-edit.generated).isEmpty();
        const auto &data=curve->keys;
        for(auto it=data.constBegin();it!=data.constEnd();++it){
            int tick=it.key();
            bool hit=picked.contains(tick);
            if(edit.generated.contains(tick) && !(samplesOnly && hit))continue;
            double frame=curve->frame(tick);
            if(!inShot(frame))continue;
            knots.append(GraphBlock::Entry{tick,frame,it.value(),{},false});
            int mask=hit?(mode==Reevaluate?3:selectedSides(tick)):0;
            if(hit && mode==Stepped)mask=2;
            if(hit && mode==Unweighted)mask=3;
            sides.append(mask);
        }
        if(knots.size()<2)return true;
        int end=knots.size()-1;
        const auto states=graphTangentState.value(curve->id);
        if(mode==Reevaluate){
            // Enter rebuilds the selected keys and the adjoining segments.
            // Offset evaluates against the current (possibly free) handles.
            for(int i=0;i<end;++i){
                if(!sides[i] && !sides[i+1])continue;
                const auto &a=knots[i],&b=knots[i+1];
                auto from=originalGuide(a,b);
                if(from.hold&2)continue;
                auto v=from.shape;
                auto recalc=[&](int j,int type,double &m,double &w){
                    if(type!=1 && type!=2)return;
                    int first=i,last=i+1;
                    if(type==2 && j && j<end && splineTriple(knots[j-1].value,knots[j].value,knots[j+1].value)){first=j-1;last=j+1;}
                    auto &l=knots[first],&r=knots[last];
                    m=(double(r.value)-l.value)*from.duration()/(double(r.tick)-l.tick);
                    w=GraphBezier::normal;
                };
                recalc(i,states.value(a.tick).outMode,v.m0,v.w0);
                recalc(i+1,states.value(b.tick).inMode,v.m1,v.w1);
                if(graphOffset && v.m0==from.shape.m0 && v.m1==from.shape.m1 &&
                   v.w0==from.shape.w0 && v.w1==from.shape.w1)continue;
                if(!buildSegment(edit,a,b,from.hold?Stepped:Spline,v.m0,v.m1,v.w0,v.w1))return false;
                if(!from.hold)rememberSegment(edit,a,b,v);
            }
            return true;
        }
        QVector<GraphBezier::Curve> shapes(end);
        QVector<int> held(end);
        for(int i=0;i<end;++i){
            if(!sides[i] && !sides[i+1])continue;
            const auto &a=knots[i],&b=knots[i+1];
            auto saved=states.value(a.tick);
            held[i]=saved.outMode==3?1:saved.outTime>0?0:heldHandles(a,b);
            // Avoid fitting a segment that will have both handles
            // replaced. A step has no measurable slope on its held side.
            bool both=(sides[i]&2) && (sides[i+1]&1);
            if(held[i] || mode==Stepped || (both && (mode==Linear || mode==Spline || mode==Flat))){
                shapes[i]={0,0};
            }else{
                Tangent t={};t.a=a;t.b=b;
                shapes[i]=fitSegment(t,data);
            }
        }
        const auto before=shapes;
        for(int i=0;i<=end;++i){
            int mask=sides[i];if(!mask)continue;
            if(mode==Unified || mode==Isometric){
                if(i && i<end && !held[i-1] && !held[i])
                    pairHandles(mode,mask,knots[i].frame-knots[i-1].frame,knots[i+1].frame-knots[i].frame,
                                shapes[i-1],shapes[i]);
                continue;
            }
            if(mode==Stepped)continue;
            // CGraphCurveKey::Unk_744ea0 uses the secant through
            // the two neighbors. Endpoints and near-constant triples
            // fall back to a straight tangent on each side.
            bool spline=mode==Spline && i && i<end;
            double slope=0;
            if(spline){
                const auto &a=knots[i-1],&b=knots[i],&c=knots[i+1];
                spline=splineTriple(a.value,b.value,c.value);
                slope=(double(c.value)-a.value)/(double(c.tick)-a.tick);
            }
            auto set=[&](int j,double &m,double &w){
                w=GraphBezier::normal;
                if(mode==Unweighted)return;
                m=mode==Flat?0:spline?slope*(double(knots[j+1].tick)-knots[j].tick)
                                     :double(knots[j+1].value)-knots[j].value;
            };
            if((mask&1) && i)set(i-1,shapes[i-1].m1,shapes[i-1].w1);
            if((mask&2) && i<end)set(i,shapes[i].m0,shapes[i].w0);
        }
        for(int i=0;i<end;++i){
            int changed=((sides[i]&2)?1:0)|((sides[i+1]&1)?2:0);
            if(!changed || (held[i]&~changed))continue;
            const auto &a=knots[i],&b=knots[i+1];
            const auto &v=shapes[i],&old=before[i];
            if(mode==Unified || mode==Isometric || mode==Unweighted){
                if(held[i] || (v.m0==old.m0 && v.m1==old.m1 && v.w0==old.w0 && v.w1==old.w1))continue;
            }
            int kind=mode==Stepped?Stepped:mode==Linear && changed==3?Linear:Spline;
            if(!deferTangents){
                if(changed&1)edit.generated.remove(a.tick);
                if(changed&2)edit.generated.remove(b.tick);
                if(!buildSegment(edit,a,b,kind,v.m0,v.m1,v.w0,v.w1))return false;
            }
            if(kind!=Stepped)rememberSegment(edit,a,b,v);
        }
        return true;
    }
    void selectAuthored(){
        if(multi()){selectRows(false);return;}
        auto mask=sampleMask();selectShot();picked.subtract(mask);syncSelection();update();
    }
    bool buildSegment(GraphChange &edit,const GraphBlock::Entry &a,const GraphBlock::Entry &b,
                      int mode,double m0,double m1,double w0=GraphBezier::normal,double w1=GraphBezier::normal,bool direct=false)const{
        if(!direct && graphOffset && !deferTangents)return offsetSegment(edit,a,b,mode,m0,m1,w0,w1);
        double span=double(b.tick)-a.tick;
        QSet<int> bake;
        bool curvedPose=keyType() && curve->b.sampleTransform;
        if(nativeInterpolation(curve)){
            // Only a whole word of zero selects the log default. Expand
            // it before setting one side, retaining the other side.
            int left=edit.values.words.value(a.tick),right=edit.values.words.value(b.tick);
            if(!left)left=curve->b.defaultCurve;
            if(!right)right=curve->b.defaultCurve;
            edit.values.words[a.tick]=(left&0xff00)|6;
            edit.values.words[b.tick]=(right&255)|0x0600;
        }
        if(curvedPose){
            // One word drives all axes. Retain cuts and sample the other
            // components at subframes even on very short nonlinear spans.
            int index=graph.motion->index(a.tick);
            for(int i=index;i+1<graph.source.size() && graph.source[i+1].tick<=b.tick;++i){
                const auto &lo=graph.source.at(i),&hi=graph.source.at(i+1);
                double duration=double(hi.tick)-lo.tick;
                if(duration<=1)continue;
                int l=lo.curve?lo.curve:curve->b.defaultCurve,r=hi.curve?hi.curve:curve->b.defaultCurve;
                int side=QtHeldSide(l,r);
                if(side)bake.insert(side<0?hi.tick-1:lo.tick+1);
                else if((l&255)!=6 || (r>>8)!=6){
                    for(int j=1;j<=3;++j){
                        int t=int(std::round(lo.tick+duration*(j*.25)));
                        if(t>lo.tick && t<hi.tick)bake.insert(t);
                    }
                }
            }
        }
        if(span<=1)return true;
        for(auto j=curve->keys.upperBound(a.tick);j!=curve->keys.end() && j.key()<b.tick;++j){
            // Existing vector samples also carry the other axes.
            if(keyType())bake.insert(j.key());
            else{edit.values.remove(j.key());edit.generated.remove(j.key());}
        }
        if(mode==Stepped)bake.insert(b.tick-1);
        if(curvedPose || (mode!=Stepped && (mode!=Linear || keyType()==2))){
            for(int frame=int(floor(a.frame))+1;frame<b.frame;++frame){
                int t=curve->time(frame);
                if(t>a.tick && t<b.tick)bake.insert(t);
            }
            if(mode==Spline && (w0!=GraphBezier::normal || w1!=GraphBezier::normal)){
                // Keep enough subframe samples to recover both handles after
                // reloading even when the keys are only a few frames apart.
                for(int i=1;i<16;++i){
                    int t=int(std::round(a.tick+span*(i/16.)));
                    if(t>a.tick && t<b.tick)bake.insert(t);
                }
            }else if(span>=4 && bake.size()<3 && mode!=Linear){
                bake.insert(a.tick+qRound(span*.25));bake.insert(b.tick-qRound(span*.25));
            }
        }
        auto ticks=bake.values();std::sort(ticks.begin(),ticks.end());
        for(int t:ticks){
            double u=(double(t)-a.tick)/span;
            double v=mode==Stepped?a.value:mode==Linear?a.value+(b.value-a.value)*u:
                a.value+GraphBezier::Curve{m0,m1,w0,w1}.value(u,double(b.value)-a.value);
            if(!allowed(float(v)))return false;
            if(curvedPose){
                // Linearizing the segment may change playback at a raw
                // spline key. Keep the evaluated pose as the bake base.
                PoseKey pose;
                if(!graph.motion->evaluate(t,pose))return false;
                edit.bakeBase.insert(t,pose);
            }
            edit.values[t]=float(v);
            if(nativeInterpolation(curve))edit.values.words[t]=0x0606;
            if(!keyType() || !curve->keys.contains(t))edit.generated.insert(t);
        }
        return true;
    }
#include "graph_tangents.inl"
