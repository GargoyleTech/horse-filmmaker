// Qt and the engine use different allocators. Lease the entire backing
// store on the engine thread and refill the canvas from the returned slot.
struct ExportImageStorage {
    std::vector<unsigned char> bgr;
    std::vector<float> rgb,depth,passes;
};
void QtFreeImageBuffers(void *cookie){delete static_cast<ExportImageStorage*>(cookie);}
bool QtSwapImageBuffers(void **cookie,const unsigned char *bytes,const float *rgb,const float *z,
                        const float *passes,int w,int h,unsigned mask){
    const size_t n=size_t(w)*h;
    const bool pending=(bytes && bytes==canvas.pendingPixels.data()) || (rgb && rgb==canvas.pendingFloats.rgb.data()) || (z && z==canvas.pendingFloats.depth.data());
    auto &out=pending?canvas.pendingFloats:canvas.floats;
    auto &pixels=pending?canvas.pendingPixels:canvas.pixels;
    // Combined stereo frames can come from the UI's own scratch buffers.
    if((bytes && (pixels.data()!=bytes || pixels.size()!=n*3)) ||
       (rgb && (out.rgb.data()!=rgb || out.rgb.size()!=n*3)) ||
       (z && (out.depth.data()!=z || out.depth.size()!=n)) ||
       (passes && (out.passes.data()!=passes || out.passes.size()!=n*Exr::channels(mask))))return false;
    try{
        if(!*cookie)*cookie=new ExportImageStorage;
        auto &storage=*static_cast<ExportImageStorage*>(*cookie);
        if(bytes)storage.bgr.resize(n*3);
        if(rgb)storage.rgb.resize(n*3);
        if(z)storage.depth.resize(n);
        if(passes)storage.passes.resize(out.passes.size());
        if(bytes)storage.bgr.swap(pixels);
        if(rgb)storage.rgb.swap(out.rgb);
        if(z)storage.depth.swap(out.depth);
        if(passes)storage.passes.swap(out.passes);
        return true;
    }catch(const std::bad_alloc &){return false;}
}
