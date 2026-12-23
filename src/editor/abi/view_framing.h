#pragma once
// How an interactive viewport image relates to its camera. The host renders
// it and the frontend draws it, so both use the same integer rectangles.
//
// The gate is the camera's own frame: what an export of the shot contains.
// The image is the picture around it. They are equal when a viewport crops to
// the camera, and the image is larger when a viewport is filled edge to edge.
// All sizes are physical pixels.
struct ViewGate {
    int x=0,y=0,width=0,height=0;
};
struct ViewFraming {
    int width=0,height=0;
    ViewGate gate;
    float aspect=0;     // Exact camera aspect. The gate rounds it to pixels.
    bool shared=false;  // Both viewports show this image.
    bool still=false;   // The answer to EditorRequest::stillWidth.
    bool cropped()const{return gate.width==width && gate.height==height;}
};
// One viewport's area. A hidden viewport has no size.
struct ViewSurface {
    int width=0,height=0;
    bool fill=false;
    bool visible()const{return width>0 && height>0;}
    bool operator==(const ViewSurface &o)const{return width==o.width && height==o.height && fill==o.fill;}
    bool operator!=(const ViewSurface &o)const{return !(*this==o);}
};
// A picture of the camera frame alone. The size need not match the aspect:
// a still stretches to the movie size like retail's ReadPixelsAndStretch.
inline ViewFraming CameraFraming(int width,int height,float aspect){
    ViewFraming f;
    f.width=f.gate.width=width;f.height=f.gate.height=height;f.aspect=aspect;
    return f;
}
// Rounds a side of the gate to the parity of the area it is centred in. The
// margins are then whole and equal, so the projection stays on a pixel centre
// line and the gate is the same picture whether or not the area is filled.
inline int GateSide(int area,double side){
    int n=int(side+.5);
    if(n>area)n=area;
    if((area-n)&1)n+=side>n && n<area?1:-1;
    const int least=area&1?1:2;
    return n<least?least:n;
}
inline ViewFraming FitCameraGate(int width,int height,float aspect,bool fill){
    auto f=CameraFraming(width,height,aspect);
    if(width<2 || height<2 || !(aspect>0))return f;
    if(double(width)>double(height)*aspect)f.gate.width=GateSide(width,double(height)*aspect);
    else f.gate.height=GateSide(height,double(width)/aspect);
    if(fill){
        f.gate.x=(width-f.gate.width)/2;f.gate.y=(height-f.gate.height)/2;
    }else{
        f.width=f.gate.width;f.height=f.gate.height;
    }
    return f;
}
// One image that covers two viewports of the same camera at the finer gate
// resolution of the two. Each viewport then draws the part it has room for.
inline ViewFraming JoinFraming(const ViewFraming &a,const ViewFraming &b){
    const bool first=a.gate.height>=b.gate.height;
    const ViewFraming &fine=first?a:b,&coarse=first?b:a;
    auto margin=[](int own,int other,int gate,int otherGate){
        const long long scaled=((long long)other*gate+otherGate-1)/otherGate;
        return scaled>own?int(scaled):own;
    };
    auto f=fine;
    f.gate.x=margin(fine.gate.x,coarse.gate.x,fine.gate.width,coarse.gate.width);
    f.gate.y=margin(fine.gate.y,coarse.gate.y,fine.gate.height,coarse.gate.height);
    f.width=fine.gate.width+2*f.gate.x;
    f.height=fine.gate.height+2*f.gate.y;
    return f;
}
