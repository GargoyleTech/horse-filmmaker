#pragma once
#include <algorithm>
#include <cmath>

// Cubic Bezier in normalized segment time. m0 and m1 are the value
// derivatives with respect to time, not the Bezier parameter.
namespace GraphBezier {
constexpr double normal=1./3.;
struct Curve {
    double m0,m1,w0=normal,w1=normal;
    double parameter(double x)const{
        if(w0==normal && w1==normal)return x;
        double lo=0,hi=1,t=x;
        for(int i=0;i<28;++i){
            double s=1-t;
            double error=t*(t*(3-2*t)+3*s*(s*w0-t*w1))-x;
            if(std::abs(error)<1e-12)break;
            if(error>0)hi=t;else lo=t;
            double d=3*(s*s*w0+2*t*s*(1-w0-w1)+t*t*w1);
            double next=t-error/d;
            t=(next>lo && next<hi)?next:(lo+hi)*.5;
        }
        return t;
    }
    double value(double x,double delta)const{
        double t=parameter(x);
        return delta*t*t*(3-2*t)+3*t*(1-t)*((1-t)*m0*w0-t*m1*w1);
    }
};
struct Point {double x,y;};
// DMX logs store samples, so recover handles by fitting playback values.
// At any given pair of time weights the two vertical offsets are linear.
inline Curve fit(double delta,const Point *p,int count){
    Curve best{delta,delta};
    if(count<2)return best;
    double scale=std::abs(delta);
    for(int i=0;i<count;++i)scale=std::max(scale,std::abs(p[i].y));
    if(!scale)return best;
    double error=1.e300;
    auto trial=[&](double w0,double w1){
        Curve c{0,0,w0,w1};
        double xx=0,xy=0,yy=0,xv=0,yv=0;
        for(int i=0;i<count;++i){
            double t=c.parameter(p[i].x),s=1-t;
            double x=3*s*s*t,y=-3*t*t*s,v=p[i].y-delta*t*t*(3-2*t);
            xx+=x*x;xy+=x*y;yy+=y*y;xv+=x*v;yv+=y*v;
        }
        double det=xx*yy-xy*xy;
        if(det<=1.e-14)return 1.e300;
        c.m0=(yy*xv-xy*yv)/det/w0;
        c.m1=(xx*yv-xy*xv)/det/w1;
        double loss=0;
        for(int i=0;i<count;++i){
            double r=c.value(p[i].x,delta)-p[i].y;loss+=r*r;
        }
        if(loss<error){error=loss;best=c;}
        return loss;
    };
    trial(normal,normal);
    if(count<5 || error<=scale*scale*count*1.e-12)return best;
    Curve unweighted=best;
    // Bound the search and keep control times within the interval. Avoid
    // nearly vertical handles that amplify sample quantization on reload.
    auto bound=[](double w){return std::max(.04,std::min(.96,w));};
    // Search from several starting points. Some shapes have two very
    // different pairs of weights with similar mid-interval curvature.
    struct Vertex {double a,b,loss;};
    auto sample=[&](double a,double b){
        a=bound(a);b=bound(b);
        return Vertex{a,b,trial(a,b)};
    };
    for(double a:{normal,.85,.1})for(double b:{normal,.85,.1}){
        Vertex triangle[]={sample(a,b),sample(a+.09,b),sample(a,b+.09)};
        for(int step=0;step<64;++step){
            if(error<scale*scale*count*1.e-14)return best;
            std::sort(triangle,triangle+3,[](const Vertex &x,const Vertex &y){return x.loss<y.loss;});
            auto &x=triangle[0],&y=triangle[1],&z=triangle[2];
            double ma=(x.a+y.a)*.5,mb=(x.b+y.b)*.5;
            auto reflect=[&](double k){return sample(ma+k*(ma-z.a),mb+k*(mb-z.b));};
            auto r=reflect(1);
            if(r.loss<x.loss){
                auto e=reflect(2);z=e.loss<r.loss?e:r;
            }else if(r.loss<y.loss)z=r;
            else{
                if(r.loss<z.loss)z=r;
                auto c=reflect(-.5);
                if(c.loss<z.loss)z=c;
                else{
                    y=sample(ma,mb);
                    z=sample((x.a+z.a)*.5,(x.b+z.b)*.5);
                }
            }
        }
    }
    // Captured or hand-edited samples may have no cubic solution.
    // Do not infer extreme weights from noise or a step.
    return error<=scale*scale*count*1.e-7?best:unweighted;
}
}
