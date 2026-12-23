// Included after progressive.inl. dstX/dstY are top-left output pixels.
// Copy from (bleed,bleed) into (dstX,dstY), clipping the copy to the
// remaining poster extent. Even a partial tile renders the full buffer.
struct PosterTile {
    int posterWidth,posterHeight,dstX,dstY,bleed;
};

static bool SetupPosterView(CViewSetup &view,const PosterTile &tile,
                            const matrix3x4_t &world,CDmeCamera *camera,
                            const FrameSampling &sampling) {
    const int w=view.width,h=view.height;
    const int W=tile.posterWidth,H=tile.posterHeight,b=tile.bleed;
    if(!camera || W<=0 || H<=0 || w<=0 || h<=0 || b<0 ||
       b>(w-1)/2 || b>(h-1)/2 || tile.dstX<0 || tile.dstX>=W ||
       tile.dstY<0 || tile.dstY>=H || !(view.fov>0 && view.fov<180) ||
       !(view.m_flAspectRatio>0))return false;

    // CMovieDoc::SetupPosterSampleView keeps vertical coverage for narrower
    // posters and horizontal coverage for wider ones. Use the unpadded
    // camera aspect supplied by capture.inl, independent of the overlap.
    const float aspect=float(W)/H;
    float halfWidth=tanf(DEG2RAD(view.fov)*.5f);
    if(aspect<view.m_flAspectRatio) {
        halfWidth*=aspect/view.m_flAspectRatio;
        view.fov=RAD2DEG(2*atanf(halfWidth));
    }
    view.fovViewmodel=view.fov;
    view.m_flAspectRatio=aspect;

    // Apply lens displacement once, in full-poster coordinates. The AA
    // offset is a fraction of an output pixel, never a fraction of a tile.
    view.m_bOffCenter=false;
    if(sampling.rendering) {
        view.width=W;view.height=H;
        sampling.skew(view,world,camera,halfWidth);
        view.width=w;view.height=h;
    }
    const double dx=view.m_bOffCenter?view.m_flOffCenterLeft:0;
    const double dy=view.m_bOffCenter?view.m_flOffCenterBottom:0;
    const double x=double(tile.dstX)-b,y=double(tile.dstY)-b;

    // MatrixBuildPerspectiveOffCenterX takes bottom-up normalized edge
    // coordinates. Extending the ray interval directly is equivalent to
    // padding the full film gate then scaling each tile into that gate.
    // Do not clamp outside [0,1] or the edge tile will be stretched.
    view.m_bRenderToSubrectOfLargerScreen=true;
    view.m_bOffCenter=true;
    view.m_flOffCenterLeft  =float(dx+x/W);
    view.m_flOffCenterRight =float(dx+(x+w)/W);
    view.m_flOffCenterBottom=float(dy+(H-y-h)/H);
    view.m_flOffCenterTop   =float(dy+(H-y)/H);
    return view.m_flOffCenterLeft<view.m_flOffCenterRight &&
           view.m_flOffCenterBottom<view.m_flOffCenterTop;
}
