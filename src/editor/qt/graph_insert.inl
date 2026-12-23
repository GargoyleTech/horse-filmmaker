    // AddKeysAtTime (0x73c9c0) samples each visible component. Modes
    // 0 and 3 fit the facing handles from the original playback, while
    // Linear/Spline compute the new key's tangents from its neighbors.
    bool prepareKeyInsertion(GraphChange &edit,int tick,const float *sampled=nullptr)const{
        // PasteKeysToComponent 0xc3a60 supplies the active tangent mode
        // for a clipboard value without handles, falling back to spline.
        const int tangentMode=sampled && !newKeyMode?2:newKeyMode;
        const auto &data=curve->keys;
        edit.values=data;
        edit.generated=sampleMask();
        if(!sampled && data.contains(tick) && !edit.generated.contains(tick)){
            edit.selection=picked;
            return true;
        }

        if(sampled){
            edit.pasted=true;
            edit.selection.insert(tick);
            // Connecting to an authored anchor should not reshape its
            // neighbors or replace an existing explicit interpolation.
            if(pasteConnect && data.contains(tick) && !edit.generated.contains(tick))return true;
            edit.movedFrom[tick]=tick;
        }
        const float value=sampled && !pasteConnect?*sampled:evaluatedGraphValue(curve,tick);
        if(!allowed(value))return false;
        edit.values[tick]=value;
        edit.generated.remove(tick);
        if(!sampled && keyType())edit.poses[tick]=graph.sample(graph.source,tick);

        auto previous=data.lowerBound(tick),next=data.upperBound(tick);
        while(next!=data.constEnd() && edit.generated.contains(next.key()))++next;
        auto left=data.constEnd();
        while(previous!=data.constBegin()){
            --previous;
            if(!edit.generated.contains(previous.key())){left=previous;break;}
        }

        const auto originalStyles=graphTangentState.value(curve->id);
        TangentState inserted;
        if(tangentMode==3)inserted=originalStyles.value(tick);
        inserted.flags|=1;
        if(tangentMode==3){inserted.flags&=~2;inserted.outMode=3;}
        else inserted.inMode=inserted.outMode=tangentMode;
        edit.styles[tick]=inserted;
        auto knot=[&](int t,float v){
            return GraphBlock::Entry{t,curve->frame(t),v,{},false};
        };
        const auto center=knot(tick,value);
        auto original=data;
        const bool offsetPaste=graphOffset && sampled;
        const auto oldCenter=knot(tick,offsetPaste?evaluatedGraphValue(curve,tick):value);
        original[tick]=oldCenter.value;
        // UpdateTangentHandles (0x7385b0) refreshes automatic handles
        // on the immediate neighbors, including their far spline sides.
        auto farLeft=data.constEnd(),farRight=data.constEnd();
        if(left!=data.constEnd())for(auto i=left;i!=data.constBegin();){
            --i;if(!edit.generated.contains(i.key())){farLeft=i;break;}
        }
        if(next!=data.constEnd())for(auto i=next+1;i!=data.constEnd();++i){
            if(!edit.generated.contains(i.key())){farRight=i;break;}
        }
        auto outerSlope=[&](bool before,double fallback){
            auto farKey=before?farLeft:farRight,nearKey=before?left:next;
            if(farKey==data.constEnd() || !splineTriple(farKey.value(),nearKey.value(),value))return fallback;
            return (double(value)-farKey.value())/(double(tick)-farKey.key());
        };
        auto connect=[&](const GraphBlock::Entry &a,const GraphBlock::Entry &b,bool before){
            Tangent segment={before?a:oldCenter,before?oldCenter:b,{0,0},1};
            const auto fitted=fittedShape(segment,original,curve->id,nullptr);
            auto shape=fitted;
            const auto outer=originalStyles.value(before?a.tick:b.tick);
            int hold=heldHandles(a,b);
            if(sampled)hold&=before?1:2;
            if(before && outer.outMode==3)hold|=1;
            const bool replaced=offsetPaste && data.contains(tick) && !sampleMask().contains(tick);
            const auto from=replaced?originalGuide(segment.a,segment.b):OffsetGuide{segment.a,segment.b,fitted,hold};
            if(!before && tangentMode==3)hold=1;
            const int innerMode=before?inserted.inMode:inserted.outMode;
            if(innerMode==1 || innerMode==2){
                const double span=double(b.tick)-a.tick;
                const double delta=double(b.value)-a.value;
                double slope=delta;
                if(innerMode==2 && left!=data.constEnd() && next!=data.constEnd() &&
                   splineTriple(left.value(),value,next.value()))
                    slope=(double(next.value())-left.value())*span/(double(next.key())-left.key());
                if(before){
                    shape.m1=slope;shape.w1=GraphBezier::normal;
                    if(outer.outTime>0){
                        shape.m0=double(outer.outDelta)*span/outer.outTime;
                        shape.w0=(outer.flags&4)?qMin(.999,outer.outTime/span):GraphBezier::normal;
                    }
                }else{
                    shape.m0=slope;shape.w0=GraphBezier::normal;
                    if(outer.inTime>0){
                        shape.m1=-double(outer.inDelta)*span/outer.inTime;
                        shape.w1=(outer.flags&4)?qMin(.999,outer.inTime/span):GraphBezier::normal;
                    }
                }
            }
            else if(before && tangentMode==3 && inserted.inTime>0){
                double d=double(b.tick)-a.tick;
                shape.m1=-double(inserted.inDelta)*d/inserted.inTime;
                shape.w1=(inserted.flags&4)?qMin(.999,inserted.inTime/d):GraphBezier::normal;
            }
            int mode=before?outer.outMode:outer.inMode;
            if(mode==1 || mode==2){
                double d=double(b.tick)-a.tick,delta=double(b.value)-a.value;
                (before?shape.m0:shape.m1)=mode==2?outerSlope(before,delta/d)*d:delta;
                (before?shape.w0:shape.w1)=GraphBezier::normal;
            }
            if(hold&1){
                auto state=edit.styles.value(a.tick,originalStyles.value(a.tick));
                state.outMode=3;state.flags|=1;state.flags&=~2;
                edit.styles[a.tick]=state;
                shape={0,0};
            }
            // Keep the native incoming hold, which cannot be expressed
            // by an outgoing step. Keep the original animation detail
            // in Curve Fit when offset mode is enabled.
            if(!(hold&2) && (tangentMode!=0 || !graphOffset)){
                const int kind=hold?Stepped:Spline;
                if(graphOffset){
                    if(!bakeOffset(edit,from,OffsetGuide{a,b,shape,hold}))return false;
                }else if(!buildSegment(edit,a,b,kind,shape.m0,shape.m1,shape.w0,shape.w1,sampled!=nullptr))return false;
            }
            rememberSegment(edit,a,b,shape);
            edit.styles[a.tick].flags|=1;
            edit.styles[b.tick].flags|=1;
            return true;
        };
        if(left!=data.constEnd() && !connect(knot(left.key(),left.value()),center,true))return false;
        if(next!=data.constEnd() && !connect(center,knot(next.key(),next.value()),false))return false;
        if(tangentMode==1 || tangentMode==2){
            auto &state=edit.styles[tick];
            if(left==data.constEnd()){state.inTime=state.outTime;state.inDelta=-state.outDelta;}
            if(next==data.constEnd()){state.outTime=state.inTime;state.outDelta=-state.inDelta;}
        }
        auto refresh=[&](bool before){
            auto nearKey=before?left:next,farKey=before?farLeft:farRight;
            if(nearKey==data.constEnd())
                return !offsetPaste || data.isEmpty() || offsetTail(edit,tick,tick,before);
            auto state=originalStyles.value(nearKey.key());
            if(farKey==data.constEnd() || (before?state.inMode:state.outMode)!=2)return true;
            auto l=before?farKey:nearKey,r=before?nearKey:farKey;
            auto a=knot(l.key(),l.value()),b=knot(r.key(),r.value());
            auto from=originalGuide(a,b);
            if(from.hold)return true;
            auto shape=from.shape;
            double d=from.duration();
            (before?shape.m1:shape.m0)=outerSlope(before,(double(b.value)-a.value)/d)*d;
            (before?shape.w1:shape.w0)=GraphBezier::normal;
            if(!buildSegment(edit,a,b,Spline,shape.m0,shape.m1,shape.w0,shape.w1))return false;
            rememberSegment(edit,a,b,shape);
            return true;
        };
        return refresh(true) && refresh(false);
    }
