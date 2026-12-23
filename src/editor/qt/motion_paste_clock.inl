// CPastePresetOperation::Redo (0x270c90) aligns clipboard samples in
// movie time. Only Alt-retimes move those samples after the initial paste.
// A retime belongs to the operations already present when it was made.
bool QtMotionShotTick(const QtLog&,int,bool,int&);
bool QtMotionLayerTick(const QtLog&,int,int&);
namespace Floating {
struct Timing {
    int from[4]={},to[4]={},shift=0;
};
using Timings=QVector<Timing>;
static const Timings *replaying=nullptr;
static int anchor(const MotionRange &r,int head){
    if(r.ticks[0]==-INT_MAX)return -INT_MAX;
    qint64 t=r.ticks[0]+(r.relative?qRound64(head*10000./s.fps):0);
    return t<=-INT_MAX || t>=INT_MAX?INT_MIN:int(t);
}
struct PasteClock {
    // Unk_263be0 omits infinite pairs and opens coincident falloffs
    // outward by a single movie tick before clip-stack conversion.
    QVector<int> from,to;
    static bool edges(const QtLog &log,const int *src,QVector<int> &dst){
        for(int i=0;i<4;++i){
            int t=src[i],shot;
            if(t==-INT_MAX || t==INT_MAX)continue;
            if(!i && t==src[1])--t;
            if(i==3 && t==src[2])++t;
            if(!QtMotionShotTick(log,t,false,shot))return false;
            dst.append(shot);
        }
        return true;
    }
    // Unk_00263070 translates the tails and interpolates at interior ticks.
    static bool map(int &t,const QVector<int> &a,const QVector<int> &b){
        if(a.isEmpty())return true;
        qint64 mapped;
        if(t<=a.first())mapped=qint64(t)-a.first()+b.first();
        else if(t>=a.last())mapped=qint64(t)-a.last()+b.last();
        else{
            auto j=std::upper_bound(a.cbegin(),a.cend(),t)-a.cbegin();
            float f=float(qint64(t)-a[j-1])/float(qint64(a[j])-a[j-1]);
            mapped=qint64(b[j-1])+qint64(std::floor(float(qint64(b[j])-b[j-1])*f+.5f));
        }
        if(mapped<=-INT_MAX || mapped>=INT_MAX)return false;
        t=int(mapped);return true;
    }
    bool prepare(const QtLog &log,QVector<int> &grid,int &budget){
        if(!replaying)return true;
        // Unk_26d4f0 walks back through prior edits, composing the knots
        // before mapping any samples. Rounding each sample at every step
        // would introduce drift after repeated stretch/compress gestures.
        for(auto it=replaying->crbegin();it!=replaying->crend();++it){
            QVector<int> a,b;
            if(!edges(log,it->from,a) || !edges(log,it->to,b) || a.size()!=b.size())return false;
            if(a.isEmpty()){
                int delta;
                if(!QtMotionShotTick(log,it->shift,true,delta))return false;
                if(from.isEmpty()){from.append(0);to.append(delta);}
                else for(auto &tick:from){
                    auto earlier=qint64(tick)-delta;
                    if(earlier<=-INT_MAX || earlier>=INT_MAX)return false;
                    tick=int(earlier);
                }
                continue;
            }
            QVector<int> x=from,y=b;
            for(int &t:x)if(!map(t,b,a))return false;
            for(int &t:y)if(!map(t,from,to))return false;
            x+=a;y+=to;
            std::sort(x.begin(),x.end());std::sort(y.begin(),y.end());
            from.clear();to.clear();
            for(int i=0;i<x.size();++i){
                if(i && x[i]==x[i-1] && y[i]==y[i-1])continue;
                from.append(x[i]);to.append(y[i]);
            }
        }
        for(int t:to){
            int tick;
            if(!QtMotionLayerTick(log,t,tick) || --budget<0)return false;
            grid.append(tick);
        }
        return true;
    }
    bool layer(const QtLog &log,int shot,int &tick)const{
        return map(shot,from,to) && QtMotionLayerTick(log,shot,tick);
    }
};
}
