namespace RenderProfile {
// Sample a prime stride to cover different lens positions and final resolves.
// The edge timestamps include device idle gaps between commands.
struct GpuSample {
    using Timer=int (*)(unsigned,double *);
    inline static Timer timer=nullptr;
    inline static unsigned index=0;
    inline static bool disabled=false;
    bool active=false;
    static void poll(){
        double result[3];
        for(int rc;(rc=timer(4,result))!=0;){
            if(rc<0){add(GpuDropped);continue;}
            add(GpuAO,1,result[0]);add(GpuView,1,result[1]);add(GpuResolve,1,result[2]);
        }
    }
    static void stop(){
        if(timer){
            poll();
            timer(5,nullptr);
            auto pending=counters[GpuSubmitted].calls-counters[GpuView].calls-counters[GpuDropped].calls;
            if(pending)add(GpuDropped,pending);
        }
        timer=nullptr;index=0;disabled=false;
    }
    void unavailable(){
        active=false;disabled=true;
        add(GpuUnsupported);
    }
    explicit GpuSample(bool eligible){
        if(!eligible || !details() || disabled || (index++%37))return;
        if(!timer)timer=reinterpret_cast<Timer>(GetProcAddress(GetModuleHandleW(L"shaderapidx9.dll"),"SFMFilmGpuTimer"));
        if(!timer){unavailable();return;}
        poll();
        int rc=timer(0,nullptr);
        if(rc<0)unavailable();
        active=rc>0;
    }
    void mark(unsigned boundary){
        if(!active)return;
        if(timer(boundary,nullptr)<0)unavailable();
        else if(boundary==3){active=false;add(GpuSubmitted);}
    }
};
}
