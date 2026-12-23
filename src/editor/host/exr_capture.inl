// A single sharp geometry sample near the shutter center keeps all four
// utility layers registered without accumulating blurred unit vectors.
// Do this before the beauty draw: the scratch color target is free here.
static bool CaptureExrGeometry(IEngineTool *engine,IMatRenderContext *ctx,FilmResolve &film,
        CViewSetup view,const matrix3x4_t &world,CDmeCamera *camera,int eye){
    auto &out=canvas.floats;
    if(!film.floatOutput() || !film.aoReady)return false;
    if(!SetupPosterView(view,canvas.tile,world,camera,FrameSampling{}))return false;
    if(eye && !SetupStereoEye(view,camera,eye))return false;
    engine->SetMainView(view.origin,view.angles);
    auto read=[&](ITexture *tex,float *dst,int count){
        return out.read(ctx,tex,view.width,view.height,canvas.width,canvas.height,canvas.tile,
                        canvas.strideX,canvas.strideY,canvas.scale,dst,count);
    };
    if(auto albedo=out.layer(Exr::Albedo)){
        // Use the first deferred G-buffer output. The world-normal view
        // excludes the main view's light shafts and postprocessing.
        auto preview=g_pCVar->FindVar("mat_lpreview_mode");
        if(!preview)return false;
        const int previous=preview->GetInt();
        auto flat=view;
        flat.m_bDrawWorldNormal=true;flat.m_bCullFrontFaces=false;
        auto tone=ctx->GetToneMappingScaleLinear();
        ctx->PushRenderTargetAndViewport(film.sample,0,0,view.width,view.height);
        ctx->SetToneMappingScaleLinear(Vector(1,1,1));
        preview->SetValue(ENABLE_FIXED_LIGHTING_OUTPUTMRTS_FOR_DEFERRED_LIGHTING);
        engine->RenderView(flat,VIEW_CLEAR_COLOR|VIEW_CLEAR_DEPTH|VIEW_CLEAR_STENCIL,0);
        preview->SetValue(previous);
        ctx->PopRenderTargetAndViewport();
        ctx->SetToneMappingScaleLinear(tone);
        if(!out.queue(ctx,film.sample,view.width,view.height,FloatFrame::Albedo) && !read(film.sample,albedo,3))return false;
    }
    auto normal=out.layer(Exr::Normal),depth=out.layer(Exr::LinearDepth);
    if(auto ao=out.layer(Exr::AO)){
        ctx->PushRenderTargetAndViewport(film.sample,0,0,view.width,view.height);
        film.occlude(engine,ctx,view,camera,0,1,true);
        ctx->PopRenderTargetAndViewport();
        if(!out.queue(ctx,film.sample,view.width,view.height,FloatFrame::AO) && !read(film.sample,ao,1))return false;
    }else if(normal || depth)film.normalView(engine,ctx,view);
    if(!normal && !depth)return true;
    if(out.queue(ctx,film.normals,view.width,view.height,FloatFrame::Normals,view.zFar))return true;
    if(!out.readSurface(ctx,film.normals,view.width,view.height))return false;
    const int step=canvas.scale,bleed=canvas.tile.bleed;
    int ox=canvas.tile.dstX/step,oy=canvas.tile.dstY/step;
    const int w=MIN(canvas.width-ox,canvas.strideX/step),h=MIN(canvas.height-oy,canvas.strideY/step);
    if(w<=0 || h<=0 || w*step+bleed>view.width || h*step+bleed>view.height)return false;
    // The AO normal buffer stores signed world normals and forward
    // distance divided by zFar. Read both from the same surface sample.
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        auto p=out.rgba.data()+4*(size_t(y*step+bleed+step/2)*view.width+x*step+bleed+step/2);
        size_t n=size_t(oy+y)*canvas.width+ox+x;
        if(!FloatFrame::normalPixel(p,normal,depth,n,view.zFar))return false;
    }
    return true;
}
