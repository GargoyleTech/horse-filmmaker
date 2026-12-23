// The tool receives a live pose per client render. Keep the client clock
// monotonic like GetMonotonicClientTime_275640 and sample the movie's time
// grid directly by index, so fractional frame rates never accumulate drift.
struct GameCameraClock {
    int next=0,warm=0;
    bool done=false;
    double elapsed=0;

    void begin(double fps,int leadSeconds,int frames,int tailSeconds){
        *this=GameCameraClock{};
        rate=fps;lead=leadSeconds;count=frames;tail=tailSeconds;
        elapsed=-lead;
    }

    double sampleTime(int frame)const{return origin+lead+frame/rate;}

    template<class Sink,class Warmup>
    bool feed(double clientTime,const CameraPose &pose,Sink sink,Warmup preRoll){
        if(done)return true;
        if(!(rate>0 && rate<=10000) || lead<0 || tail<0 ||
           !std::isfinite(clientTime) || !valid(pose))return false;

        if(!started){
            if(lead*rate>INT_MAX)return false;
            warm=-int(std::floor(lead*rate));
            started=true;
            origin=last=clientTime;
            previous=pose;
        }
        double step=clientTime-last;
        if(std::fabs(step)>2.0)return false;
        if(step<0)return true; // Ignore a stale pose as well as its timestamp.
        double before=elapsed;
        elapsed=(clientTime-origin)-lead;

        // IEngineTool::ClientTime is a float. The difference of two absolute
        // timestamps can be just short of the intended frame boundary. Never
        // allow the tolerance to advance an entire frame on long-running maps.
        double magnitude=std::fabs(clientTime)+std::fabs(origin)+1.0;
        double tolerance=magnitude*5.9604644775390625e-8; // half FLT_EPSILON
        if(tolerance>0.25/rate)tolerance=0.25/rate;
        auto ratio=[&](double time){
            return step>0 && time<elapsed?float(time<=before?0:(time-before)/step):1.f;
        };
        // An emitter may already have live particles when recording starts.
        // Keep its preceding motion without extending the take or camera.
        while(warm<0 && warm/rate<=elapsed+tolerance){
            preRoll(warm,ratio(warm/rate));++warm;
        }
        while(count<=0 || next<count){
            double time=next/rate;
            if(time>elapsed+tolerance)break;
            CameraPose sample=pose;
            if(time<elapsed && step>0){
                sample=time<=before?previous:interpolate(previous,pose,(time-before)/step);
            }
            float blend=ratio(time);
            if(next==INT_MAX || !valid(sample) || !sink(next,sample,blend))return false;
            ++next;
        }
        last=clientTime;
        previous=pose;
        done=count>0 && next==count && elapsed+tolerance>=count/rate+tail;
        return true;
    }

private:
    double rate=0,origin=0,last=0,lead=0,tail=0;
    int count=0;
    bool started=false;
    CameraPose previous={};

    static bool valid(const CameraPose &p){
        return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
            std::isfinite(p.pitch) && std::isfinite(p.yaw) && std::isfinite(p.roll) &&
            p.fov>0 && p.fov<180 && std::isfinite(p.focus);
    }
    static CameraPose interpolate(const CameraPose &a,const CameraPose &b,double u){
        auto mix=[u](float x,float y){return float((1.0-u)*x+u*y);};
        // mathlib's QAngle specialization takes the short quaternion arc,
        // including when the rendered yaw crosses the +/-180 degree seam.
        QAngle angles=Lerp<QAngle>(float(u),QAngle(a.pitch,a.yaw,a.roll),QAngle(b.pitch,b.yaw,b.roll));
        return {mix(a.x,b.x),mix(a.y,b.y),mix(a.z,b.z),angles.x,angles.y,angles.z,
                mix(a.fov,b.fov),mix(a.focus,b.focus)};
    }
};
