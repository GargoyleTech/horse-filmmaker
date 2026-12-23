// CDmeGraphEditorCurve::OnElementSerialized writes eight parallel arrays
// on each modified component. Neither selection nor curve values are saved.
// The channel's DmeLog remains the sole source of playback data.
namespace SavedTangents {
enum Field { State,InMode,OutMode,Time,InTime,InDelta,OutTime,OutDelta,FieldCount };
static const int kinds[FieldCount]={16,16,16,21,21,17,21,17};
static QByteArray fieldName(int field,int component,bool overlay=false){
    static const char *names[]={"keysStateFlags_","keysInMode_","keysOutMode_","keysTime_",
                                "keysInTime_","keysInDelta_","keysOutTime_","keysOutDelta_"};
    return (overlay?QByteArray("sfmLayer_"):QByteArray())+names[field]+QByteArray::number(component);
}
static bool valid(int tick,const TangentState &k){
    return tick>INT_MIN && tick<INT_MAX && !(k.flags&~7) &&
        k.inMode>=0 && k.inMode<=3 && k.outMode>=0 && k.outMode<=3 &&
        k.inTime>=0 && k.outTime>=0 && qIsFinite(k.inDelta) && qIsFinite(k.outDelta);
}
static void encode(QByteArray *fields,int tick,const TangentState &k){
    using namespace SessionFile;
    fields[State]+=word(k.flags);fields[InMode]+=word(k.inMode);fields[OutMode]+=word(k.outMode);
    fields[Time]+=word(tick);
    fields[InTime]+=word(k.inTime);fields[InDelta]+=real(k.inDelta);
    fields[OutTime]+=word(k.outTime);fields[OutDelta]+=real(k.outDelta);
}
static bool readComponent(const dmx::Document &doc,int graph,int component,TangentKeys &keys,bool overlay=false){
    const dmx::Attr *fields[FieldCount];
    for(int i=0;i<FieldCount;++i){
        fields[i]=doc[graph].find(fieldName(i,component,overlay).constData());
        if(!fields[i] || fields[i]->kind!=kinds[i] || fields[i]->count!=fields[0]->count)return false;
    }
    for(size_t j=0;j<fields[0]->count;++j){
        auto number=[&](int field){return doc.number(*fields[field],j);};
        int t=int(number(Time));
        TangentState k;
        k.flags=int(number(State));k.inMode=int(number(InMode));k.outMode=int(number(OutMode));
        k.inTime=int(number(InTime));k.outTime=int(number(OutTime));
        if(k.inTime==INT_MIN)k.inTime=0;
        if(k.outTime==INT_MIN)k.outTime=0;
        k.inDelta=float(number(InDelta));k.outDelta=float(number(OutDelta));
        if(!valid(t,k) || keys.contains(t))return false;
        keys[t]=k;
    }
    return true;
}
// Do not update an unrelated graph, an external reference, or a graph
// shared by several channels. The arrays describe one log, not one layer.
struct Binding {
    int channel,graph;
    QString layer;
    bool scalar,rotation;
    bool overlay=false;
    QString row(int axis)const{return scalar?layer:graphAxisId(layer,axis);}
    SampleMask mask(int axis)const{return scalar?generatedTicks.value(layer):graphAxisMask(layer,axis);}
    Keys values(int axis)const{
        if(scalar)return curveFor(layer)->keys;
        TransformGraph g;g.axis=axis;g.motion=&motions[layer];g.project(g.motion->keys);
        return g.display.keys;
    }
};
template<typename Visitor> static void visit(const dmx::Document &src,Visitor visitor){
    QHash<int,int> owners;
    for(const auto &e:src.nodes)if(e.type=="DmeChannel" && e.ref("graphCurve")>=0)++owners[e.ref("graphCurve")];
    for(int i=0;i<int(src.nodes.size());++i){
        const auto &e=src[i];
        if(e.type!="DmeChannel" || e.ref("log")<0)continue;
        const auto &log=src[e.ref("log")];
        const bool scalar=log.type=="DmeFloatLog",rotation=log.type=="DmeQuaternionLog";
        if(!scalar && !rotation && log.type!="DmeVector3Log")continue;
        const auto &layers=log.refs("layers");
        if(layers.empty() || layers.back()<0)continue;
        QString id=clipGuid(src[layers.back()].guid.data());
        if(scalar?!curveFor(id):!motions.contains(id))continue;
        // Retail graphCurve belongs to the base. Store the same eight
        // arrays directly on an overlay so popping it restores the prior row.
        if(layers.size()>1){
            visitor(Binding{i,layers.back(),id,scalar,rotation,true});
            continue;
        }
        int graph=e.ref("graphCurve");
        if(auto a=e.find("graphCurve"))if(a->kind!=1 || !a->strings.empty())continue;
        if(graph>=0 && (owners.value(graph)!=1 || src[graph].type!="DmeGraphEditorCurve"))continue;
        visitor(Binding{i,graph,id,scalar,rotation});
    }
}
// Fill unedited endpoints of a partially modified curve from its existing
// samples. A native component array must include the untouched keys too.
static void complete(const Keys &data,const SampleMask &mask,TangentKeys &keys){
    auto prev=data.constEnd();
    for(auto it=data.constBegin();it!=data.constEnd();++it){
        if(mask.contains(it.key()))continue;
        auto &right=keys[it.key()];
        if(prev!=data.constEnd()){
            auto &left=keys[prev.key()];
            if(!left.outTime || !right.inTime){
                double span=double(it.key())-prev.key(),delta=double(it.value())-prev.value();
                GraphBezier::Point points[24];int n=0;
                int count=0;
                for(auto p=prev+1;p!=it;++p)++count;
                bool step=count && (it-1).key()>=double(it.key())-10 && qAbs(delta)>.001;
                int index=0;
                for(auto p=prev+1;p!=it;++p){
                    double v=double(p.value())-prev.value();
                    if(qAbs(v)>.001)step=false;
                    if(++index<(n+1)*(double(count+1)/25.) || n>=24)continue;
                    points[n++]={(double(p.key())-prev.key())/span,v};
                }
                auto shape=step?GraphBezier::Curve{0,0}:GraphBezier::fit(delta,points,n);
                auto duration=[&](double weight){return int(qBound(qint64(1),qRound64(weight*span),qint64(INT_MAX-1)));};
                if(!left.outTime){
                    left.outTime=duration(left.flags&4?shape.w0:GraphBezier::normal);
                    left.outDelta=float(shape.m0*left.outTime/span);
                    if(step){left.outMode=3;left.flags&=~2;}
                }
                if(!right.inTime){
                    right.inTime=duration(right.flags&4?shape.w1:GraphBezier::normal);
                    right.inDelta=float(-shape.m1*right.inTime/span);
                }
            }
        }
        prev=it;
    }
    if(keys.isEmpty())return;
    auto &first=keys.begin().value(),&last=(keys.end()-1).value();
    if(!first.inTime){first.inTime=qMax(1,first.outTime);first.inDelta=-first.outDelta;}
    if(!last.outTime){last.outTime=qMax(1,last.inTime);last.outDelta=-last.inDelta;}
}
} // namespace SavedTangents

static void readGraphTangents(){
    using namespace SavedTangents;
    graphTangentState.clear();originalTangents.clear();
    // This runs on every scene update. The basis is only replaced when a
    // session loads, so search the whole file for the markers once per buffer.
    static const char *checkedData=nullptr;static qsizetype checkedSize=-1;static bool marked=false;
    if(checkedData!=s.basis.constData() || checkedSize!=s.basis.size()){
        checkedData=s.basis.constData();checkedSize=s.basis.size();
        marked=s.basis.contains("DmeGraphEditorCurve") || s.basis.contains("sfmLayer_keysTime_");
    }
    if(!marked)return;
    try{
        dmx::Document src(dmx::Bytes(s.basis.begin(),s.basis.end()));
        visit(src,[&](Binding b){
            if(b.graph<0)return;
            for(int axis=0;axis<(b.scalar?1:3);++axis){
                TangentKeys keys;
                if(!readComponent(src,b.graph,bookmarkComponent(axis,b.rotation),keys,b.overlay) || keys.isEmpty())continue;
                auto data=b.values(axis);auto hidden=b.mask(axis);
                for(auto it=keys.begin();it!=keys.end();)
                    if(!data.contains(it.key()) || hidden.contains(it.key()))it=keys.erase(it);
                    else ++it;
                if(!keys.isEmpty())originalTangents[b.row(axis)]=keys;
            }
        });
    }catch(const std::exception &){originalTangents.clear();}
    graphTangentState=originalTangents;
}

static void writeGraphTangents(SessionFile::DmxWriter &out,const dmx::Document &src){
    using namespace SavedTangents;
    if(graphTangentState.isEmpty() && originalTangents.isEmpty())return;
    visit(src,[&](Binding b){
        int graph=b.graph;
        for(int axis=0;axis<(b.scalar?1:3);++axis){
            auto row=b.row(axis);
            auto keys=graphTangentState.value(row);
            const auto old=originalTangents.value(row);
            if(keys.isEmpty() && old.isEmpty())continue;
            if(keys==old && !maskChanged(b.layer)){
                // Sparse arrays loaded from an existing file are allowed.
                // Never expand them on an unrelated session edit.
                if(b.scalar){
                    auto c=curveFor(b.layer);if(c->keys==c->base)continue;
                }else{
                    const auto &m=motions[b.layer];if(m.keys==m.base)continue;
                }
            }
            auto data=b.values(axis);auto hidden=b.mask(axis);
            bool modified=false;
            for(auto i=keys.begin();i!=keys.end();){
                if(hidden.contains(i.key()) || !data.contains(i.key()))i=keys.erase(i);
                else{if(i->flags&1)modified=true;++i;}
            }
            if(keys==old && keys.size()==data.size()-hidden.size())continue;
            if(modified)complete(data,hidden,keys);
            else keys.clear();
            if(keys.isEmpty() && old.isEmpty())continue;
            if(graph<0){
                auto name=src[b.channel].name;
                graph=out.add("DmeGraphEditorCurve",QByteArray("graphCurve_")+QByteArray(name.data(),int(name.size())));
                out.replaceField(src,b.channel,"graphCurve",1,SessionFile::word(graph));
            }
            QByteArray fields[FieldCount];
            for(auto &f:fields)f=SessionFile::word(keys.size());
            for(auto i=keys.constBegin();i!=keys.constEnd();++i){
                if(!valid(i.key(),i.value()))throw std::runtime_error("Invalid tangent state.");
                encode(fields,i.key(),i.value());
            }
            for(int f=0;f<FieldCount;++f){
                auto name=fieldName(f,bookmarkComponent(axis,b.rotation),b.overlay);
                if(b.graph<0)out.set(graph,name,kinds[f],fields[f]);
                else out.replaceField(src,graph,name.constData(),kinds[f],fields[f]);
            }
        }
    });
}

// Adjustment files carry just the differing rows. An empty row explicitly
// clears metadata inherited from the original session.
static void storeTangentAdjustments(QSettings &out){
    using namespace SavedTangents;
    out.beginGroup("GraphTangents");
    auto rows=asSet(originalTangents.keys())|asSet(graphTangentState.keys());
    for(const auto &row:rows){
        auto keys=graphTangentState.value(row);
        if(keys==originalTangents.value(row))continue;
        bool scalar=!row.contains('~');
        auto layer=scalar?row:row.left(row.size()-2);
        if(scalar?!curveFor(layer):!motions.contains(layer))continue;
        Binding b={-1,-1,layer,scalar,false};
        int axis=scalar?0:row.right(1).toInt();
        auto data=b.values(axis);auto hidden=b.mask(axis);
        QByteArray bytes;
        for(auto i=keys.constBegin();i!=keys.constEnd();++i){
            if(!data.contains(i.key()) || hidden.contains(i.key()))continue;
            QByteArray fields[FieldCount];
            encode(fields,i.key(),i.value());
            for(const auto &f:fields)bytes+=f;
        }
        out.setValue(row,bytes);
    }
    out.endGroup();
}
static bool readTangentAdjustments(QSettings &in,TangentRows &result,const SampleMasks &masks,
                                   const QMap<QString,Keys> &logs,const QMap<QString,Samples> &poses){
    using namespace SavedTangents;
    result=originalTangents;
    in.beginGroup("GraphTangents");
    const auto changed=asSet(in.childKeys());
    for(const auto &row:changed|asSet(originalTangents.keys())){
        bool scalar=!row.contains('~');
        if(!scalar && (row.indexOf('~')!=row.size()-2 || !QString("012").contains(row.at(row.size()-1))))return false;
        auto layer=scalar?row:row.left(row.size()-2);
        QVector<int> times;
        if(scalar && logs.contains(layer))times=graphTimes(logs.value(layer));
        else if(!scalar && poses.contains(layer))times=graphTimes(poses.value(layer));
        else if(scalar && curveFor(layer))times=graphTimes(curveFor(layer)->base);
        else if(!scalar && motions.contains(layer))times=graphTimes(motions[layer].base);
        else if(changed.contains(row))return false;
        auto hidden=masks.value(row,masks.value(layer));
        auto present=[&](int tick){return !hidden.contains(tick) && std::binary_search(times.constBegin(),times.constEnd(),tick);};
        if(!changed.contains(row)){
            auto &keys=result[row];
            for(auto i=keys.begin();i!=keys.end();)
                if(!present(i.key()))i=keys.erase(i);else ++i;
            if(keys.isEmpty())result.remove(row);
            continue;
        }
        result.remove(row);
        auto bytes=in.value(row).toByteArray();
        const int stride=4*FieldCount;
        if(bytes.size()%stride || bytes.size()/stride>times.size())return false;
        for(int pos=0;pos<bytes.size();pos+=stride){
            auto word=[&](int f){int x;memcpy(&x,bytes.constData()+pos+f*4,4);return x;};
            auto real=[&](int f){float x;memcpy(&x,bytes.constData()+pos+f*4,4);return x;};
            int t=word(Time);
            TangentState k;
            k.flags=word(State);k.inMode=word(InMode);k.outMode=word(OutMode);
            k.inTime=word(InTime);k.inDelta=real(InDelta);
            k.outTime=word(OutTime);k.outDelta=real(OutDelta);
            if(!valid(t,k) || !present(t) || result[row].contains(t))return false;
            result[row][t]=k;
        }
    }
    in.endGroup();
    return in.status()==QSettings::NoError;
}
