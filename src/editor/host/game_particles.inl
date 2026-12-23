// The game and movie may run at different rates. Snapshot the client once
// per render, then resample the control points at the same times as the camera.
struct GameParticles {
    struct State {
        std::vector<GameEntityPose> points;
        std::vector<int> objects;
        bool emitting=false;
    };
    struct System {
        int seed=0;
        unsigned long long numeric=0;
        std::string name;
        State last,now;
        bool live=false,written=false;
    };
    std::map<int,System> systems;
    IMovieParticleCapture *source=nullptr;
    int samples=0,invalid=0;
    bool start(CreateInterfaceFn factory){
        source=factory?static_cast<IMovieParticleCapture*>(factory(SFM_PARTICLE_CAPTURE,nullptr)):nullptr;
        samples=invalid=0;systems.clear();
        return source!=nullptr;
    }
    void clear(){
        systems.clear();source=nullptr;
    }
    void copy(const MovieParticleSnapshot &s){
        if(!s.name || !*s.name || !s.points || s.count<1 || s.count>64){++invalid;return;}
        auto &v=systems[s.id];
        if(v.name.empty()){
            v.name=s.name;v.seed=s.seed;
        }
        v.numeric=s.numeric;
        v.now.emitting=s.emitting;
        v.now.points.resize(s.count);v.now.objects.resize(s.count);
        for(int i=0;i<s.count;++i){
            auto &p=v.now.points[i];
            Vector pos;Quaternion rot;
            MatrixAngles(s.points[i],rot,pos);
            if(!GameEntities::pose(p,pos,rot)){++invalid;v.now.points.clear();return;}
            v.now.objects[i]=s.entities?s.entities[i]:-1;
        }
        v.live=true;
    }
    void snapshot(){
        if(!source)return;
        for(auto &entry:systems)entry.second.live=false;
        source->Snapshot(this,[](void *ctx,const MovieParticleSnapshot &s){
            static_cast<GameParticles*>(ctx)->copy(s);
        });
    }
    void output(int index,float blend,CDmeFilmClip *shot,GameEntities &entities){
        if(!source)return;
        matrix3x4_t inverse;
        if(shot){
            auto scene=shot->GetScene(false);if(!scene)return;
            matrix3x4_t parent;scene->GetAbsTransform(parent);MatrixInvert(parent,inverse);
        }
        std::vector<GameEntityPose> points;
        std::vector<int> objects;
        for(auto &entry:systems){
            auto &v=entry.second;
            // Keep a short burst that began and ended between film samples
            // for one frame. Never promote a burst that ended in pre-roll.
            if(!v.live && (v.written || index<=0))continue;
            auto &s=v.live?v.now:v.last;
            if(s.points.empty())continue;
            points=s.points;objects=s.objects;
            for(int i=0;i<int(points.size());++i){
                auto &p=points[i];
                Vector pos(p.p[0],p.p[1],p.p[2]);
                Quaternion q(p.q[0],p.q[1],p.q[2],p.q[3]);
                if(v.live && blend<1 && i<int(v.last.points.size())){
                    const auto &a=v.last.points[i];
                    for(int k=0;k<3;++k)pos[k]=a.p[k]+(pos[k]-a.p[k])*blend;
                    Quaternion prev(a.q[0],a.q[1],a.q[2],a.q[3]),out;
                    QuaternionSlerp(prev,q,blend,out);q=out;
                }
                if(shot && !(v.numeric&(1ULL<<i))){
                    matrix3x4_t world,local;QuaternionMatrix(q,pos,world);
                    ConcatTransforms(inverse,world,local);MatrixAngles(local,q,pos);
                }
                if(!GameEntities::pose(p,pos,q)){++invalid;points.clear();break;}
                objects[i]=entities.modelId(objects[i]);
            }
            if(points.empty())continue;
            QtRecordParticle(entry.first,index,v.name.c_str(),v.seed,s.emitting,
                             int(points.size()),points.data(),objects.data());
            v.written=true;++samples;
        }
    }
    void advance(bool inTake){
        for(auto it=systems.begin();it!=systems.end();){
            auto &v=it->second;
            if(!v.live && (v.written || !inTake)){it=systems.erase(it);continue;}
            if(v.live)std::swap(v.now,v.last);
            ++it;
        }
    }
};
