    // Active graph rows share movie-frame coordinates, but their native
    // ticks (and the playback samples between authored keys) are independent.
    // Store layer IDs across events. A live model can be removed by undo.
    using GraphBlocks=QMap<QString,GraphBlock>;
    using Changes=QMap<QString,GraphChange>;
    QStringList rows;
    QSet<QString> graphSelectedScalars;
    QMap<QString,int> graphSelectedParts;
    QString isolatedGraphRow,graphRowBeforeIsolation;
    SampleMasks chosenRows,beforeRows;
    GraphBlocks movingRows;
    Changes rowPreview,requestedPreview;
    mutable QMap<QString,TransformGraph> axisRows;
    QMap<QString,Samples> rowPosePreview;
    static int rowKind(const Curve *c){return !c->component?0:c->componentIndex>=3?2:1;}
    QString rowLayer(const QString &id)const{
        if(curve==&graph.display && graph.display.id==id && graph.motion)return graph.motion->id;
        return axisRows.contains(id)?id.left(id.size()-2):id;
    }
    SampleMask rowMask(const QString &id)const{
        auto i=axisRows.constFind(id);
        return i==axisRows.constEnd()?generatedTicks.value(id):graphAxisMask(rowLayer(id),i->axis);
    }
    Curve *rowCurve(const QString &id)const{
        auto i=axisRows.find(id);
        if(i==axisRows.end())return curveFor(id);
        auto m=motions.constFind(rowLayer(id));
        return m!=motions.constEnd() && i->motion==&m.value()?&i->display:nullptr;
    }
    const Samples *previewPoses(const QString &id)const{
        if(!multi() && curve==&graph.display && !previewLayer.isEmpty())return &singlePreview;
        auto i=rowPosePreview.constFind(rowLayer(id));
        return i==rowPosePreview.constEnd()?nullptr:&i.value();
    }
#include "graph_axis_edit.inl"
    QMap<QString,Keys> initialRows;
    int pressedFrame=0;
    double pressedExactFrame=0;
    bool multi()const{return mode==2 && rows.size()>1 && curve;}
    int selectedCount()const{
        if(!multi())return picked.size();
        int n=0;for(const auto &ts:chosenRows)n+=ts.size();
        return n;
    }
    // Use exactly the same tick conversion, step boundaries, interpolation
    // and validation as the single-log tools. Never emit signals in scope.
    struct ScopedLog {
        Timestrip &view;
        Curve *saved;
        SampleMask selection;
        TransformGraph savedGraph;
        ScopedLog(Timestrip &w,Curve *c):view(w),saved(w.curve),selection(w.picked),savedGraph(w.graph){
            if(rowKind(c)){
                w.graph=w.axisRows.value(c->id);w.curve=&w.graph.display;
            }else w.curve=c;
            w.picked=w.chosenRows.value(c->id);
        }
        ScopedLog(Timestrip &w,Motion *motion,int axis):view(w),saved(w.curve),selection(w.picked),savedGraph(w.graph){
            w.graph=TransformGraph{};w.graph.bind(motion,axis);
            w.curve=&w.graph.display;w.picked.clear();
        }
        ~ScopedLog(){view.graph=savedGraph;view.curve=saved;view.picked=selection;}
    };
    void restoreRows(){
        for(auto i=rowPreview.constBegin();i!=rowPreview.constEnd();++i)
            if(auto c=curveFor(i.key()))c->publish(c->keys);
        for(auto it=rowPosePreview.constBegin();it!=rowPosePreview.constEnd();++it){
            auto m=motions.constFind(it.key());
            if(m!=motions.constEnd())m->publish(m->keys);
        }
        rowPreview.clear();requestedPreview.clear();rowPosePreview.clear();
    }
    void syncRows(){
        for(const auto &id:rows){
            auto c=rowCurve(id);
            if(!c){stopKeys();rows.clear();chosenRows.clear();return;}
            if(rowKind(c))axisRows[id].sync();
            if(drag && initialRows.contains(id) && initialRows.value(id)!=c->keys)stopKeys();
            auto &ts=chosenRows[id];
            for(auto i=ts.begin();i!=ts.end();)
                if(!c->keys.contains(*i))i=ts.erase(i);else ++i;
        }
    }
#include "graph_rows_draw.inl"
    void selectRows(bool samples){
        handleSelection.clear();chosenRows.clear();selectedMark.clear();
        for(auto &id:rows)if(auto c=rowCurve(id)){
            auto mask=rowMask(id);
            for(auto i=c->keys.constBegin();i!=c->keys.constEnd();++i)
                if((samples || !mask.contains(i.key())) && inShot(c->frame(i.key())))chosenRows[id].insert(i.key());
        }
        update();
    }
    GraphBlocks captureRows(){
        GraphBlocks blocks;
        for(const auto &id:rows)if(!chosenRows.value(id).isEmpty())if(auto c=rowCurve(id)){
            ScopedLog use(*this,c);
            blocks.insert(id,captureKeys(true));
        }
        return blocks;
    }
    bool prepareRows(Changes &edits,const GraphBlocks &blocks,KeyOperation op,double time,float delta=0,bool normalizedDelta=false,bool preciseTime=false){
        if(blocks.isEmpty())return false;
        double range[2]={1e20,-1e20};
        for(const auto &b:blocks){
            if(b.data.isEmpty())return false;
            range[0]=qMin(range[0],b.data.first().frame);
            range[1]=qMax(range[1],b.data.last().frame);
        }
        for(auto i=blocks.constBegin();i!=blocks.constEnd();++i){
            auto c=rowCurve(i.key());if(!c || !rows.contains(i.key()))return false;
            ScopedLog use(*this,c);
            if(op==PasteKeys && !compatibleClipboard(i.value()))return false;
            if(!prepare(edits[i.key()],i.value(),op,time,normalizedDelta?float(nativeDelta(c,delta)):delta,range,true,nullptr,preciseTime))return false;
        }
        return true;
    }
    void applyRows(const Changes &edits,const QString &label){
        if(edits.isEmpty())return;
        bool macro=false;
        AxisChanges layers;
        if(!solveRows(edits,layers)){graphNotice(tr("The transform edits have incompatible interpolation."));return;}
        emit editing();
        if(edits.first().pasted)chosenRows.clear();
        for(auto i=layers.constBegin();i!=layers.constEnd();++i){
            auto m=&motions[i.key()];
            if(!i->changed(m))continue;
            if(!macro){history->beginMacro(label);macro=true;}
            history->push(new TransformCommand(m,i->poses,0,&i->generated,i->axes));
        }
        for(auto i=edits.constBegin();i!=edits.constEnd();++i){
            auto c=rowCurve(i.key());auto &e=i.value();
            if(!rowKind(c) && (c->keys!=e.values || rowMask(i.key())!=e.generated)){
                if(!macro){history->beginMacro(label);macro=true;}
                history->push(new KeyEdit(c,e.values,0,&e.generated));
            }
            if(auto cmd=styleCommand(i.key(),e)){
                if(!macro){history->beginMacro(label);macro=true;}
                history->push(cmd);
            }
            if(!e.movedFrom.isEmpty())handleSelection.clear();
            chosenRows[i.key()]=e.selection;
            for(int t:e.selection){
                float v=float(graphValue(c,e.values.value(t))),room=(high-low)*.08f;
                if(v<low)low=v-room;
                if(v>high)high=v+room;
            }
        }
        if(macro)history->endMacro();
        syncSelection();
        selectedMark.clear();update();
    }
    void insertRows(){
        Changes edits;
        for(const auto &id:rows){
            auto c=rowCurve(id);if(!c)return;
            ScopedLog use(*this,c);
            if(!prepareKeyInsertion(edits[id],curve->time(s.frame))){
                graphNotice(tr("Cannot add keys within the selected controls' ranges."));return;
            }
        }
        handleSelection.clear();
        applyRows(edits,tr("Add Keys"));
    }
    // A macro step cannot merge with the next move of the same slider or
    // preset drag. Undo the previous step of that gesture and push the
    // rebuilt one, so each gesture leaves one history entry.
    const QUndoCommand *gestureStep=nullptr;
    int gestureStepId=0,gestureStepIndex=-1;
    bool reopenGestureStep(int gesture){
        const int i=history->index();
        const bool ours=gesture && gestureStep && gesture==gestureStepId && i>0 &&
                        i==gestureStepIndex && i==history->count() && history->command(i-1)==gestureStep;
        gestureStep=nullptr;
        if(!ours)return false;
        history->undo();
        return true;
    }
    // Remove the step just undone (the first redo step) without
    // reapplying it: QUndoStack::redo deletes an obsolete command.
    void dropUndoneStep(){
        const int i=history->index();
        if(i>=history->count())return;
        if(auto c=const_cast<QUndoCommand*>(history->command(i))){c->setObsolete(true);history->redo();}
    }
    void holdGestureStep(int gesture){
        const int i=history->index();
        gestureStep=i>0?history->command(i-1):nullptr;
        gestureStepId=gesture;gestureStepIndex=i;
    }
    // AnimSetAttributeSliderPanel 1110-1121 -> SetKeysForChannels (0xc4850):
    // a Graph mode slider drag keys every displayed channel of the control
    // at the head, the stereo peer and the visible transform components
    // included. The others keep their value. Single curves use commit().
    bool keySliderRows(float value,int gesture,const QString &title){
        if(!multi() || !qIsFinite(value) || !rowCurve(curve->id))return false;
        const QString main=curve->id,layer=rowLayer(main);
        const bool component=curve==&graph.display || rowKind(curve);
        const QString peer=component?QString():stereoPeer(main);
        QStringList siblings;
        for(const auto &id:rows){
            if(id==main)continue;
            auto c=rowCurve(id);if(!c)continue;
            if(component?(rowKind(c) && rowLayer(id)==layer):(!peer.isEmpty() && id==peer))siblings<<id;
        }
        if(siblings.isEmpty())return false;
        const bool reopened=reopenGestureStep(gesture);
        const int base=history->index();
        Changes edits;
        bool valid=true;
        for(const auto &id:siblings){
            ScopedLog use(*this,rowCurve(id));
            if(!prepareKeyInsertion(edits[id],curve->time(s.frame))){valid=false;break;}
        }
        if(valid){
            ScopedLog use(*this,rowCurve(main));
            const int t=curve->time(s.frame);
            auto &e=edits[main];
            e.values=curve->keys;e.generated=sampleMask();
            e.values[t]=value;e.generated.remove(t);
            e.selection.clear();e.selection.insert(t);
            valid=allowed(value);
        }
        AxisChanges layers;
        valid=valid && solveRows(edits,layers);
        if(valid){handleSelection.clear();applyRows(edits,title);}
        else graphNotice(tr("Cannot add keys within the selected controls' ranges."));
        if(history->index()>base)holdGestureStep(gesture);
        else if(reopened){history->redo();holdGestureStep(gesture);}
        return true;
    }
    // Add Key at Shot Time (0xc40e0): key every displayed curve at frame.
    bool keyFrameRows(int frame,const QString &label){
        if(!curve)return false;
        Changes edits;
        if(multi()){
            for(const auto &id:rows){
                auto c=rowCurve(id);if(!c)return false;
                ScopedLog use(*this,c);
                if(!prepareKeyInsertion(edits[id],curve->time(frame)))return false;
            }
        }else if(!prepareKeyInsertion(edits[curve->id],curve->time(frame)))return false;
        handleSelection.clear();
        if(multi())applyRows(edits,label);
        else applyKeys(edits.first(),&label);
        return true;
    }
    // CQGraphEditorWindow::Paste_d7630 with only bookmarks on the clipboard
    // adds keys to every active curve at each bookmark time (0xc4340 ->
    // 0xc40e0), all in one "Paste Bookmarks" step.
    int bookmarkKeyFrames(QVector<int> *out=nullptr)const{
        QVector<int> frames;
        for(const auto &item:Transfer::buffer.bookmarks){
            const double f=item.movieTick*s.fps/10000.;
            if(!qIsFinite(f) || qAbs(f)>=INT_MAX)continue;
            const int frame=qRound(f);
            if(frame<first || frame>last || frames.contains(frame))continue;
            frames.append(frame);
        }
        if(out)*out=frames;
        return int(frames.size());
    }
    bool pasteKeysAtBookmarks(){
        if(mode!=2 || !curve || drag || box)return false;
        QVector<int> frames;
        if(!bookmarkKeyFrames(&frames)){graphNotice(tr("No copied bookmark lies within this shot."));return false;}
        syncSelection();
        // Skip an empty history step when every curve already has the keys.
        bool needed=false;
        for(const auto &id:multi()?rows:QStringList{curve->id}){
            auto c=multi()?rowCurve(id):curve;if(!c)continue;
            const auto mask=multi()?rowMask(id):sampleMask();
            for(int f:frames){const int t=c->time(f);if(!c->keys.contains(t) || mask.contains(t))needed=true;}
        }
        if(!needed)return true;
        // beginMacro discards the redo steps, so check every frame against
        // the current curves first: a paste that cannot apply leaves the
        // history untouched. The rollback below covers the rest.
        auto insertable=[&](int f){
            if(multi()){
                for(const auto &id:rows){
                    auto c=rowCurve(id);if(!c)return false;
                    ScopedLog use(*this,c);
                    GraphChange probe;
                    if(!prepareKeyInsertion(probe,curve->time(f)))return false;
                }
                return true;
            }
            GraphChange probe;
            return prepareKeyInsertion(probe,curve->time(f));
        };
        for(int f:frames)if(!insertable(f)){
            graphNotice(tr("Cannot add keys within the selected controls' ranges."));
            return false;
        }
        emit editing();
        history->beginMacro(tr("Paste Bookmarks"));
        bool valid=true;
        for(int f:frames)if(!keyFrameRows(f,tr("Add Key at Shot Time"))){valid=false;break;}
        history->endMacro();
        // Roll back a partial paste and leave no history entry.
        if(!valid){
            history->undo();dropUndoneStep();
            graphNotice(tr("Cannot add keys within the selected controls' ranges."));
        }
        return valid;
    }
    void eraseRows(bool remove){
        Changes edits;
        for(const auto &id:rows){
            if(chosenRows.value(id).isEmpty())continue;
            auto c=rowCurve(id);if(!c)return;
            ScopedLog use(*this,c);
            if(!prepareKeyDeletion(edits[id],remove)){
                graphNotice(tr("Cannot delete the selected range on every curve."));return;
            }
        }
        handleSelection.clear();tangentCache.clear();
        applyRows(edits,remove?tr("Remove Keys"):tr("Delete Keys"));
    }
    bool shapeRows(int kind){
        Changes edits;
        for(const auto &id:rows)if(!chosenRows.value(id).isEmpty())if(auto c=rowCurve(id)){
            ScopedLog use(*this,c);
            if(!makeShape(kind,edits[id])){graphNotice(tr("A curve exceeds its valid range."));return false;}
        }
        if(edits.isEmpty()){graphNotice(tr("Select a key or tangent handle."));return false;}
        applyRows(edits,tr("Shape graph keys"));return true;
    }
#include "graph_clipboard.inl"
    void changeRows(KeyOperation op,double time,float delta){
        Changes edits;
        auto blocks=captureRows();
        if(!prepareRows(edits,blocks,op,time,delta)){
            graphNotice(tr("Cannot fit these keys within the shot, time order or control range."));return;
        }
        applyRows(edits,tr("Edit graph keys"));
    }
    void jumpRows(bool forward){
        int best=s.count;
        for(auto &id:rows)if(auto c=rowCurve(id)){
            auto mask=rowMask(id);
            for(auto i=c->keys.constBegin();i!=c->keys.constEnd();++i)if(!mask.contains(i.key())){
                int f=qRound(c->frame(i.key())),d=forward?f-s.frame:s.frame-f;
                if(f>=first && f<=last && d>0 && d<best)best=d;
            }
        }
        if(best==s.count)return;
        int target=s.frame+(forward?best:-best);
        chosenRows.clear();selectedMark.clear();
        for(auto &id:rows)if(auto c=rowCurve(id)){
            auto mask=rowMask(id);
            for(auto i=c->keys.constBegin();i!=c->keys.constEnd();++i)
                if(!mask.contains(i.key()) && qRound(c->frame(i.key()))==target)chosenRows[id].insert(i.key());
        }
        emit seek(target);update();
    }
    void pressRows(QMouseEvent *e){
        int t=0;auto c=rowAt(e->pos(),t);
        if(e->button()==Qt::RightButton){
            if(c && !chosenRows.value(c->id).contains(t)){handleSelection.clear();chosenRows.clear();chosenRows[c->id].insert(t);}
            recordPick();
            update();keyMenu(e->globalPos());return;
        }
        bool add=e->modifiers()&Qt::ShiftModifier,ctrl=e->modifiers()&Qt::ControlModifier;
        selectedMark.clear();press=corner=e->pos();beforeRows=chosenRows;startFrame=s.frame;moved=false;
        if(!c){
            box=true;toggleBox=ctrl;
            if(!add && !ctrl)chosenRows.clear();
            setCursor(graphSelectCursor(e->modifiers()));
            update();return;
        }
        if(ctrl && chosenRows[c->id].remove(t)){recordPick();update();return;}
        if(add && !chosenRows.value(c->id).isEmpty()){
            auto mask=rowMask(c->id);
            int start=t,end=t;
            for(int tick:chosenRows.value(c->id)){start=qMin(start,tick);end=qMax(end,tick);}
            for(auto i=c->keys.constBegin();i!=c->keys.constEnd();++i)
                if(i.key()>=start && i.key()<=end && !mask.contains(i.key()))chosenRows[c->id].insert(i.key());
        }else if(!ctrl && !add && !chosenRows.value(c->id).contains(t))chosenRows.clear();
        chosenRows[c->id].insert(t);
        movingRows=captureRows();
        for(auto i=movingRows.constBegin();i!=movingRows.constEnd();++i)initialRows[i.key()]=rowCurve(i.key())->keys;
        drag=nextGesture();initial=curve->keys;
        pressedExactFrame=c->frame(t);
        pressedFrame=previewFrame=qRound(pressedExactFrame);
        if(!editPreview)emit seek(pressedFrame);
        update();
    }
    void moveRows(QMouseEvent *e,QPoint delta){
        if(e->modifiers()&Qt::ShiftModifier){
            if(qAbs(delta.x())>qAbs(delta.y()))delta.setY(0);else delta.setX(0);
        }
        double n=graphDragDelta(delta.x());
        for(const auto &b:movingRows)n=clampGraphDrag(n,b);
        float dv=-delta.y()*(high-low)/graphScaleHeight();
        Changes edits;
        restoreRows();
        AxisChanges layers;
        validMove=prepareRows(edits,movingRows,SlideKeys,n,dv,true,!snapToFrame) && solveRows(edits,layers);
        if(validMove){
            previewRows(edits,layers);
            previewFrame=qRound((snapToFrame?pressedFrame:pressedExactFrame)+n);
            if(!editPreview && previewFrame!=s.frame){int previous=left;emit seek(previewFrame);left=previous;}
        }else restoreRows();
        setCursor(validMove?Qt::SizeAllCursor:Qt::ForbiddenCursor);update();
    }
    void finishRows(){
        bool apply=moved && validMove;
        for(auto i=initialRows.constBegin();i!=initialRows.constEnd();++i){
            auto c=rowCurve(i.key());if(!c || c->keys!=i.value())apply=false;
        }
        Changes edits=requestedPreview;stopKeys();
        if(apply)applyRows(edits,tr("Move graph keys"));
        if(!editPreview)emit seek(apply?previewFrame:pressedFrame);
    }
public:
    // CGraphEditorPanel previews TS_LEFT_HOLD. Resolve proposed ticks in
    // each log's own time domain and leave the document playhead untouched.
    int graphRenderFrame()const{
        if(mode!=2 || !editPreview || !drag || !moved || !validMove || tangentSide)return s.frame;
        int earliest=s.count;
        auto consider=[&](const Curve *c,const GraphChange &change){
            if(!c)return;
            for(int tick:change.selection){
                int f=qRound(c->frame(tick));
                if(f>=first && f<=last)earliest=qMin(earliest,f);
            }
        };
        if(multi()){
            for(auto i=requestedPreview.cbegin();i!=requestedPreview.cend();++i)
                consider(rowCurve(i.key()),i.value());
        }else consider(curve,proposal);
        return earliest<s.count?earliest:s.frame;
    }
    int graphRowCount()const{return multi()?rows.size():curve?1:0;}
    void setGraphRows(const QSet<QString> &items,const QMap<QString,int> &parts){
        if(graphSelectedScalars!=items || graphSelectedParts!=parts)clearGraphIsolation();
        graphSelectedScalars=items;
        graphSelectedParts=parts;
        QStringList next;
        QMap<QString,Motion*> selected;
        if(mode==2 && curve){
            for(const auto &id:items){
                auto c=curveFor(id);
                if(c && c->shot==s.shotId)next.append(id);
            }
            for(auto i=parts.constBegin();i!=parts.constEnd();++i){
                auto pose=transforms.constFind(i.key());
                if(pose==transforms.constEnd() || pose->shot!=s.shotId)continue;
                for(int r=0;r<2;++r){
                    if(!(i.value()&(r?0x70:0x0e)))continue;
                    auto m=pose->part(r);if(!m || !m->animated)continue;
                    // ASE rotation rows are X/Y/Z, projections are pitch/yaw/roll.
                    for(int a=0;a<3;++a)if(i.value()&(2<<(r?3+(a+1)%3:a))){
                        QString id=graphAxisId(m->id,a);
                        selected.insert(id,m);next.append(id);
                    }
                }
            }
            if(!isolatedGraphRow.isEmpty()){
                if(next.contains(isolatedGraphRow)){
                    if(auto m=selected.value(isolatedGraphRow))
                        transformAxis(m,isolatedGraphRow.right(1).toInt());
                    else setCurve(curveFor(isolatedGraphRow));
                    next.clear();
                }else clearGraphIsolation();
            }
            if(next.size()<2 || !next.removeOne(curve->id))next.clear();
            else{next.sort();next.prepend(curve->id);}
        }
        if(rows==next && (!next.isEmpty() || axisRows.isEmpty())){graphSelectionChanged();return;}
        clearKeys();rows=next;axisRows.clear();
        if(multi()){
            for(auto it=selected.constBegin();it!=selected.constEnd();++it)
                axisRows[it.key()].bind(it.value(),it.key().right(1).toInt());
        }
        graphSelectionChanged();update();
    }
private:
    void clearGraphIsolation(){
        isolatedGraphRow.clear();
        graphRowBeforeIsolation.clear();
    }

    // CQGraphEditorView::mouseDoubleClickEvent (0xd1990) temporarily
    // focuses one component and restores the previous active curves on
    // another double-click. The animation-set selection stays intact.
    void graphDoubleClick(QPointF pos){
        stopKeys();
        scrubbing=false;
        if(!isolatedGraphRow.isEmpty()){
            const QString previous=graphRowBeforeIsolation;
            clearGraphIsolation();
            if(auto c=curveFor(previous))setCurve(c);
            else if(previous.size()>2){
                auto m=motions.find(previous.left(previous.size()-2));
                if(m!=motions.end())transformAxis(&m.value(),previous.right(1).toInt());
            }
        }else{
            if(!multi())return;
            QString hit=graphCurveAt(pos);
            if(hit.isEmpty())return;
            graphRowBeforeIsolation=curve->id;
            isolatedGraphRow=hit;
        }
        clearKeys();
        setGraphRows(graphSelectedScalars,graphSelectedParts);
        frameGraphView(false,true);
    }
