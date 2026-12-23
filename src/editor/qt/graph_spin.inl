    // A pair of equal quaternions does not encode a complete turn. Bake
    // intermediate orientations into the ordinary playback log and keep
    // the user's authored handles and both boundary poses intact.
    struct SpinRange {
        QString layer;
        int axis=-1,first=INT_MAX,last=INT_MIN;
        bool valid()const{return !layer.isEmpty() && first<last;}
    };
    SpinRange selectedSpinRange()const{
        SpinRange range;
        auto add=[&](const Curve *c,const SampleMask &ticks){
            if(ticks.isEmpty())return true;
            if(!c || rowKind(c)!=2)return false;
            const auto id=rowLayer(c->id);
            if(!range.layer.isEmpty() && range.layer!=id)return false;
            if(range.layer.isEmpty())range.axis=c->componentIndex-3;
            else if(range.axis!=c->componentIndex-3)range.axis=-1;
            range.layer=id;
            for(int t:ticks){range.first=qMin(range.first,t);range.last=qMax(range.last,t);}
            return true;
        };
        if(multi()){
            for(const auto &id:rows)if(!add(rowCurve(id),chosenRows.value(id)))return {};
        }else if(!add(curve,picked))return {};
        return range;
    }
    QString planSpin(const SpinRange &range,int turns,int axis,int &steps)const{
        auto it=motions.find(range.layer);
        if(!range.valid() || it==motions.end() || !it->rotation || !it->animated ||
           axis<0 || axis>2 || !turns || turns < -1000 || turns>1000)return tr("Select rotation keys on one control.");
        auto m=&it.value();
        const auto &src=m->keys;
        const int lo=m->index(range.first),hi=m->index(range.last);
        if(hi>=src.size() || src.at(lo).tick!=range.first || src.at(hi).tick!=range.last)
            return tr("The selected keys changed.");
        const qint64 span=qint64(range.last)-range.first;
        if(span<8*qAbs(turns))return tr("Select a longer interval for this many turns.");
        // Retain original interpolation outside the range. Holds have no
        // continuous path to superimpose a spin on.
        auto word=[&](int i){return src.at(i).curve?src.at(i).curve:m->log.defaultCurve;};
        if(m->curved)for(int j=lo;j<hi;++j)
            if(QtHeldSide(word(j),word(j+1)))return tr("Change held segments to continuous interpolation before adding turns.");
        for(int component=0;component<3;++component){
            const auto styles=graphTangentState.value(graphAxisId(range.layer,component));
            auto key=styles.lowerBound(range.first);
            if(key!=styles.constBegin() && (key==styles.constEnd() || key.key()!=range.first))--key;
            for(;key!=styles.constEnd() && key.key()<range.last;++key){
                if(key->outMode!=3)continue;
                auto next=src.cbegin()+m->index(key.key());
                const auto mask=graphAxisMask(range.layer,component);
                while(next!=src.cend() && (next->tick<=key.key() || mask.contains(next->tick)))++next;
                if(next!=src.cend() && next->tick>range.first)
                    return tr("Change stepped tangents to continuous interpolation before adding turns.");
            }
        }
        const auto count=qMin(span,qMax<qint64>(24*qAbs(turns),qRound64(std::ceil(span/10000.*s.fps))));
        if(count>2500000)return tr("Select a shorter interval.");
        steps=int(count);
        return {};
    }
    QString applySpin(const SpinRange &range,int turns,int axis){
        int steps=0;
        auto error=planSpin(range,turns,axis,steps);
        if(!error.isEmpty())return error;
        auto m=&motions[range.layer];
        const auto &src=m->keys;
        const int lo=m->index(range.first),hi=m->index(range.last);
        const qint64 span=qint64(range.last)-range.first;
        Samples next;next.reserve(src.size()+steps);
        SampleMask masks[3];
        for(int i=0;i<3;++i)masks[i]=graphAxisMask(range.layer,i);
        TransformGraph sampler;sampler.motion=m;
        const QVector3D direction=axis==0?QVector3D(0,1,0):axis==1?QVector3D(0,0,1):QVector3D(1,0,0);
        for(int i=0;i<lo;++i)next.append(src.at(i));
        int j=lo;
        for(int n=0;n<=steps;++n){
            int grid=int(range.first+(span*n+steps/2)/steps);
            for(;;){
                const bool existing=j<=hi && src.at(j).tick<=grid;
                int t=existing?src.at(j).tick:grid;
                PoseKey k=existing?src.at(j++):sampler.sample(src,t);
                if(!existing)for(auto &mask:masks)mask.insert(t);
                k.tick=t;
                if(m->curved){
                    int flags=existing?(k.curve?k.curve:m->log.defaultCurve):0;
                    k.curve=(t==range.first?flags&0xff00:0x0600)|(t==range.last?flags&255:6);
                }
                if(t!=range.first && t!=range.last){
                    double angle=360.*turns*(qint64(t)-range.first)/span;
                    auto spin=QQuaternion::fromAxisAndAngle(direction,float(std::remainder(angle,720.)));
                    auto q=TransformGraph::rotation(k);
                    if(!qIsFinite(q.lengthSquared()) || q.lengthSquared()<.5f)return tr("Cannot sample the selected orientation.");
                    TransformGraph::store(k,(axis==1?spin*q:q*spin).normalized());
                }
                next.append(k);
                if(t==grid)break;
            }
        }
        for(;j<src.size();++j)next.append(src.at(j));
        if(next==src)return tr("The rotation track did not change.");
        auto generated=masks[0]&masks[1]&masks[2];
        history->beginMacro(tr("Add Revolutions"));
        // Yaw about parent Z and roll about local X add a linear ramp
        // to one Euler curve. Preserve handle weights and adjust its slope.
        // A local Y turn couples the axes, so refit from the new samples.
        for(int c=0;c<3;++c){
            if(axis!=0 && axis!=c)continue;
            const auto row=graphAxisId(range.layer,c);
            auto states=graphTangentState.value(row);
            if(states.isEmpty())continue;
            bool changed=false;
            const double slope=360.*turns/span;
            for(auto h=states.lowerBound(range.first);h!=states.end() && h.key()<=range.last;++h){
                const bool incoming=h.key()>range.first,outgoing=h.key()<range.last;
                if(incoming!=outgoing || !axis)h->flags&=~2;
                if(incoming){
                    if(axis)h->inDelta-=float(h->inTime*slope);
                    else{h->inTime=0;h->inDelta=0;h->inMode=0;}
                }
                if(outgoing){
                    if(axis)h->outDelta+=float(h->outTime*slope);
                    else{h->outTime=0;h->outDelta=0;h->outMode=0;}
                }
                h->flags|=1;changed=true;
            }
            if(!changed)continue;
            if(!axis){
                TransformGraph projected;projected.motion=m;projected.axis=c;projected.project(next);
                auto fitted=states;
                SavedTangents::complete(projected.display.keys,masks[c],fitted);
                for(auto h=states.lowerBound(range.first);h!=states.end() && h.key()<=range.last;++h){
                    const auto fit=fitted.value(h.key());
                    if(h.key()>range.first){h->inTime=fit.inTime;h->inDelta=fit.inDelta;}
                    if(h.key()<range.last){h->outTime=fit.outTime;h->outDelta=fit.outDelta;}
                }
            }
            history->push(new TangentCommand(row,states));
        }
        history->push(new TransformCommand(m,next,0,&generated,masks));
        history->endMacro();
        handleSelection.clear();tangentCache.clear();syncSelection();frameKeys();update();
        return {};
    }
    void spinDialog(SpinRange range){
        if(!range.valid())return;
        QDialog dlg(this);dlg.setWindowTitle(tr("Add Revolutions"));
        QFormLayout form(&dlg);
        QLabel note(tr("Add a constant spin between the first and last selected keys. Intermediate samples are baked into the rotation track with spherical interpolation. Negative turns reverse direction."));
        note.setWordWrap(true);note.setMinimumWidth(330);form.addRow(&note);
        QComboBox axis;axis.addItems({tr("Pitch (local Y)"),tr("Yaw (parent Z)"),tr("Roll (local X)")});
        axis.setCurrentIndex(range.axis<0?2:range.axis);form.addRow(tr("Axis"),&axis);
        QSpinBox turns;turns.setRange(-1000,1000);turns.setValue(1);form.addRow(tr("Full turns"),&turns);
        QLabel summary;summary.setWordWrap(true);form.addRow(&summary);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        connect(&buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
        auto preview=[&]{
            int steps=0;
            auto error=turns.value()?planSpin(range,turns.value(),axis.currentIndex(),steps):tr("Enter a nonzero turn count.");
            buttons.button(QDialogButtonBox::Ok)->setEnabled(error.isEmpty());
            if(!error.isEmpty()){summary.setText(error);return;}
            const auto &m=motions.constFind(range.layer).value();
            const qint64 span=qint64(range.last)-range.first;
            int added=0;
            for(int i=1;i<steps;++i){
                int t=int(range.first+(span*i+steps/2)/steps);
                if(m.keys.at(m.index(t)).tick!=t)++added;
            }
            summary.setText(tr("%1 degrees over %2 seconds. Adds %3 playback samples. %4")
                .arg(turns.value()*360).arg(span/10000.,0,'f',4).arg(added)
                .arg(axis.currentIndex()==0?tr("Refits rotation handles in the range."):tr("Adjusts the selected axis slope.")));
        };
        connect(&turns,&QSpinBox::valueChanged,&dlg,preview);
        connect(&axis,&QComboBox::currentIndexChanged,&dlg,preview);
        preview();
        form.addRow(&buttons);
        const auto film=s.film;
        if(dlg.exec()!=QDialog::Accepted || s.film!=film || mode!=2)return;
        auto error=applySpin(range,turns.value(),axis.currentIndex());
        if(!error.isEmpty())QMessageBox::warning(this,dlg.windowTitle(),error);
    }
