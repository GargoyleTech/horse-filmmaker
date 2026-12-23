// Diagnostic adapter only. Do not register this object as VEngineRenderView013:
// Branch-specific rendering behavior and structure semantics remain unverified.
struct SfmVisOverride013
{
    Vector origin;
    float areaPortalTolerance;
};
static_assert(sizeof(SfmVisOverride013) == 16, "SFM visibility override prefix");
static_assert(sizeof(WorldListLeafData_t) == 8, "SFM world-list leaf layout");
static_assert(sizeof(WorldListInfo_t) == 16, "SFM Win32 world-list header");
static_assert(sizeof(VisibleFogVolumeInfo_t) == 24, "SFM fog result layout");
static_assert(offsetof(WorldListInfo_t, m_bHasWater) == 8, "SFM world-list water flag");
static_assert(offsetof(WorldListInfo_t, m_pLeafDataList) == 12, "SFM world-list leaf pointer");
static_assert(offsetof(VisibleFogVolumeInfo_t, m_bEyeInFogVolume) == 8, "SFM fog eye flag");
static_assert(offsetof(VisibleFogVolumeInfo_t, m_flDistanceToWater) == 12, "SFM fog distance");
static_assert(offsetof(VisibleFogVolumeInfo_t, m_flWaterHeight) == 16, "SFM fog water height");
static_assert(offsetof(VisibleFogVolumeInfo_t, m_pFogVolumeMaterial) == 20, "SFM fog material");

// The stock engine and client use the 0xf4-byte Alien Swarm view layout.
// Keep its packed flags explicit: the later donor has a different tail.
struct SfmViewSetup013
{
    int x, y, width, height;
    bool ortho;
    float orthoLeft, orthoTop, orthoRight, orthoBottom;
    bool customViewMatrix;
    matrix3x4_t viewMatrix;
    float fov, fovViewmodel;
    Vector origin;
    QAngle angles;
    float zNear, zFar, zNearViewmodel, zFarViewmodel, aspectRatio;
    float nearBlurDepth, nearFocusDepth, farFocusDepth, farBlurDepth;
    float nearBlurRadius, farBlurRadius;
    int dofQuality, motionBlurMode;
    float shutterTime;
    Vector shutterOpenPosition;
    QAngle shutterOpenAngles;
    Vector shutterClosePosition;
    QAngle shutterCloseAngles;
    float offCenterTop, offCenterBottom, offCenterLeft, offCenterRight;
    unsigned char flags, flags2;
};
static_assert(sizeof(SfmViewSetup013) == 0xf4, "SFM view size");
static_assert(offsetof(SfmViewSetup013, customViewMatrix) == 0x24, "SFM custom view flag");
static_assert(offsetof(SfmViewSetup013, viewMatrix) == 0x28, "SFM custom view matrix");
static_assert(offsetof(SfmViewSetup013, fov) == 0x58, "SFM view fov");
static_assert(offsetof(SfmViewSetup013, aspectRatio) == 0x88, "SFM view aspect ratio");
static_assert(offsetof(SfmViewSetup013, offCenterTop) == 0xe0, "SFM off-center bounds");
static_assert(offsetof(SfmViewSetup013, flags) == 0xf0, "SFM view flags");

static CViewSetup SfmConvertView013(const SfmViewSetup013 &old)
{
    CViewSetup view;
    view.x = view.m_nUnscaledX = old.x;
    view.y = view.m_nUnscaledY = old.y;
    view.width = view.m_nUnscaledWidth = old.width;
    view.height = view.m_nUnscaledHeight = old.height;
    view.m_bOrtho = old.ortho;
    view.m_OrthoLeft = old.orthoLeft; view.m_OrthoTop = old.orthoTop;
    view.m_OrthoRight = old.orthoRight; view.m_OrthoBottom = old.orthoBottom;
    view.m_bCustomViewMatrix = old.customViewMatrix;
    view.m_matCustomViewMatrix = old.viewMatrix;
    view.m_bCustomProjMatrix = false;
    view.m_matCustomProjMatrix.Identity();
    view.m_pCSMVolumeCuller = nullptr;
    view.fov = old.fov; view.fovViewmodel = old.fovViewmodel;
    view.origin = old.origin; view.angles = old.angles;
    view.zNear = old.zNear; view.zFar = old.zFar;
    view.zNearViewmodel = old.zNearViewmodel; view.zFarViewmodel = old.zFarViewmodel;
    view.m_flAspectRatio = old.aspectRatio;
    view.m_flNearBlurDepth = old.nearBlurDepth; view.m_flNearFocusDepth = old.nearFocusDepth;
    view.m_flFarFocusDepth = old.farFocusDepth; view.m_flFarBlurDepth = old.farBlurDepth;
    view.m_flNearBlurRadius = old.nearBlurRadius; view.m_flFarBlurRadius = old.farBlurRadius;
    view.m_nDoFQuality = old.dofQuality;
    view.m_nMotionBlurMode = static_cast<MotionBlurMode_t>(old.motionBlurMode);
    view.m_flShutterTime = old.shutterTime;
    view.m_vShutterOpenPosition = old.shutterOpenPosition; view.m_shutterOpenAngles = old.shutterOpenAngles;
    view.m_vShutterClosePosition = old.shutterClosePosition; view.m_shutterCloseAngles = old.shutterCloseAngles;
    view.m_flOffCenterTop = old.offCenterTop; view.m_flOffCenterBottom = old.offCenterBottom;
    view.m_flOffCenterLeft = old.offCenterLeft; view.m_flOffCenterRight = old.offCenterRight;
    view.m_bOffCenter = (old.flags & 0x01) != 0;
    view.m_bRenderToSubrectOfLargerScreen = (old.flags & 0x02) != 0;
    view.m_bDoBloomAndToneMapping = (old.flags & 0x04) != 0;
    view.m_bDoDepthOfField = (old.flags & 0x08) != 0;
    view.m_bHDRTarget = (old.flags & 0x10) != 0;
    view.m_bDrawWorldNormal = (old.flags & 0x20) != 0;
    view.m_bCullFrontFaces = (old.flags & 0x40) != 0;
    view.m_bCacheFullSceneState = (old.flags & 0x80) != 0;
    view.m_bCSMView = false;
    // flags2 bit 0 requests flashlight depth translucents; this donor's view
    // has no equivalent, so this diagnostic cannot claim full equivalence.
    return view;
}

class SfmRenderView013Prefix
{
public:
    virtual void DrawBrushModel(IClientEntity *entity, model_t *model,
        const Vector &origin, const QAngle &angles, bool sort)
    { s_RenderView.DrawBrushModel(entity, model, origin, angles, sort); }
    virtual void DrawIdentityBrushModel(IWorldRenderList *list, model_t *model)
    { s_RenderView.DrawIdentityBrushModel(list, model); }
    virtual void TouchLight(dlight_t *light) { s_RenderView.TouchLight(light); }
    virtual void Draw3DDebugOverlays() { s_RenderView.Draw3DDebugOverlays(); }
    virtual void SetBlend(float blend) { s_RenderView.SetBlend(blend); }
    virtual float GetBlend() { return s_RenderView.GetBlend(); }
    virtual void SetColorModulation(const float *color) { s_RenderView.SetColorModulation(color); }
    virtual void GetColorModulation(float *color) { s_RenderView.GetColorModulation(color); }
    virtual void SceneBegin() { s_RenderView.SceneBegin(); }
    virtual void SceneEnd() { s_RenderView.SceneEnd(); }
    virtual void GetVisibleFogVolume(const Vector &eye, VisibleFogVolumeInfo_t *out)
    { s_RenderView.GetVisibleFogVolume(eye, nullptr, out); }
    virtual IWorldRenderList *CreateWorldList() { return s_RenderView.CreateWorldList(); }
    virtual void BuildWorldLists(IWorldRenderList *list, WorldListInfo_t *out,
        int leaf, const SfmVisOverride013 *vis, bool shadow, float *waterHeight)
    {
        // The later structure appends portal fields absent from SFM's 16-byte
        // input. Initialize those fields instead of reading beyond the caller.
        VisOverrideData_t donorVis = {};
        if (vis) {
            donorVis.m_vecVisOrigin = vis->origin;
            donorVis.m_fDistToAreaPortalTolerance = vis->areaPortalTolerance;
        }
        s_RenderView.BuildWorldLists(list, out, leaf, vis ? &donorVis : nullptr, shadow, waterHeight);
        // The later renderer separates its decal/lightmap epilogue from build;
        // old callers have no epilogue slot. The donor may queue the build job;
        // an immediate epilogue does not synchronize it. This is unsafe until
        // a compatible synchronous build path is established and map-tested.
        s_RenderView.BuildWorldLists_Epilogue(list, out, shadow);
    }
    virtual void DrawWorldLists(IWorldRenderList *list, unsigned long flags, float waterZ)
    {
        CMatRenderContextPtr context(materials);
        s_RenderView.DrawWorldLists(context, list, flags, waterZ);
    }
    virtual int GetNumIndicesForWorldLists(IWorldRenderList *list, unsigned long flags)
    { return R_GetNumIndicesForWorldList(list, flags); }
    virtual void DrawTopView(bool enable) { s_RenderView.DrawTopView(enable); }
    virtual void TopViewBounds(const Vector2D &mins, const Vector2D &maxs)
    { s_RenderView.TopViewBounds(mins, maxs); }
    virtual void DrawLights() { s_RenderView.DrawLights(); }
    virtual void DrawMaskEntities() { s_RenderView.DrawMaskEntities(); }
    virtual void DrawTranslucentSurfaces(IWorldRenderList *list, int *sortList,
        int sortCount, unsigned long flags)
    {
        CMatRenderContextPtr context(materials);
        s_RenderView.DrawTranslucentSurfaces(context, list, sortList, sortCount, flags);
    }
    virtual void DrawLineFile() { s_RenderView.DrawLineFile(); }
    virtual void DrawLightmaps(IWorldRenderList *list, int pageId)
    { s_RenderView.DrawLightmaps(list, pageId); }
    virtual void ViewSetupVis(bool novis, int count, const Vector origins[])
    { s_RenderView.ViewSetupVis(novis, count, origins); }
    virtual bool AreAnyLeavesVisible(int *leaves, int count)
    { return s_RenderView.AreAnyLeavesVisible(leaves, count); }
    virtual void VguiPaint() { s_RenderView.VguiPaint(); }
    virtual void ViewDrawFade(byte *color, IMaterial *material)
    { s_RenderView.ViewDrawFade(color, material, true); }
    virtual void OLD_SetProjectionMatrix(float fov, float nearZ, float farZ)
    { s_RenderView.OLD_SetProjectionMatrix(fov, nearZ, farZ); }
    virtual colorVec GetLightAtPoint(Vector &position)
    { return s_RenderView.GetLightAtPoint(position); }
    virtual int GetViewEntity() { return s_RenderView.GetViewEntity(); }
    virtual bool IsViewEntity(int index) { return s_RenderView.IsViewEntity(index); }
    virtual float GetFieldOfView() { return s_RenderView.GetFieldOfView(); }
    virtual unsigned char **GetAreaBits() { return s_RenderView.GetAreaBits(); }
    virtual void SetFogVolumeState(int volume, bool heightFog)
    { s_RenderView.SetFogVolumeState(volume, heightFog); }
    virtual void InstallBrushSurfaceRenderer(IBrushRenderer *renderer)
    { s_RenderView.InstallBrushSurfaceRenderer(renderer); }
    virtual void DrawBrushModelShadow(IClientRenderable *renderable)
    { s_RenderView.DrawBrushModelShadow(renderable); }
    virtual bool LeafContainsTranslucentSurfaces(IWorldRenderList *list, int sortIndex,
        unsigned long flags)
    { return s_RenderView.LeafContainsTranslucentSurfaces(list, sortIndex, flags); }
    virtual bool DoesBoxIntersectWaterVolume(const Vector &mins, const Vector &maxs,
        int leafWaterDataID)
    { return s_RenderView.DoesBoxIntersectWaterVolume(mins, maxs, leafWaterDataID); }
    virtual void SetAreaState(unsigned char *areaBits, unsigned char *portalBits)
    { s_RenderView.SetAreaState(areaBits, portalBits); }
    virtual void VGui_Paint(int mode) { s_RenderView.VGui_Paint(mode); }
    // Unique names preserve the stock MSVC vtable order without relying on
    // the compiler's special handling of overloaded virtual declarations.
    virtual void Push3DViewDepth(const SfmViewSetup013 &view, int flags,
        ITexture *target, Frustum frustum, ITexture *depth)
    {
        CMatRenderContextPtr context(materials);
        CViewSetup converted = SfmConvertView013(view);
        s_RenderView.Push3DView(context, converted, flags, target, frustum, depth);
    }
    virtual void Push3DViewBasic(const SfmViewSetup013 &view, int flags,
        ITexture *target, Frustum frustum)
    { Push3DViewDepth(view, flags, target, frustum, nullptr); }
    virtual void Push2DView(const SfmViewSetup013 &view, int flags,
        ITexture *target, Frustum frustum)
    {
        CMatRenderContextPtr context(materials);
        CViewSetup converted = SfmConvertView013(view);
        s_RenderView.Push2DView(context, converted, flags, target, frustum);
    }
    virtual void PopView(Frustum frustum)
    {
        CMatRenderContextPtr context(materials);
        s_RenderView.PopView(context, frustum);
    }
    virtual void SetMainView(const Vector &origin, const QAngle &angles)
    { s_RenderView.SetMainView(origin, angles); }
    virtual void ViewSetupVisEx(bool novis, int count, const Vector origins[], unsigned int &flags)
    { s_RenderView.ViewSetupVisEx(novis, count, origins, flags); }
    virtual void OverrideViewFrustum(Frustum custom)
    { s_RenderView.OverrideViewFrustum(custom); }
    virtual void DrawBrushModelShadowDepth(IClientEntity *entity, model_t *model,
        const Vector &origin, const QAngle &angles, bool sort)
    {
        // The donor's implementation ignores its final depth-mode parameter,
        // unlike stock's wrapper which forwards the old sort argument.
        s_RenderView.DrawBrushModelShadowDepth(entity, model, origin, angles, DEPTH_MODE_SHADOW);
    }
    virtual void UpdateBrushModelLightmap(model_t *model, IClientRenderable *renderable)
    { s_RenderView.UpdateBrushModelLightmap(model, renderable); }
    virtual void BeginUpdateLightmaps() { s_RenderView.BeginUpdateLightmaps(); }
    virtual void EndUpdateLightmaps() { s_RenderView.EndUpdateLightmaps(); }
    virtual void OLD_SetOffCenterProjectionMatrix(float fov, float nearZ, float farZ,
        float aspect, float bottom, float top, float left, float right)
    { s_RenderView.OLD_SetOffCenterProjectionMatrix(fov, nearZ, farZ, aspect, bottom, top, left, right); }
    virtual void OLD_SetProjectionMatrixOrtho(float left, float top, float right,
        float bottom, float nearZ, float farZ)
    { s_RenderView.OLD_SetProjectionMatrixOrtho(left, top, right, bottom, nearZ, farZ); }
    virtual void GetMatricesForView(const SfmViewSetup013 &view, VMatrix *worldToView,
        VMatrix *viewToProjection, VMatrix *worldToProjection, VMatrix *worldToPixels)
    {
        CViewSetup converted = SfmConvertView013(view);
        s_RenderView.GetMatricesForView(converted, worldToView, viewToProjection,
            worldToProjection, worldToPixels);
    }
};

static SfmRenderView013Prefix g_SfmRenderView013Prefix;
extern "C" __declspec(dllexport) void *SfmDiagnosticRenderView013Prefix()
{ return &g_SfmRenderView013Prefix; }
