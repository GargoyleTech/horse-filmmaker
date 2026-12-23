// Standalone animation files use the parent time of their channels clip.
// Retain all subframe keys and graph bookmarks, including negative preroll.
bool QtAnimationAscii(const void*,int,void*,void (*)(void*,const void*,int));
namespace AnimationFile {
struct Channel {
    QString name,attr;
    int width=0;
    Samples data,authored;
    int defaultCurve=0;
    float low=0,high=1;
    // Ticks which are samples only, in graph order (pitch, yaw, roll
    // for rotations). An empty axis can coexist with a keyed sibling.
    SampleMask masks[3];
    int components()const{return width==1?1:3;}
    void readMasks(const QString &id,SampleMask *dest)const{
        for(int axis=0;axis<components();++axis)
            dest[axis]=width==1?generatedTicks.value(id):graphAxisMask(id,axis);
    }
    void remapMasks(const SampleMask *source,int from,int to){
        for(int axis=0;axis<components();++axis)
            if(source[axis].contains(from))masks[axis].insert(to);
    }
    // Trim in the exported channel clock after nonlinear interpolation has
    // been sampled. Preserve subframe interior keys and evaluate both cuts.
    void trim(int first,int last){
        if(data.isEmpty())return;
        auto edge=[&](int tick){
            auto it=std::lower_bound(data.cbegin(),data.cend(),tick,[](const PoseKey &k,int t){return k.tick<t;});
            PoseKey k=it==data.cend()?data.last():*it;
            if(it!=data.cbegin() && it!=data.cend() && it->tick!=tick){
                const auto &a=*(it-1);
                double f=(double(tick)-a.tick)/(double(it->tick)-a.tick);
                if(width==4)TransformGraph::store(k,QQuaternion::slerp(TransformGraph::rotation(a),
                    TransformGraph::rotation(*it),float(f)).normalized());
                else for(int i=0;i<width;++i)k.v[i]=float(a.v[i]+(double(it->v[i])-a.v[i])*f);
            }
            k.tick=tick;return k;
        };
        Samples clipped;clipped.append(edge(first));
        for(const auto &k:data)if(k.tick>first && k.tick<last)clipped.append(k);
        if(last>first)clipped.append(edge(last));
        data.swap(clipped);
    }
    bool nativeCurve=false;
    QString title()const{return name+"  /  "+attr;}
    bool valid()const{
        if(data.isEmpty())return false;
        int previous=INT_MIN;
        for(const auto &k:data){
            if(k.tick<=previous || k.tick>=INT_MAX)return false;
            previous=k.tick;
            for(int i=0;i<width;++i)if(!qIsFinite(k.v[i]))return false;
            if(width==4){
                float length=TransformGraph::rotation(k).lengthSquared();
                if(!qIsFinite(length) || length<.00001f)return false;
            }
        }
        return true;
    }
};
struct Take {
    QString name;
    int total=0;
    QVector<Channel> channels;
    static void receive(void *ctx,const char *label,const char *attr,int width,const PoseKey *keys,int n,const int *marks,int count,const int *axisCounts,const QtRawCurve *raw){
        auto &all=*static_cast<QVector<Take>*>(ctx);
        if(!attr){Take take;take.name=utf(label);take.total=n;all.append(take);return;}
        Channel c;c.name=utf(label);c.attr=utf(attr);c.width=width;c.data.reserve(n);
        SampleMask sampleTimes;
        for(int j=0;j<n;++j){c.data.append(keys[j]);if(count)sampleTimes.insert(keys[j].tick);}
        if(count){
            int start[3]={};
            if(axisCounts){start[1]=axisCounts[0];start[2]=axisCounts[0]+axisCounts[1];}
            for(int axis=0;axis<c.components();++axis){
                int component=bookmarkComponent(axis,width==4);
                int nMarks=axisCounts?axisCounts[component]:count;
                c.masks[axis]=sampleTimes;
                for(int j=0;j<nMarks;++j)c.masks[axis].remove(marks[start[component]+j]);
            }
        }
        if(raw){
            c.defaultCurve=raw->defaultCurve;c.low=raw->low;c.high=raw->high;
            c.authored.reserve(raw->count);
            for(int j=0;j<raw->count;++j)c.authored.append(raw->data[j]);
        }
        if(c.valid())all.last().channels.append(c);
    }
};
static QString read(const QString &path,QVector<Take> &takes){
    QFile f(path);if(!f.open(QIODevice::ReadOnly))return f.errorString();
    if(f.size()>512*1024*1024)return QObject::tr("Animation files over 512 MB are unsupported.");
    auto bytes=f.readAll();
    if(!QtReadAnimation(bytes.constData(),bytes.size(),s.fps,&takes,Take::receive))
        return QObject::tr("Cannot read this animation. Choose a standalone binary or KeyValues2 DMX animation file.");
    if(takes.isEmpty())return QObject::tr("This DMX contains no animation clips.");
    return {};
}
static QString simple(QString name){
    int a=name.lastIndexOf('('),b=name.indexOf(')',a+1);
    if(a>=0 && b>a+1)name=name.mid(a+1,b-a-1);
    if(name.startsWith("ValveBiped.",Qt::CaseInsensitive))name.remove(0,11);
    return name.toLower();
}
struct Binding {
    QString name,attr,id,overrideKey,group;
    int width=0,bone=-1;
    float base=0,scale=1;
    bool camera=false;
    QString title()const{return name+"  /  "+attr;}
    bool accepts(const Channel &c)const{
        return width==c.width && !attr.compare(c.attr,Qt::CaseInsensitive);
    }
    int find(const Take &take)const{
        int best=-1,score=0;bool ambiguous=false;
        for(int i=0;i<take.channels.size();++i){
            auto &c=take.channels[i];
            if(!accepts(c))continue;
            int rank=0;
            if(!name.compare(c.name,Qt::CaseInsensitive))rank=4;
            else if(simple(name)==simple(c.name))rank=3;
            else if(width>1 && bone==-1 && (QStringList()<<"roottransform"<<"unnamed"<<"root"<<"transform").contains(simple(c.name)))rank=2;
            else if(camera || attr=="eyes_convergence" || attr=="localViewTargetFactor")rank=1;
            if(rank>score){best=i;score=rank;ambiguous=false;}
            else if(rank==score)ambiguous=true;
        }
        return ambiguous?-1:best;
    }
    QtLog clock()const{return width==1?curveFor(id)->b:motions[id].log;}
};
// Native curve logs have an implicit left sample at tick zero and
// another just beyond the final key. Translating keys or rescaling the
// values alone can therefore change even an otherwise identical spline.
static bool sameCurveSpace(const Curve &curve,const Binding &binding){
    const auto &log=curve.b;
    if(log.layerCount!=1 || log.below || log.curveEdges || log.curveRightTick ||
       binding.base!=0 || binding.scale!=1 || curve.keys.isEmpty() ||
       !qIsFinite(log.curveMin) || !qIsFinite(log.curveMax) || log.curveMin>log.curveMax ||
       QtAnimationTick(log,0,false)!=0)return false;
    for(auto i=curve.keys.constBegin();i!=curve.keys.constEnd();++i)
        if(QtAnimationTick(log,i.key(),false)!=i.key() || QtAnimationTick(log,i.key(),true)!=i.key())return false;
    return true;
}
static bool sameTransformSpace(const QtLog &log,const Binding &binding,const Samples &keys){
    // Bone conversion changes the basis relative to the implicit edge
    // values. Only pass through curves in the original coordinate system.
    if(binding.bone>=0 || !log.sampleTransform || log.layerCount!=1 || log.below ||
       log.curveEdges || log.curveRightTick || keys.isEmpty() || QtAnimationTick(log,0,false)!=0)return false;
    for(const auto &k:keys)
        if(QtAnimationTick(log,k.tick,false)!=k.tick || QtAnimationTick(log,k.tick,true)!=k.tick)return false;
    return true;
}
static bool closeTransform(const PoseKey &a,const PoseKey &b,const PoseKey &p,double fraction,int width){
    if(width==4){
        auto q=QQuaternion::slerp(TransformGraph::rotation(a).normalized(),TransformGraph::rotation(b).normalized(),
                                  float(fraction)).normalized();
        auto actual=TransformGraph::rotation(p).normalized();
        // q and -q describe the same rotation. Compare chord distance
        // to retain sub-degree precision without acos near one.
        return qMin((q-actual).lengthSquared(),(q+actual).lengthSquared())<=2.5e-9f;
    }
    for(int i=0;i<3;++i){
        double line=a.v[i]+(double(b.v[i])-a.v[i])*fraction;
        if(qAbs(line-p.v[i])>1.e-4+1.e-6*qAbs(line))return false;
    }
    return true;
}
template<class Sampler> static bool sampleTransformInterval(Sampler &sink,const PoseKey &a,const PoseKey &b,int width){
    qint64 span=qint64(b.tick)-a.tick;
    if(span<=1)return sink.push(b);
    PoseKey middle={};
    for(int part:{2,1,3}){
        qint64 delta=span*part/4;
        if(!delta || (part!=2 && delta==span/2))continue;
        PoseKey p={};
        if(!sink.sample(int(a.tick+delta),p))return false;
        if(part==2)middle=p;
        if(!closeTransform(a,b,p,double(delta)/span,width))
            return sampleTransformInterval(sink,a,middle,width) && sampleTransformInterval(sink,middle,b,width);
    }
    return sink.push(b);
}
struct CurveBake {
    const Curve *curve;
    const Motion *motion;
    const QtLog &log;
    const Binding &binding;
    Channel &out;
    SampleMask anchors[3];
    // Match the standalone reader's key budget and bound subdivision on
    // pathological time scales. Never truncate an animation on overflow.
    int limit;
    CurveBake(const Binding &b,Channel &channel,int n)
        :curve(b.width==1?curveFor(b.id):nullptr),motion(b.width>1?&motions[b.id]:nullptr),
         log(curve?curve->b:motion->log),binding(b),out(channel),limit(n){}
    bool sample(int t,PoseKey &key)const{
        int local=QtAnimationTick(log,t,true);
        if(local==INT_MIN || local==INT_MAX)return false;
        if(curve){
            key.tick=t;key.v[0]=binding.base+binding.scale*curve->sample(local);
            return qIsFinite(key.v[0]);
        }
        if(!motion->evaluate(local,key))return false;
        for(int i=0;i<binding.width;++i)if(!qIsFinite(key.v[i]))return false;
        if(motion->rotation){
            auto q=TransformGraph::rotation(key);
            if(!qIsFinite(q.lengthSquared()) || q.lengthSquared()<.00001f)return false;
            TransformGraph::store(key,q.normalized());
        }
        key.tick=t;key.curve=0;
        return true;
    }
    bool push(const PoseKey &k){
        if(out.data.size()>=limit)return false;
        out.data.append(k);
        for(int axis=0;axis<out.components();++axis)
            if(!anchors[axis].contains(k.tick))out.masks[axis].insert(k.tick);
        return true;
    }
    bool run(){
        SampleMask generated[3];out.readMasks(binding.id,generated);
        QVector<int> local;
        if(curve){
            for(auto it=curve->keys.constBegin();it!=curve->keys.constEnd();++it)local<<it.key();
        }else for(const auto &k:motion->keys)local<<k.tick;
        const int authored=local.size();
        if(log.below){
            if(!log.lowerTicks)return false;
            // The top can cover every lower key yet expose layer zero
            // again immediately before and after its own authored range.
            if(!local.isEmpty()){
                int left=local.first(),right=local.last();
                if(left>INT_MIN+1)local<<left-1;
                if(right<INT_MAX-1)local<<right+1;
            }
            log.lowerTicks(log,INT_MIN+1,INT_MAX-1,&local,[](void *v,int tick){
                static_cast<QVector<int>*>(v)->append(tick);
            });
        }
        if(local.isEmpty())local<<0;
        QVector<int> ticks;
        for(int i=0;i<local.size();++i){
            int t=local.at(i);
            int at=QtAnimationTick(log,t,false);
            if(at==INT_MIN || at==INT_MAX)return false;
            ticks<<at;
            if(i<authored)for(int axis=0;axis<out.components();++axis)
                if(!generated[axis].contains(t))anchors[axis].insert(at);
        }
        auto bounds=std::minmax_element(local.constBegin(),local.constEnd());
        int first=*bounds.first,last=*bounds.second;
        if(log.below && authored){
            int left=ticks.first(),right=ticks.at(authored-1);
            if(left>INT_MIN+1)ticks<<left-1;
            if(right<INT_MAX-1)ticks<<right+1;
        }
        if(first>0 && log.validLeftEdge){
            first=0;ticks<<QtAnimationTick(log,0,false);
        }
        if(log.curveRightTick){
            first=qMin(first,log.curveRightTick);
            last=qMax(last,log.curveRightTick);
            int edge=QtAnimationTick(log,log.curveRightTick,false);
            ticks<<edge;
            if(edge<INT_MAX-1)ticks<<edge+1;
        }
        auto range=std::minmax_element(ticks.constBegin(),ticks.constEnd());
        int lo=*range.first,hi=*range.second;
        if(lo==INT_MIN || hi==INT_MAX || qint64(hi)-lo>=INT_MAX)return false;
        // Bracket all cuts, including Hold on either side and top-layer
        // changes. One output tick is the finest representable interval.
        int count=ticks.size();
        for(int i=0;i<count;++i){
            int at=ticks.at(i);
            if(at>lo)ticks<<at-1;
            if(at<hi)ticks<<at+1;
        }
        if(first<last){
            double a=log.frame(log,first),b=log.frame(log,last);
            if(!qIsFinite(a) || !qIsFinite(b) || a<=INT_MIN || b>=INT_MAX || b<a || b-a>5000000)return false;
            for(int f=int(ceil(a));f<=int(floor(b));++f){
                int t=QtAnimationTick(log,log.tick(log,f),false);
                if(t>lo && t<hi)ticks<<t;
            }
        }
        std::sort(ticks.begin(),ticks.end());
        ticks.erase(std::unique(ticks.begin(),ticks.end()),ticks.end());
        if(ticks.size()>limit)return false;
        PoseKey prev={};
        if(!sample(ticks.first(),prev) || !push(prev))return false;
        for(int i=1;i<ticks.size();++i){
            PoseKey next={};
            if(!sample(ticks.at(i),next))return false;
            if(!(curve?sampleFloatInterval(*this,prev,next):sampleTransformInterval(*this,prev,next,binding.width)))return false;
            prev=next;
        }
        return true;
    }
};
// Retail animation/unk_1db5b0.cpp:150-215 adds root.exportTags to every
// Export Animation DMX. The caller fills the session context.
struct ExportTags {
    bool enabled=false;
    QString session,map,clip,clipText,mdl,vproject;
    double fps=24;
};
struct Rig {
    QString name;
    bool camera=false;
    ExportTags tags;
    AddedModel model;
    QVector<QtBoneAxes> axes;
    QVector<Binding> bindings;
    void transform(const TransformData &t,bool wholeShot=false){
        if(currentLink(t.id).flags || t.bone>=axes.size())return;
        for(int r=0;r<2;++r){
            if(t.blocked[r] || t.drivers[r].size()!=1)continue;
            auto m=wholeShot?&motions[t.drivers[r].first()]:t.part(r);
            if(!m || !m->animated)continue;
            Binding b;b.name=t.name;b.id=m->id;b.attr=r?"orientation":"position";b.width=r?4:3;b.bone=t.bone;b.camera=camera;
            if(t.bone>=0){b.name=utf(model.bones[t.bone].name);b.group=QObject::tr("Bones");}
            else if(t.bone==-3)b.group=QObject::tr("Rig");
            else if(t.bone==-2){b.name="viewTarget";b.group=QObject::tr("Eyes");}
            else b.group=camera?QObject::tr("Camera"):QObject::tr("Root");
            bindings.append(b);
        }
    }
    void scalar(const Curve &c,QString target,QString attr,QString group,QString key,float base=0,float scale=1){
        Binding b;b.id=c.id;b.name=target;b.width=1;b.attr=attr;b.group=group;b.overrideKey=key;
        b.camera=camera;b.base=base;b.scale=scale;bindings.append(b);
    }
    void convert(Channel &c,const Binding &b,bool importing)const{
        if(b.width==1){
            for(auto &k:c.data)k.v[0]=importing?(k.v[0]-b.base)/b.scale:b.base+b.scale*k.v[0];
            return;
        }
        if(b.bone<0){
            if(importing && b.width==4)for(auto &k:c.data)
                TransformGraph::store(k,TransformGraph::rotation(k).normalized());
            return;
        }
        auto &ax=axes.at(b.bone);
        auto quat=[](const float *v){return QQuaternion(v[3],v[0],v[1],v[2]).normalized();};
        auto a=quat(ax.before),z=quat(ax.after);
        QVector3D p(ax.pos[0],ax.pos[1],ax.pos[2]);
        for(auto &k:c.data){
            if(b.width==3){
                QVector3D v(k.v[0],k.v[1],k.v[2]);
                v=importing?a.rotatedVector(v)+p:a.conjugated().rotatedVector(v-p);
                k.v[0]=v.x();k.v[1]=v.y();k.v[2]=v.z();
            }else{
                auto q=quat(k.v);
                TransformGraph::store(k,(importing?a*q*z:a.conjugated()*q*z.conjugated()).normalized());
            }
        }
    }
    Channel extract(const Binding &b,int remaining=5000000,bool bakeEdges=false)const{
        auto log=b.clock();
        Channel c;c.name=b.name;c.attr=b.attr;c.width=b.width;
        bool overridden=b.width==1 && !b.overrideKey.isEmpty() && s.edits.contains(b.overrideKey);
        if(b.width==1){
            auto curve=curveFor(b.id);
            if(overridden)
                c.data.append(PoseKey{0,{(s.edits[b.overrideKey]-b.base)/b.scale,0,0,0}});
            else{
                if(log.sampleCurve){
                    c.nativeCurve=!bakeEdges && sameCurveSpace(*curve,b);
                    if(!c.nativeCurve){
                        CurveBake bake(b,c,remaining);
                        if(!bake.run())return Channel{};
                        return c; // Already in exported time and value units.
                    }
                }
                for(auto it=curve->keys.constBegin();it!=curve->keys.constEnd();++it)
                    c.data.append(PoseKey{it.key(),{it.value(),0,0,0},curve->keys.words.value(it.key())});
            }
            if(c.data.isEmpty() && !log.below)c.data.append(PoseKey{0,{curve->neutral,0,0,0}});
        }else{
            auto &m=motions[b.id];
            if(log.sampleTransform){
                c.nativeCurve=!bakeEdges && sameTransformSpace(log,b,m.keys);
                if(!c.nativeCurve){
                    CurveBake bake(b,c,remaining);
                    if(!bake.run())return Channel{};
                    // Rigid bone-axis conversion preserves the error metric.
                    convert(c,b,false);
                    return c;
                }
            }
            c.data=m.keys;
            if(c.data.isEmpty() && !log.below)c.data=motions[staticId(m.target,m.rotation)].base;
        }
        SampleMask masks[3];c.readMasks(b.id,masks);
        // For the remaining linear tracks, retain exposed lower layers.
        if(!overridden && log.below && log.lowerTicks){
            QVector<int> ticks;
            log.lowerTicks(log,INT_MIN+1,INT_MAX-1,&ticks,[](void *out,int t){
                static_cast<QVector<int>*>(out)->append(t);
            });
            if(c.data.isEmpty()){
                if(ticks.isEmpty())ticks.append(0);
            }else{
                // Keep cuts even when the top spans all lower key times.
                int a=c.data.first().tick,z=c.data.last().tick;
                auto cut=[&](int t){
                    ticks.append(t);
                    for(int axis=0;axis<c.components();++axis)masks[axis].insert(t);
                };
                if(a>INT_MIN+1)cut(a-1);
                if(z<INT_MAX-1)cut(z+1);
            }
            Samples extra;
            for(int tick:ticks){
                if(!c.data.isEmpty() && tick>=c.data.first().tick && tick<=c.data.last().tick)continue;
                PoseKey key={};key.tick=tick;
                if(!log.below(log,tick,key.v))return Channel{};
                extra.append(key);
            }
            c.data+=extra;
            std::sort(c.data.begin(),c.data.end(),[](const PoseKey &a,const PoseKey &b){return a.tick<b.tick;});
            c.data.erase(std::unique(c.data.begin(),c.data.end(),[](const PoseKey &a,const PoseKey &b){
                return a.tick==b.tick;
            }),c.data.end());
        }
        for(auto &k:c.data){
            int local=k.tick;
            k.tick=QtAnimationTick(log,local,false);
            c.remapMasks(masks,local,k.tick);
        }
        convert(c,b,false);return c;
    }
    QString apply(QUndoStack &history,const Take &take,const QMap<int,int> &matches,bool playhead,bool *batchStarted=nullptr)const{
        if(matches.isEmpty())return QObject::tr("Select at least one matched channel.");
        int first=INT_MAX;
        for(auto it=matches.cbegin();it!=matches.cend();++it){
            int target=it.key(),source=it.value();
            if(target<0 || target>=bindings.size() || source<0 || source>=take.channels.size() ||
               !bindings[target].accepts(take.channels[source]) || take.channels[source].data.isEmpty())
                return QObject::tr("Invalid or incompatible animation channel assignment.");
            first=qMin(first,take.channels[source].data.first().tick);
        }
        QVector<Channel> pending;
        for(auto it=matches.constBegin();it!=matches.constEnd();++it){
            const auto &b=bindings[it.key()];const auto &source=take.channels.at(it.value());
            const auto log=b.clock();Channel c=source;
            for(auto &mask:c.masks)mask.clear();
            qint64 shift=playhead?qint64(QtAnimationTick(log,log.tick(log,s.frame),false))-first:0;
            c.nativeCurve=!shift && !c.authored.isEmpty() && log.defaultCurve==c.defaultCurve &&
                (b.width==1 ? log.writeCurve && log.curveMin==c.low && log.curveMax==c.high &&
                              sameCurveSpace(*curveFor(b.id),b)
                            : motions[b.id].curved && sameTransformSpace(log,b,c.authored));
            if(c.nativeCurve){
                for(const auto &k:c.authored)
                    if(QtAnimationTick(log,k.tick,true)!=k.tick){c.nativeCurve=false;break;}
                if(c.nativeCurve)c.data=c.authored;
            }
            bool linearTransform=b.width>1 && !c.nativeCurve && motions[b.id].curved;
            for(auto &k:c.data){
                int original=k.tick;
                if(k.tick+shift<=INT_MIN || k.tick+shift>=INT_MAX)return QObject::tr("The animation exceeds the timeline limits.");
                k.tick=QtAnimationTick(log,int(k.tick+shift),true);
                if(linearTransform)k.curve=0x0606;
                c.remapMasks(source.masks,original,k.tick);
                if(b.camera && (b.attr.toLower().endsWith("fov") || b.attr=="fieldOfView") && !(k.v[0]>0 && k.v[0]<180))return QObject::tr("Invalid field of view.");
            }
            if(!c.nativeCurve)convert(c,b,true);
            if(!c.valid())return QObject::tr("Cannot represent the time scale or values for %1.").arg(b.title());
            pending.append(c);
        }
        if(batchStarted && !*batchStarted){
            history.beginMacro(QObject::tr("Import Animations"));
            *batchStarted=true;
        }
        history.beginMacro(QObject::tr("Import Animation - %1").arg(take.name));
        int index=0;
        for(int row:matches.keys()){
            const auto &b=bindings.at(row);auto &c=pending[index++];
            if(b.width==1){
                Keys keys;
                bool curved=curveFor(b.id)->b.writeCurve!=nullptr;
                for(auto &k:c.data){
                    keys[k.tick]=k.v[0];
                    if(curved)keys.words[k.tick]=c.nativeCurve?k.curve:0x0606;
                }
                if(!b.overrideKey.isEmpty() && s.edits.contains(b.overrideKey))history.push(new Change(b.overrideKey,-1));
                history.push(new KeyEdit(curveFor(b.id),keys,0,&c.masks[0]));
            }else{
                auto common=c.masks[0]&c.masks[1]&c.masks[2];
                history.push(new TransformCommand(&motions[b.id],c.data,0,&common,c.masks));
            }
        }
        history.endMacro();return {};
    }
    QString write(const QString &path,const QList<int> &rows,bool ascii=false,bool trim=false,
                  int first=0,int last=0,bool replace=false)const{
        using namespace SessionFile;
        if(rows.isEmpty())return QObject::tr("Select channels to export.");
        DmxWriter doc;
        QByteArray label=name.toUtf8();
        int root=doc.add("DmElement","root"),skeleton=doc.add("DmeModel",label);
        int list=doc.add("DmeAnimationList",label);
        doc.set(root,"skeleton",1,word(skeleton));doc.set(root,"animationList",1,word(list));
        if(tags.enabled){
            // Field order and formats follow unk_1db5b0.cpp:155-209. Empty
            // session, map, clipText, mdl and vproject are omitted as in retail.
            int t=doc.add("DmElement","exportTags");
            auto put=[&](const char *key,const QString &value,bool optional){
                if(optional && value.isEmpty())return;
                doc.set(t,key,5,doc.text(value.toUtf8()));
            };
            const auto now=QDateTime::currentDateTime();
            put("app","sfm",false);put("appVersion","x64 Qt6",false);
            put("session",QDir::fromNativeSeparators(tags.session),true);
            put("map",QDir::fromNativeSeparators(tags.map),true);
            put("clip",tags.clip,false);put("clipText",tags.clipText,true);
            put("mdl",QDir::fromNativeSeparators(tags.mdl),true);
            put("type","animation",false);doc.set(t,"frameCount",2,word(0));
            put("frameRate",QString::asprintf("%gfps",tags.fps>0?tags.fps:24.),false);
            put("frameRange",QString(),false);put("timeRange",QString(),false);put("upAxis",QString(),false);
            put("vproject",QDir::fromNativeSeparators(tags.vproject),true);
            put("date",now.toString("yyyy/MM/dd"),false);put("time",now.toString("HH:mm:ss"),false);
            put("user",qEnvironmentVariable("USERNAME"),false);
            put("machine",qEnvironmentVariable("COMPUTERNAME",QSysInfo::machineHostName()),false);
            doc.set(root,"exportTags",1,word(t));
        }
        ChannelWriter writer(doc,label);
        QMap<int,int> targets;
        QMap<int,QVector<int> > children;
        QVector<int> dags;
        auto node=[&](int bone,int dag,int parent,QByteArray name,const BonePose &pose){
            int tr=doc.add("DmeTransform",name);targets[bone]=tr;
            doc.set(tr,"position",10,real(pose.x)+real(pose.y)+real(pose.z));
            doc.set(tr,"orientation",13,real(pose.qx)+real(pose.qy)+real(pose.qz)+real(pose.qw));
            doc.set(dag,"transform",1,word(tr));doc.set(dag,"visible",4,flag(true));doc.set(dag,"shape",1,word(-1));
            if(parent>=0)children[parent].append(dag);
        };
        BonePose identity={};identity.qw=1;
        QByteArray rootLabel=camera?"transform":"rootTransform";
        for(auto &b:bindings)if(b.width>1 && b.bone==-1 && !b.name.isEmpty()){rootLabel=b.name.toUtf8();break;}
        node(-1,skeleton,-1,rootLabel,identity);
        for(int i=0;i<model.bones.size();++i){
            auto &bone=model.bones[i];
            int id=doc.add("DmeDag",bone.name);
            node(i,id,bone.parent<0?skeleton:dags.at(bone.parent),bone.name,bone);dags.append(id);
        }
        for(int row:rows)if(bindings[row].width>1 && bindings[row].bone==-2){
            int eye=doc.add("DmeDag","viewTarget");node(-2,eye,skeleton,"viewTarget",identity);dags.append(eye);break;
        }
        QMap<QString,int> handles;
        for(int row:rows){
            const auto &b=bindings.at(row);
            if(b.width<=1 || b.bone!=-3 || handles.contains(b.name))continue;
            int handle=doc.add("DmeDag",b.name.toUtf8());
            node(-3,handle,skeleton,b.name.toUtf8(),identity);dags.append(handle);
            handles[b.name]=targets.take(-3);
        }
        dags.append(skeleton);
        for(int d:dags)doc.set(d,"children",15,indexList(children.value(d)));
        int fields=-1,begin=INT_MAX,end=INT_MIN,remaining=5000000;
        for(int row:rows){
            const auto &b=bindings.at(row);Channel c=extract(b,remaining,trim);
            if(trim && c.valid())c.trim(first,last);
            if(!c.valid())return QObject::tr("Invalid key values or timing on %1.").arg(b.title());
            if(c.data.size()>remaining)return QObject::tr("This take exceeds the animation reader's key limit.");
            remaining-=c.data.size();
            int target;
            auto name=c.name.toUtf8(),attr=c.attr.toUtf8();
            if(c.width>1)target=b.bone==-3?handles.value(b.name,-1):targets.value(b.bone,-1);
            else if(attr=="value")target=doc.add("DmElement",name);
            else if(attr=="flexWeight")target=doc.add("DmeGlobalFlexControllerOperator",name);
            else{
                if(fields<0)fields=doc.add(camera?"DmeCamera":"DmElement",name);
                target=fields;
            }
            if(target<0)return QObject::tr("Missing animation target.");
            if(c.width==1)doc.set(target,attr,3,real(c.data.first().v[0]));
            QByteArray title=name+"_"+(c.width==3?QByteArray("p"):c.width==4?QByteArray("o"):attr);
            QByteArray type=c.width==3?"DmeVector3Log":c.width==4?"DmeQuaternionLog":"DmeFloatLog";
            int channel=doc.add("DmeChannel",title),log=doc.add(type,title),layer=doc.add(type+"Layer",title);
            doc.set(channel,"toElement",1,word(target));doc.set(channel,"toAttribute",5,doc.text(attr));
            doc.set(channel,"toIndex",2,word(0));doc.set(channel,"mode",2,word(3));doc.set(channel,"log",1,word(log));
            doc.set(log,"layers",15,refs({layer}));doc.set(log,"usedefaultvalue",4,flag(false));
            ChannelWriter::Layer values;
            QVector<int> anchors[3];
            values.times=values.values=word(c.data.size());
            for(auto &k:c.data){
                values.times+=word(k.tick);
                values.values.append(reinterpret_cast<const char*>(k.v),c.width*4);
                for(int axis=0;axis<c.components();++axis)
                    if(!c.masks[axis].contains(k.tick))anchors[axis].append(k.tick);
            }
            for(int axis=0;axis<c.components();++axis)
                values.anchors[bookmarkComponent(axis,c.width==4)]=indexList(anchors[axis]);
            if(c.nativeCurve){
                auto source=b.clock();
                int info=doc.add(c.width==1?"DmeFloatCurveInfo":c.width==3?"DmeVector3CurveInfo":"DmeQuaternionCurveInfo",title);
                doc.set(log,"curveinfo",1,word(info));
                doc.set(info,"defaultCurveType",2,word(source.defaultCurve));
                doc.set(info,"minvalue",3,real(source.curveMin));
                doc.set(info,"maxvalue",3,real(source.curveMax));
                doc.set(info,"useEdgeInfo",4,flag(false));
                QByteArray words=word(c.data.size());
                for(auto &k:c.data)words+=word(k.curve);
                writer.writeAnchors(log,values,c.width==1);
                doc.set(layer,"times",21,values.times);
                doc.set(layer,"values",c.width==1?17:c.width==3?24:27,values.values);
                doc.set(layer,"curvetypes",16,words);doc.set(layer,"compressed",6,word(0));
            }else{
                writer.samples[title]=values;
                writer.writeSamples(log,layer,title,c.width==1?17:c.width==3?24:27,{});
            }
            writer.channels.append(channel);
            begin=qMin(begin,c.data.first().tick);end=qMax(end,c.data.last().tick);
        }
        // Start == offset leaves the log clock unchanged, including preroll.
        if(qint64(end)-begin>=INT_MAX)return QObject::tr("The animation duration is too long.");
        int clip=writer.channelClip(begin,end-begin+1,begin);
        doc.set(list,"animations",15,refs({clip}));
        QByteArray bytes=doc.encode("model 18");
        if(ascii){
            QByteArray text;
            if(!QtAnimationAscii(bytes.constData(),bytes.size(),&text,[](void *out,const void *buf,int n){
                static_cast<QByteArray*>(out)->append(static_cast<const char*>(buf),n);
            }) || text.isEmpty())return QObject::tr("Could not convert animation to KeyValues2.");
            bytes.swap(text);
        }
        if(!replace)return writeBytes(path,bytes);
        QSaveFile output(path);
        if(!output.open(QIODevice::WriteOnly) || output.write(bytes)!=bytes.size() || !output.commit())
            return output.errorString();
        return {};
    }
};
} // namespace AnimationFile
