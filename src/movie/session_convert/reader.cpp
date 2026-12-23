#include "movie.hpp"
#include <iostream>
#include <map>
using namespace dmx;
using std::cout;
void dump(const Document& d,Id id) {
    auto& e=d[id];
    cout<<id<<" "<<e.type<<" "<<e.name<<"\n";
    for(auto& a:e.attrs){
        cout<<"  "<<a.name<<" ("<<int(a.kind)<<" x"<<a.count<<")";
        for(size_t i=0;i<std::min<size_t>(12,a.count);i++) {
            cout<<" ";
            if(a.base()==1) cout<<a.refs[i];
            else if(a.base()==5) cout<<a.strings[i];
            else if(a.base()!=6) {
                int axes[]={0,0,1,1,1,0,0,1,1,2,3,4,3,4,16};
                for(int k=0;k<axes[a.base()];k++) cout<<(k?",":"")<<d.number(a,i,k);
            }
        }
        cout<<"\n";
    }
}
void vec(Vec v) {for(auto x:v) cout<<'\t'<<x;}
void emit(const Movie& movie,Tick t) {
    auto frame=movie.sample(t);

    cout<<t<<'\t'<<frame.shot<<'\t'<<frame.localTime<<'\t'<<frame.camera<<'\t'<<frame.models.size()<<'\t'<<frame.lights.size()<<'\t'<<frame.channels.size()<<'\t'<<frame.skipped<<'\t'<<frame.missingTarget;
    if(frame.camera>=0) {
        Pose pose=frame.world.at(frame.camera);
        vec(pose.p);vec(pose.q);
        for(auto key:{"fieldOfView","focalDistance","aperture","toneMapScale","bloomScale"}) cout<<'\t'<<frame.value(frame.camera,key)[0];
        for(auto light:frame.lights) cout<<'\t'<<light;
    }
    cout<<"\n";
}
void scene(const Movie& movie,Tick t) {
    auto frame=movie.sample(t);
    auto& d=movie.doc;
    auto pose=[&](Id id) {
        auto& p=frame.world.at(id);
        cout<<id<<'\t'<<d[id].name;
        vec(p.p);vec(p.q);
    };
    cout<<"shot\t"<<frame.shot<<"\n";
    if(frame.camera>=0) {
        cout<<"camera\t";
        pose(frame.camera);
        cout<<'\t'<<frame.value(frame.camera,"fieldOfView")[0]<<"\n";
    }
    for(auto id:frame.lights) {
        cout<<"light\t";
        pose(id);
        vec(frame.value(id,"color"));
        for(auto key:{"intensity","constantAttenuation","linearAttenuation","quadraticAttenuation","maxDistance","minDistance","horizontalFOV","verticalFOV","castsShadows","shadowDepthBias","shadowSlopeScaleDepthBias","shadowFilterSize","farZAtten","ambientIntensity","radius","shadowAtten","uberlight","volumetric"})
            cout<<'\t'<<frame.value(id,key)[0];
        cout<<'\t'<<d[id].str("texture")<<"\n";
    }
    for(auto id:frame.models) {
        cout<<"model\t";pose(id);
        cout<<'\t'<<d[id].str("modelName")<<'\t'<<frame.value(id,"skin")[0]<<'\t'<<frame.value(id,"body")[0]<<"\n";
        for(auto bone:d[id].refs("bones")) if(bone>=0) {
            cout<<"bone\t"<<bone<<'\t'<<d[bone].name;
            vec(frame.value(bone,"position"));vec(frame.value(bone,"orientation"));cout<<"\n";
        }
        for(auto flex:d[id].refs("globalFlexControllers")) if(flex>=0)
            cout<<"flex\t"<<flex<<'\t'<<d[flex].name<<'\t'<<frame.value(flex,"flexWeight")[0]<<"\n";
    }
}
void timeline(const Movie& m) {
    auto& d=m.doc;
    cout<<"movie\t"<<d[m.film].name<<'\t'<<d[m.film].str("mapname")<<'\t'<<m.fps<<" fps\n";
    cout<<"shot\tname\tstart\tend\toffset\tscale\tcamera\tscene\n";
    for(auto id:m.shots) {
        Timing tf(d,id);
        cout<<id<<'\t'<<d[id].name<<'\t'<<tf.start<<'\t'<<tf.end<<'\t'<<tf.offset<<'\t'<<tf.scale<<'\t'<<d[id].ref("camera")<<'\t'<<d[id].ref("scene")<<"\n";
    }
    cout<<"tick\tshot\tlocal\tcamera\tmodels\tlights\tanimated\tskipped\tmissingTarget\tx\ty\tz\tpad\tqx\tqy\tqz\tqw\tfov\tfocus\taperture\ttonemap\tbloom\tlightIDs...\n";
    for(auto id:m.shots) {
        Timing tf(d,id);
        emit(m,tf.start);
        emit(m,(tf.start+tf.end)/2);
    }
    std::map<std::string,size_t> status;
    for(auto& e:d.nodes) if(e.type=="DmeChannel") {
        auto log=e.ref("log");
        if(log<0) { ++status["missing log"];continue; }
        auto& layers=d[log].refs("layers");
        if(layers.size()!=1) {++status["multi"];continue;}
        auto layer=layers[0];
        auto times=d[layer].find("times");
        auto values=d[layer].find("values");
        std::string type(d[log].type);
        if(!times || !values) {++status["missing data"]; continue;}
        if(times->count!=values->count) type+=" compressed";
        else if(!times->count) type+=" empty";
        else if(d[log].ref("curveinfo")>=0) type+=" curves";
        if(d.num(Id(&e-d.nodes.data()),"toIndex")) type+=" indexed";
        if(e.ref("toElement")<0) type+=" null target";
        ++status[type];
    }
    for(auto& entry:status) cout<<entry.first<<"\t"<<entry.second<<"\n";
}
int main(int argc,char** argv) try {
    if(argc<2) { std::cerr<<"dmx64 session.dmx [timeline|frames|scene ticks|elementID ...|type ...]\n";return 2; }
    Document d(argv[1]);
    cout.precision(9);
    if(argc>3 && View(argv[2])=="scene") {scene(Movie(d),std::stoll(argv[3]));return 0;}
    if(argc>2 && View(argv[2])=="timeline") {timeline(Movie(d));return 0;}
    if(argc>2 && View(argv[2])=="frames") {
        Movie m(d);
        if(m.fps<=0 || m.fps>10000) throw std::runtime_error("bad frame rate");
        for(int n=0;;n++) {
            Tick t=std::llround(n*10000./m.fps);
            if(t>=Timing(d,m.film).end) break;
            emit(m,t);
        }
        return 0;
    }
    if(argc==2) {
        cout<<d.header<<d.nodes.size()<<" elements\n";
        std::map<View,int> counts;
        for(auto& e:d.nodes) ++counts[e.type];
        for(auto& entry:counts) cout<<entry.first<<" "<<entry.second<<"\n";
        dump(d,0);
    }
    for(int i=2;i<argc;i++) {
        if(isdigit(argv[i][0])) dump(d,std::stoi(argv[i]));
        else for(Id j=0;j<Id(d.nodes.size());j++) if(d[j].type==argv[i]) cout<<j<<" "<<d[j].name<<"\n";
    }
} catch(const std::exception& ex) { std::cerr<<ex.what()<<"\n";return 1; }




