#pragma once
#include "dmx.hpp"
#include <cmath>
#include <map>


namespace dmx {
using Tick=int64_t;
struct Timing {
    Tick start,end,offset;
    double scale;
    Timing(const Document& d,Id clip) {
        Id tf=d[clip].ref("timeFrame");
        start=Tick(d.num(tf,"start"));
        end=start+Tick(d.num(tf,"duration"));
        offset=Tick(d.num(tf,"offset"));
        scale=d.num(tf,"scale",1);
    }
    Tick local(Tick t) const { return std::llround(double(t-start+offset)*scale); }
    bool active(Tick t) const { return start<=t && t<end; }
};
inline Vec numeric(const Document& d,const Attr* a,size_t i=0) {
    Vec result{};
    if(!a || i>=a->count) return result;
    int kind=a->base();
    if(kind==8) {
        uint32_t color=uint32_t(int32_t(d.number(*a,i)));
        for(int j=0;j<4;j++) result[j]=float((color>>(8*j))&255);
    } else {
        constexpr int axes[]={0,0,1,1,1,0,0,1,1,2,3,4,3,4,0};
        for(int k=0;k<axes[kind];k++) result[k]=float(d.number(*a,i,k));
    }
    return result;
}
inline Vec mix(Vec a,Vec b,float f,bool quaternion) {
    float left=1-f,right=f;
    if(quaternion) {
        float dot=0;
        for(int k=0;k<4;k++) dot+=a[k]*b[k];
        if(dot<0) { for(auto& val:b) val=-val; dot=-dot; }
        if(dot<0.999999f) {
            float theta=std::acos(dot);
            left=std::sin(left*theta)/std::sin(theta);
            right=std::sin(right*theta)/std::sin(theta);
        }
    }
    for(int k=0;k<4;k++) a[k]=a[k]*left+b[k]*right;
    return a;
}
struct Pose {
    Vec p{},q{0,0,0,1};
    static Vec mul(Vec a,Vec b) {
        return {a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],
                a[3]*b[1]+a[1]*b[3]+a[2]*b[0]-a[0]*b[2],
                a[3]*b[2]+a[2]*b[3]+a[0]*b[1]-a[1]*b[0],
                a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]};
    }
    Pose child(Pose local) const {
        Vec v=mul(mul(q,local.p),{-q[0],-q[1],-q[2],q[3]});
        for(int k=0;k<3;k++) v[k]+=p[k];
        v[3]=0;
        return {v,mul(q,local.q)};
    }
};
// Source compressed_stream_t and ExtractAnimValue, movieobjects/dmelog.cpp.
// Each component has its own 16-bit run stream; rotations store radians.
template<class T> T packed(View data,size_t pos) {
    if(pos>data.size() || sizeof(T)>data.size()-pos) throw std::runtime_error("short packed stream");
    T value;
    std::memcpy(&value,data.data()+pos,sizeof(value));
    return value;
}
inline Vec unpack(View data,size_t i,bool rotation) {
    Vec v{};
    for(size_t k=0;k<3;k++) {
        size_t pos=k?packed<uint32_t>(data,20+k*4):32;
        size_t index=i;
        for(;;) {
            size_t valid=packed<uint8_t>(data,pos),total=packed<uint8_t>(data,pos+1);
            if(!valid || valid>total) throw std::runtime_error("invalid animation run");
            if(index<total) {
                auto sample=packed<int16_t>(data,pos+2*(std::min)(index+1,valid));
                v[k]=packed<float>(data,12+k*4)+packed<float>(data,k*4)*sample;
                break;
            }
            pos+=2*(valid+1);
            index-=total;
        }
    }
    if(!rotation) return v;
    Vec q{0,0,0,1};
    for(int axis=0;axis<3;axis++) {
        Vec rot{};
        rot[axis]=std::sin(v[axis]*0.5f);
        rot[3]=std::cos(v[axis]*0.5f);
        q=Pose::mul(rot,q);
    }
    return q;
}
using Key=std::pair<Id,View>;
struct Frame {
    const Document& doc;
    Id shot=-1,camera=-1;
    Tick localTime=0;
    std::vector<Id> lights,models;
    std::map<Id,Pose> world;
    std::map<Key,Vec> channels;
    std::map<Key,View> strings;
    std::map<Key,std::array<float,16>> matrices;
    size_t skipped=0,missingTarget=0;
    explicit Frame(const Document& d):doc(d){}
    Vec value(Id id,View key) const {
        auto it=channels.find({id,key});
        return it!=channels.end()?it->second:numeric(doc,doc[id].find(key));
    }
    Pose pose(Id id) const {
        Id tf=doc[id].ref("transform");
        if(tf<0) return {};
        return {value(tf,"position"),value(tf,"orientation")};
    }
    void visit(Id id,Pose parent={},size_t depth=0) {
        if(id<0) return;
        if(depth>256) throw std::runtime_error("cycle in scene");
        auto& node=doc[id];
        if(node.find("visible") && !value(id,"visible")[0]) return;
        Pose transform=parent.child(pose(id));
        world[id]=transform;
        if(node.type=="DmeProjectedLight") lights.push_back(id);
        if(node.type=="DmeGameModel") models.push_back(id);
        for(Id child:node.refs("children")) visit(child,transform,depth+1);
    }
};
struct Movie {
    const Document& doc;
    Id film;
    double fps;
    std::vector<Id> shots;
    explicit Movie(const Document& d):doc(d),film(d[0].ref("activeClip")) {
        fps=d.num(d[d[0].ref("settings")].ref("renderSettings"),"frameRate",24);
        for(Id track:d[d[film].ref("subClipTrackGroup")].refs("tracks"))
            if(!d.num(track,"mute")) for(Id clip:d[track].refs("children"))
                if(d[clip].type=="DmeFilmClip" && !d.num(clip,"mute")) shots.push_back(clip);
    }
    void animate(Frame& out,Id channel,Tick t) const {
        const auto& c=doc[channel];
        Id target=c.ref("toElement"),log=c.ref("log");
        if(target<0) { ++out.missingTarget; return; }
        if(log<0) { ++out.skipped; return; }
        auto key=std::make_pair(target,c.str("toAttribute"));
        auto& layers=doc[log].refs("layers");
        if(layers.size()!=1 || doc.num(channel,"toIndex")!=0) { ++out.skipped; return; }
        const auto& layer=doc[layers[0]];
        auto times=layer.find("times"),values=layer.find("values");
        bool compressed=values && !values->count && (values->base()==10 || values->base()==13) && layer.find("compressed");
        if(!times || !values || (!compressed && times->count!=values->count)) {
            ++out.skipped; return;
        }
        if(!times->count) {
            if(doc.num(log,"usedefaultvalue")) out.channels[key]=numeric(doc,doc[log].find("defaultvalue"));
            return;
        }
        size_t lo=0,hi=times->count;
        while(lo<hi) {
            size_t mid=(lo+hi)/2;
            if(doc.number(*times,mid)<=double(t)) lo=mid+1;
            else hi=mid;
        }
        size_t i=lo?lo-1:0;
        if(values->base()==5) { out.strings[key]=values->strings.at(i);return; }
        if(values->base()==14) {
            auto& matrix=out.matrices[key];
            for(size_t k=0;k<16;k++) matrix[k]=float(doc.number(*values,i,k));
            return;
        }
        auto get=[&](size_t index) {
            return compressed?unpack(doc.binary(*layer.find("compressed")),index,values->base()==13):numeric(doc,values,index);
        };
        Vec v=get(i);
        if(lo && lo<times->count && values->base()!=4 && values->base()!=2) {
            double start=doc.number(*times,lo-1);
            float f=float((double(t)-start)/(doc.number(*times,lo)-start));
            v=mix(v,get(lo),f,values->base()==13);
        }
        out.channels[key]=v;
    }
    Frame sample(Tick t) const {
        Frame out(doc);
        if(!Timing(doc,film).active(t)) return out;
        t=Timing(doc,film).local(t);
        for(Id shot:shots) {
            Timing tf(doc,shot);
            if(!tf.active(t)) continue;
            out.shot=shot;
            out.camera=doc[shot].ref("camera");
            out.localTime=tf.local(t);
            std::vector<Id> pass;
            for(Id group:doc[shot].refs("trackGroups")) if(!doc.num(group,"mute"))
            for(Id track:doc[group].refs("tracks")) if(!doc.num(track,"mute"))
            for(Id clip:doc[track].refs("children")) {
                if(doc[clip].type!="DmeChannelsClip" || doc.num(clip,"mute")) continue;
                Timing ct(doc,clip);
                if(!ct.active(out.localTime)) continue;
                for(Id c:doc[clip].refs("channels")) {
                    int mode=int(doc.num(c,"mode"));
                    if(mode==3) animate(out,c,ct.local(out.localTime));
                    else if(mode==1) pass.push_back(c);
                }
            }
            for(Id c:pass) {
                Id source=doc[c].ref("fromElement"),target=doc[c].ref("toElement");
                if(source<0 || target<0) { ++out.skipped;continue; }
                if(doc[source].str("expr")=="lerp(value, lo, hi)") {
                    auto f=out.value(source,"value")[0];
                    out.channels[{source,"result"}]=mix(out.value(source,"lo"),out.value(source,"hi"),f,false);
                } else if(doc[source].type=="DmePackVector3Operator") {
                    out.channels[{source,"vector"}]={out.value(source,"x")[0],out.value(source,"y")[0],out.value(source,"z")[0],0};
                } else { ++out.skipped; continue; }
                out.channels[{target,doc[c].str("toAttribute")}]=out.value(source,doc[c].str("fromAttribute"));
            }
            out.visit(doc[shot].ref("scene"));
            if(out.camera>=0 && !out.world.count(out.camera)) out.world[out.camera]=out.pose(out.camera);
            break;
        }
        return out;
    }
};
}



