    // Normalization is a view transform. Keep each component's scale
    // stable across a gesture, time panning and playback.
    struct GraphRange {
        double lo=0,hi=0;
        bool valid=false;
        void include(double v){
            if(!qIsFinite(v))return;
            if(!valid){lo=hi=v;valid=true;}
            else{lo=qMin(lo,v);hi=qMax(hi,v);}
        }
        void ensure(double size){
            if(!valid)include(0);
            if(hi-lo<size){double mid=(lo+hi)*.5;lo=mid-size*.5;hi=mid+size*.5;}
        }
    };
    QMap<QString,GraphRange> graphRanges;
    QStringList displayedRows;
    bool normalizeGraph=false,autoFrameGraph=true;
    double nativeDelta(const Curve *c,double dv)const{
        if(mode!=2 || !normalizeGraph || !c)return dv;
        auto r=graphRanges.constFind(c->id);
        return r==graphRanges.constEnd()?dv:dv*(r->hi-r->lo)*.5;
    }
    double graphValue(const Curve *c,double v)const{
        if(mode!=2 || !normalizeGraph || !c)return v;
        auto r=graphRanges.constFind(c->id);
        if(r==graphRanges.constEnd() || r->hi<=r->lo)return v;
        return 2.*(v-r->lo)/(r->hi-r->lo)-1.;
    }
    double nativeValue(const Curve *c,double v)const{
        if(mode!=2 || !normalizeGraph || !c)return v;
        auto r=graphRanges.constFind(c->id);
        return r==graphRanges.constEnd()?v:r->lo+(v+1.)*(r->hi-r->lo)*.5;
    }
    int graphY(const Curve *c,double value)const{return y(float(graphValue(c,value)));}
    GraphRange componentRange(const Curve *c,int start,int end)const{
        if(start>end)qSwap(start,end);
        TransformGraph sampler;
        auto poses=rowRotations(c,sampler);
        GraphRange range;
        for(int t:{start,end})range.include(rowValue(c,c->keys,sampler,poses,t));
        auto it=c->keys.upperBound(start);
        if(it!=c->keys.constEnd() && it.key()<end)
            for(;it!=c->keys.constEnd() && it.key()<=end;++it)range.include(it.value());
        for(int t:layerTicks(c->b,c->keys,start,end))range.include(c->sample(t));
        return range;
    }
    // Frame on the handles and the neighboring authored keys. The
    // normalizer uses the resulting time window shared across the layer.
    void frameGraphView(bool selection,bool fitHeight,bool whole=false){
        if(mode!=2 || !curve)return;
        GraphRange times,values;
        QMap<QString,GraphRange> windows,bounds;
        struct FixedTip {QString id;double base,tip,frames;};
        QVector<FixedTip> fixedTips;
        auto ids=multi()?rows:QStringList()<<curve->id;
        auto find=[&](const QString &id){return multi()?rowCurve(id):curve;};
        if(selection)for(const auto &id:ids)if(auto c=find(id)){
            auto chosen=multi()?chosenRows.value(id):picked;
            auto mask=multi()?rowMask(id):sampleMask();
            auto states=graphTangentState.value(id);
            auto &rect=bounds[id];
            auto &window=windows[rowLayer(id)];
            auto include=[&](int t){
                rect.include(c->keys.value(t));
                window.include(t);times.include(c->frame(t));
            };
            for(int t:chosen)if(c->keys.contains(t) && !mask.contains(t)){
                include(t);
                auto key=states.value(t);
                for(const auto &h:handlePair(c,t,mask,false,true)){
                    int neighbor=h.side<0?h.a.tick:h.b.tick;
                    include(neighbor);
                    const auto other=states.value(neighbor);
                    if(other.flags&1){
                        double v=c->keys.value(neighbor);
                        rect.include(v+other.inDelta);rect.include(v+other.outDelta);
                    }
                    double duration=double(h.b.tick)-h.a.tick;
                    if(duration<=1 || (h.side>0 && key.outMode==3))continue;
                    // Reuse the rendered segment. An obsolete weight after
                    // retiming can lie beyond the next authored key.
                    double tip=h.side<0?h.b.value-h.shape.m1*h.shape.w1:h.a.value+h.shape.m0*h.shape.w0;
                    rect.include(tip);
                    if(!(key.flags&4)){
                        double base=c->keys.value(t);
                        fixedTips.append({id,base,tip,(h.b.frame-h.a.frame)*(h.side<0?h.shape.w1:h.shape.w0)});
                    }
                }
            }
        }
        if(selection && !times.valid){frameGraphView(false,fitHeight,whole);return;}
        QMap<QString,GraphRange> layers;
        if(!selection)graphRanges.clear();
        for(const auto &id:ids)if(auto c=find(id)){
            auto layer=rowLayer(id);
            auto window=windows.value(layer);
            if(selection && !window.valid)continue;
            int a=window.valid?int(window.lo):c->time(whole?first:left);
            int b=window.valid?int(window.hi):c->time(whole?last:left+span);
            auto range=componentRange(c,a,b);
            auto padded=range;padded.ensure(.1);graphRanges[id]=padded;
            auto bound=selection?bounds.value(id):range;
            if(!bound.valid)continue;
            auto &r=layers[layer];
            r.include(graphValue(c,bound.lo));r.include(graphValue(c,bound.hi));
        }
        if(!fitHeight)return;
        // getframebounds.cpp fits the actual min/max. Only a range under
        // s_flMinFrameRange (0.1) widens, around its midpoint.
        for(const auto &layer:layers){
            values.include(layer.lo);values.include(layer.hi);
        }
        if(normalizeGraph){values.include(-1);values.include(1);}
        values.ensure(.1);
        // y() already maps the range into a canvas inset by ten pixels
        // at each edge. Applying 0xd27e0's padding again doubles the margin.
        if(selection && times.hi>times.lo && s.count>0){
            const double a=qBound(double(first),times.lo,double(last));
            const double b=qBound(a,times.hi,double(last));
            if(b>a){
                // ZoomToTimeRange_d68d0 snaps an out-of-range playhead to
                // the midpoint. Seek first, since reveal() can pan the view.
                if(s.frame<a || s.frame>b)emit seek(qBound(first,qRound(a+(b-a)*.5),last));
                int from=int(floor(a)),to=int(ceil(b));
                // timeInset() already leaves both boundary keys accessible.
                span=qMin(s.count,to-from+1);
                left=qBound(0,from,s.count-span);
            }
        }
        // Unweighted handles are drawn 60 pixels long regardless of their
        // native time weight. Widen only the side that would be clipped.
        // A larger range reduces the projected vertical handle length.
        for(int pass=0;pass<5 && !fixedTips.isEmpty();++pass){
            double scale=(values.hi-values.lo)/graphScaleHeight();
            auto expanded=values;
            for(const auto &h:fixedTips)if(auto c=find(h.id)){
                double v=graphValue(c,h.base),dy=(graphValue(c,h.tip)-v)/scale;
                double dx=h.frames*timeWidth()/span;
                double length=std::hypot(dx,dy);
                if(length>0 && qIsFinite(length))
                    expanded.include(v+scale*dy/length*qMin(60.,graphScaleHeight()*.48));
            }
            if(expanded.lo==values.lo && expanded.hi==values.hi)break;
            values=expanded;
        }
        low=float(values.lo);high=float(values.hi);
        if(!qIsFinite(low) || !qIsFinite(high) || !(high>low)){low=-1;high=1;}
        update();
    }
    void graphSelectionChanged(){
        QStringList next;
        if(curve){if(multi())next=rows;else next<<curve->id;}
        if(next==displayedRows)return;
        bool initial=displayedRows.isEmpty();
        displayedRows=next;
        if(curve)frameGraphView(false,initial || autoFrameGraph);
        else graphRanges.clear();
        emit graphRowsChanged();
    }
public:
    // The curves the graph is actually showing (rows, or the single curve).
    QStringList graphActiveRows()const{return displayedRows;}
    // CQGraphEditorTreeView::OnDoubleClicked calls 0xd69f0 with no
    // clip. Without a key selection only the visible values are fitted.
    bool hasGraphChoices=false;
    void frameOutliner(){
        if(mode!=2 || !curve)return;
        syncSelection();
        frameGraphView(selectedCount()>0,true);
    }
    void setGraphNormalized(bool enabled){
        if(normalizeGraph==enabled)return;
        stopKeys();normalizeGraph=enabled;
        frameGraphView(false,!enabled);
        if(enabled){low=-1.1f;high=1.1f;}
        update();
    }
    void setAutoFrame(bool enabled){
        autoFrameGraph=enabled;
        if(enabled)frameGraphView(false,true);
    }
    void setGraphOffset(bool enabled){stopKeys();graphOffset=enabled;}
private:
