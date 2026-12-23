    QSet<int> picked,prior;
    QPoint press,corner;
    bool box=false,toggleBox=false,moved=false,validMove=false;
    GraphBlock moving;
    GraphChange proposal;
    int startFrame=0,previewFrame=0;
    bool editPreview=false;
    SampleMask sampleMask()const{return curve==&graph.display?graphAxisMask(graph.motion->id,graph.axis):generatedTicks.value(curve->id);}
    int keyType()const{return curve!=&graph.display?0:graph.motion->rotation?2:1;}
    static bool nativeInterpolation(const Curve *c){return c->b.sampleCurve || c->b.sampleTransform;}
    bool inShot(double f)const{return f>=first-.01 && f<=last+.01;}
    bool allowed(float v)const{
        return validLensSample(curve,curve->attribute,v);
    }
    void selectOne(int t){handleSelection.clear();if(multi()){chosenRows.clear();chosenRows[curve->id].insert(t);}picked.clear();picked.insert(t);key=t;selectedMark.clear();}
    // Preview in the native evaluator without publishing intermediate values
    // to the adjustment file or polluting the undo stack. Re-resolve on
    // cancellation because an undo may already have detached the layer.
    QString previewLayer;
    Samples singlePreview;
    void restoreLayer(){
        if(previewLayer.isEmpty())return;
        if(auto c=curveFor(previewLayer))c->publish(c->keys);
        else{
            auto m=motions.constFind(previewLayer);
            if(m!=motions.constEnd())m->publish(m->keys);
        }
        previewLayer.clear();singlePreview.clear();
    }
    void previewKeys(){
        if(!validMove){restoreLayer();return;}
        if(curve==&graph.display){
            restoreLayer();
            AxisEdit layer;
            if(!singleAxis(proposal,layer)){validMove=false;return;}
            previewLayer=graph.motion->id;
            singlePreview=layer.poses;graph.motion->publish(singlePreview);
        }else{
            previewLayer=curve->id;curve->publish(proposal.values);
        }
        if(!editPreview && !tangentSide && s.frame!=previewFrame){
            int savedLeft=left;emit seek(previewFrame);left=savedLeft;
        }
    }
    void stopKeys(){
        resetGraphToolGesture();
        restoreLayer();restoreRows();beforeRows.clear();movingRows.clear();initialRows.clear();
        tangentRow.clear();dragShapes.clear();dragStates.clear();previousHandles.clear();
        tangentSide=0;drag=0;box=moved=validMove=false;initial.clear();prior.clear();moving=GraphBlock();proposal=GraphChange();
        unsetCursor();update();
    }
    void clearKeys(){stopKeys();handleSelection.clear();picked.clear();chosenRows.clear();}
    void syncSelection(){
        if(!curve)return;
        if(multi())syncRows();
        if(curve==&graph.display)graph.sync();
        if(drag && initial!=curve->keys)stopKeys();
        for(auto i=picked.begin();i!=picked.end();)
            if(!curve->keys.contains(*i))i=picked.erase(i);else ++i;
        if(!picked.isEmpty() && !picked.contains(key))key=*picked.constBegin();
    }
    void selectShot(){
        handleSelection.clear();
        if(multi()){selectRows(true);return;}
        picked.clear();selectedMark.clear();
        for(auto i=curve->keys.constBegin();i!=curve->keys.constEnd();++i)
            if(inShot(curve->frame(i.key()))){picked.insert(i.key());key=i.key();}
        update();
    }
    // The small samples between two graph keys stay attached to the
    // interval. Stretch them if one end moves. Copy only complete intervals.
    GraphBlock captureKeys(bool link=false,const SampleMask *include=nullptr)const{
        const auto &selected=include?*include:picked;
        GraphBlock b;b.styles=graphTangentState.value(curve->id);b.kind=keyType();b.fps=s.fps;auto generated=sampleMask();
        auto read=[&](Keys::const_iterator i){
            GraphBlock::Entry e={i.key(),curve->frame(i.key()),i.value(),{},generated.contains(i.key())};
            // Copy authored control points, not the evaluated B-spline
            // or the adjacent pose produced by an incoming Hold.
            if(b.kind)e.pose=graph.sample(graph.source,e.tick);
            // Both scalar and transform entries carry the original packed
            // curve word, including playback samples in a linked interval.
            else if(curve->b.sampleCurve)e.pose.curve=curve->keys.words.value(e.tick);
            return e;
        };
        auto end=curve->keys.constEnd(),prev=end;
        for(auto i=curve->keys.constBegin();i!=end;++i){
            if(link && generated.contains(i.key()) && !selected.contains(i.key()))continue;
            bool hit=selected.contains(i.key());
            if(hit)b.data.append(read(i));
            if(link && prev!=end && prev+1!=i && (hit || selected.contains(prev.key()))){
                GraphBlock::Run run={prev.key(),i.key(),{}};
                for(auto j=prev+1;j!=i;++j)run.data.append(read(j));
                b.runs.append(run);
            }
            prev=i;
        }
        return b;
    }
    // Preserve fractional frames, but keep frame-aligned keys on the exact
    // ticks the native evaluator samples, even at non-integral frame rates.
    int graphTick(double frame,bool precise=false)const{
        return graphTickFor(curve,frame,precise);
    }
    static int graphTickFor(const Curve *curve,double frame,bool precise=false){
        int f=qRound(frame),t=curve->time(f);
        double df=frame-curve->frame(t);
        if(!precise && qAbs(df)<=.00011*s.fps)return t;
        int other=f+(df>0?1:-1);
        int end=curve->time(other);
        double width=curve->frame(end)-curve->frame(t);
        return width?qRound(t+(double(end)-t)*df/width):t;
    }
    double graphDragDelta(int pixels)const{
        const double frames=pixels*double(span)/timeWidth();
        return snapToFrame?qRound(frames):frames;
    }
    double clampGraphDrag(double frames,const GraphBlock &block)const{
        const double begin=block.data.first().frame,end=block.data.last().frame;
        if(snapToFrame)return qBound(double(first-qRound(begin)),frames,double(last-qRound(end)));
        return qBound(qMin(0.,first-begin),frames,qMax(0.,last-end));
    }
    enum KeyOperation { SlideKeys,PasteKeys,ReverseKeys,ScaleKeys,SnapKeys };
    // Time reversal swaps the two sides and mirrors a directional
    // easing function. Early and Late are opposite Kochanek biases.
    // Quaternions treat both bias codes as ordinary slerp.
    static int reversedSide(int code,int kind){
        if(code==2 || code==3)return 5-code;
        if(kind!=2 && (code==8 || code==9))return 17-code;
        return code;
    }
    bool compatibleClipboard(const GraphBlock &b)const{
        if(b.data.isEmpty() || b.kind!=keyType())return false;
        if(nativeInterpolation(curve))return true;
        // A plain log has no place for explicit interpolation.
        // Include complete baked runs, just as prepare() does for paste.
        SampleMask copied;
        for(const auto &e:b.data){
            if(e.pose.curve)return false;
            copied.insert(e.tick);
        }
        for(const auto &run:b.runs)if(copied.contains(run.lo) && copied.contains(run.hi))
            for(const auto &e:run.data)if(e.pose.curve)return false;
        return true;
    }
    // Retail FixupKeyList (0x73b130) orders every handle on this
    // component by its requested time. Each tie advances by one DmeTime
    // tick, including a chain of stationary keys downstream of the edit.
    bool separateKeyTimes(QMap<int,int> &target,const SampleMask &hidden,SampleMask &displaced)const{
        SampleMask requested;
        bool collision=false;
        for(auto i=target.constBegin();i!=target.constEnd();++i){
            int t=i.value();
            if(requested.contains(t) || (curve->keys.contains(t) && !hidden.contains(t) && !target.contains(t))){
                collision=true;break;
            }
            requested.insert(t);
        }
        if(!collision)return true;

        // Match CUtlSortVector::FindLessOrEqual's midpoint on equal
        // times, including three or more keys snapped to the same frame.
        QVector<QPair<int,int>> order;
        order.reserve(curve->keys.size());
        for(auto i=curve->keys.constBegin();i!=curve->keys.constEnd();++i){
            int src=i.key();
            if(hidden.contains(src) && !target.contains(src))continue;
            int t=target.value(src,src);
            int lo=0,hi=order.size()-1;
            while(lo<=hi){
                int mid=lo+(hi-lo)/2;
                if(order.at(mid).first<t)lo=mid+1;
                else if(order.at(mid).first>t)hi=mid-1;
                else{lo=mid+1;break;}
            }
            order.insert(lo,qMakePair(t,src));
        }
        qint64 previous=INT_MIN;
        for(const auto &k:order){
            if(k.first>previous){previous=k.first;continue;}
            if(++previous>=INT_MAX || !inShot(curve->frame(int(previous))))return false;
            if(!target.contains(k.second))displaced.insert(k.second);
            target[k.second]=int(previous);
        }
        return true;
    }
    bool prepare(GraphChange &out,const GraphBlock &b,KeyOperation op,double time,float delta=0,const double *range=nullptr,bool processOffset=true,const QMap<int,int> *typedTimes=nullptr,bool preciseTime=false)const{
        if(b.data.isEmpty() || b.kind!=keyType())return false;
        const auto &a=b.data.first(),&z=b.data.last();
        double origin=range?range[0]:a.frame,lastFrame=range?range[1]:z.frame;
        GraphChange edit;edit.values=curve->keys;edit.generated=sampleMask();
        bool paste=op==PasteKeys;edit.pasted=paste;
        bool reversing=op==ReverseKeys || (op==ScaleKeys && time<0);
        QMap<int,int> target;
        for(const auto &e:b.data){
            double frame=paste?time+(e.frame-origin)*s.fps/b.fps:
                op==ReverseKeys?origin+lastFrame-e.frame:
                op==ScaleKeys?origin+(e.frame-origin)*time:
                op==SnapKeys?qRound(e.frame):e.frame+time;
            if(!inShot(frame))return false;
            int t=typedTimes?typedTimes->value(e.tick):frame==e.frame && !paste?e.tick:
                graphTick(frame,preciseTime || (e.generated && op!=SnapKeys));
            if(t==INT_MIN || t==INT_MAX)return false;
            target.insert(e.tick,t);
        }
        // A float subtraction followed by addition can change the anchor
        // even when Paste Connect should leave an existing key untouched.
        double connectOffset=0;
        float anchorValue=0;
        if(paste && pasteConnect){
            // Retail paste connect offsets the pasted values so the first
            // key lands on the curve at the paste start.
            const int start=target.value(b.data.first().tick);
            // Use the same unwrapped angle branch as the displayed curve.
            anchorValue=evaluatedGraphValue(curve,start);
            connectOffset=double(anchorValue)-b.data.first().value;
        }
        if(paste && pasteMode){
            // 0xc3a60 uses the whole clipboard span beginning at each
            // component's first destination key, even for staggered rows.
            int lo=target.value(a.tick),hi=target.value(z.tick);
            if(range && lastFrame-origin>z.frame-a.frame){
                double end=time+(a.frame-origin+lastFrame-origin)*s.fps/b.fps;
                if(!qIsFinite(end) || end>=INT_MAX || end<=INT_MIN)return false;
                int tick=graphTick(end);
                if(tick==INT_MAX || tick==INT_MIN || tick<lo)return false;
                hi=qMax(hi,tick);
            }
            if(pasteMode==1){
                // 0x73cbc0 shifts by exactly the local duration. At the
                // shared endpoint 0x73a780 replaces the shifted value.
                const qint64 shift=qint64(hi)-lo;
                if(shift<0 || shift>=INT_MAX)return false;
                if(shift){
                    auto old=graphTangentState.value(curve->id);
                    // Traverse backwards so a shifted key can reuse the
                    // original time of a later key without inheriting its
                    // tangent settings, interpolation or sample status.
                    auto it=curve->keys.constEnd();
                    while(it!=curve->keys.constBegin()){
                        --it;
                        const int t=it.key();
                        if(t<lo)break;
                        if(t+shift>=INT_MAX || !inShot(curve->frame(int(t+shift))))return false;
                        const int dest=int(t+shift);
                        edit.values.remove(t);
                        edit.values.insert(dest,it.value());
                        if(curve->keys.words.contains(t))edit.values.words[dest]=curve->keys.words.value(t);
                        if(edit.generated.remove(t))edit.generated.insert(dest);
                        else{
                            edit.movedFrom[dest]=t;
                            if(old.contains(t))edit.styles[dest]=old.value(t);
                        }
                        if(b.kind==2)edit.poses[dest]=graph.sample(graph.source,t);
                    }
                }
            }else{
                // Retail PASTE_OVERWRITE removes the keys inside the span.
                for(auto it=edit.values.lowerBound(lo);it!=edit.values.constEnd() && it.key()<=hi;)it=edit.values.erase(it);
                for(auto it=edit.generated.begin();it!=edit.generated.end();)
                    if(*it>=lo && *it<=hi)it=edit.generated.erase(it);
                    else ++it;
            }
        }
        SampleMask displaced;
        if(!paste && !separateKeyTimes(target,edit.generated,displaced))return false;
        // Recollect both adjacent runs for any displaced neighbors, but
        // keep their values, interpolation directions and selection intact.
        GraphBlock expanded;
        if(!displaced.isEmpty()){
            auto affected=asSet(target.keys());
            expanded=captureKeys(true,&affected);
        }
        const auto &block=displaced.isEmpty()?b:expanded;
        if(!paste){
            for(const auto &e:block.data){edit.values.remove(e.tick);edit.generated.remove(e.tick);}
            for(const auto &run:block.runs)for(const auto &e:run.data){
                edit.values.remove(e.tick);edit.generated.remove(e.tick);
            }
        }
        QSet<int> placed;
        auto place=[&](const GraphBlock::Entry &e,int t,float dv,bool reverse){
            if(!paste && (placed.contains(t) || (edit.values.contains(t) && !edit.generated.contains(t))))return false;
            if(paste){
                // Rounded source times can coincide. As in SetFloatKey,
                // the last incoming key at that time owns the value.
                edit.styles.remove(t);edit.poses.remove(t);
            }
            float v=paste && pasteConnect && e.tick==a.tick?anchorValue:
                    float(double(e.value)+dv+connectOffset);
            if(!allowed(v))return false;
            int word=e.pose.curve;
            if(reverse)word=(reversedSide(word&255,b.kind)<<8)|reversedSide(word>>8,b.kind);
            if(b.kind){
                if(!QtValidTransformWord(word))return false;
                // Retain the exact quaternion for a joint time-only edit.
                // A single-axis paste uses the copied coordinate instead.
                if(!dv && !connectOffset && !b.componentOnly && b.kind==2)edit.poses.insert(t,e.pose);
            }
            if(nativeInterpolation(curve))edit.values.words[t]=word;
            if(e.generated)edit.generated.insert(t);else edit.generated.remove(t);
            edit.values.insert(t,v);placed.insert(t);return true;
        };
        for(const auto &e:block.data){
            int t=target.value(e.tick);
            bool selected=!displaced.contains(e.tick);
            if(!place(e,t,selected?delta:0,selected && reversing))return false;
            if(!e.generated && (paste || t!=e.tick))edit.movedFrom[t]=e.tick;
            if(!e.generated && b.styles.contains(e.tick)){
                auto state=b.styles.value(e.tick);
                if(selected && reversing){
                    qSwap(state.inDelta,state.outDelta);qSwap(state.inMode,state.outMode);qSwap(state.inTime,state.outTime);
                }
                if(paste || t!=e.tick || reversing)edit.styles[t]=state;
            }
            if(selected)edit.selection.insert(t);
        }
        // Insert creates new time. Only merge and overwrite have existing
        // motion under the pasted span to carry onto the new handles.
        bool offsetPaste=paste && graphOffset && pasteMode!=1;
        for(const auto &run:block.runs){
            if(offsetPaste)continue;
            bool start=target.contains(run.lo) && !displaced.contains(run.lo);
            bool end=target.contains(run.hi) && !displaced.contains(run.hi);
            if(paste && !(start && end))continue;
            int x=target.value(run.lo,run.lo),y=target.value(run.hi,run.hi);
            if(paste && x==y)continue;
            if(y<=x && !(reversing && start && end))return false;
            // A straight position segment may contain playback samples
            // solely because a sibling has a key there. Carrying them to
            // rounded ticks introduces bends on repeated drags. Let the
            // layer merge resample the line at the sibling's exact times.
            if(!paste && b.kind==1 && !nativeInterpolation(curve) && (x!=run.lo || y!=run.hi)){
                double a=curve->keys.value(run.lo),b=curve->keys.value(run.hi);
                bool linear=true;
                for(const auto &e:run.data){
                    double v=a+(b-a)*(double(e.tick)-run.lo)/(double(run.hi)-run.lo);
                    if(qAbs(v-e.value)>2.e-7*qMax(1.,qAbs(v))){linear=false;break;}
                }
                if(linear)continue;
            }
            // Always reserve the endpoints for the handles. Keep every
            // baked sample in order when there is space. If the interval
            // shrinks to one tick there is no intermediate playback time.
            int sign=y>x?1:-1;
            qint64 span=qAbs(qint64(y)-x),previous=0;
            int count=int(qMin(qint64(run.data.size()),span-1));
            for(int j=0;j<count;++j){
                int index=j;
                if(count<run.data.size()){
                    // Subsample a compressed bake, including the last
                    // one-tick hold immediately before the right handle.
                    index=count==1?run.data.size()-1:qRound(j*double(run.data.size()-1)/(count-1));
                }
                const auto &e=run.data.at(index);
                double w=(double(e.tick)-run.lo)/(double(run.hi)-run.lo);
                qint64 step=qRound64(w*span);
                if(e.tick==run.hi-1)step=span-1;
                else if(e.tick==run.lo+1)step=1;
                previous=qBound(previous+1,step,span-(count-j));
                int t=int(x+sign*previous);
                if(!paste && e.tick==run.hi-1 && e.value==curve->keys.value(run.lo))w=0;
                float dv=delta*float((start?1.-w:0)+(end?w:0));
                // A copied playback sample is never an authored key.
                if(paste && edit.values.contains(t) && !edit.generated.contains(t))continue;
                if(!place(e,t,dv,y<x))return false;
            }
        }
        if(offsetPaste && !offsetPastedKeys(edit))return false;
        if(processOffset && graphOffset && !paste && !offsetMovedKeys(edit,target,op))return false;
        out=edit;return true;
    }
    void applyKeys(const GraphChange &edit,const QString *label=nullptr){
        if(!edit.movedFrom.isEmpty())handleSelection.clear();
        picked=edit.selection;selectedMark.clear();
        if(!picked.isEmpty())key=*picked.constBegin();
        commit(edit.values,0,&edit,&edit.generated,label);syncSelection();
        if(!picked.isEmpty()){
            float lo=low,hi=high;
            for(int t:picked){float v=float(graphValue(curve,curve->keys.value(t)));lo=qMin(lo,v);hi=qMax(hi,v);}
            float room=(hi-lo)*.08f;
            if(lo<low)low=lo-room;
            if(hi>high)high=hi+room;
        }
        update();
    }
    void graphNotice(const QString &message){QToolTip::showText(mapToGlobal(QPoint(gutter,32)),message,this);}
    void changeKeys(KeyOperation op,double time=0,float delta=0){
        if(!curve)return;
        if(op==PasteKeys){pasteGraphKeys(time);return;}
        if(multi()){changeRows(op,time,delta);return;}
        auto block=captureKeys(true);
        if(block.data.isEmpty())return;
        GraphChange edit;
        if(prepare(edit,block,op,time,delta))applyKeys(edit);
        else graphNotice(tr("Cannot fit these keys within the shot, time order or control range."));
    }
    // Retail 0xd48d0/0xd4920 use 0xc2df0 when the selection is empty.
    // Resolve each displayed component in its own clock before replacing
    // the clipboard. Never copy a hidden axis or a full source quaternion.
    bool sampleGraphHead(GraphCopy &copy)const{
        for(const auto &id:multi()?rows:QStringList{curve->id}){
            auto c=multi()?rowCurve(id):curve;
            if(!c || !c->b.tick)return false;
            int tick=c->time(s.frame);
            if(tick==INT_MIN || tick==INT_MAX)return false;
            float value=evaluatedGraphValue(c,tick);
            if(!qIsFinite(value))return false;
            GraphBlock block;
            block.fps=s.fps;block.kind=rowKind(c);block.componentOnly=true;
            block.data.append(GraphBlock::Entry{tick,double(s.frame),value,{},false});
            // Paste computes weighted handles in the destination's mode.
            copy.blocks.insert(id,std::move(block));
        }
        return !copy.blocks.isEmpty();
    }
    void copyKeys(bool cut){
        if(!curve)return;
        GraphCopy copy;
        const bool sample=!selectedCount();
        copy.sampled=sample;
        copy.sourceFrame=s.frame;
        if(sample){
            if(!sampleGraphHead(copy)){
                graphNotice(tr("Could not sample every visible curve at the playhead."));return;
            }
        }else if(multi())copy.blocks=captureRows();
        else copy.blocks.insert(curve->id,captureKeys(true));
        if(copy.blocks.isEmpty())return;
        copy.range[0]=1e20;copy.range[1]=-1e20;
        for(auto i=copy.blocks.cbegin();i!=copy.blocks.cend();++i){
            auto c=multi()?rowCurve(i.key()):curve;
            if(!c || i->data.isEmpty())return;
            copy.channels.insert(i.key(),graphChannel(c));
            copy.range[0]=qMin(copy.range[0],i->data.first().frame);
            copy.range[1]=qMax(copy.range[1],i->data.last().frame);
        }
        graphClipboard=std::move(copy);Transfer::buffer.bookmarks.clear();
        if(sample)graphNotice(tr("Copied %1 values at frame %2").arg(graphClipboard.blocks.size()).arg(s.frame));
        else if(cut)deleteKey();
        else graphNotice(tr("Copied %1 keys on %2 curves").arg(selectedCount()).arg(graphClipboard.blocks.size()));
    }
    void frameKeys(){
        bool selected=selectedCount()>0;
        if(!selected)fitShot();
        frameGraphView(selected,true,!selected);
    }
#include "graph_shape.inl"
#include "graph_offset.inl"
#include "graph_delete.inl"
#include "graph_multi.inl"
#include "graph_insert.inl"
#include "graph_spin.inl"
#include "graph_numeric.inl"
    // Retail records graph selection steps: CQGraphEditorView 0xd3250
    // ("Select Keys"), CQGraphEditorManipulation 0xbf8f0 ("Select Tangents")
    // and 0xbf950 ("Select curves"), 0xc4b90 for the select commands.
    // A step only restores while the same curves are displayed.
    struct GraphPick {
        QString curveId;
        QStringList rows;
        SampleMask picked;
        SampleMasks chosen;
        HandleSelection handles;
        bool operator==(const GraphPick &o)const{
            return curveId==o.curveId && rows==o.rows && picked==o.picked && chosen==o.chosen && handles==o.handles;
        }
    };
    class GraphPickCommand:public QUndoCommand {
        Timestrip *view;
        GraphPick before,after;
    public:
        GraphPickCommand(Timestrip *v,const QString &text,const GraphPick &a,const GraphPick &b):view(v),before(a),after(b){setText(text);}
        // A step for curves no longer displayed cannot apply. Marking it
        // obsolete makes QUndoStack drop it instead of keeping a no-op.
        // A restored step moves an adjacent clean point across itself, so
        // undoing back to the saved selection still reads clean.
        void undo()override{if(!view->restorePick(before))drop(view->history->index()-1);else followClean(view->history,-1);}
        void redo()override{if(!view->restorePick(after))drop(view->history->index());else followClean(view->history,1);}
        // The step sits at index at. A selection step leaves the session
        // unchanged, so when the clean point is just after it, deleting it
        // (QUndoStack then calls resetClean) must move that point to at
        // instead of leaving the session modified for good.
        void drop(int at){
            setObsolete(true);
            QUndoStack *stack=view->history;
            if(stack->cleanIndex()!=at+1)return;
            QTimer::singleShot(0,stack,[stack,at]{if(stack->cleanIndex()<0 && stack->index()==at)stack->setClean();});
        }
    };
    GraphPick pickBefore;
    int pickTier=0;
    GraphPick currentPick()const{
        GraphPick p;
        if(!curve)return p;
        p.curveId=curve->id;p.rows=rows;p.picked=picked;p.handles=handleSelection;
        for(auto i=chosenRows.constBegin();i!=chosenRows.constEnd();++i)if(!i->isEmpty())p.chosen.insert(i.key(),i.value());
        return p;
    }
    bool restorePick(const GraphPick &p){
        if(mode!=2 || !curve || curve->id!=p.curveId || rows!=p.rows)return false;
        if(drag || box)return true;
        handleSelection=p.handles;picked=p.picked;chosenRows=p.chosen;
        syncSelection();update();
        return true;
    }
    // CQGraphEditorWindow::Slot4_6d6c60: every key selection change clears
    // the bookmark selection (CQBookmarkManager::ClearSelection 0xb19c0)
    // unless the keys came from bookmarks (m_b298). Paint compares the
    // selection with the last painted one, so Paste, Add Key, Clear
    // Selection, outliner picks and key stepping all clear it. A bookmark
    // selection made in the same step wins, like the m_b298 guard.
    GraphPick shownPick;
    QSet<QByteArray> shownMarks;
    bool shownPickValid=false;
    void noteKeySelection(){
        if(mode!=2){shownPickValid=false;return;}
        GraphPick now=currentPick();
        if(shownPickValid && !(now==shownPick) && !selectedMark.isEmpty() && selectedMark==shownMarks)selectedMark.clear();
        shownPick=now;shownMarks=selectedMark;shownPickValid=true;
    }
    void markPick(){pickBefore=currentPick();pickTier=0;}
    // Push one selection step if the selection differs from markPick().
    void recordPick(int tier=-1){
        if(tier<0)tier=pickTier;
        const auto now=currentPick();
        if(mode!=2 || !curve || now==pickBefore || now.curveId!=pickBefore.curveId || now.rows!=pickBefore.rows){pickBefore=now;return;}
        const QString text=tier==1?tr("Select Tangents"):tier==2?tr("Select curves"):tr("Select Keys");
        // A selection step does not modify the session: keep a saved
        // session clean (no '*', save prompt or autosave). Like retail,
        // the step still discards any redo steps. Undoing it back to the
        // save point stays clean (followClean).
        const bool clean=history->isClean();
        history->push(new GraphPickCommand(this,text,pickBefore,now));
        if(clean)history->setClean();
        pickBefore=now;
    }
    bool nearestKey(QPoint pos,int &target)const{
        int best=10;auto generated=sampleMask();
        for(auto i=curve->keys.constBegin();i!=curve->keys.constEnd();++i){
            double f=curve->frame(i.key());if(!inShot(f))continue;
            int d=(QPoint(x(f),graphY(curve,i.value()))-pos).manhattanLength();
            if(generated.contains(i.key()))d+=4;
            if(d<best){best=d;target=i.key();}
        }
        return best<10;
    }
    // Values from public/interpolatortypes.h. The high byte controls
    // the incoming side, the low byte the outgoing side.
    static QString interpolationName(int code,int kind){
        // Native rotation playback treats the spline modes as ordinary
        // slerp. Keep their original words when reading older sessions.
        if(kind==2 && code!=2 && code!=3 && code!=4 && code!=15)
            return code==6?tr("Linear (Slerp)"):tr("Slerp (code %1)").arg(code);
        if(kind==1 && (code==0 || code==12 || code==13))return tr("Catmull-Rom (code %1)").arg(code);
        switch(code){
            case 0:case 1:return tr("Catmull-Rom (time normalized)");
            case 2:return tr("Ease In");
            case 3:return tr("Ease Out");
            case 4:return tr("Ease In/Out");
            case 5:return tr("B-Spline");
            case 6:return tr("Linear");
            case 7:return tr("Kochanek-Bartels");
            case 8:return tr("Kochanek-Bartels Early");
            case 9:return tr("Kochanek-Bartels Late");
            case 10:return tr("Simple Cubic");
            case 11:return tr("Catmull-Rom");
            case 12:return tr("Catmull-Rom (normalized)");
            case 13:return tr("Catmull-Rom (tangent)");
            case 14:return tr("Exponential Decay");
            case 15:return tr("Hold");
        }
        return tr("Unknown");
    }
    QString interpolationTip(const Curve *c,int t)const{
        if(!nativeInterpolation(c))return QString();
        int kind=multi()?rowKind(c):keyType();
        int raw=c->keys.words.value(t),word=raw?raw:c->b.defaultCurve;
        return tr("\nIncoming %1    Outgoing %2").arg(interpolationName(word>>8,kind),interpolationName(word&255,kind))
            +(raw?QString():tr(" (log default)"))+(kind?tr("\nInterpolation applies to all axes."):QString());
    }
    using InterpolationActions=QMap<QAction*,QPair<int,int> >;
    void interpolationMenu(QMenu &menu,InterpolationActions &actions){
        if(!selectedCount())return;
        // Restrict the menu to types supported by every selected curved log.
        // Position supports fewer types than float, rotation fewer again.
        int kind=0,count=0,common=-1,in=-1,out=-1;
        bool mixed=false;
        auto inspect=[&](const Curve *c,const SampleMask &selection){
            if(!c || selection.isEmpty() || !nativeInterpolation(c))return;
            int type=multi()?rowKind(c):keyType();
            if(count && kind!=type)mixed=true;
            kind=qMax(kind,type);
            for(int t:selection){
                if(!c->keys.contains(t))continue;
                int raw=c->keys.words.value(t),word=raw?raw:c->b.defaultCurve;
                if(!count){common=raw;in=word>>8;out=word&255;}
                if(common!=raw)common=-1;
                if(in!=(word>>8))in=-1;
                if(out!=(word&255))out=-1;
                ++count;
            }
        };
        if(multi())for(const auto &id:rows)inspect(rowCurve(id),chosenRows.value(id));
        else inspect(curve,picked);
        if(!count)return;
        bool partial=count!=selectedCount();
        auto both=menu.addMenu(kind?
            (partial?tr("Key Interpolation (curved tracks only, all axes)"):tr("Key Interpolation (all axes)")):
            (partial?tr("Key Interpolation (%1 curved keys)").arg(count):tr("Key Interpolation")));
        auto incoming=both->addMenu(tr("Incoming"));
        auto outgoing=both->addMenu(tr("Outgoing"));
        auto add=[&](QMenu *m,const QString &text,int mask,int bits,bool current){
            auto a=m->addAction(text);a->setCheckable(true);a->setChecked(current);
            actions.insert(a,qMakePair(mask,bits));
        };
        both->addSeparator();
        add(both,tr("Log Default"),0xffff,0,common==0);
        add(both,tr("Ease In to Ease Out"),0xffff,0x0203,common==0x0203);
        add(both,tr("Linear to Hold"),0xffff,0x060f,common==0x060f);
        add(both,tr("Hold to Linear"),0xffff,0x0f06,common==0x0f06);
        both->addSeparator();
        for(int code:{6,15,1,2,3,4,5,7,8,9,10,11,12,13,14}){
            if(kind==2 && code!=2 && code!=3 && code!=4 && code!=6 && code!=15)continue;
            if(kind==1 && (code==12 || code==13 || code==14))continue;
            auto text=interpolationName(code,mixed?0:kind);
            add(both,text,0xffff,code*257,common==code*257);
            add(incoming,text,0xff00,code<<8,in==code);
            add(outgoing,text,255,code,out==code);
        }
    }
    void setInterpolation(int mask,int bits){
        // The default is per log. Expand it before changing one side so
        // each selected key retains its own opposite interpolation.
        auto change=[&](const Curve *c,const SampleMask &selection,GraphChange &edit){
            edit.values=c->keys;edit.selection=selection;
            edit.generated=multi()?rowMask(c->id):sampleMask();
            for(int t:selection){
                if(!edit.values.contains(t))return false;
                int raw=edit.values.words.value(t),word=((raw?raw:c->b.defaultCurve)&~mask)|bits;
                if(c->b.sampleTransform && !QtValidTransformWord(word))return false;
                edit.values.words[t]=word;
            }
            return true;
        };
        if(multi()){
            Changes edits;
            for(const auto &id:rows){
                auto selection=chosenRows.value(id);
                if(selection.isEmpty())continue;
                auto c=rowCurve(id);
                if(!c)return;
                if(nativeInterpolation(c) && !change(c,selection,edits[id]))return;
            }
            applyRows(edits,tr("Change key interpolation"));
        }else if(nativeInterpolation(curve) && !picked.isEmpty()){
            GraphChange edit;
            if(change(curve,picked,edit))applyKeys(edit);
        }
    }
    void keyMenu(const QPoint &global){
        using G=GraphBindings;
        auto label=[&](int command,QString text=QString()){
            return graphBindings.caption(G::Command(command),text);
        };
        QMenu menu(this);
        // BuildContextMenu 0xd49f0: title, Show Outliner, Preview Edit Time,
        // Paste Connect Mode, Paste Mode (Overwrite, Insert, Merge), New Key
        // Mode. The toolbar and grid toggles are x64 extras after them.
        menu.addAction(tr("Graph Editor"))->setEnabled(false);
        menu.addSeparator();
        auto options=[&]{
            auto showOutliner=menu.addAction(label(G::ToggleShowOutliner));
            showOutliner->setCheckable(true);
            showOutliner->setChecked(graphOutliner);
            menu.addSeparator();
            auto previewItem=menu.addAction(label(G::TogglePreviewEditTime));
            previewItem->setCheckable(true);
            previewItem->setChecked(editPreview);
            previewItem->setToolTip(tr("Preview the earliest edited key without moving the playhead"));
            auto connectItem=menu.addAction(label(G::TogglePasteConnectMode));
            connectItem->setCheckable(true);
            connectItem->setChecked(pasteConnect);
            auto pasteModes=menu.addMenu(tr("Paste Mode"));
            for(int i=2;i>=0;--i){
                auto a=pasteModes->addAction(label(G::SetPasteModeMerge+i));
                a->setCheckable(true);
                a->setChecked(pasteMode==i);
                connect(a,&QAction::triggered,this,[this,i]{setPasteMode(i);});
            }
            menu.addSeparator();
            auto keyMode=menu.addMenu(tr("New Key Mode"));
            for(int i=0;i<4;++i){
                auto a=keyMode->addAction(label(G::SetAddKeyModeCurveFit+i));
                a->setCheckable(true);
                a->setChecked(newKeyMode==i);
                connect(a,&QAction::triggered,this,[this,i]{setNewKeyMode(i);});
            }
            auto showToolbar=menu.addAction(label(G::ToggleToolbar));
            showToolbar->setCheckable(true);
            showToolbar->setChecked(graphToolbar);
            menu.addAction(graphBindings.actions.at(G::ToggleDisplayGrid));
            connect(showToolbar,&QAction::triggered,this,[this](bool on){setGraphToolbarShown(on);});
            connect(showOutliner,&QAction::triggered,this,[this](bool on){setGraphOutlinerShown(on);});
            connect(previewItem,&QAction::triggered,this,[this](bool on){editPreview=on;});
            connect(connectItem,&QAction::triggered,this,[this](bool on){setPasteConnect(on);});
        };
        // Retail shows only these items. Keep them first with or without a
        // curve; the x64 key commands follow below them.
        options();
        if(!curve){menu.exec(global);return;}
        menu.addSeparator();
        auto select=menu.addAction(tr("Select all samples"));
        auto authored=menu.addAction(label(G::SelectAuthored));
        auto clearSelection=menu.addAction(label(G::ClearSelection));
        clearSelection->setEnabled(selectedCount()>0);
        auto fit=menu.addAction(icon("grapheditor_autoframe"),label(G::FrameSelection));
        auto addHere=menu.addAction(label(G::AddKeyAtHead));
        menu.addSeparator();
        auto copy=menu.addAction(label(G::Copy));
        auto cut=menu.addAction(label(G::Cut));
        auto paste=menu.addAction(label(G::Paste));
        paste->setEnabled(graphPasteable());
        auto special=menu.addAction(tr("Paste Special..."));
        special->setEnabled(!graphClipboard.blocks.isEmpty());
        auto erase=menu.addAction(label(G::DeleteSelectedKeys));
        auto remove=menu.addAction(label(G::RemoveSelectedKeys));
        remove->setToolTip(tr("Remove graph keys while preserving the sampled animation."));
        menu.addSeparator();
        auto shapes=menu.addMenu(tr("Tangents"));
        shapes->setEnabled(selectedCount()>0);
        QMap<QAction*,int> presets;
        for(int i=0;i<8;++i)presets[shapes->addAction(icon(shapeIcon(i)),label(G::TangentsLinear+i,shapeName(i)))]=G::TangentsLinear+i;
        shapes->addSeparator();
        for(int i=0;i<6;++i)presets[shapes->addAction(icon(shapeIcon(i)),label(G::TangentsLinearFree+i))]=G::TangentsLinearFree+i;
        shapes->addSeparator();
        presets[shapes->addAction(label(G::Reevaluate))]=G::Reevaluate;
        InterpolationActions interpolation;
        interpolationMenu(menu,interpolation);
        menu.addSeparator();
        auto offset=menu.addAction(icon("grapheditor_offset"),tr("Offset time and value..."));
        auto scale=menu.addAction(icon("grapheditor_scale"),tr("Scale time from first key..."));
        auto reverse=menu.addAction(tr("Reverse time"));
        auto spin=menu.addAction(label(G::AddRevolutions));
        spin->setEnabled(selectedSpinRange().valid());
        spin->setStatusTip(tr("Select two or more rotation keys on one control."));
        auto snap=menu.addAction(tr("Snap to frames"));
        auto previous=menu.addAction(label(G::PreviousKey));
        auto next=menu.addAction(label(G::NextKey));
        if(!selectedCount()){
            copy->setText(label(G::Copy,tr("Copy Values at Playhead")));
            cut->setStatusTip(tr("With no keys selected, Cut copies visible values and leaves the curves unchanged."));
        }
        for(auto action:{erase,remove,offset,snap})action->setEnabled(selectedCount()>0);
        for(auto action:{scale,reverse})action->setEnabled(selectedCount()>1);
        QAction *addLayer=nullptr,*removeLayer=nullptr,*enableCurves=nullptr,*flattenLayers=nullptr;
        QString layerId;
        bool oneLayer=true;
        if(multi())for(const auto &id:rows)if(rowLayer(id)!=rowLayer(curve->id))oneLayer=false;
        if(oneLayer){
            bool available=keyType()?!graph.motion->generated:!curve->generated;
            bool curved=keyType()?graph.motion->curved:curve->b.sampleCurve!=nullptr;
            layerId=keyType()?graph.motion->id:curve->id;
            menu.addSeparator();
            if(available && !curved && !curve->keys.isEmpty())
                enableCurves=menu.addAction(tr("Enable Key Interpolation"));
            addLayer=menu.addAction(tr("Add Animation Layer"));addLayer->setEnabled(available);
            removeLayer=menu.addAction(tr("Remove Top Layer..."));
            removeLayer->setEnabled(available && curve->b.layerCount>1);
        }else menu.addSeparator();
        QStringList layerIds;
        int minimumDepth=INT_MAX;
        auto considerLayer=[&](const QString &key,const Curve *display){
            if(!display || display->b.layerCount<2 || layerIds.contains(key))return;
            auto m=motions.constFind(key);
            if(m==motions.cend()?display->generated:(!m->animated || m->generated))return;
            layerIds<<key;
            minimumDepth=qMin(minimumDepth,display->b.layerCount);
        };
        if(multi()){
            for(const auto &id:rows)considerLayer(rowLayer(id),rowCurve(id));
        }else considerLayer(layerId,curve);
        QMap<QAction*,QString> lowerEdits;
        if(layerIds.size()==1)lowerEdits[menu.addAction(tr("Edit Lower Layers..."))]=layerIds.first();
        else if(!layerIds.isEmpty()){
            auto layersMenu=menu.addMenu(tr("Edit Lower Layers"));
            for(const auto &id:layerIds){
                auto c=curveFor(id);auto m=motions.constFind(id);
                auto label=c?c->group+" / "+c->name:transforms.value(m->target).graphName()+(m->rotation?tr(" / Rotation"):tr(" / Position"));
                lowerEdits[layersMenu->addAction(label.replace("&","&&"))]=id;
            }
        }
        flattenLayers=menu.addAction(layerIds.size()>1?tr("Flatten Animation Layers on %1 Tracks...").arg(layerIds.size()):tr("Flatten Animation Layers..."));
        flattenLayers->setEnabled(!layerIds.isEmpty());
        if(automaticGraphFlatten)menu.addAction(automaticGraphFlatten);
        if(!multi() && !curve->allowEmpty() && picked.size()>=curve->keys.size()){erase->setEnabled(false);cut->setEnabled(false);}
        auto result=menu.exec(global);
        if(!result || !curve || mode!=2)return;
        if(result==spin){runGraphCommand(G::AddRevolutions);return;}
        if(result==addHere){addKey();return;}
        if(result==clearSelection){markPick();clearKeys();recordPick();return;}
        if(presets.contains(result)){runGraphCommand(G::Command(presets.value(result)));return;}
        if(result==enableCurves){emit enableKeyCurves(layerId);return;}
        if(lowerEdits.contains(result)){emit editLowerLayers(lowerEdits.value(result));return;}
        if(result==flattenLayers){emit this->flattenLayers(layerIds,minimumDepth);return;}
        if(interpolation.contains(result)){
            auto action=interpolation.value(result);setInterpolation(action.first,action.second);return;
        }
        if(result==addLayer || result==removeLayer){emit logLayer(layerId,result==addLayer);return;}
        if(result==select){markPick();selectShot();recordPick();}
        if(result==authored){markPick();selectAuthored();recordPick();}
        if(result==fit)frameKeys();
        if(result==copy || result==cut)copyKeys(result==cut);
        if(result==paste)changeKeys(PasteKeys,s.frame);
        if(result==special){graphPasteDialog();return;}
        if(result==erase || result==remove)deleteKey(result==remove);
        if(result==previous || result==next)jumpKey(result==next);
        if(result==reverse)changeKeys(ReverseKeys);
        if(result==snap)changeKeys(SnapKeys);
        if(result==scale){
            bool ok;
            double factor=QInputDialog::getDouble(this,tr("Scale key times"),tr("Duration (%)"),100,.001,100000,3,&ok);
            if(ok)changeKeys(ScaleKeys,factor/100.);
        }
        if(result==offset){
            QDialog dlg(this);dlg.setWindowTitle(tr("Offset %1 keys").arg(selectedCount()));
            QFormLayout form(&dlg);
            QSpinBox frames;frames.setRange(-s.count,s.count);form.addRow(tr("Frames"),&frames);
            QDoubleSpinBox dv;dv.setRange(-1000000,1000000);dv.setDecimals(5);form.addRow(tr("Value"),&dv);
            QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
            connect(&buttons,SIGNAL(accepted()),&dlg,SLOT(accept()));
            connect(&buttons,SIGNAL(rejected()),&dlg,SLOT(reject()));form.addRow(&buttons);
            if(dlg.exec())changeKeys(SlideKeys,frames.value(),float(dv.value()));
        }
    }
    // CQTimestripWidget::OnCustomContextMenuRequested (0x19c6e0, hit 5/6)
    // titles the row menu "Keys" outside bookmark mode, and
    // AddBookmarkItems_b25e0 swaps the bookmark clipboard items for the
    // owner's key actions. With copied bookmarks Paste keys the curves at
    // their times (Paste_d7630); the keyboard Paste still pastes bookmarks.
    void keyRowMenu(const QPoint &global){
        using G=GraphBindings;
        if(!curve)return;
        emit editing();syncSelection();
        auto label=[&](int command,const QString &text){
            return graphBindings.caption(G::Command(command),text);
        };
        const int selected=selectedCount();
        QMenu menu(this);
        menu.addAction(tr("Keys"))->setEnabled(false);
        menu.addSeparator();
        auto cut=menu.addAction(label(G::Cut,selected>1?tr("Cut Keys"):tr("Cut Key")));
        auto copy=menu.addAction(label(G::Copy,selected>1?tr("Copy Keys"):tr("Copy Key")));
        // AddBookmarkItems_b25e0:124-136 relabels Paste for a bookmark
        // clipboard, which Paste_d7630 turns into keys at those times.
        const int bookmarkClip=int(Transfer::buffer.bookmarks.size());
        auto paste=menu.addAction(label(G::Paste,bookmarkClip>1?tr("Paste Keys from Bookmark Times"):
                                                 bookmarkClip==1?tr("Paste Key from Bookmark Time"):
                                                 graphClipboard.blocks.size()>1?tr("Paste Keys"):tr("Paste Key")));
        auto erase=menu.addAction(label(G::DeleteSelectedKeys,selected>1?tr("Delete Keys"):tr("Delete Key")));
        cut->setEnabled(selected>0);copy->setEnabled(selected>0);erase->setEnabled(selected>0);
        paste->setEnabled(bookmarkClip?bookmarkKeyFrames()>0:graphPasteable());
        // Same guard as the graph key menu: never empty a curve that needs a key.
        if(!multi() && !curve->allowEmpty() && picked.size()>=curve->keys.size()){
            cut->setEnabled(false);erase->setEnabled(false);
        }
        menu.addSeparator();
        auto all=menu.addAction(tr("Select All"));
        auto clear=menu.addAction(label(G::ClearSelection,tr("Clear Key Selection")));
        menu.addSeparator();
        auto previous=menu.addAction(label(G::PreviousKey,tr("Jump to Previous")));
        auto following=menu.addAction(label(G::NextKey,tr("Jump to Next")));
        addRulerMenu(menu,false);
        auto choice=menu.exec(global);
        if(!choice || mode!=2 || !curve || box || drag || graphToolActive())return;
        syncSelection();
        if(choice==cut || choice==copy){if(selectedCount())copyKeys(choice==cut);}
        else if(choice==paste){
            if(!Transfer::buffer.bookmarks.isEmpty())pasteKeysAtBookmarks();
            else changeKeys(PasteKeys,s.frame);
        }
        else if(choice==erase){if(selectedCount())deleteKey();}
        else if(choice==all){markPick();selectAuthored();recordPick();}
        else if(choice==clear){markPick();clearKeys();recordPick();}
        else if(choice==previous || choice==following)jumpKey(choice==following);
    }
    void jumpKey(bool forward){
        handleSelection.clear();
        if(multi()){jumpRows(forward);return;}
        int best=s.count;auto mask=sampleMask();
        for(auto i=curve->keys.constBegin();i!=curve->keys.constEnd();++i){
            if(mask.contains(i.key()))continue;
            int f=qRound(curve->frame(i.key()));
            int d=forward?f-s.frame:s.frame-f;
            if(f>=first && f<=last && d>0 && d<best){best=d;key=i.key();}
        }
        if(best<s.count){selectOne(key);emit seek(qRound(curve->frame(key)));update();}
    }
    void pressKeys(QMouseEvent *e){
        emit editing();syncSelection();
        // CQGraphEditorView::mousePressEvent (0xd3810) first clears any
        // bookmark selection, whatever the button or the hit.
        if(!selectedMark.isEmpty()){selectedMark.clear();update();}
        markPick();
        if(pressTangent(e))return;
        if(e->button()==Qt::LeftButton)handleSelection.clear();
        if(multi()){pressRows(e);return;}
        int t=0;bool hit=nearestKey(e->pos(),t);
        if(e->button()==Qt::RightButton){
            if(hit && !picked.contains(t))selectOne(t);
            recordPick();
            update();keyMenu(e->globalPos());return;
        }
        bool add=e->modifiers()&Qt::ShiftModifier,ctrl=e->modifiers()&Qt::ControlModifier;
        press=corner=e->pos();prior=picked;startFrame=s.frame;moved=false;
        if(!hit){
            box=true;toggleBox=ctrl;
            if(!add && !ctrl)picked.clear();
            setCursor(graphSelectCursor(e->modifiers()));
            update();return;
        }
        if(ctrl && picked.remove(t)){syncSelection();recordPick();update();return;}
        if(add && !picked.isEmpty()){
            auto mask=sampleMask();
            for(auto i=curve->keys.constBegin();i!=curve->keys.constEnd();++i)
                if(!mask.contains(i.key()) && i.key()>=qMin(t,key) && i.key()<=qMax(t,key))picked.insert(i.key());
        }else if(!ctrl && !picked.contains(t))picked.clear();
        picked.insert(t);key=t;
        drag=nextGesture();initial=curve->keys;moving=captureKeys(true);
        previewFrame=qRound(curve->frame(t));
        if(!editPreview)emit seek(previewFrame);
        update();
    }
    void moveKeys(QMouseEvent *e){
        QPoint delta=e->pos()-press;
        if(!moved && delta.manhattanLength()<4)return;
        moved=true;corner=e->pos();
        if(tangentSide){moveTangent(e,delta);return;}
        // DrawRubberBand 0xd1500 only previews the hits; release applies them.
        if(box){setCursor(graphSelectCursor(e->modifiers()));update();return;}
        if(multi()){moveRows(e,delta);return;}
        if(e->modifiers()&Qt::ShiftModifier){
            if(qAbs(delta.x())>qAbs(delta.y()))delta.setY(0);else delta.setX(0);
        }
        const double n=clampGraphDrag(graphDragDelta(delta.x()),moving);
        float dv=-delta.y()*(high-low)/graphScaleHeight();
        if(graphOffset)restoreLayer();
        validMove=prepare(proposal,moving,SlideKeys,n,float(nativeDelta(curve,dv)),nullptr,true,nullptr,!snapToFrame);
        const double keyFrame=curve->frame(key);
        previewFrame=qRound((snapToFrame?qRound(keyFrame):keyFrame)+n);
        previewKeys();setCursor(validMove?Qt::SizeAllCursor:Qt::ForbiddenCursor);
        update();
    }
    void finishKeys(QMouseEvent *event){
        if(box){
            corner=event->pos();
            bool hit=selectGraphBox(event->modifiers(),true);
            bool seekHere=!hit && !moved && !toggleBox && !selectedCount() && !(event->modifiers()&Qt::AltModifier);
            stopKeys();recordPick();if(seekHere)emit seek(at(press.x()));return;
        }
        // The selection step precedes the edit, as in retail.
        if(tangentSide){recordPick(1);finishTangent();return;}
        if(multi()){recordPick();finishRows();return;}
        bool apply=moved && validMove && curve->keys==initial;
        auto edit=proposal;stopKeys();
        recordPick();
        if(apply)applyKeys(edit);
        if(!editPreview)emit seek(apply?previewFrame:qRound(curve->frame(key)));
    }
    void runGraphCommand(GraphBindings::Command cmd){
        using G=GraphBindings;
        if(mode!=2 || box || drag || graphToolActive() || panning || dragMark>=0)return;
        if((cmd==G::Cut || cmd==G::Copy) && selectedIndex()>=0){bookmarkClipboard(cmd==G::Cut?0:1);return;}
        if(cmd==G::Paste && !Transfer::buffer.bookmarks.isEmpty()){bookmarkClipboard(2);return;}
        if(cmd>=G::SetPrimaryOperationSelect && cmd<=G::SetPrimaryOperationZoom){
            int index=cmd-G::SetPrimaryOperationSelect;
            setGraphTool(index);emit graphToolPicked(index);return;
        }
        if(cmd>=G::SetPasteModeMerge && cmd<=G::SetPasteModeOverwrite){setPasteMode(cmd-G::SetPasteModeMerge);return;}
        if(cmd>=G::SetAddKeyModeCurveFit && cmd<=G::SetAddKeyModeStepped){setNewKeyMode(cmd-G::SetAddKeyModeCurveFit);return;}
        switch(cmd){
        case G::ToggleShowOutliner:setGraphOutlinerShown(!graphOutliner);return;
        case G::ToggleDisplayGrid:return; // QAction::toggled applies the preference.
        case G::ToggleToolbar:setGraphToolbarShown(!graphToolbar);return;
        case G::TogglePreviewEditTime:editPreview=!editPreview;return;
        case G::TogglePasteConnectMode:setPasteConnect(!pasteConnect);return;
        case G::ToggleOffsetMode:case G::ToggleAutoFrameMode:case G::ToggleCurveNormalization:
            emit graphToggleRequested(cmd-G::ToggleOffsetMode);return;
        case G::AddRevolutions:{
            if(curve)syncSelection();
            auto range=curve?selectedSpinRange():SpinRange{};
            if(range.valid())spinDialog(range);
            else QToolTip::showText(mapToGlobal(rect().center()),tr("Select at least two rotation keys on one control."),this);
            return;
        }
        case G::ClearSelection:markPick();clearKeys();recordPick();return;
        case G::DeleteSelectedKeys:
            noteKeySelection();
            if(selectedIndex()>=0){removeMark(selectedIndex());return;}
            break;
        default:break;
        }
        if(!curve)return;
        syncSelection();
        if(cmd>=G::TangentsLinear && cmd<=G::TangentsUnweighted)shapeGraph(shapeId(cmd-G::TangentsLinear));
        else if(cmd>=G::TangentsLinearFree && cmd<=G::TangentsIsometricFree)shapeGraph(shapeId(cmd-G::TangentsLinearFree),true);
        else switch(cmd){
        case G::Cut:case G::Copy:copyKeys(cmd==G::Cut);break;
        case G::Paste:changeKeys(PasteKeys,s.frame);break;
        case G::Reevaluate:if(!repeatGraphNumber() && selectedCount())shapeGraph(Reevaluate);break;
        case G::FrameSelection:frameGraph();break;
        case G::DeleteSelectedKeys:case G::RemoveSelectedKeys:deleteKey(cmd==G::RemoveSelectedKeys);break;
        case G::InsertAtHead:case G::AddKeyAtHead:addKey();break;
        case G::SelectAuthored:markPick();selectAuthored();recordPick();break;
        case G::PreviousKey:case G::NextKey:jumpKey(cmd==G::NextKey);break;
        default:break;
        }
    }
