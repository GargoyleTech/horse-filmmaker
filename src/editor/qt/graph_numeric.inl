    // Qt graph fields edit native values, even in normalized display.
    // ParseValueOp_bf4c0 recognizes four relative forms. A leading minus
    // without '=' is an absolute negative number.
    QString pendingGraphNumber;
    bool pendingGraphTime=false;
    // 0xd7a60 (IGraphEditorEventListener slot 4, key selection changed)
    // clears both pending texts, so Enter then reevaluates instead of
    // repeating the last typed operation on a different key set.
    SampleMasks pendingGraphSelection;
    SampleMasks graphNumberSelection()const{
        SampleMasks out;
        if(!curve)return out;
        if(multi()){
            for(const auto &id:rows){
                const auto keys=chosenRows.value(id);
                if(!keys.isEmpty())out.insert(id,keys);
            }
        }else if(!picked.isEmpty())out.insert(curve->id,picked);
        return out;
    }
    bool typedKeyTime(GraphChange &edit,int op,float operand)const{
        extern bool QtGraphNumberTick(const QtLog&,int,int,float,int&);
        auto block=captureKeys(true);
        QMap<int,int> times;
        for(const auto &k:block.data){
            int t;
            if(!QtGraphNumberTick(curve->b,k.tick,op,operand,t) ||
               t==INT_MIN || t==INT_MAX || !inShot(curve->frame(t)))return false;
            times[k.tick]=t;
        }
        // Reuse the normal graph edit path so collision fixup, linked
        // samples, offsets and interpolation words follow a typed retime.
        return prepare(edit,block,SlideKeys,0,0,nullptr,true,&times);
    }
    // weight<1 moves each key part of the way toward an absolute operand
    // (BlendSelectedKeysForChannels). wrap takes the nearest angle turn.
    bool typedKeyValue(GraphChange &edit,int op,float operand,float weight=1.f,bool wrap=false)const{
        auto block=captureKeys(true);
        if(block.data.isEmpty())return false;
        edit.values=curve->keys;edit.generated=sampleMask();edit.selection=picked;
        QMap<int,int> target;
        for(const auto &k:block.data){
            float goal=operand;
            if(op==1 && wrap)goal=float(operand-360.*std::round((double(operand)-k.value)/360.));
            float v=op==1?(weight==1.f?goal:k.value+weight*(goal-k.value)):op==2?k.value+operand:k.value*operand;
            if(!allowed(v))return false;
            edit.values[k.tick]=v;
            target[k.tick]=k.tick;
        }
        // Update derived slopes without changing either manual handle.
        // Offset mode computes its own guide against the original take.
        if(!graphOffset && !block.styles.isEmpty()){
            QVector<int> knots;
            for(auto it=curve->keys.constBegin();it!=curve->keys.constEnd();++it)
                if(!edit.generated.contains(it.key()))knots.append(it.key());
            for(int j=0;j<knots.size();++j){
                int tick=knots[j];
                if(!block.styles.contains(tick))continue;
                auto state=block.styles.value(tick);
                auto slope=[&](int mode,int side,int length,float &dv){
                    if(length<=0 || (mode!=1 && mode!=2))return;
                    int a=side<0?j-1:j,b=side>0?j+1:j;
                    if(mode==2 && j && j+1<knots.size()){a=j-1;b=j+1;}
                    if(a<0 || b>=knots.size())return;
                    int lo=knots[a],hi=knots[b];
                    if(!picked.contains(lo) && !picked.contains(hi))return;
                    dv=float((double(edit.values.value(hi))-edit.values.value(lo))*(side*double(length))/(double(hi)-lo));
                };
                slope(state.inMode,-1,state.inTime,state.inDelta);
                slope(state.outMode,1,state.outTime,state.outDelta);
                if(!qIsFinite(state.inDelta) || !qIsFinite(state.outDelta))return false;
                if(!(state==block.styles.value(tick)))edit.styles[tick]=state;
            }
        }
        // Generated samples stay attached to their enclosing interval.
        // Unlike a drag, setting or multiplying gives each end its own
        // delta. Keep one-tick cuts and the authored handle offsets intact.
        for(const auto &r:block.runs){
            const double a=curve->keys.value(r.lo),b=curve->keys.value(r.hi);
            const double da=edit.values.value(r.lo)-a,db=edit.values.value(r.hi)-b;
            if(!da && !db)continue;
            Tangent t={};
            t.a.tick=r.lo;t.b.tick=r.hi;t.a.value=float(a);t.b.value=float(b);
            int hold=heldHandles(t.a,t.b);
            const auto left=block.styles.value(r.lo),right=block.styles.value(r.hi);
            bool custom=!hold && (left.outTime>0 || right.inTime>0);
            GraphBezier::Curve shape={};
            if(custom){
                shape=fitSegment(t,curve->keys);
                shape.m0=(double(edit.styles.value(r.lo,left).outDelta)-left.outDelta)/shape.w0;
                shape.m1=(double(right.inDelta)-edit.styles.value(r.hi,right).inDelta)/shape.w1;
            }
            for(const auto &k:r.data){
                double u=(double(k.tick)-r.lo)/(double(r.hi)-r.lo);
                double change;
                if(hold)change=(hold&1)?da:db;
                else if(custom)change=da+shape.value(u,db-da);
                else change=da+(db-da)*u;
                float v=float(k.value+change);
                if(!allowed(v))return false;
                edit.values[k.tick]=v;
            }
        }
        if(graphOffset && !offsetMovedKeys(edit,target,SlideKeys))return false;
        return true;
    }
public:
    void clearGraphNumber(){pendingGraphNumber.clear();pendingGraphSelection.clear();}
    bool graphNumberEnabled()const{return mode==2 && curve && !drag && !box && selectedCount()>0;}
    // Keep the move crosshair and both fields on the same projected key.
    // Native ticks determine the retail multiple-time border (0xc4360).
    struct GraphReadout {
        int local=INT_MAX,count=0;
        float value=0;
        double frame=0;
        QPoint point;
        bool multiple=false;
        QString text(bool time)const{
            if(!count)return {};
            if(!time)return QString::number(value,'f',2);
            double f=local*s.fps/10000.;
            return QString::number(f,'f',qAbs(f-std::round(f))<.01?0:2);
        }
    };
    GraphReadout graphReadout()const{
        extern int QtGraphNumberLocal(const QtLog&,int);
        GraphReadout result;
        if(mode!=2 || !curve)return result;
        struct Candidate {const Curve *c;int tick,local;float value;};
        QVarLengthArray<Candidate,16> candidates;
        int firstNative=0;
        auto read=[&](const Curve *c,const Keys &data,const SampleMask &selection){
            if(!c || !c->b.shot || !c->b.clip || !c->b.film)return;
            for(int tick:selection){
                auto it=data.constFind(tick);
                if(it==data.constEnd() || !qIsFinite(it.value()))continue;
                int local=QtGraphNumberLocal(c->b,tick);
                if(local==INT_MAX || local==INT_MIN)continue;
                if(!result.count)firstNative=tick;
                if(qAbs(qint64(tick)-firstNative)>10)result.multiple=true;
                ++result.count;
                if(qint64(local)>qint64(result.local)+10)continue;
                if(qint64(local)<qint64(result.local)-10)candidates.clear();
                result.local=qMin(result.local,local);
                candidates.append(Candidate{c,tick,local,it.value()});
            }
        };
        if(multi()){
            for(const auto &id:rows){
                auto c=rowCurve(id);if(!c)continue;
                auto live=rowPreview.constFind(id);
                if(live!=rowPreview.constEnd())read(c,live->values,live->selection);
                else read(c,c->keys,chosenRows.value(id));
            }
        }else if(drag && moved && validMove && !tangentSide)
            read(curve,proposal.values,proposal.selection);
        else read(curve,curve->keys,picked);
        // Selection sets have no chronological order. Only compare values
        // within ten ticks of the final earliest time, avoiding chained ties.
        const Candidate *best=nullptr;
        for(const auto &k:candidates){
            if(qint64(k.local)>qint64(result.local)+10)continue;
            if(!best || k.value<best->value || (k.value==best->value && k.local<best->local))best=&k;
        }
        if(best){
            result.value=best->value;
            result.frame=best->c->frame(best->tick);
            result.point=QPoint(x(result.frame),graphY(best->c,best->value));
        }
        return result;
    }
    bool editGraphNumber(bool time,const QString &input){
        clearGraphNumber();
        if(!graphNumberEnabled())return false;
        syncSelection();
        if(!graphNumberEnabled())return false;
        float operand=0;
        int op=PropertyNumbers::parseExpression(input,operand);
        if(!op){graphNotice(tr("Enter a number or use +=, -=, *= or /= with a valid operand."));return false;}
        bool one=time && (op==1 || (op==3 && operand==0));
        if(one){
            bool conflict=!multi() && picked.size()>1;
            if(multi())for(const auto &keys:chosenRows)if(keys.size()>1)conflict=true;
            if(conflict){graphNotice(tr("Choose at most one key per curve to set an absolute time."));return false;}
        }
        auto build=[&](GraphChange &e){
            return time?typedKeyTime(e,op,operand):typedKeyValue(e,op,operand);
        };
        // Prepare every row before the first history command. This also
        // prevents a failed lens edit from moving sibling bone tracks.
        bool valid=true;
        if(multi()){
            Changes edits;
            for(const auto &id:rows){
                if(chosenRows.value(id).isEmpty())continue;
                auto c=rowCurve(id);
                if(!c){valid=false;break;}
                ScopedLog scoped(*this,c);
                if(!build(edits[id])){valid=false;break;}
            }
            AxisChanges layers;
            valid=valid && !edits.isEmpty() && solveRows(edits,layers);
            if(valid)applyRows(edits,time?tr("Type in key time"):tr("Type in key value"));
        }else{
            GraphChange edit;AxisEdit layer;
            valid=build(edit) && (!keyType() || singleAxis(edit,layer));
            if(valid)applyKeys(edit);
        }
        if(!valid){graphNotice(time?tr("Cannot place these keys within the shot."):tr("Value outside a selected control's range."));return false;}
        if(op!=1){pendingGraphNumber=input;pendingGraphTime=time;pendingGraphSelection=graphNumberSelection();}
        return true;
    }
    bool repeatGraphNumber(){
        if(pendingGraphNumber.isEmpty() || !graphNumberEnabled())return false;
        if(pendingGraphSelection!=graphNumberSelection()){clearGraphNumber();return false;}
        const auto text=pendingGraphNumber;
        editGraphNumber(pendingGraphTime,text);
        return true;
    }
    // AnimSetAttributeSliderPanel 1196-1232: with graph keys selected a
    // preset drag calls BlendSelectedKeysForChannels (0x720560,
    // OPERATION_BLEND_KEYS) instead of keying the head. Every selected key
    // moves toward the preset value by the drag amount ("Blend Keys"). Each
    // move rebuilds the one history step from the original keys.
    struct KeyBlend {
        int gesture=0;
        QMap<QString,float> values,gains;
        QSet<QString> wrap;
    } keyBlend;
    bool keyBlendActive()const{return keyBlend.gesture!=0;}
    void endKeyBlend(){keyBlend=KeyBlend();gestureStep=nullptr;}
    // scalars and gains use curve ids; poses and parts (0x0e position,
    // 0x70 QAngle bits) use motion ids. Unlisted channels are left alone.
    bool beginKeyBlend(const QMap<QString,float> &scalars,const QMap<QString,float> &gains,
                       const QMap<QString,PoseKey> &poses,const QMap<QString,int> &parts){
        endKeyBlend();
        if(mode!=2 || !curve || drag || box)return false;
        syncSelection();
        const auto selection=graphNumberSelection();
        for(auto i=selection.constBegin();i!=selection.constEnd();++i){
            const QString &id=i.key();
            if(multi()?axisRows.contains(id):curve==&graph.display){
                const TransformGraph &axis=multi()?axisRows[id]:graph;
                if(!axis.motion)continue;
                auto p=poses.constFind(axis.motion->id);
                if(p==poses.constEnd())continue;
                const int bit=2<<(axis.motion->rotation?3+axis.axis:axis.axis);
                if(!(parts.value(axis.motion->id,0x7e)&bit))continue;
                const float v=axis.component(*p);
                if(!qIsFinite(v))continue;
                keyBlend.values[id]=v;keyBlend.gains[id]=1.f;
                if(axis.motion->rotation)keyBlend.wrap.insert(id);
            }else{
                auto c=multi()?rowCurve(id):curve;
                auto v=c?scalars.constFind(c->id):scalars.constEnd();
                if(v==scalars.constEnd() || !qIsFinite(*v))continue;
                keyBlend.values[id]=*v;keyBlend.gains[id]=gains.value(c->id,1.f);
            }
        }
        if(keyBlend.values.isEmpty())return false;
        keyBlend.gesture=nextGesture();
        return true;
    }
    bool blendGraphKeys(float amount){
        if(!keyBlend.gesture)return false;
        if(mode!=2 || !curve || drag || box){endKeyBlend();return true;}
        const int gesture=keyBlend.gesture;
        const bool reopened=reopenGestureStep(gesture);
        const int base=history->index();
        syncSelection();
        const QString title=tr("Blend Keys");
        auto weight=[&](const QString &id){return qBound(0.f,amount*keyBlend.gains.value(id,1.f),1.f);};
        bool valid=true;
        if(amount>0){
            if(multi()){
                Changes edits;
                for(auto i=keyBlend.values.constBegin();i!=keyBlend.values.constEnd();++i){
                    if(chosenRows.value(i.key()).isEmpty() || !rows.contains(i.key()))continue;
                    auto c=rowCurve(i.key());if(!c){valid=false;break;}
                    ScopedLog scoped(*this,c);
                    if(!typedKeyValue(edits[i.key()],1,i.value(),weight(i.key()),keyBlend.wrap.contains(i.key()))){valid=false;break;}
                }
                AxisChanges layers;
                valid=valid && !edits.isEmpty() && solveRows(edits,layers);
                if(valid)applyRows(edits,title);
            }else{
                auto i=keyBlend.values.constFind(curve->id);
                GraphChange edit;AxisEdit layer;
                valid=i!=keyBlend.values.constEnd() && !picked.isEmpty() &&
                      typedKeyValue(edit,1,i.value(),weight(curve->id),keyBlend.wrap.contains(curve->id)) &&
                      (!keyType() || singleAxis(edit,layer));
                if(valid)applyKeys(edit,&title);
            }
        }
        if(history->index()>base)holdGestureStep(gesture);
        else if(reopened && amount>0){history->redo();holdGestureStep(gesture);}
        else if(reopened)dropUndoneStep(); // back at 0: no redoable blend left
        if(!valid)graphNotice(tr("Value outside a selected control's range."));
        update();
        return true;
    }
private:
