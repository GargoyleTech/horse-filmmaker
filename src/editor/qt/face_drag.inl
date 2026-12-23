    // Direct Motion Editor drags offset the original logs. Preset sliders
    // still blend toward a pose. Freeze each stereo displacement for replay.
    struct FaceDrag {
        struct Side {
            QString id,key;
            Keys grid;
            SampleMask mask;
            int edge[4]={};
            double start=0;
        } sides[2];
        FaceState base;
        QPointer<QWidget> slider;
        QString control;
        int shot=-1,frame=0,gesture=0,bounds[6]={},undoIndex=0;
        bool modified=false;
    } faceDrag;
    void stopFaceDrag(){faceDrag=FaceDrag();}
    static bool faceGrid(Curve *c,const int *bounds,int &budget,FaceDrag::Side &side){
        if(!c->b.write || !QtLensActive(c->b,bounds[0]) || !QtLensActive(c->b,bounds[3]))return false;
        side.id=c->id;side.key=c->flex();
        if(!motionLayerEdges(c->b,bounds,side.edge))return false;
        bool sampled=c->b.sampleCurve || nonlinearFalloff();
        budget-=int(c->keys.size())+(sampled?0:6);
        if(budget<0)return false;
        if(sampled){
            MotionControlGrid grid;
            if(!grid.prepare(c,bounds,budget,false))return false;
            side.grid=grid.keys;side.mask=grid.mask;
            return true;
        }
        side.grid=c->keys;side.mask=generatedTicks.value(c->id);
        // Adding a linear falloff to a linear log only needs splits
        // at the handles, exposed layer keys and guards.
        auto include=[&](int tick){
            if(side.grid.contains(tick))return;
            side.grid.insert(tick,c->sample(tick));side.mask.insert(tick);
        };
        auto lower=layerTicks(c->b,c->keys,side.edge[0],side.edge[3],true);
        budget-=lower.size();if(budget<0)return false;
        for(int tick:lower)include(tick);
        if(side.edge[0]>c->time(bounds[4]))include(side.edge[0]-1);
        if(side.edge[3]<c->time(bounds[5]))include(side.edge[3]+1);
        for(int tick:side.edge)include(tick);
        // DMX cannot represent a log consisting entirely of unkeyed
        // samples. Give a previously empty log its first hold keys.
        if(c->keys.isEmpty()){
            side.mask.remove(side.edge[1]);side.mask.remove(side.edge[2]);
        }
        return true;
    }
    static bool applyFaceOffset(const Curve *c,const FaceDrag::Side &side,double delta,FaceState &after){
        if(!delta)return false;
        auto keys=side.grid;
        bool moved=false;
        for(auto it=keys.lowerBound(side.edge[0]);it!=keys.end() && it.key()<=side.edge[3];++it){
            float old=it.value();
            float next=qBound(qMin(old,c->sliderLow),float(old+delta*motionWeight(it.key(),side.edge)),qMax(old,c->sliderHigh));
            if(next!=old){it.value()=next;moved=true;}
        }
        if(!moved)return false;
        after.keys[side.id]=keys;after.masks[side.id]=side.mask;
        after.overrides[side.key]=-1;return true;
    }
    bool startFaceDrag(CQSlider *bar){
        stopFaceDrag();
        auto left=curveFor(bar->id);
        if(!left || left->model==-1 || timeline->mode!=1)return false;
        auto &drag=faceDrag;
        drag.slider=bar;drag.frame=s.frame;drag.shot=s.shotId;
        // COffsetFloatControlOperation / COffsetStereoControlOperation are
        // created under CUndoScopeGuard("Modify %s", control name).
        drag.control=bar->linked && !bar->pairedName.isEmpty()?bar->pairedName:left->name;
        if(!timeline->motionSelection(drag.bounds))return true;
        auto bounds=drag.bounds;
        bool mouse=bar->isSliderDown();
        int budget=2500000;
        for(int n=0;n<2;++n){
            // CQSlider has already weighted each side's displacement. At
            // either extreme leave the opposite log and its override alone.
            if(n && (!mouse || !bar->linked || bar->balance==0))continue;
            if(!n && mouse && bar->linked && bar->balance==20)continue;
            auto c=n?curveFor(bar->peer):left;
            if(!c || c->model!=left->model || c->shot!=drag.shot || !bankItems.contains(c->id) ||
               !c->b.write || !QtLensActive(c->b,bounds[0]) || !QtLensActive(c->b,bounds[3])){
                statusBar()->showMessage(tr("Select a time range inside the active facial animation clip."),5000);
                return true;
            }
            auto &side=drag.sides[n];
            if(!faceGrid(c,bounds,budget,side)){
                statusBar()->showMessage(tr("Unable to sample this facial animation. Try a shorter time selection."),5000);
                return true;
            }
            side.start=n?bar->peerValue:(mouse?bar->value():c->sliderValue(c->sample(c->time(drag.frame))))/c->sliderScale();
            drag.base.keys[c->id]=c->keys;
            drag.base.masks[c->id]=generatedTicks.value(c->id);
            drag.base.overrides[side.key]=s.get(side.key,-1);
        }
        drag.undoIndex=history.index();drag.gesture=nextGesture();
        return true;
    }
    bool updateFaceDrag(CQSlider *bar,int value){
        // A focused QSlider can also emit valueChanged from a keypress.
        bool oneShot=!bar->isSliderDown();
        if(oneShot){
            if(!startFaceDrag(bar))return false;
            pause();
        }
        auto &drag=faceDrag;
        if(drag.slider.data()!=bar)return false;
        int bounds[6];
        if(!drag.gesture || s.frame!=drag.frame || s.shotId!=drag.shot ||
           history.index()!=drag.undoIndex || !timeline->motionSelection(bounds))return true;
        for(int i=0;i<6;++i)if(bounds[i]!=drag.bounds[i])return true;
        FaceState after=drag.base;
        QMap<QString,double> offsets;
        bool changed=false;
        for(int n=0;n<2;++n){
            const auto &side=drag.sides[n];
            if(side.id.isEmpty())continue;
            auto c=curveFor(side.id);
            if(!c || c->shot!=drag.shot || c->flex()!=side.key)return true;
            double delta=(n?bar->peerValue:value/c->sliderScale())-side.start;
            if(!qIsFinite(delta))return true;
            offsets.insert(side.id,delta);
            changed|=applyFaceOffset(c,side,delta,after);
        }
        if(changed || drag.modified){
            // A return to the starting position must restore the exact
            // original masks, overrides and keys, including an empty log.
            auto replay=[offsets](const int *range,int &budget){
                FaceState out;
                for(auto it=offsets.cbegin();it!=offsets.cend();++it){
                    auto c=curveFor(it.key());
                    FaceDrag::Side side;
                    if(!c || c->shot!=s.shotId || c->model==-1 || !faceGrid(c,range,budget,side))return false;
                    applyFaceOffset(c,side,it.value(),out);
                }
                out.apply();return true;
            };
            auto label=tr("Modify %1").arg(drag.control.isEmpty()?QStringLiteral("<NULL>"):drag.control);
            if(!floatingPush(history,drag.gesture,label,offsets.keys(),replay,&after))
                history.push(new FaceCommand(drag.gesture,label,drag.base,after));
            drag.modified=changed;drag.undoIndex=history.index();
            timeline->update();bar->update();
        }
        if(oneShot)stopFaceDrag();
        return true;
    }
