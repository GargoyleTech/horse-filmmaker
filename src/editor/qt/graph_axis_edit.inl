    // A layer has one vector/quaternion per tick. Its three sets of
    // graph handles are independent. Combine proposals before publishing
    // so a second axis never reads a partially updated quaternion.
    struct AxisEdit {
        Samples poses;
        SampleMask generated,axes[3];
        bool changed(Motion *m)const{
            if(poses!=m->keys || generated!=generatedTicks.value(m->id))return true;
            for(int a=0;a<3;++a)if(axes[a]!=graphAxisMask(m->id,a))return true;
            return false;
        }
    };
    static float betweenKeys(const Keys &data,int t,int fallback){
        auto hi=data.lowerBound(t);
        if(hi==data.constEnd())return (hi-1).value();
        if(hi==data.constBegin() || hi.key()==t)return hi.value();
        auto lo=hi-1;
        int l=data.words.value(lo.key()),r=data.words.value(hi.key());
        int side=QtHeldSide(l?l:fallback,r?r:fallback);
        if(side)return side<0?lo.value():hi.value();
        return float(lo.value()+(double(hi.value())-lo.value())*(double(t)-lo.key())/(double(hi.key())-lo.key()));
    }
    // When a key moves for the second time, the old tick may now be
    // hidden on all three axes. Keep baked motion and finite layer edges,
    // but don't accumulate redundant linear samples on every drag.
    static void trimLinear(const Motion *m,AxisEdit &out){
        if(m->curved || m->rotation || out.generated.isEmpty())return;
        auto &data=out.poses;
        const auto baked=generatedTicks.value(m->id);
        int n=0;
        for(int j=0;j<data.size();++j){
            PoseKey k=data.at(j);
            bool edge=!n || j+1==data.size();
            if(out.generated.contains(k.tick) && !baked.contains(k.tick) &&
               (!edge || !m->log.below) && (n || j+1<data.size())){
                const auto &a=n?data.at(n-1):data.at(j+1);
                const auto &b=j+1<data.size()?data.at(j+1):a;
                double u=edge?0.:(double(k.tick)-a.tick)/(double(b.tick)-a.tick);
                bool linear=true;
                for(int axis=0;axis<3;++axis){
                    double v=a.v[axis]+(double(b.v[axis])-a.v[axis])*u;
                    if(qAbs(v-k.v[axis])>2.e-7*qMax(1.,qAbs(v)))linear=false;
                }
                if(linear){
                    out.generated.remove(k.tick);
                    for(auto &mask:out.axes)mask.remove(k.tick);
                    continue;
                }
            }
            data[n++]=k;
        }
        data.resize(n);
    }
    static bool combineAxes(Motion *m,const GraphChange *const *edits,AxisEdit &out){
        QMap<int,bool> times;
        TransformGraph source[3];
        SampleMask hidden[3];
        for(int a=0;a<3;++a){
            source[a].bind(m,a);
            const auto *e=edits[a];
            const auto &keys=e?e->values:source[a].display.keys;
            hidden[a]=e?e->generated:graphAxisMask(m->id,a);
            for(auto it=keys.constBegin();it!=keys.constEnd();++it)times.insert(it.key(),true);
        }
        // Removing graph bookmarks must leave the complete native log
        // intact, even when the last visible axis at a linear tick goes away.
        bool masksOnly=true;
        for(int a=0;a<3;++a)if(auto e=edits[a])
            if(e->values!=source[a].display.keys || !e->poses.isEmpty() || !e->bakeBase.isEmpty())masksOnly=false;
        if(masksOnly){
            out.poses=m->keys;
            for(int a=0;a<3;++a)out.axes[a]=hidden[a];
            out.generated=hidden[0]&hidden[1]&hidden[2];
            return true;
        }
        if(times.isEmpty() && !source[0].display.allowEmpty())return false;
        out.poses.reserve(times.size());
        for(auto it=times.constBegin();it!=times.constEnd();++it){
            int t=it.key();
            bool existed=source[0].display.keys.contains(t);
            PoseKey k=source[0].sample(m->keys,t);k.tick=t;
            int oldWord=existed?k.curve:0;
            // A complete retime can preserve all four original floats,
            // including quaternion sign and values near a singularity.
            bool baking=false;
            for(int a=0;a<3;++a)if(edits[a] && edits[a]->bakeBase.contains(t)){
                k=edits[a]->bakeBase.value(t);k.tick=t;baking=true;break;
            }
            bool joint=m->rotation && !baking;
            for(int a=0;a<3 && joint;++a)
                joint=edits[a] && edits[a]->poses.contains(t) &&
                      edits[0]->poses.value(t)==edits[a]->poses.value(t);
            if(joint){k=edits[0]->poses.value(t);k.tick=t;}
            int word=oldWord;
            bool rotate=false;
            float angles[3]={};
            for(int a=0;a<3;++a){
                auto e=edits[a];
                const auto &base=source[a].display.keys;
                const auto &keys=e?e->values:base;
                bool present=keys.contains(t);
                if(!present || hidden[a].contains(t))out.axes[a].insert(t);
                if(!e || keys.isEmpty())continue;
                if(m->curved && present){
                    int next=keys.words.value(t);
                    if(next!=oldWord){
                        if(!QtValidTransformWord(next) || (word!=oldWord && word!=next))return false;
                        word=next;
                    }
                }
                if(joint)continue;
                // Keep original playback for an insertion on a sibling
                // outside the changed interval, especially for slerp.
                if(!present && !existed){
                    auto hi=keys.lowerBound(t);
                    auto old=base.lowerBound(t);
                    auto same=[](Keys::const_iterator x,const Keys &u,Keys::const_iterator y,const Keys &v){
                        if(x==u.constEnd() || y==v.constEnd())return x==u.constEnd() && y==v.constEnd();
                        return x.key()==y.key() && x.value()==y.value();
                    };
                    if(same(hi,keys,old,base) && same(hi==keys.constBegin()?keys.constEnd():hi-1,keys,
                        old==base.constBegin()?base.constEnd():old-1,base))continue;
                }
                float v=betweenKeys(keys,t,m->curved?m->log.defaultCurve:0);
                if(!qIsFinite(v))return false;
                if(existed && !baking && v==base.value(t))continue;
                if(!m->rotation){k.v[a]=v;continue;}
                if(!rotate)TransformGraph::angles(k,angles);
                if(std::remainder(double(v)-angles[a],360.)==0)continue;
                angles[a]=v;rotate=true;
            }
            if(rotate)TransformGraph::storeAngles(k,angles,k);
            k.curve=word;
            out.poses.append(k);
        }
        out.generated=out.axes[0]&out.axes[1]&out.axes[2];
        trimLinear(m,out);
        return true;
    }
    bool singleAxis(const GraphChange &edit,AxisEdit &out)const{
        const GraphChange *parts[3]={};
        parts[graph.axis]=&edit;
        return combineAxes(graph.motion,parts,out);
    }
    using AxisChanges=QMap<QString,AxisEdit>;
    bool solveRows(const Changes &edits,AxisChanges &layers)const{
        for(auto i=edits.constBegin();i!=edits.constEnd();++i){
            auto c=rowCurve(i.key());if(!c)return false;
            if(!rowKind(c))continue;
            QString layer=rowLayer(i.key());
            if(layers.contains(layer))continue;
            const GraphChange *parts[3]={};
            for(int a=0;a<3;++a){
                auto e=edits.constFind(graphAxisId(layer,a));
                if(e!=edits.constEnd())parts[a]=&e.value();
            }
            if(!combineAxes(&motions[layer],parts,layers[layer]))return false;
        }
        return true;
    }
    void previewRows(const Changes &edits,const AxisChanges &layers){
        requestedPreview=edits;rowPreview=edits;
        for(auto i=layers.constBegin();i!=layers.constEnd();++i){
            rowPosePreview[i.key()]=i->poses;
            for(int a=0;a<3;++a){
                QString id=graphAxisId(i.key(),a);
                if(!axisRows.contains(id))continue;
                auto adapter=axisRows.value(id);
                adapter.project(i->poses);
                auto &row=rowPreview[id];row.values=adapter.display.keys;
                row.generated=i->axes[a];
                if(!edits.contains(id))row.selection=chosenRows.value(id);
            }
            motions[i.key()].publish(i->poses);
        }
        for(auto i=edits.constBegin();i!=edits.constEnd();++i)
            if(auto c=curveFor(i.key()))c->publish(i->values);
    }
