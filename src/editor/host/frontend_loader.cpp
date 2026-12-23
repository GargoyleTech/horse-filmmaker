#include "editor.h"
#include "tier0/icommandline.h"
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>

EditorFrontendApi g_sfmFrontendApi{};
static HMODULE g_sfmFrontendModule = nullptr;

static const EditorHostApi &SfmBuildHostApi(void *engineFactory, void *engineTool) {
    static EditorHostApi api{};
    if (api.abiVersion != 0) {
        api.engineFactory = engineFactory;
        api.engineTool = engineTool;
        return api;
    }
    api.abiVersion = SFM_EDITOR_ABI_VERSION;
    api.structSize = sizeof(EditorHostApi);
    api.engineFactory = engineFactory;
    api.engineTool = engineTool;
    api.QtAnchorFrame = &QtAnchorFrame;
    api.QtAnchorPose = &QtAnchorPose;
    api.QtAnimationAscii = &QtAnimationAscii;
    api.QtAnimationAxes = &QtAnimationAxes;
    api.QtAnimationSetElements = &QtAnimationSetElements;
    api.QtAnimationTick = &QtAnimationTick;
    api.QtApplyMaterialConVars = &QtApplyMaterialConVars;
    api.QtAudioShotTime = &QtAudioShotTime;
    api.QtBakeBiped = &QtBakeBiped;
    api.QtBindSavedBiped = &QtBindSavedBiped;
    api.QtBrowseTextures = &QtBrowseTextures;
    api.QtBuildBiped = &QtBuildBiped;
    api.QtCaptureScriptMotion = &QtCaptureScriptMotion;
    api.QtChannelSeries = &QtChannelSeries;
    api.QtChannelTime = &QtChannelTime;
    api.QtCheckDemo = &QtCheckDemo;
    api.QtCleanLogLayer = &QtCleanLogLayer;
    api.QtClearScriptConstraints = &QtClearScriptConstraints;
    api.QtClearScriptRigs = &QtClearScriptRigs;
    api.QtCloseSequences = &QtCloseSequences;
    api.QtConstantChannelLog = &QtConstantChannelLog;
    api.QtConvertLayer = &QtConvertLayer;
    api.QtDagOrigin = &QtDagOrigin;
    api.QtDagPose = &QtDagPose;
    api.QtDialogFilterMotion = &QtDialogFilterMotion;
    api.QtDrawStereoFrustum = &QtDrawStereoFrustum;
    api.QtDropBiped = &QtDropBiped;
    api.QtDropScriptDrivers = &QtDropScriptDrivers;
    api.QtElementClasses = &QtElementClasses;
    api.QtElementNeverCopy = &QtElementNeverCopy;
    api.QtElementReferrers = &QtElementReferrers;
    api.QtEndSurfaceTrace = &QtEndSurfaceTrace;
    api.QtEngineFrameSync = &QtEngineFrameSync;
    api.QtEngineStatus = &QtEngineStatus;
    api.QtFaceposerModel = &QtFaceposerModel;
    api.QtFacialExport = &QtFacialExport;
    api.QtFilterLayer = &QtFilterLayer;
    api.QtFilterMotion = &QtFilterMotion;
    api.QtFlattenLog = &QtFlattenLog;
    api.QtFlexSide = &QtFlexSide;
    api.QtFloatOutputAvailable = &QtFloatOutputAvailable;
    api.QtFlySpeeds = &QtFlySpeeds;
    api.QtFreeImageBuffers = &QtFreeImageBuffers;
    api.QtGameRelativePath = &QtGameRelativePath;
    api.QtGatherLayerIds = &QtGatherLayerIds;
    api.QtGenerateSamples = &QtGenerateSamples;
    api.QtGetConVarFloat = &QtGetConVarFloat;
    api.QtGetConVarInt = &QtGetConVarInt;
    api.QtGetConVarString = &QtGetConVarString;
    api.QtGetMaterials = &QtGetMaterials;
    api.QtGraphChannelNames = &QtGraphChannelNames;
    api.QtGraphNumberLocal = &QtGraphNumberLocal;
    api.QtGraphNumberTick = &QtGraphNumberTick;
    api.QtGraphicsAdapter = &QtGraphicsAdapter;
    api.QtGraphicsDiagnostics = &QtGraphicsDiagnostics;
    api.QtHL2Phonemes = &QtHL2Phonemes;
    api.QtHandleParents = &QtHandleParents;
    api.QtHasScale = &QtHasScale;
    api.QtImportPresetGroup = &QtImportPresetGroup;
    api.QtInspectInfo = &QtInspectInfo;
    api.QtInstallEyes = &QtInstallEyes;
    api.QtInstallScale = &QtInstallScale;
    api.QtLayerStorage = &QtLayerStorage;
    api.QtLensActive = &QtLensActive;
    api.QtLightPose = &QtLightPose;
    api.QtLinkAccepts = &QtLinkAccepts;
    api.QtLinkInfo = &QtLinkInfo;
    api.QtLinkRemovable = &QtLinkRemovable;
    api.QtLinkTypes = &QtLinkTypes;
    api.QtLockBake = &QtLockBake;
    api.QtLockSet = &QtLockSet;
    api.QtLockTarget = &QtLockTarget;
    api.QtLockWouldCycle = &QtLockWouldCycle;
    api.QtLooseModelPath = &QtLooseModelPath;
    api.QtLooseSoundPath = &QtLooseSoundPath;
    api.QtLooseTexturePath = &QtLooseTexturePath;
    api.QtMapLoadState = &QtMapLoadState;
    api.QtMapView = &QtMapView;
    api.QtMaterialNames = &QtMaterialNames;
    api.QtMaterialNode = &QtMaterialNode;
    api.QtMissingMods = &QtMissingMods;
    api.QtModelAttachmentPose = &QtModelAttachmentPose;
    api.QtModelHull = &QtModelHull;
    api.QtModelPreview = &QtModelPreview;
    api.QtModelProcedures = &QtModelProcedures;
    api.QtMotionEdges = &QtMotionEdges;
    api.QtMotionFalloff = &QtMotionFalloff;
    api.QtMotionLayerTick = &QtMotionLayerTick;
    api.QtMotionMapTick = &QtMotionMapTick;
    api.QtMotionRangeTicks = &QtMotionRangeTicks;
    api.QtMotionReduce = &QtMotionReduce;
    api.QtMotionResample = &QtMotionResample;
    api.QtMotionShotTick = &QtMotionShotTick;
    api.QtMountedMaps = &QtMountedMaps;
    api.QtOpenSequences = &QtOpenSequences;
    api.QtOrbitSpeeds = &QtOrbitSpeeds;
    api.QtOverlayPreview = &QtOverlayPreview;
    api.QtParticleSheet = &QtParticleSheet;
    api.QtParticleSpan = &QtParticleSpan;
    api.QtPhonemeDefaults = &QtPhonemeDefaults;
    api.QtPhonemeDescription = &QtPhonemeDescription;
    api.QtPlayScriptFrame = &QtPlayScriptFrame;
    api.QtPlotPointTriangle = &QtPlotPointTriangle;
    api.QtPreviewTempEnts = &QtPreviewTempEnts;
    api.QtProceduralBones = &QtProceduralBones;
    api.QtProcedureTracks = &QtProcedureTracks;
    api.QtReadAnchoredPresets = &QtReadAnchoredPresets;
    api.QtReadAnimatedPresets = &QtReadAnimatedPresets;
    api.QtReadAnimation = &QtReadAnimation;
    api.QtReadBakeLayer = &QtReadBakeLayer;
    api.QtReadBoneStyle = &QtReadBoneStyle;
    api.QtReadFacePresets = &QtReadFacePresets;
    api.QtReadLayerStack = &QtReadLayerStack;
    api.QtReadMapHeader = &QtReadMapHeader;
    api.QtReadScenePresets = &QtReadScenePresets;
    api.QtReadTFItems = &QtReadTFItems;
    api.QtReadTransformBindings = &QtReadTransformBindings;
    api.QtReadTransformPresets = &QtReadTransformPresets;
    api.QtRenderHardware = &QtRenderHardware;
    api.QtResizableArray = &QtResizableArray;
    api.QtRestoreScriptPlayback = &QtRestoreScriptPlayback;
    api.QtRestoreScriptReferencePose = &QtRestoreScriptReferencePose;
    api.QtRotationSamples = &QtRotationSamples;
    api.QtSampleAudioListener = &QtSampleAudioListener;
    api.QtSampleLayerDraft = &QtSampleLayerDraft;
    api.QtSampleProcedures = &QtSampleProcedures;
    api.QtScenePresetBindings = &QtScenePresetBindings;
    api.QtScriptAttachment = &QtScriptAttachment;
    api.QtScriptBakeHandles = &QtScriptBakeHandles;
    api.QtScriptBakeMotion = &QtScriptBakeMotion;
    api.QtScriptBeginRig = &QtScriptBeginRig;
    api.QtScriptClock = &QtScriptClock;
    api.QtScriptControlledName = &QtScriptControlledName;
    api.QtScriptCreateHandle = &QtScriptCreateHandle;
    api.QtScriptDagById = &QtScriptDagById;
    api.QtScriptDagElement = &QtScriptDagElement;
    api.QtScriptFrame = &QtScriptFrame;
    api.QtScriptHandleLocal = &QtScriptHandleLocal;
    api.QtScriptHasConstraint = &QtScriptHasConstraint;
    api.QtScriptIK = &QtScriptIK;
    api.QtScriptMotion = &QtScriptMotion;
    api.QtScriptMotionPose = &QtScriptMotionPose;
    api.QtScriptOffsets = &QtScriptOffsets;
    api.QtScriptParentHandle = &QtScriptParentHandle;
    api.QtScriptReferencePose = &QtScriptReferencePose;
    api.QtScriptRigGroup = &QtScriptRigGroup;
    api.QtScriptSceneDag = &QtScriptSceneDag;
    api.QtScriptSceneMove = &QtScriptSceneMove;
    api.QtScriptSceneParent = &QtScriptSceneParent;
    api.QtScriptSceneSolve = &QtScriptSceneSolve;
    api.QtScriptSelectionPose = &QtScriptSelectionPose;
    api.QtScriptValue = &QtScriptValue;
    api.QtScriptVector = &QtScriptVector;
    api.QtSequenceDrivePose = &QtSequenceDrivePose;
    api.QtSequenceDuration = &QtSequenceDuration;
    api.QtSequencePoseMask = &QtSequencePoseMask;
    api.QtSequenceSample = &QtSequenceSample;
    api.QtSetConVarFloat = &QtSetConVarFloat;
    api.QtSetConVarInt = &QtSetConVarInt;
    api.QtSetConVarString = &QtSetConVarString;
    api.QtSetExportTargetMbOverride = &QtSetExportTargetMbOverride;
    api.QtSetMaterials = &QtSetMaterials;
    api.QtSoundCatalog = &QtSoundCatalog;
    api.QtSpeechMap = &QtSpeechMap;
    api.QtSpeechTick = &QtSpeechTick;
    api.QtStandardPhonemes = &QtStandardPhonemes;
    api.QtSurfaceTrace = &QtSurfaceTrace;
    api.QtSurfaceTraceTriangle = &QtSurfaceTraceTriangle;
    api.QtSurfaceTriangles = &QtSurfaceTriangles;
    api.QtSwapImageBuffers = &QtSwapImageBuffers;
    api.QtSwitchSavedBiped = &QtSwitchSavedBiped;
    api.QtTemporaryRigElement = &QtTemporaryRigElement;
    api.QtTemporaryScriptElement = &QtTemporaryScriptElement;
    api.QtTexturePreview = &QtTexturePreview;
    api.QtTransformPath = &QtTransformPath;
    api.QtTrimLogLayer = &QtTrimLogLayer;
    api.QtTxformSensitivity = &QtTxformSensitivity;
    api.QtValidMap = &QtValidMap;
    api.QtVoidField = &QtVoidField;
    api.QtWorkshopPath = &QtWorkshopPath;
    api.QtWriteCurveKeys = &QtWriteCurveKeys;
    return api;
}

static void SfmFrontendAnchor() {}

static void SfmLogLoader(const char *msg) {
    if (FILE *f = fopen("sfm-movie.log", "a")) {
        fputs(msg, f); fputc('\n', f); fclose(f);
    }
}

static HMODULE SfmTryLoadFrontend(const wchar_t *dllName) {
    HMODULE self = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&SfmFrontendAnchor), &self) && self) {
        wchar_t path[MAX_PATH * 2]{};
        DWORD len = GetModuleFileNameW(self, path, MAX_PATH * 2);
        if (len > 0 && len < MAX_PATH * 2) {
            std::wstring dir(path, len);
            size_t slash = dir.find_last_of(L"\\/");
            if (slash != std::wstring::npos) {
                dir.resize(slash);
                // Staged layout: bin\tools\ifm.dll -> bin\<dll>
                size_t parentSlash = dir.find_last_of(L"\\/");
                if (parentSlash != std::wstring::npos) {
                    std::wstring staged = dir.substr(0, parentSlash + 1) + dllName;
                    if (HMODULE h = LoadLibraryW(staged.c_str())) return h;
                }
                // Build layout: bin\ifm.dll -> bin\<dll>
                std::wstring sibling = dir + L"\\" + dllName;
                if (HMODULE h = LoadLibraryW(sibling.c_str())) return h;
            }
        }
    }
    return LoadLibraryW(dllName);
}

bool SfmEnsureFrontendLoaded(void *engineFactory, void *engineTool) {
    if (g_sfmFrontendModule) return true;
    const bool modernVgui = CommandLine() && CommandLine()->FindParm("-sfm_vgui_modern");
    const wchar_t *dllName = modernVgui ? L"sfm_vgui.dll" : L"sfm_widgets.dll";
    HMODULE mod = SfmTryLoadFrontend(dllName);
    if (!mod) {
        SfmLogLoader(modernVgui ? "[SFM ABI] Failed to load sfm_vgui.dll" : "[SFM ABI] Failed to load sfm_widgets.dll");
        return false;
    }
    auto bindFn = reinterpret_cast<SfmFrontendBindFn>(GetProcAddress(mod, "SfmFrontendBind"));
    if (!bindFn) {
        SfmLogLoader("[SFM ABI] SfmFrontendBind export missing");
        FreeLibrary(mod);
        return false;
    }
    EditorFrontendApi bound{};
    if (!bindFn(SFM_EDITOR_ABI_VERSION, &SfmBuildHostApi(engineFactory, engineTool), &bound) ||
        bound.abiVersion != SFM_EDITOR_ABI_VERSION ||
        bound.structSize != sizeof(EditorFrontendApi) ||
        !bound.QtStart || !bound.QtPump || !bound.QtStop || !bound.QtOpenEditable) {
        SfmLogLoader("[SFM ABI] SfmFrontendBind handshake rejected");
        FreeLibrary(mod);
        return false;
    }
    g_sfmFrontendApi = bound;
    g_sfmFrontendModule = mod;
    SfmLogLoader(modernVgui ? "[SFM ABI] Bound sfm_vgui.dll" : "[SFM ABI] Bound sfm_widgets.dll");
    return true;
}

void SfmUnloadFrontend() {
    // Keep Qt6/frontend modules resident once bound to avoid unsafe in-process DLL unload/reload.
}
