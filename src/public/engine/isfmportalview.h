#pragma once
class IMatRenderContext;
class IClientEntity;
class Vector;
class QAngle;
struct model_t;
#define SFM_PORTAL_VIEW_VERSION "SfmPortalView001"

// Additional view state for recursive draws. Keep IShadowMgr's derived
// interfaces and the legacy IMatRenderContext vtable binary compatible.
class ISfmPortalView
{
public:
    virtual void DrawBrushModelEx(IClientEntity *,model_t *,const Vector &,const QAngle &,int) = 0;
    virtual void PushScissorRect(IMatRenderContext *, int, int, int, int) = 0;
    virtual void PopScissorRect(IMatRenderContext *) = 0;
    virtual void PushFlashlightScissorBounds() = 0;
    virtual void PopFlashlightScissorBounds() = 0;
};
#ifdef CLIENT_DLL
extern ISfmPortalView *g_SfmPortalView;
#endif
