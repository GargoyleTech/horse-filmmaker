#pragma once
#include "editor_abi.h"
#include "game_sound.h"
#include "game_temp.h"
#include <vector>

extern EditorFrontendApi g_sfmFrontendApi;
bool SfmEnsureFrontendLoaded(void *engineFactory, void *engineTool);
void SfmUnloadFrontend();

// Host functions implemented by ifm.dll.
bool QtAnchorFrame(void *, int, void * const *, void *, bool (__cdecl*)(void *,void *,float *), float const *, float const *, float *);
bool QtAnchorPose(void *, float const *, int, void * const *, float const *, float *);
bool QtAnimationAscii(void const *, int, void *, void (__cdecl*)(void *,void const *,int));
bool QtAnimationAxes(char const *, int, QtBoneAxes *, bool = false);
void QtAnimationSetElements(int, void const *, void (__cdecl*)(void *,char const *,char const *,char const *,int,void const *,int), void *);
int QtAnimationTick(QtLog const &, int, bool);
void QtApplyMaterialConVars();
bool QtAudioShotTime(void *, void *, int, int &);
bool QtBakeBiped(LiveChannels const &, BipedBinding const *, int, BipedOutput const *, int, void *, void (__cdecl*)(void *,int,int,PoseKey const &));
bool QtBindSavedBiped(int, BipedPart const *, int, LiveChannels &, BipedBinding *, char const *, void * *);
void QtBrowseTextures(char const *, void *, void (__cdecl*)(void *,char const *,bool), bool = false);
bool QtBuildBiped(int, BipedPart const *, int, LiveChannels &, BipedBinding *, void *, void (__cdecl*)(void *,int,int,PoseKey const &));
bool QtCaptureScriptMotion(ScriptMotion *, int);
bool QtChannelSeries(void *, void const *, bool, void *, void (__cdecl*)(void *,char const *,int,int,int const *,float const *));
int QtChannelTime(void *, void const *);
char const * QtCheckDemo(char const *, GameRecordSettings &);
bool QtCleanLogLayer(void const *, double, double, void *, void (__cdecl*)(void *,int,void const *,int,int));
void QtClearScriptConstraints();
void QtClearScriptRigs();
void QtCloseSequences(SequenceModel *);
int QtConstantChannelLog(void *, void const *);
int QtConvertLayer(void *, void const *, bool, void *, void (__cdecl*)(void *,void const *,int), bool (__cdecl*)(void *,int,void const *,void const *,int));
bool QtDagOrigin(void *, float *);
bool QtDagPose(void *, float *);
bool QtDialogFilterMotion(QtLog const &, MotionFilter const &, bool, int, int, void *, void (__cdecl*)(void *,PoseKey const &));
bool QtDrawStereoFrustum();
void QtDropBiped(int, LiveChannels &, BipedBinding *);
void QtDropScriptDrivers(void *);
void QtElementClasses(void *, void (__cdecl*)(void *,char const *,char const *,bool));
bool QtElementNeverCopy(void const *, char const *);
bool QtElementReferrers(void *, int, void (__cdecl*)(void *,char const *,char const *,char const *,int,void const *,int), void *);
void QtEndSurfaceTrace();
bool QtEngineFrameSync(float);
bool QtEngineStatus(float &, float &);
bool QtFaceposerModel(void *, int, bool, bool &, void *, void (__cdecl*)(void *,char const *,float,float), void (__cdecl*)(void *,char const *,char const *));
bool QtFacialExport(void const *, void const *, void const *, void *, void (__cdecl*)(void *,void const *,int));
int QtFilterLayer(void *, void const *, float, int, QtRotationPlan const *, void *, void (__cdecl*)(void *,int,int const *,void const *,int const *), bool (__cdecl*)(void *,int,void const *,void const *,int,int const *));
bool QtFilterMotion(QtLog const &, MotionFilter const &, int, PoseKey const *, int, int const *, int, void *, void (__cdecl*)(void *,PoseKey const &));
bool QtFlattenLog(void *, void const *, float, int, int, void *, void (__cdecl*)(void *,PoseKey const &), bool &, bool &);
int QtFlexSide(FlexPose const *, int, int);
bool QtFloatOutputAvailable();
void QtFlySpeeds(float &, float &);
void QtFreeImageBuffers(void *);
bool QtGameRelativePath(char const *, char *, int);
void QtGatherLayerIds(void *, void const *, void *, void (__cdecl*)(void *,void const *,bool));
char const * QtGenerateSamples(void *, void *, double, int, int, int, void *, void * *, int, int, float, CameraPose const *, void *, void (__cdecl*)(void *,int,int,int,PoseKey const &));
bool QtGetConVarFloat(char const *, float &);
bool QtGetConVarInt(char const *, int &);
bool QtGetConVarString(char const *, char *, int);
int QtGetMaterials(int, void *, int);
bool QtGraphChannelNames(QtLog const &, void *, char *, int, char *, int);
int QtGraphNumberLocal(QtLog const &, int);
bool QtGraphNumberTick(QtLog const &, int, int, float, int &);
bool QtGraphicsAdapter(char *, int, unsigned int &, unsigned int &);
void QtGraphicsDiagnostics(char *, int, char *, int, int &);
bool QtHL2Phonemes(void *, void (__cdecl*)(void *,char const *,int));
int QtHandleParents(void *, bool, void const * *, int);
bool QtHasScale(void *);
void QtImportPresetGroup(char const *, int, void (__cdecl*)(void *,char const *,char const *,char const *,int,float const *), QtMountedReader const &);
bool QtInspectInfo(int, void const *, FieldData &);
bool QtInstallEyes(void *, int, bool, LiveChannels &, LiveEyes &);
bool QtInstallScale(void *, void *, char const *, bool, LiveChannels &, QtLog &);
int QtLayerStorage(void *, void const *);
bool QtLensActive(QtLog const &, int);
bool QtLightPose(int, CameraPose &, float * = nullptr);
bool QtLinkAccepts(char const *, char const *);
bool QtLinkInfo(void *, int, char const *, int, void const *, FieldData &, char const * &, int &, bool &);
bool QtLinkRemovable(void *, int, char const *);
void QtLinkTypes(char const *, void *, void (__cdecl*)(void *,char const *));
bool QtLockBake(void *, void *, int, double, void *, void *, int, int, QtLog const *, QtLog const *, void *, void (__cdecl*)(void *,int,PoseKey const &));
bool QtLockSet(void *, void *, int);
void const * QtLockTarget(void *, int &);
bool QtLockWouldCycle(void *, void *);
bool QtLooseModelPath(char const *, char *, int);
bool QtLooseSoundPath(char const *, char *, int);
bool QtLooseTexturePath(char const *, char *, int);
int QtMapLoadState(char const *);
bool QtMapView(char const *, CameraPose &);
bool QtMaterialNames(int, void *, void (__cdecl*)(void *,char const *,char const *,int,void const *));
bool QtMaterialNode(void *, void const *, char const *, char const *);
int QtMissingMods(char *, int, void *, void (__cdecl*)(void *,char const *));
bool QtModelAttachmentPose(int, char const *, ModelPose *);
bool QtModelHull(char const *, float *, float *);
bool QtModelPreview(char const *, BonePose const *, int, ModelPreview const &, unsigned char *);
void QtModelProcedures(int, bool);
bool QtMotionEdges(QtLog const &, int, int const *, bool, PoseKey *);
float QtMotionFalloff(float, int);
bool QtMotionLayerTick(QtLog const &, int, int &);
bool QtMotionMapTick(int const *, int const *, int, int, int &);
bool QtMotionRangeTicks(QtLog const &, int const *, int *, int, int &);
bool QtMotionReduce(QtLog const &, int, int const *, void *, void (__cdecl*)(void *,PoseKey const &));
bool QtMotionResample(QtLog const &, int, int, int const *, int const *, int, void *, void (__cdecl*)(void *,PoseKey const &));
bool QtMotionShotTick(QtLog const &, int, bool, int &);
void QtMountedMaps(void *, void (__cdecl*)(void *,char const *));
SequenceModel * QtOpenSequences(char const *, int, void *, void (__cdecl*)(void *,char const *,int,bool), void (__cdecl*)(void *,char const *,int,float,float,float));
void QtOrbitSpeeds(float &, float &);
bool QtOverlayPreview(char const *, int, void *, void (__cdecl*)(void *,unsigned char const *,int,int,bool,int,int,float,bool));
bool QtParticleSheet(char const *, void *, void (__cdecl*)(void *,unsigned char const *,int,int,int,int const *,int const *,float const *,int));
void QtParticleSpan(QtLog const &, int, int);
void QtPhonemeDefaults(void *, void (__cdecl*)(void *,char const *));
char const * QtPhonemeDescription(char const *, int &);
bool QtPlayScriptFrame(void *, int);
int QtPlotPointTriangle();
void QtPreviewTempEnts(void * const *, int);
int QtProceduralBones(int, int *, int, bool &, PoseKey * = nullptr);
bool QtProcedureTracks(LiveChannels &, int, TransformRef const *, LiveTransform *);
void QtReadAnchoredPresets(void *, int, void *, void (__cdecl*)(void *,char const *,char const *,char const *,bool,float const *), void (__cdecl*)(void *,char const *,char const *,char const *,int,float const *));
void QtReadAnimatedPresets(void *, int, void *, void (__cdecl*)(void *,char const *,char const *,char const *,int,PoseKey const *,int));
bool QtReadAnimation(char const *, int, double, void *, void (__cdecl*)(void *,char const *,char const *,int,PoseKey const *,int,int const *,int,int const *,QtRawCurve const *));
bool QtReadBakeLayer(void const *, void *, void (__cdecl*)(void *,int,void const *,int,int));
void QtReadBoneStyle(QtBoneStyle &);
void QtReadFacePresets(void *, int, char const *, void *, void (__cdecl*)(void *,char const *,char const *,char const *,int,float const *), QtMountedReader const *);
bool QtReadLayerStack(void *, void const *, int, int, void *, void (__cdecl*)(void *,int,void const *,PoseKey const *), int = 0);
MapHeaderInfo QtReadMapHeader(char const *);
void QtReadScenePresets(bool, void *, void (__cdecl*)(void *,char const *,char const *,char const *,int,float const *), QtMountedReader const &);
bool QtReadTFItems(void *, void (__cdecl*)(void *,char const *,char const *,char const *,char const *,int), void (__cdecl*)(void *,char const *,int));
void QtReadTransformBindings(void *, int, void *, void (__cdecl*)(void *,char const *,void const *,bool));
void QtReadTransformPresets(void *, int, void *, void (__cdecl*)(void *,char const *,char const *,void const *,bool,float const *));
bool QtRenderHardware(int &, int &, int &, int &);
bool QtResizableArray(void *, int, char const *, FieldData &);
void QtRestoreScriptPlayback();
void QtRestoreScriptReferencePose();
int QtRotationSamples(QtRotationPlan const &);
bool QtSampleAudioListener(void *, void *, int, int, CameraPose &);
bool QtSampleLayerDraft(void *, void const *, int, int, PoseKey const *, int, int const *, PoseKey *);
bool QtSampleProcedures(int, void *, int, int, int, void *, void (__cdecl*)(void *,int,int,PoseKey const &));
void QtScenePresetBindings(void *, void *, void (__cdecl*)(void *,void const *,bool,char const *,void const *,bool));
int QtScriptAttachment(void *, char const *, float *, FieldData *, FieldData *, FieldData *);
char const * QtScriptBakeHandles(void *, void *, double, ScriptBakeHandle const *, int, int &, void *, void (__cdecl*)(void *,int,int,PoseKey const &));
bool QtScriptBakeMotion(void *, void *, double, int, ScriptBakeOutput const *, int, void *, void (__cdecl*)(void *,int,PoseKey const &,PoseKey const &), int const *, int, int const *);
bool QtScriptBeginRig(void *, char const *, FieldData &);
bool QtScriptClock(void *, void *, double, int, int, bool, int &, int &, int &);
char const * QtScriptControlledName(void *);
bool QtScriptCreateHandle(void *, void *, char const *, float const *, int, FieldData &, FieldData &);
void * QtScriptDagById(void *, void const *);
bool QtScriptDagElement(void *, void *, FieldData &);
int QtScriptFrame(int, float, int);
bool QtScriptHandleLocal(void *, float *);
bool QtScriptHasConstraint(void *);
bool QtScriptIK(void *, void *, void *, void *, void *, bool, float const *, float *, char const *, bool, FieldData &);
bool QtScriptMotion(void *, void *, double, int, ScriptMotion const *, int, void *, void (__cdecl*)(void *,void *,int,PoseKey const &));
bool QtScriptMotionPose(ScriptMotion const *, int, void * *, int, int, void *, float *);
bool QtScriptOffsets(int, void *, void * *, int, bool, float, float *, char const *, bool, float const *, void *, FieldData &);
bool QtScriptParentHandle(void *, void *, bool);
bool QtScriptReferencePose(void *, void * *, int);
bool QtScriptRigGroup(void *, char const *, FieldData &);
bool QtScriptSceneDag(void *, char const *, bool, FieldData &, FieldData &);
bool QtScriptSceneMove(void *, bool, float const *, int, void *, bool);
bool QtScriptSceneParent(void *, void *, bool);
bool QtScriptSceneSolve(void *);
bool QtScriptSelectionPose(void * *, int, int, void *, float *);
bool QtScriptValue(void *, int, void const *, char const *, int, FieldData &);
bool QtScriptVector(void *, float *);
bool QtSequenceDrivePose(SequenceModel *, SequenceMix &, float, float);
float QtSequenceDuration(SequenceModel *, SequenceMix const &);
unsigned int QtSequencePoseMask(SequenceModel *, int);
bool QtSequenceSample(SequenceModel *, SequenceMix const &, float, float, BonePose *, int, BonePose *, SequenceRootState *, SequenceInput const *);
bool QtSetConVarFloat(char const *, float);
bool QtSetConVarInt(char const *, int);
bool QtSetConVarString(char const *, char const *);
void QtSetExportTargetMbOverride(int);
bool QtSetMaterials(int, void const *, int);
void QtSoundCatalog(void *, void (__cdecl*)(void *,char const *,char const *,char const *,float,int,int));
void QtSpeechMap(void *, int, void *, void (__cdecl*)(void *,char const *,char const *));
int QtSpeechTick(QtLog const &, int);
void QtStandardPhonemes(void *, void (__cdecl*)(void *,char const *));
bool QtSurfaceTrace(float const *, float const *, int const *, int, float *, float *, int &);
bool QtSurfaceTraceTriangle(float *);
void QtSurfaceTriangles(int, void *, void (__cdecl*)(void *,float const *,int));
bool QtSwapImageBuffers(void * *, unsigned char const *, float const *, float const *, float const *, int, int, unsigned int);
void QtSwitchSavedBiped(void *, LiveChannels const &, BipedBinding const *, int, bool);
bool QtTemporaryRigElement(void *, void const *);
bool QtTemporaryScriptElement(void *, void const *);
bool QtTexturePreview(char const *, int, void *, void (__cdecl*)(void *,unsigned char const *,int,int,int,int,int));
char const * QtTransformPath(void *, void *, void *, double, int const *, int, float *, bool = false, float const * = nullptr);
bool QtTrimLogLayer(void const *, int, int, void *, void (__cdecl*)(void *,int,void const *,int,int));
float QtTxformSensitivity();
bool QtValidMap(char const *);
bool QtVoidField(void *, int, char const *, FieldData &);
bool QtWorkshopPath(char const *, char *, int);
void QtWriteCurveKeys(QtLog const &, bool, int, PoseKey const *);
int QtParticleTime(void *shot, int filmTick);

// Frontend callbacks dispatched dynamically through g_sfmFrontendApi.
inline void QtAimWork(EditorRequest &a0) { g_sfmFrontendApi.QtAimWork(a0); }
inline void QtAnimationGroup(char const *a0, char const *a1, unsigned int a2) { g_sfmFrontendApi.QtAnimationGroup(a0, a1, a2); }
inline void QtAnimationGroupStyle(char const *a0, unsigned int a1, unsigned int a2, int a3) { g_sfmFrontendApi.QtAnimationGroupStyle(a0, a1, a2, a3); }
inline void QtAudioReadWarning(char const *a0, char const *a1) { g_sfmFrontendApi.QtAudioReadWarning(a0, a1); }
inline void QtBindConsole(ConsoleService a0) { g_sfmFrontendApi.QtBindConsole(a0); }
inline void QtBindConsoleFlush(void (__cdecl*a0)(void)) { g_sfmFrontendApi.QtBindConsoleFlush(a0); }
inline void QtBindFields(bool (__cdecl*a0)(void *,int,void const *,char const *,int,FieldData &,int,void const *), bool (__cdecl*a1)(void *,int,void const *,char const *,int,FieldAction,FieldData &)) { g_sfmFrontendApi.QtBindFields(a0, a1); }
inline void QtBoneGroup(void const *a0, char const *a1, unsigned int a2) { g_sfmFrontendApi.QtBoneGroup(a0, a1, a2); }
inline void QtBookmarks(QtMarkHost const &a0, void const *a1, int a2, int a3, QtMarkSet const *a4) { g_sfmFrontendApi.QtBookmarks(a0, a1, a2, a3, a4); }
inline bool QtCacheSourceMap(char const *a0) { return g_sfmFrontendApi.QtCacheSourceMap(a0); }
inline void QtCameraGroup(int a0, ShotCameraHost const &a1) { g_sfmFrontendApi.QtCameraGroup(a0, a1); }
inline void QtCameraPose(CameraPose const &a0) { g_sfmFrontendApi.QtCameraPose(a0); }
inline void QtChannelTarget(void const *a0, void const *a1, char const *a2) { g_sfmFrontendApi.QtChannelTarget(a0, a1, a2); }
inline void QtClip(int a0, char const *a1, char const *a2, QtClipRef const &a3, ClipState const &a4, char const *a5, char const *a6) { g_sfmFrontendApi.QtClip(a0, a1, a2, a3, a4, a5, a6); }
inline void QtClipsReady() { g_sfmFrontendApi.QtClipsReady(); }
inline void QtCloseSession() { g_sfmFrontendApi.QtCloseSession(); }
inline void QtConsoleExportImage(bool a0) { g_sfmFrontendApi.QtConsoleExportImage(a0); }
inline void QtConsoleLine(char const *a0, int a1, int a2, int a3, bool a4 = false) { g_sfmFrontendApi.QtConsoleLine(a0, a1, a2, a3, a4); }
inline void QtConsoleReleaseMouseCapture() { g_sfmFrontendApi.QtConsoleReleaseMouseCapture(); }
inline void QtConsoleStyleSheet(int a0) { g_sfmFrontendApi.QtConsoleStyleSheet(a0); }
inline void QtConsoleWatchFileRemove(char const *a0) { g_sfmFrontendApi.QtConsoleWatchFileRemove(a0); }
inline void QtControlGroup(void const *a0, char const *a1, int a2, unsigned int a3) { g_sfmFrontendApi.QtControlGroup(a0, a1, a2, a3); }
inline char const * QtCurrentPath() { return g_sfmFrontendApi.QtCurrentPath(); }
inline void QtDrivenField(void const *a0, char const *a1) { g_sfmFrontendApi.QtDrivenField(a0, a1); }
inline void QtElementId(int a0, void const *a1) { g_sfmFrontendApi.QtElementId(a0, a1); }
inline void QtEndScene() { g_sfmFrontendApi.QtEndScene(); }
inline void QtExportEye(unsigned char const *a0, int a1, int a2, int a3, int a4, float const *a5, float const *a6, float const *a7) { g_sfmFrontendApi.QtExportEye(a0, a1, a2, a3, a4, a5, a6, a7); }
inline void QtEyeOwner(void const *a0, int a1) { g_sfmFrontendApi.QtEyeOwner(a0, a1); }
inline void QtEyePoint(int a0, float const *a1, float const *a2) { g_sfmFrontendApi.QtEyePoint(a0, a1, a2); }
inline void QtFilmOverlay(void const *a0, void const *a1) { g_sfmFrontendApi.QtFilmOverlay(a0, a1); }
inline bool QtFinishResolved(unsigned char const *a0, int a1, int a2, int a3, float const *a4 = nullptr, float const *a5 = nullptr, float const *a6 = nullptr) { return g_sfmFrontendApi.QtFinishResolved(a0, a1, a2, a3, a4, a5, a6); }
inline void QtFlex(int a0, char const *a1, float a2) { g_sfmFrontendApi.QtFlex(a0, a1, a2); }
inline void QtFlushSoundSampleCache() { g_sfmFrontendApi.QtFlushSoundSampleCache(); }
inline void QtFrustumResult(int a0, int a1, int a2, float a3, float a4, FrustumObject const *a5, int a6, int a7) { g_sfmFrontendApi.QtFrustumResult(a0, a1, a2, a3, a4, a5, a6, a7); }
inline void QtGameClose() { g_sfmFrontendApi.QtGameClose(); }
inline GameCommand QtGameCommand(CameraPose &a0, bool &a1, bool &a2, GameRecordSettings &a3) { return g_sfmFrontendApi.QtGameCommand(a0, a1, a2, a3); }
inline bool QtGameOpen(void *a0) { return g_sfmFrontendApi.QtGameOpen(a0); }
inline bool QtGamePump() { return g_sfmFrontendApi.QtGamePump(); }
inline void QtGameStandby() { g_sfmFrontendApi.QtGameStandby(); }
inline bool QtGameStartRequested() { return g_sfmFrontendApi.QtGameStartRequested(); }
inline void QtGameStatus(char const *a0) { g_sfmFrontendApi.QtGameStatus(a0); }
inline void QtGraphBookmarks(void const *a0, int a1, int const *a2, int const *a3 = nullptr, bool a4 = false) { g_sfmFrontendApi.QtGraphBookmarks(a0, a1, a2, a3, a4); }
inline void QtInspect(void (__cdecl*a0)(int,char const *,int,void (__cdecl*)(void *,char const *,char const *,char const *,int,void const *,int),void *), int a1, int a2, int a3) { g_sfmFrontendApi.QtInspect(a0, a1, a2, a3); }
inline void QtItem(int a0, int a1, char const *a2, char const *a3, char const *a4, int a5 = -1, void const *a6 = nullptr) { g_sfmFrontendApi.QtItem(a0, a1, a2, a3, a4, a5, a6); }
inline void QtLight(void const *a0, void const *a1, int a2, char const *a3, LightState const &a4) { g_sfmFrontendApi.QtLight(a0, a1, a2, a3, a4); }
inline void QtLightComponent(void const *a0, void const *a1, char const *a2) { g_sfmFrontendApi.QtLightComponent(a0, a1, a2); }
inline void QtLightDriven(void const *a0, char const *a1) { g_sfmFrontendApi.QtLightDriven(a0, a1); }
inline void QtMapLoaded(bool a0) { g_sfmFrontendApi.QtMapLoaded(a0); }
inline void QtMapUnloaded() { g_sfmFrontendApi.QtMapUnloaded(); }
inline void QtModelHost(void const *a0, ModelHost const &a1, char const *a2) { g_sfmFrontendApi.QtModelHost(a0, a1, a2); }
inline void QtMotionDefaults(MotionRecipe const &a0) { g_sfmFrontendApi.QtMotionDefaults(a0); }
inline void QtNarrationPath(char const *a0) { g_sfmFrontendApi.QtNarrationPath(a0); }
inline bool QtOpenEditable(char const *a0, char *a1, int a2, bool (__cdecl*a3)(char const *,char *,int)) { return g_sfmFrontendApi.QtOpenEditable(a0, a1, a2, a3); }
inline void QtOpenError(char const *a0) { g_sfmFrontendApi.QtOpenError(a0); }
inline void QtOriginalModel(int a0, char const *a1, void const *a2, void const *a3, char const *a4, bool a5) { g_sfmFrontendApi.QtOriginalModel(a0, a1, a2, a3, a4, a5); }
inline void QtParticleCatalog(IMovieParticleCatalog *a0) { g_sfmFrontendApi.QtParticleCatalog(a0); }
inline bool QtParticleData(int a0, void const *a1, void const * &a2, void const * &a3, int &a4) { return g_sfmFrontendApi.QtParticleData(a0, a1, a2, a3, a4); }
inline void QtParticleFactories(IMovieParticleFactories *a0) { g_sfmFrontendApi.QtParticleFactories(a0); }
inline void QtParticleInstances(IMovieParticleInstances *a0) { g_sfmFrontendApi.QtParticleInstances(a0); }
inline void QtParticleKeys(QtLog const &a0, void const *a1, int a2, int a3, char const *a4, char const *a5, void const *a6, int a7, void const *a8, int a9, int a10, int a11, int const *a12, float const *a13) { g_sfmFrontendApi.QtParticleKeys(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13); }
inline void QtParticleTransform(void const *a0, int a1, void const *a2) { g_sfmFrontendApi.QtParticleTransform(a0, a1, a2); }
inline char const * QtPendingSession(char const * *a0, int *a1, char const * *a2, char const * *a3) { return g_sfmFrontendApi.QtPendingSession(a0, a1, a2, a3); }
inline void QtPresent(unsigned char const *a0, ViewFraming const &a1, int a2, bool a3 = false, int a4 = 1, int a5 = 1) { g_sfmFrontendApi.QtPresent(a0, a1, a2, a3, a4, a5); }
inline void QtPreviewCommands(int a0, void const *a1) { g_sfmFrontendApi.QtPreviewCommands(a0, a1); }
inline void QtProgressiveSettings(int a0, int a1) { g_sfmFrontendApi.QtProgressiveSettings(a0, a1); }
inline bool QtPump(EditorRequest &a0) { return g_sfmFrontendApi.QtPump(a0); }
inline bool QtQueueResolved(int a0) { return g_sfmFrontendApi.QtQueueResolved(a0); }
inline void QtRecordEnd(bool a0, char const *a1) { g_sfmFrontendApi.QtRecordEnd(a0, a1); }
inline void QtRecordEntity(GameEntitySample const &a0) { g_sfmFrontendApi.QtRecordEntity(a0); }
inline void QtRecordGroup(int a0, char const *a1) { g_sfmFrontendApi.QtRecordGroup(a0, a1); }
inline void QtRecordParticle(int a0, int a1, char const *a2, int a3, bool a4, int a5, GameEntityPose const *a6, int const *a7) { g_sfmFrontendApi.QtRecordParticle(a0, a1, a2, a3, a4, a5, a6, a7); }
inline void QtRecordProgress(double a0, int a1) { g_sfmFrontendApi.QtRecordProgress(a0, a1); }
inline void QtRecordSample(GameCameraSample const &a0) { g_sfmFrontendApi.QtRecordSample(a0); }
inline void QtRecordSound(const GameSoundEvent &e) {
    GameSoundEventView v{};
    v.name = e.name.c_str();
    v.time = e.time; v.stop = e.stop;
    v.duration = e.duration; v.delay = e.delay; v.volume = e.volume;
    for (int i = 0; i < 3; ++i) { v.origin[i] = e.origin[i]; v.direction[i] = e.direction[i]; }
    v.pitch = e.pitch; v.channel = e.channel; v.flags = e.flags; v.level = e.level;
    v.isStatic = e.isStatic; v.looping = e.looping; v.stopped = e.stopped; v.narration = e.narration;
    g_sfmFrontendApi.QtRecordSound(v);
}
inline void QtRecordTemp(const GameTempEvent &e) {
    std::vector<GameTempFieldView> fields;
    fields.reserve(e.fields.size());
    for (const auto &kv : e.fields) {
        GameTempFieldView f{};
        f.key = kv.first.c_str();
        f.kind = int(kv.second.kind);
        f.integer = kv.second.integer;
        f.number = kv.second.number;
        f.text = kv.second.text.c_str();
        for (int i = 0; i < 4; ++i) f.color[i] = kv.second.color[i];
        fields.push_back(f);
    }
    GameTempEventView v{};
    v.name = e.name.c_str();
    v.fields = fields.empty() ? nullptr : fields.data();
    v.fieldCount = int(fields.size());
    v.frame = e.frame; v.modelId = e.modelId; v.fraction = e.fraction;
    g_sfmFrontendApi.QtRecordTemp(v);
}
inline void QtRefreshLens(EditorRequest &a0) { g_sfmFrontendApi.QtRefreshLens(a0); }
inline void QtRegisterLog(QtLog const &a0, int a1, int a2, char const *a3, char const *a4, void const *a5, int a6, int const *a7, float const *a8, float a9) { g_sfmFrontendApi.QtRegisterLog(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
inline void QtRenderCapabilities(bool a0, bool a1) { g_sfmFrontendApi.QtRenderCapabilities(a0, a1); }
inline void QtRenderError(char const *a0) { g_sfmFrontendApi.QtRenderError(a0); }
inline void QtRenderStatus(int a0, int a1) { g_sfmFrontendApi.QtRenderStatus(a0, a1); }
inline char const * QtRequestedMap() { return g_sfmFrontendApi.QtRequestedMap(); }
inline void QtRestoreMap(char const *a0) { g_sfmFrontendApi.QtRestoreMap(a0); }
inline char const * QtSessionMap() { return g_sfmFrontendApi.QtSessionMap(); }
inline void QtLoadHeartbeat(int a0) { g_sfmFrontendApi.QtLoadHeartbeat(a0); }
inline void QtRigOwner(void const *a0, int a1) { g_sfmFrontendApi.QtRigOwner(a0, a1); }
inline void QtSampleProgress(int a0, int a1) { g_sfmFrontendApi.QtSampleProgress(a0, a1); }
inline void QtScaleLayer(void const *a0, void const *a1, bool a2) { g_sfmFrontendApi.QtScaleLayer(a0, a1, a2); }
inline void QtScaledLens(void const *a0, void const *a1, char const *a2, int a3) { g_sfmFrontendApi.QtScaledLens(a0, a1, a2, a3); }
inline void QtScaledLightCone(void const *a0, void const *a1, char const *a2, int a3) { g_sfmFrontendApi.QtScaledLightCone(a0, a1, a2, a3); }
inline void QtScene(char const *a0, int a1, int a2, char const *a3, char const *a4, float a5, float a6) { g_sfmFrontendApi.QtScene(a0, a1, a2, a3, a4, a5, a6); }
inline void QtSceneCamera(int a0, int a1, char const *a2, void const *a3, void const *a4, bool a5) { g_sfmFrontendApi.QtSceneCamera(a0, a1, a2, a3, a4, a5); }
inline void QtScriptPaths(char const *a0) { g_sfmFrontendApi.QtScriptPaths(a0); }
inline void * QtSessionFilm() { return g_sfmFrontendApi.QtSessionFilm(); }
inline char const * QtSessionOpenError() { return g_sfmFrontendApi.QtSessionOpenError(); }
inline void QtSetOwner(void const *a0, void const *a1) { g_sfmFrontendApi.QtSetOwner(a0, a1); }
inline void QtStart(void *a0, char const *a1, char const *a2, int a3, double a4, int a5) { g_sfmFrontendApi.QtStart(a0, a1, a2, a3, a4, a5); }
inline void QtStartHome() { g_sfmFrontendApi.QtStartHome(); }
inline bool QtStartupParticles(char const *a0) { return g_sfmFrontendApi.QtStartupParticles(a0); }
inline void QtStereoControl(int a0, void const *a1, void const *a2, char const *a3) { g_sfmFrontendApi.QtStereoControl(a0, a1, a2, a3); }
inline void QtStop() { g_sfmFrontendApi.QtStop(); }
inline bool QtTakeMapReload() { return g_sfmFrontendApi.QtTakeMapReload(); }
inline bool QtTakeMapUnload() { return g_sfmFrontendApi.QtTakeMapUnload(); }
inline void QtTimeSample(bool a0) { g_sfmFrontendApi.QtTimeSample(a0); }
inline void QtTimelineElement(int a0, char const *a1, char const *a2, int a3, QtClipRef const &a4, ClipState const &a5, void const *a6, char const *a7) { g_sfmFrontendApi.QtTimelineElement(a0, a1, a2, a3, a4, a5, a6, a7); }
inline void QtTimelineGroup(void const *a0, void const *a1, int a2, char const *a3, char const *a4, int a5, bool a6, bool a7, bool a8) { g_sfmFrontendApi.QtTimelineGroup(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline void QtTimelineTrack(int a0, char const *a1, char const *a2, SoundBinding const &a3, bool a4, bool a5, int a6) { g_sfmFrontendApi.QtTimelineTrack(a0, a1, a2, a3, a4, a5, a6); }
inline void QtTrackHost(SoundTrackHost const &a0) { g_sfmFrontendApi.QtTrackHost(a0); }
inline void QtTransform(void const *a0, int a1, int a2, char const *a3, int a4, TransformRef const &a5, PoseKey const &a6, PoseKey const &a7) { g_sfmFrontendApi.QtTransform(a0, a1, a2, a3, a4, a5, a6, a7); }
inline void QtTransformLayer(void const *a0, bool a1, QtLog const &a2, void const *a3, PoseKey const *a4, int a5, bool (__cdecl*a6)(QtLog const &,int), void const *a7 = nullptr, int a8 = 0, bool a9 = false) { g_sfmFrontendApi.QtTransformLayer(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9); }
inline bool QtValidPresetBinary(char const *a0, int a1) { return g_sfmFrontendApi.QtValidPresetBinary(a0, a1); }
inline bool QtVisible(int a0) { return g_sfmFrontendApi.QtVisible(a0); }
inline bool QtWave(char const *a0, void const *a1, int a2) { return g_sfmFrontendApi.QtWave(a0, a1, a2); }
inline float QtWeight(int a0, char const *a1, float a2) { return g_sfmFrontendApi.QtWeight(a0, a1, a2); }
inline void QtWorldHandle(void const *a0, void const *a1, float const *a2, float const *a3, float const *a4, float const *a5, char const *a6, int a7, bool a8) { g_sfmFrontendApi.QtWorldHandle(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
