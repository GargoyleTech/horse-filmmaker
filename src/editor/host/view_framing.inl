// The projection of an interactive viewport image. Included after
// progressive.inl and tile_view.inl.
//
// Every culling frustum in the engine is built from the field of view and the
// aspect ratio alone and ignores off-center extents. Widening the extents past
// [0,1] at the camera's own field of view would therefore drop world, models,
// lights and shadows outside the camera frame. Describe the whole image with
// the field of view instead and place the camera frame inside it.
static bool SetupFramedView(CViewSetup &view,const ViewFraming &framing,const matrix3x4_t &world,
                            CDmeCamera *camera,const FrameSampling &sampling,float tanHalfFOV){
    const auto &gate=framing.gate;
    if(framing.width<1 || framing.height<1 || gate.width<1 || gate.height<1)return false;
    // The lens samples belong to the camera: its frame sets the size of the
    // aperture's focal plane, and one antialiasing pixel is one gate pixel.
    if(sampling.rendering){
        view.width=gate.width;view.height=gate.height;
        sampling.skew(view,world,camera,tanHalfFOV);
        view.width=framing.width;view.height=framing.height;
    }
    if(framing.cropped())return true;
    const float scaleX=float(framing.width)/gate.width,scaleY=float(framing.height)/gate.height;
    const float halfWidth=tanHalfFOV*scaleX;
    // CalcFovY rejects angles over 179 degrees. A wide lens in a narrow
    // viewport can pass that, so cover the rest with the extents.
    const float limit=tanf(DEG2RAD(89.f));
    const float base=MIN(halfWidth,limit),spread=halfWidth/base;
    view.m_flAspectRatio*=scaleX/scaleY;
    view.fov=view.fovViewmodel=RAD2DEG(2*atanf(base));
    const float shiftX=view.m_bOffCenter?view.m_flOffCenterLeft/scaleX:0;
    const float shiftY=view.m_bOffCenter?view.m_flOffCenterBottom/scaleY:0;
    // The gate is centred, so the image is symmetric about the lens axis.
    const float low=.5f-.5f*spread,high=.5f+.5f*spread;
    view.m_bOffCenter=shiftX || shiftY || spread>1;
    view.m_flOffCenterLeft=low+shiftX*spread;view.m_flOffCenterRight=high+shiftX*spread;
    view.m_flOffCenterBottom=low+shiftY*spread;view.m_flOffCenterTop=high+shiftY*spread;
    return true;
}
