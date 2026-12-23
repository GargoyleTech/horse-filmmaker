bool QtReadBakeLayer(const void*,void*,void (*)(void*,int,const void*,int,int));
namespace SessionFile {
namespace StaticBake {
struct Local {
    QVector3D p;
    QQuaternion q;
    bool identity()const{return p==QVector3D() && q.isIdentity();}
    Local compose(const Local &b)const{return {p+q.rotatedVector(b.p),(q*b.q).normalized()};}
};
class Writer {
    const dmx::Document &src;
    const QByteArray &bytes;
    DmxWriter out;
    QSet<int> constrained,driven,visited,edited;
    QMap<int,QList<int>> channels;
    QMap<int,int> places,users;
    bool changed=false;
    static void check(bool ok){
        if(!ok)throw std::runtime_error("Cannot bake a shared, cyclic or unsupported transform. No edits were applied.");
    }
    static Local read(const char *ptr,bool rot){
        float f[4]={};
        memcpy(f,ptr,rot?16:12);
        for(float v:f)check(qIsFinite(v));
        if(!rot)return {{f[0],f[1],f[2]},{}};
        QQuaternion q(f[3],f[0],f[1],f[2]);
        check(!q.isNull());
        return {{},q.normalized()};
    }
    Local field(int id,const char *key,bool rot)const{
        auto a=src[id].find(key);
        if(!a)return {};
        check(a->kind==(rot?13:10));
        return read(bytes.constData()+a->data,rot);
    }
    Local pose(int id)const{return {field(id,"position",false).p,field(id,"orientation",true).q};}
    static QByteArray encode(const Local &v,bool rot){
        if(rot)return real(v.q.x())+real(v.q.y())+real(v.q.z())+real(v.q.scalar());
        return real(v.p.x())+real(v.p.y())+real(v.p.z());
    }
    void write(int id,const Local &v){
        check(!edited.contains(id));edited.insert(id);
        out.replaceField(src,id,"position",10,encode(v,false));
        out.replaceField(src,id,"orientation",13,encode(v,true));
        changed=true;
    }
    void curve(int log,bool rot,const Local &parent){
        check(log>=0 && users.value(log)==1 && !edited.contains(log));
        edited.insert(log);
        int type=rot?13:10,width=rot?16:12;
        auto def=parent.compose(field(log,"defaultvalue",rot));
        out.replaceField(src,log,"defaultvalue",type,encode(def,rot));
        out.replaceField(src,log,"usedefaultvalue",4,flag(true));
        const auto &layers=src[log].refs("layers");
        if(layers.empty())return;
        int id=layers.back();
        check(id>=0 && users.value(id)==1);
        const auto &node=src[id];
        auto times=node.find("times"),values=node.find("values"),packed=node.find("compressed");
        if(!times || !times->count)return;
        check(times->kind==21 && times->count<=INT_MAX/width);
        int n=int(times->count);
        QByteArray data;
        if(packed && !src.binary(*packed).empty()){
            HandleTrim::Samples samples;
            check(QtReadBakeLayer(node.guid.data(),&samples,HandleTrim::Samples::send) &&
                 samples.count==n && samples.width==width && samples.times==bytes.mid(times->data,n*4));
            data=samples.values;
            out.replaceField(src,id,"compressed",6,word(0));
        }else{
            check(values && values->kind==type+14 && values->count==times->count);
            data=bytes.mid(values->data,width*n);
        }
        QByteArray result=word(n);
        result.reserve(4+data.size());
        for(int i=0;i<n;++i)result+=encode(parent.compose(read(data.constData()+i*width,rot)),rot);
        out.replaceField(src,id,"values",type+14,result);
    }
    void visit(int id,const Local &parent,int depth){
        check(depth<256 && !visited.contains(id));visited.insert(id);
        const auto &dag=src[id];
        int t=dag.ref("transform");
        if(t<0){check(parent.identity());return;}
        const auto &children=dag.refs("children");
        bool bake=(dag.type=="DmeDag" || dag.type=="DmeRig") &&
            !driven.contains(id) && !channels.contains(t) && !constrained.contains(id);
        int count=0;
        for(int c:children)if(c>=0){
            ++count;
            if(constrained.contains(c) || src[c].ref("overrideParent")>=0)bake=false;
        }
        bake=bake && count;
        if(!bake && parent.identity())return;
        Local local=pose(t),total=parent.compose(local);
        if(bake){
            check(places.value(id)<=1);
            if(!local.identity()){
                check(places.value(id)<=1 && users.value(t)==1);
                write(t,{});
            }
            for(int c:children)if(c>=0)visit(c,total,depth+1);
            return;
        }
        check(places.value(id)<=1 && users.value(t)==1);
        write(t,total);
        QSet<int> controls;
        for(int ch:channels.value(t)){
            auto name=src[ch].str("toAttribute");
            if(name!="orientation" && name!="position")continue;
            curve(src[ch].ref("log"),name=="orientation",parent);
            int ctrl=src[ch].ref("fromElement");
            if(ctrl>=0 && src[ctrl].type=="DmeTransformControl")controls.insert(ctrl);
        }
        for(int ctrl:controls){
            check(!edited.contains(ctrl));edited.insert(ctrl);
            Local value=parent.compose({field(ctrl,"valuePosition",false).p,field(ctrl,"valueOrientation",true).q});
            out.replaceField(src,ctrl,"valuePosition",10,encode(value,false));
            out.replaceField(src,ctrl,"valueOrientation",13,encode(value,true));
        }
    }
public:
    Writer(const dmx::Document &doc,const QByteArray &b):src(doc),bytes(b){
        out.import(src,b);
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &node=src[i];
            if(node.type=="DmeChannel" && node.ref("toElement")>=0)channels[node.ref("toElement")]<<i;
            for(const auto &a:node.attrs)for(int ref:a.refs)if(ref>=0){
                if(node.type=="DmeConstraintSlave")constrained.insert(ref);
                if(node.type=="DmeChannel")driven.insert(ref);
                if(a.name=="children" || a.name=="scene")++places[ref];
                if(a.name=="transform" || a.name=="log" || a.name=="layers")++users[ref];
            }
        }
    }
    // Element Viewer supplies DAG GUIDs directly rather than film clips.
    QByteArray applyDags(const QStringList &ids){
        for(int i=0;i<int(src.nodes.size());++i)
            if(ids.contains(clipGuid(src[i].guid.data())))visit(i,{},0);
        return changed?out.encode():bytes;
    }
    QByteArray apply(const QStringList &ids){
        for(auto &node:src.nodes)if(node.type=="DmeFilmClip" && node.ref("scene")>=0 &&
            ids.contains(clipGuid(node.guid.data())))visit(node.ref("scene"),{},0);
        return changed?out.encode():bytes;
    }
};
}
static QByteArray bakeStaticTransforms(const QByteArray &before,const QStringList &ids){
    const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    return StaticBake::Writer(src,before).apply(ids);
}
}
