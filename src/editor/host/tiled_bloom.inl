// When the full GPU set will not fit, gather the linear tile interiors
// before bloom. Mirror sfm_shape, sfm_blur and sfm_integercombine on a
// single half-size image. All sample locations are relative to the film.
struct TiledBloom {
    static constexpr int radius=17;
    std::vector<float> linear,half,row;
    bool attempted=false,active=false;
    float amount=0;

    void prepare(int w,int h,bool floatColor){
        linear.resize(floatColor?0:size_t(w)*h*3);
        half.resize(size_t(w/2)*(h/2)*3);
        row.resize(size_t(MAX(w,h)/2)*3);
        active=true;
    }

    // Use one temporary scanline for either axis, with clamp addressing
    // only at the bounds of the complete image.
    void blur(float *base,int count,int step,const float *weights){
        for(int i=0;i<count;++i){
            const float *pixel=base+i*step;
            for(int c=0;c<3;++c)row[3*i+c]=pixel[c]*weights[0];
            for(int tap=1;tap<=radius;++tap){
                const float *left=base+MAX(i-tap,0)*step;
                const float *right=base+MIN(i+tap,count-1)*step;
                for(int c=0;c<3;++c)row[3*i+c]+=(left[c]+right[c])*weights[tap];
            }
        }
        for(int i=0;i<count;++i)memcpy(base+i*step,row.data()+3*i,3*sizeof(float));
    }

    void filter(int w,int h,float width){
        if(!(width>.001f))return;
        const float sigma=width*.5f;
        float weights[radius+1]={1.f},total=1.f;
        for(int i=1;i<=radius;++i){
            weights[i]=expf(-float(i*i)/(2*sigma*sigma));
            total+=2*weights[i];
        }
        for(auto &weight:weights)weight/=total;
        for(int y=0;y<h;++y)blur(half.data()+3*w*y,w,3,weights);
        for(int x=0;x<w;++x)blur(half.data()+3*x,h,3*w,weights);
    }

    struct Axis {
        int lo,hi;
        float t;
        Axis(int i,int size){
            const float p=MAX(0.f,(i+.5f)*(size/2)/size-.5f);
            lo=int(p);
            hi=MIN(lo+1,size/2-1);
            t=p-lo;
        }
    };

    bool finish(int width,int height,float spread,
                std::vector<unsigned char> &pixels,std::vector<float> &rgb){
        float *source=rgb.empty()?linear.data():rgb.data();
        const int w=width/2,h=height/2;
        for(int y=0;y<h;++y){
            const int sy=(2*y+1)*height/(2*h);
            for(int x=0;x<w;++x){
                const int sx=(2*x+1)*width/(2*w);
                const float *p=source+3*(sy*width+sx);
                float l=clamp(.30f*p[0]+.59f*p[1]+.11f*p[2],0.f,1.f);
                l*=l;
                for(int c=0;c<3;++c)half[3*(y*w+x)+c]=MAX(0.f,p[c]*l*l);
            }
        }
        filter(w,h,spread);
        for(int y=0;y<height;++y){
            const Axis v(y,height);
            for(int x=0;x<width;++x){
                const Axis u(x,width);
                const int index=3*(y*width+x);
                for(int c=0;c<3;++c){
                    auto sample=[&](int r){
                        const float *line=half.data()+3*w*r+c;
                        return (1-u.t)*line[3*u.lo]+u.t*line[3*u.hi];
                    };
                    const float glow=(1-v.t)*sample(v.lo)+v.t*sample(v.hi);
                    const float value=source[index+c]+amount*glow;
                    const float display=value<=.0031308f?12.92f*value:1.055f*powf(value,1.f/2.4f)-.055f;
                    if(!IsFinite(display))return false;
                    if(rgb.empty())pixels[index+2-c]=static_cast<unsigned char>(clamp(display,0.f,1.f)*255+.5f);
                    else rgb[index+c]=display;
                }
            }
        }
        return true;
    }
};
