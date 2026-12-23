// CMovieDoc::SetupStereoOffcenterView (tools/ifm/document/moviedoc.cpp).
// Call once on a fresh center sample, after any tiled projection and lens
// jitter. Eye 1 is left, eye 2 is right. Both share the camera orientation.
static bool SetupStereoEye(CViewSetup &view,CDmeCamera *camera,int eye) {
    if(eye==0)return true;
    if(!camera || (eye!=1 && eye!=2) || view.m_bOrtho ||
       !(view.fov>0 && view.fov<180) || !view.angles.IsValid())return false;

    const float shift=camera->GetEyeSeparation()*(eye==1?.5f:-.5f);
    if(shift==0)return true;
    const float distance=camera->GetZeroParallaxDistance();
    if(!IsFinite(shift) || !IsFinite(distance) || !(distance>0))return false;

    // The effective horizontal FOV already includes the 4:3 camera
    // conversion, poster aspect adjustment and any work-camera override.
    // Off-center coordinates refer to the full gate even on a narrow tile.
    const float gateWidth=2.f*tanf(DEG2RAD(.5f*view.fov))*distance;
    if(!IsFinite(gateWidth) || !(gateWidth>0))return false;
    const float offset=shift/gateWidth;
    const float left=(view.m_bOffCenter?view.m_flOffCenterLeft:0.f)+offset;
    const float right=(view.m_bOffCenter?view.m_flOffCenterRight:1.f)+offset;
    if(!IsFinite(left) || !IsFinite(right) || !(left<right))return false;

    // AngleVectors gives the negative of column 1 of the camera transform.
    // Translate left and shift the gate right to meet at the zero-parallax plane.
    Vector axis;
    AngleVectors(view.angles,nullptr,&axis,nullptr);
    VectorNormalize(axis);
    const Vector origin=view.origin-axis*shift;
    if(!origin.IsValid())return false;
    view.origin=origin;
    if(!view.m_bOffCenter) {
        view.m_flOffCenterBottom=0;
        view.m_flOffCenterTop=1;
    }
    view.m_flOffCenterLeft=left;
    view.m_flOffCenterRight=right;
    view.m_bOffCenter=true;
    return true;
}
