#include "tiled_bloom.inl"

// One target set per export, reused for every frame and stereo eye. A native
// frame is a full film gate with no overlap and no CPU stitching.
struct ExportCanvas {
    FilmResolve targets;
    bool planned=false,floatPipeline=false;
    PosterTile tile={};
    int width=0,height=0,bufferW=0,bufferH=0,strideX=0,strideY=0,scale=1;
    int number=0,count=0,eye=0;
    bool advance=false;
    std::vector<unsigned char> pixels,pendingPixels;
    FloatFrame floats,pendingFloats;
    TiledBloom bloom;

    void reset(){
        targets.release();
        planned=floatPipeline=false;
        advance=false;number=count=eye=0;
        std::vector<unsigned char>().swap(pixels);
        std::vector<unsigned char>().swap(pendingPixels);
        floats.release();pendingFloats.release();
        bloom={};
    }
    // sfm_blur_ps30 uses 17 taps on either side at half resolution.
    // Include the linear upsample footprint and align the halo to the
    // 32-pixel AO and shadow noise period, just like the interior stride.
    static constexpr int alignment=32;
    static constexpr int border=((2*TiledBloom::radius+2+alignment-1)/alignment)*alignment;
    bool direct()const{return targets.available(width,height);}

    const char *prepareTargets(IMaterialSystem *system){
        int cap=CommandLine()->ParmValue("-sfm_export_target_mb",-1);
#ifdef SFM_QT_EDITOR
        if(!CommandLine()->FindParm("-sfm_export_target_mb") && qtExportTargetMbOverride>=-1)
            cap=qtExportTargetMbOverride;
#endif
        if(cap==0)return "backbuffer requested";
        if(!filmResolve.ready || !g_pMaterialSystemHardwareConfig)return "GPU resolve unavailable";
        uint64_t budget=FilmResolve::memoryBudget();
        if(cap>0)budget=MIN(budget,uint64_t(cap)*1024*1024);
        const bool hdr=FilmResolve::floatPipeline();
        auto limit=[&](int w,int h){return FilmResolve::limit(w,h,budget);};
        int w=width,h=height;
        const char *reason=limit(w,h);
        if(reason){
            // Split the long axis until a padded view fits. Large posters
            // can still use most of the GPU instead of hundreds of views.
            int x=(w+alignment-1)/alignment,y=(h+alignment-1)/alignment;
            do{
                if(x==1 && y==1)return reason;
                if(x>=y)x=(x+1)/2;
                else y=(y+1)/2;
                w=x*alignment+2*border;
                h=y*alignment+2*border;
            }while(limit(w,h));
            if(uint64_t(w)*h<=uint64_t(filmResolve.width)*filmResolve.height)return reason;
        }
        system->Flush();
        // Never reduce the selected resolution to fit a second color target.
        const uint64_t dual=uint64_t(w)*h*(hdr?84:32)+uint64_t(w/2)*(h/2)*(hdr?32:16);
        bool pipeline=!reason && dual<=budget && !qtRequest.stereo && !qtRequest.floatColor && !qtRequest.depth &&
            qtRequest.exportStop>qtRequest.frame+1 && !CommandLine()->FindParm("-sfm_sync_readback") &&
            system->GetThreadMode()==MATERIAL_SINGLE_THREADED;
        // Two sets of independent lockable transfer surfaces. Never reduce
        // the render resolution to enable asynchronous image readback.
        const unsigned mask=qtRequest.exrPasses;
        int copies=int(qtRequest.floatColor)+int(qtRequest.depth || (mask&(Exr::bit(Exr::PreBloom)|Exr::bit(Exr::Bloom))))+
            int(!!(mask&Exr::bit(Exr::Albedo)))+int(!!(mask&Exr::bit(Exr::AO)))+
            int(!!(mask&(Exr::bit(Exr::Normal)|Exr::bit(Exr::LinearDepth))));
        const uint64_t staging=uint64_t(w)*h*32*copies;
        floatPipeline=hdr && copies && !reason && qtRequest.imageSequence && !qtRequest.stereo &&
            !CommandLine()->FindParm("-sfm_sync_readback") && system->GetThreadMode()==MATERIAL_SINGLE_THREADED &&
            dual+staging<=budget && staging<=512ull*1024*1024;
        // Half floats hold a single sample of a byte frame well enough. The
        // Direct3D 11 renderer sums the samples in full precision.
        const auto line=CommandLine();
        const bool half=line->FindParm("-sfm_half_hdr") ||
            (line->FindParm("-dx11") && !line->FindParm("-dx9") && !line->FindParm("-sfm_full_hdr"));
        bool halfColor=hdr && !reason && !qtRequest.floatColor && !qtRequest.depth && half;
        bool asyncCopy=pipeline && dual+uint64_t(w)*h*4<=budget;
        FilmTargetOptions options;
        options.exporting=true;options.pipeline=pipeline;
        options.halfColor=halfColor;options.asyncCopy=asyncCopy;
        options.nativePasses=hdr && !reason && !qtRequest.floatColor && !qtRequest.depth && !qtRequest.exrPasses &&
            dual+FilmResolve::nativeBytes(w,h,halfColor)<=budget && !CommandLine()->FindParm("-sfm_material_passes") && system->GetThreadMode()==MATERIAL_SINGLE_THREADED;
        if(!targets.init(system,"Canvas",w,h,options))return "exact targets unavailable";
        if(auto log=fopen("sfm-movie.log","a")){
            fprintf(log,"[SFM canvas] double buffered color=%d async=%d half color=%d progressive AO=%d renderer passes=%d\n",
                int(targets.previousOutput!=nullptr),int(targets.queueColor!=nullptr),int(halfColor),int(targets.progressiveAO),int(targets.native!=nullptr));
            fclose(log);
        }
        return reason;
    }
    void prepareBloom(bool floatColor){
        bloom.active=false;
        if(count<=1 || !(refinement.bloom>0) || !(targets.ready?targets:filmResolve).floatOutput())return;
        // Make a single memory decision for the job, including both eyes.
        if(bloom.attempted){bloom.active=!bloom.half.empty();return;}
        bloom.attempted=true;
        // Keep the bounded GPU kernel and its overlap when host memory is
        // tight. Float color already owns a full-size RGB buffer we can reuse.
        MEMORYSTATUSEX memory={sizeof(memory)};
        const size_t frame=size_t(width)*height;
        const size_t staging=size_t(bufferW)*bufferH*4;
        const size_t extra=frame*(floatColor?3:15)+(floats.rgba.empty()?staging*sizeof(float):0);
        if(GlobalMemoryStatusEx(&memory) && extra>MIN(memory.ullAvailPhys,memory.ullAvailPageFile)/2)return;
        try{
            floats.rgba.resize(staging);
            bloom.prepare(width,height,floatColor);
        }catch(const std::bad_alloc &){
            bloom={};
            bloom.attempted=true;
        }
    }
    bool begin(IMaterialSystem *system,const EditorRequest &request,bool camera){
        if(!system)return false;
        int hostW,hostH;
        system->GetBackBufferDimensions(hostW,hostH);
        if(hostW<1 || hostH<1 || hostW>16384 || hostH>16384)return false;
        const bool implicit=!request.outputWidth && !request.outputHeight;
        const int w=implicit?hostW:request.outputWidth,h=implicit?hostH:request.outputHeight;
        if(w<16 || h<16 || w>(request.poster?QtPosterMaxWidth:16384) ||
           h>(request.poster?QtPosterMaxHeight:16384))return false;
        if(w!=width || h!=height)reset();
        advance=false;number=count=eye=0;
        width=w;height=h;
        eye=request.stereo?1:0;
        const bool preparing=camera && !planned;
        const char *reason=nullptr;
        if(preparing){
            reason=prepareTargets(system);
            planned=true;
        }
        bufferW=targets.ready?targets.width:hostW;
        bufferH=targets.ready?targets.height:hostH;
        const bool tiled=camera && (width>bufferW || height>bufferH);
        // Preserve integer supersampling on the legacy buffer fallback.
        scale=tiled || !camera?1:MIN(bufferW/width,bufferH/height);
        tile={width*scale,height*scale,0,0,tiled?border:0};
        strideX=tiled?((bufferW-2*border)/alignment)*alignment:bufferW;
        strideY=tiled?((bufferH-2*border)/alignment)*alignment:bufferH;
        if(strideX<1 || strideY<1)return false;
        count=camera?((tile.posterWidth+strideX-1)/strideX)*((tile.posterHeight+strideY-1)/strideY):1;
        try{
            pixels.resize(request.floatColor?0:size_t(width)*height*3);
            floats.async=camera && floatPipeline && direct();
            floats.begin(request,width,height,bufferW,bufferH,camera);
        }
        catch(const std::bad_alloc &){reset();return false;}
        prepareBloom(request.floatColor);
        if(preparing){
            if(auto log=fopen("sfm-movie.log","a")){
                fprintf(log,"[SFM canvas] %dx%d per eye, host %dx%d, target %dx%d, %d view(s), %s%s%s\n",
                        width,height,hostW,hostH,bufferW,bufferH,count,
                        reason?"fallback: ":"",reason?reason:"native offscreen",bloom.active?", shared bloom":"");
                fclose(log);
            }
        }
        return true;
    }
    void progress(int pass,int total)const{
        if(count)QtSampleProgress(((eye==2?count:0)+number)*total+pass,count*total*(eye?2:1));
        else QtSampleProgress(pass,total);
    }
    bool append(const SfmMovieFrame &frame,const unsigned char *src,int w,int h,int pass,int total){
        if(!count || w!=bufferW || h!=bufferH || number>=count)return false;
        progress(pass,total);
        if(pass<total)return true;
        if(IsBlackMovieFrame(frame)){
            // Clear every eye before overlays, including buffers reused from a camera frame.
            std::fill(pixels.begin(),pixels.end(),0);
            std::fill(floats.rgb.begin(),floats.rgb.end(),0.f);
            std::fill(floats.depth.begin(),floats.depth.end(),0.f);
            std::fill(floats.passes.begin(),floats.passes.end(),0.f);
        }else if(!direct()){
            const int dx=tile.dstX,dy=tile.dstY;
            int cols=MIN(tile.posterWidth-dx,strideX),rows=MIN(tile.posterHeight-dy,strideY);
            if(cols<1 || rows<1 || cols+tile.bleed>w || rows+tile.bleed>h)return false;
            if(bloom.active){
                // Copy sharp RGB and pre-bloom depth from one accumulation read.
                auto &rgb=floats.rgb.empty()?bloom.linear:floats.rgb;
                for(int y=0;y<rows;++y){
                    auto p=floats.rgba.data()+4*(size_t(y+tile.bleed)*w+tile.bleed);
                    size_t dst=size_t(y+dy)*width+dx;
                    for(int x=0;x<cols;++x,p+=4,++dst){
                        if(!IsFinite(p[0]) || !IsFinite(p[1]) || !IsFinite(p[2]))return false;
                        memcpy(rgb.data()+3*dst,p,3*sizeof(float));
                        if(!floats.depth.empty()){
                            if(!IsFinite(p[3]))return false;
                            floats.depth[dst]=p[3];
                        }
                    }
                }
            }else if(pixels.empty()){
                // Float color bypasses the display buffer entirely.
            }else if(scale==1){
                for(int y=0;y<rows;++y)
                    memcpy(&pixels[3*(size_t(y+dy)*width+dx)],src+3*(size_t(y+tile.bleed)*w+tile.bleed),3*cols);
            }else{
                const int area=scale*scale;
                for(int y=0;y<height;++y)for(int x=0;x<width;++x){
                    int sum[3]={};
                    for(int j=0;j<scale;++j){
                        auto p=src+3*((size_t(y)*scale+j)*w+x*scale);
                        for(int i=0;i<scale;++i,p+=3)for(int c=0;c<3;++c)sum[c]+=p[c];
                    }
                    for(int c=0;c<3;++c)pixels[3*(size_t(y)*width+x)+c]=static_cast<unsigned char>((sum[c]+area/2)/area);
                }
            }
            tile.dstX+=strideX;
            if(tile.dstX>=tile.posterWidth){tile.dstX=0;tile.dstY+=strideY;}
        }
        if(++number<count){advance=true;return true;}
        if(bloom.active && floats.sharp())
            std::copy(floats.rgb.begin(),floats.rgb.end(),floats.sharp());
        if(bloom.active && !bloom.finish(width,height,refinement.bloomWidth,pixels,floats.rgb))
            return false;
        // Film overlays and FX tracks use whole-frame coordinates.
        floats.splitLighting();
        // Viewport FX clips move depth and every AOV with the beauty. The
        // layers follow whichever beauty is composited first, exactly once:
        // the float colour, or the 8-bit colour of a PNG/TGA + Depth export.
        MovieFxLayer aovs[Exr::Count+1];
        int aovCount=0;
        if(!floats.depth.empty())aovs[aovCount++]={floats.depth.data(),1};
        for(int i=0;i<Exr::Count;++i){
            if(i==Exr::Overlay)continue;
            if(auto p=floats.layer(i))aovs[aovCount++]={p,Exr::components(i)};
        }
        const bool floatBeauty=!floats.rgb.empty();
        if(floatBeauty && !RenderMovieOverlayFloat(frame,width,height,floats.rgb.data(),floats.layer(Exr::Overlay),aovs,aovCount))return false;
        if(!pixels.empty() && !RenderMovieOverlay(frame,width,height,pixels.data(),
                                                  floatBeauty?nullptr:aovs,floatBeauty?0:aovCount))return false;
        if(!eye && !floats.active())QtPresent(pixels.data(),CameraFraming(width,height,float(width)/height),frame.frame,false,count*total,count*total);
        else{
            QtExportEye(pixels.empty()?nullptr:pixels.data(),width,height,frame.frame,eye,
                        floats.rgb.empty()?nullptr:floats.rgb.data(),floats.depth.empty()?nullptr:floats.depth.data(),
                        floats.passes.empty()?nullptr:floats.passes.data());
            // Restart the same frame and shutter sequence for the other
            // eye. No playhead advance, movie append or second audio mix.
            if(eye==1){
                tile.dstX=tile.dstY=0;number=0;eye=2;advance=true;
            }
        }
        return true;
    }
};
static ExportCanvas canvas;
