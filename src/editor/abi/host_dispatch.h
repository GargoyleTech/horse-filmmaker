#pragma once
#include "editor_abi.h"
#include "game_sound.h"
#include "game_temp.h"

extern const EditorHostApi *g_sfmHostApi;

// Host functions dispatched dynamically through g_sfmHostApi.
inline bool QtAnchorFrame(void *a0, int a1, void * const *a2, void *a3, bool (__cdecl*a4)(void *,void *,float *), float const *a5, float const *a6, float *a7) { return g_sfmHostApi->QtAnchorFrame(a0, a1, a2, a3, a4, a5, a6, a7); }
inline bool QtAnchorPose(void *a0, float const *a1, int a2, void * const *a3, float const *a4, float *a5) { return g_sfmHostApi->QtAnchorPose(a0, a1, a2, a3, a4, a5); }
inline bool QtAnimationAscii(void const *a0, int a1, void *a2, void (__cdecl*a3)(void *,void const *,int)) { return g_sfmHostApi->QtAnimationAscii(a0, a1, a2, a3); }
inline bool QtAnimationAxes(char const *a0, int a1, QtBoneAxes *a2, bool a3 = false) { return g_sfmHostApi->QtAnimationAxes(a0, a1, a2, a3); }
inline void QtAnimationSetElements(int a0, void const *a1, void (__cdecl*a2)(void *,char const *,char const *,char const *,int,void const *,int), void *a3) { g_sfmHostApi->QtAnimationSetElements(a0, a1, a2, a3); }
inline int QtAnimationTick(QtLog const &a0, int a1, bool a2) { return g_sfmHostApi->QtAnimationTick(a0, a1, a2); }
inline void QtApplyMaterialConVars() { g_sfmHostApi->QtApplyMaterialConVars(); }
inline bool QtAudioShotTime(void *a0, void *a1, int a2, int &a3) { return g_sfmHostApi->QtAudioShotTime(a0, a1, a2, a3); }
inline bool QtBakeBiped(LiveChannels const &a0, BipedBinding const *a1, int a2, BipedOutput const *a3, int a4, void *a5, void (__cdecl*a6)(void *,int,int,PoseKey const &)) { return g_sfmHostApi->QtBakeBiped(a0, a1, a2, a3, a4, a5, a6); }
inline bool QtBindSavedBiped(int a0, BipedPart const *a1, int a2, LiveChannels &a3, BipedBinding *a4, char const *a5, void * *a6) { return g_sfmHostApi->QtBindSavedBiped(a0, a1, a2, a3, a4, a5, a6); }
inline void QtBrowseTextures(char const *a0, void *a1, void (__cdecl*a2)(void *,char const *,bool), bool a3 = false) { g_sfmHostApi->QtBrowseTextures(a0, a1, a2, a3); }
inline bool QtBuildBiped(int a0, BipedPart const *a1, int a2, LiveChannels &a3, BipedBinding *a4, void *a5, void (__cdecl*a6)(void *,int,int,PoseKey const &)) { return g_sfmHostApi->QtBuildBiped(a0, a1, a2, a3, a4, a5, a6); }
inline bool QtCaptureScriptMotion(ScriptMotion *a0, int a1) { return g_sfmHostApi->QtCaptureScriptMotion(a0, a1); }
inline bool QtChannelSeries(void *a0, void const *a1, bool a2, void *a3, void (__cdecl*a4)(void *,char const *,int,int,int const *,float const *)) { return g_sfmHostApi->QtChannelSeries(a0, a1, a2, a3, a4); }
inline int QtChannelTime(void *a0, void const *a1) { return g_sfmHostApi->QtChannelTime(a0, a1); }
inline char const * QtCheckDemo(char const *a0, GameRecordSettings &a1) { return g_sfmHostApi->QtCheckDemo(a0, a1); }
inline bool QtCleanLogLayer(void const *a0, double a1, double a2, void *a3, void (__cdecl*a4)(void *,int,void const *,int,int)) { return g_sfmHostApi->QtCleanLogLayer(a0, a1, a2, a3, a4); }
inline void QtClearScriptConstraints() { g_sfmHostApi->QtClearScriptConstraints(); }
inline void QtClearScriptRigs() { g_sfmHostApi->QtClearScriptRigs(); }
inline void QtCloseSequences(SequenceModel *a0) { g_sfmHostApi->QtCloseSequences(a0); }
inline int QtConstantChannelLog(void *a0, void const *a1) { return g_sfmHostApi->QtConstantChannelLog(a0, a1); }
inline int QtConvertLayer(void *a0, void const *a1, bool a2, void *a3, void (__cdecl*a4)(void *,void const *,int), bool (__cdecl*a5)(void *,int,void const *,void const *,int)) { return g_sfmHostApi->QtConvertLayer(a0, a1, a2, a3, a4, a5); }
inline bool QtDagOrigin(void *a0, float *a1) { return g_sfmHostApi->QtDagOrigin(a0, a1); }
inline bool QtDagPose(void *a0, float *a1) { return g_sfmHostApi->QtDagPose(a0, a1); }
inline bool QtDialogFilterMotion(QtLog const &a0, MotionFilter const &a1, bool a2, int a3, int a4, void *a5, void (__cdecl*a6)(void *,PoseKey const &)) { return g_sfmHostApi->QtDialogFilterMotion(a0, a1, a2, a3, a4, a5, a6); }
inline bool QtDrawStereoFrustum() { return g_sfmHostApi->QtDrawStereoFrustum(); }
inline void QtDropBiped(int a0, LiveChannels &a1, BipedBinding *a2) { g_sfmHostApi->QtDropBiped(a0, a1, a2); }
inline void QtDropScriptDrivers(void *a0) { g_sfmHostApi->QtDropScriptDrivers(a0); }
inline void QtElementClasses(void *a0, void (__cdecl*a1)(void *,char const *,char const *,bool)) { g_sfmHostApi->QtElementClasses(a0, a1); }
inline bool QtElementNeverCopy(void const *a0, char const *a1) { return g_sfmHostApi->QtElementNeverCopy(a0, a1); }
inline bool QtElementReferrers(void *a0, int a1, void (__cdecl*a2)(void *,char const *,char const *,char const *,int,void const *,int), void *a3) { return g_sfmHostApi->QtElementReferrers(a0, a1, a2, a3); }
inline void QtEndSurfaceTrace() { g_sfmHostApi->QtEndSurfaceTrace(); }
inline bool QtEngineFrameSync(float a0) { return g_sfmHostApi->QtEngineFrameSync(a0); }
inline bool QtEngineStatus(float &a0, float &a1) { return g_sfmHostApi->QtEngineStatus(a0, a1); }
inline bool QtFaceposerModel(void *a0, int a1, bool a2, bool &a3, void *a4, void (__cdecl*a5)(void *,char const *,float,float), void (__cdecl*a6)(void *,char const *,char const *)) { return g_sfmHostApi->QtFaceposerModel(a0, a1, a2, a3, a4, a5, a6); }
inline bool QtFacialExport(void const *a0, void const *a1, void const *a2, void *a3, void (__cdecl*a4)(void *,void const *,int)) { return g_sfmHostApi->QtFacialExport(a0, a1, a2, a3, a4); }
inline int QtFilterLayer(void *a0, void const *a1, float a2, int a3, QtRotationPlan const *a4, void *a5, void (__cdecl*a6)(void *,int,int const *,void const *,int const *), bool (__cdecl*a7)(void *,int,void const *,void const *,int,int const *)) { return g_sfmHostApi->QtFilterLayer(a0, a1, a2, a3, a4, a5, a6, a7); }
inline bool QtFilterMotion(QtLog const &a0, MotionFilter const &a1, int a2, PoseKey const *a3, int a4, int const *a5, int a6, void *a7, void (__cdecl*a8)(void *,PoseKey const &)) { return g_sfmHostApi->QtFilterMotion(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline bool QtFlattenLog(void *a0, void const *a1, float a2, int a3, int a4, void *a5, void (__cdecl*a6)(void *,PoseKey const &), bool &a7, bool &a8) { return g_sfmHostApi->QtFlattenLog(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline int QtFlexSide(FlexPose const *a0, int a1, int a2) { return g_sfmHostApi->QtFlexSide(a0, a1, a2); }
inline bool QtFloatOutputAvailable() { return g_sfmHostApi->QtFloatOutputAvailable(); }
inline void QtFlySpeeds(float &a0, float &a1) { g_sfmHostApi->QtFlySpeeds(a0, a1); }
inline void QtFreeImageBuffers(void *a0) { g_sfmHostApi->QtFreeImageBuffers(a0); }
inline bool QtGameRelativePath(char const *a0, char *a1, int a2) { return g_sfmHostApi->QtGameRelativePath(a0, a1, a2); }
inline void QtGatherLayerIds(void *a0, void const *a1, void *a2, void (__cdecl*a3)(void *,void const *,bool)) { g_sfmHostApi->QtGatherLayerIds(a0, a1, a2, a3); }
inline char const * QtGenerateSamples(void *a0, void *a1, double a2, int a3, int a4, int a5, void *a6, void * *a7, int a8, int a9, float a10, CameraPose const *a11, void *a12, void (__cdecl*a13)(void *,int,int,int,PoseKey const &)) { return g_sfmHostApi->QtGenerateSamples(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13); }
inline bool QtGetConVarFloat(char const *a0, float &a1) { return g_sfmHostApi->QtGetConVarFloat(a0, a1); }
inline bool QtGetConVarInt(char const *a0, int &a1) { return g_sfmHostApi->QtGetConVarInt(a0, a1); }
inline bool QtGetConVarString(char const *a0, char *a1, int a2) { return g_sfmHostApi->QtGetConVarString(a0, a1, a2); }
inline int QtGetMaterials(int a0, void *a1, int a2) { return g_sfmHostApi->QtGetMaterials(a0, a1, a2); }
inline bool QtGraphChannelNames(QtLog const &a0, void *a1, char *a2, int a3, char *a4, int a5) { return g_sfmHostApi->QtGraphChannelNames(a0, a1, a2, a3, a4, a5); }
inline int QtGraphNumberLocal(QtLog const &a0, int a1) { return g_sfmHostApi->QtGraphNumberLocal(a0, a1); }
inline bool QtGraphNumberTick(QtLog const &a0, int a1, int a2, float a3, int &a4) { return g_sfmHostApi->QtGraphNumberTick(a0, a1, a2, a3, a4); }
inline bool QtGraphicsAdapter(char *a0, int a1, unsigned int &a2, unsigned int &a3) { return g_sfmHostApi->QtGraphicsAdapter(a0, a1, a2, a3); }
inline void QtGraphicsDiagnostics(char *a0, int a1, char *a2, int a3, int &a4) { g_sfmHostApi->QtGraphicsDiagnostics(a0, a1, a2, a3, a4); }
inline bool QtHL2Phonemes(void *a0, void (__cdecl*a1)(void *,char const *,int)) { return g_sfmHostApi->QtHL2Phonemes(a0, a1); }
inline int QtHandleParents(void *a0, bool a1, void const * *a2, int a3) { return g_sfmHostApi->QtHandleParents(a0, a1, a2, a3); }
inline bool QtHasScale(void *a0) { return g_sfmHostApi->QtHasScale(a0); }
inline void QtImportPresetGroup(char const *a0, int a1, void (__cdecl*a2)(void *,char const *,char const *,char const *,int,float const *), QtMountedReader const &a3) { g_sfmHostApi->QtImportPresetGroup(a0, a1, a2, a3); }
inline bool QtInspectInfo(int a0, void const *a1, FieldData &a2) { return g_sfmHostApi->QtInspectInfo(a0, a1, a2); }
inline bool QtInstallEyes(void *a0, int a1, bool a2, LiveChannels &a3, LiveEyes &a4) { return g_sfmHostApi->QtInstallEyes(a0, a1, a2, a3, a4); }
inline bool QtInstallScale(void *a0, void *a1, char const *a2, bool a3, LiveChannels &a4, QtLog &a5) { return g_sfmHostApi->QtInstallScale(a0, a1, a2, a3, a4, a5); }
inline int QtLayerStorage(void *a0, void const *a1) { return g_sfmHostApi->QtLayerStorage(a0, a1); }
inline bool QtLensActive(QtLog const &a0, int a1) { return g_sfmHostApi->QtLensActive(a0, a1); }
inline bool QtLightPose(int a0, CameraPose &a1, float *a2 = nullptr) { return g_sfmHostApi->QtLightPose(a0, a1, a2); }
inline bool QtLinkAccepts(char const *a0, char const *a1) { return g_sfmHostApi->QtLinkAccepts(a0, a1); }
inline bool QtLinkInfo(void *a0, int a1, char const *a2, int a3, void const *a4, FieldData &a5, char const * &a6, int &a7, bool &a8) { return g_sfmHostApi->QtLinkInfo(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline bool QtLinkRemovable(void *a0, int a1, char const *a2) { return g_sfmHostApi->QtLinkRemovable(a0, a1, a2); }
inline void QtLinkTypes(char const *a0, void *a1, void (__cdecl*a2)(void *,char const *)) { g_sfmHostApi->QtLinkTypes(a0, a1, a2); }
inline bool QtLockBake(void *a0, void *a1, int a2, double a3, void *a4, void *a5, int a6, int a7, QtLog const *a8, QtLog const *a9, void *a10, void (__cdecl*a11)(void *,int,PoseKey const &)) { return g_sfmHostApi->QtLockBake(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11); }
inline bool QtLockSet(void *a0, void *a1, int a2) { return g_sfmHostApi->QtLockSet(a0, a1, a2); }
inline void const * QtLockTarget(void *a0, int &a1) { return g_sfmHostApi->QtLockTarget(a0, a1); }
inline bool QtLockWouldCycle(void *a0, void *a1) { return g_sfmHostApi->QtLockWouldCycle(a0, a1); }
inline bool QtLooseModelPath(char const *a0, char *a1, int a2) { return g_sfmHostApi->QtLooseModelPath(a0, a1, a2); }
inline bool QtLooseSoundPath(char const *a0, char *a1, int a2) { return g_sfmHostApi->QtLooseSoundPath(a0, a1, a2); }
inline bool QtLooseTexturePath(char const *a0, char *a1, int a2) { return g_sfmHostApi->QtLooseTexturePath(a0, a1, a2); }
inline int QtMapLoadState(char const *a0) { return g_sfmHostApi->QtMapLoadState(a0); }
inline bool QtMapView(char const *a0, CameraPose &a1) { return g_sfmHostApi->QtMapView(a0, a1); }
inline bool QtMaterialNames(int a0, void *a1, void (__cdecl*a2)(void *,char const *,char const *,int,void const *)) { return g_sfmHostApi->QtMaterialNames(a0, a1, a2); }
inline bool QtMaterialNode(void *a0, void const *a1, char const *a2, char const *a3) { return g_sfmHostApi->QtMaterialNode(a0, a1, a2, a3); }
inline int QtMissingMods(char *a0, int a1, void *a2, void (__cdecl*a3)(void *,char const *)) { return g_sfmHostApi->QtMissingMods(a0, a1, a2, a3); }
inline bool QtModelAttachmentPose(int a0, char const *a1, ModelPose *a2) { return g_sfmHostApi->QtModelAttachmentPose(a0, a1, a2); }
inline bool QtModelHull(char const *a0, float *a1, float *a2) { return g_sfmHostApi->QtModelHull(a0, a1, a2); }
inline bool QtModelPreview(char const *a0, BonePose const *a1, int a2, ModelPreview const &a3, unsigned char *a4) { return g_sfmHostApi->QtModelPreview(a0, a1, a2, a3, a4); }
inline void QtModelProcedures(int a0, bool a1) { g_sfmHostApi->QtModelProcedures(a0, a1); }
inline bool QtMotionEdges(QtLog const &a0, int a1, int const *a2, bool a3, PoseKey *a4) { return g_sfmHostApi->QtMotionEdges(a0, a1, a2, a3, a4); }
inline float QtMotionFalloff(float a0, int a1) { return g_sfmHostApi->QtMotionFalloff(a0, a1); }
inline bool QtMotionLayerTick(QtLog const &a0, int a1, int &a2) { return g_sfmHostApi->QtMotionLayerTick(a0, a1, a2); }
inline bool QtMotionMapTick(int const *a0, int const *a1, int a2, int a3, int &a4) { return g_sfmHostApi->QtMotionMapTick(a0, a1, a2, a3, a4); }
inline bool QtMotionRangeTicks(QtLog const &a0, int const *a1, int *a2, int a3, int &a4) { return g_sfmHostApi->QtMotionRangeTicks(a0, a1, a2, a3, a4); }
inline bool QtMotionReduce(QtLog const &a0, int a1, int const *a2, void *a3, void (__cdecl*a4)(void *,PoseKey const &)) { return g_sfmHostApi->QtMotionReduce(a0, a1, a2, a3, a4); }
inline bool QtMotionResample(QtLog const &a0, int a1, int a2, int const *a3, int const *a4, int a5, void *a6, void (__cdecl*a7)(void *,PoseKey const &)) { return g_sfmHostApi->QtMotionResample(a0, a1, a2, a3, a4, a5, a6, a7); }
inline bool QtMotionShotTick(QtLog const &a0, int a1, bool a2, int &a3) { return g_sfmHostApi->QtMotionShotTick(a0, a1, a2, a3); }
inline void QtMountedMaps(void *a0, void (__cdecl*a1)(void *,char const *)) { g_sfmHostApi->QtMountedMaps(a0, a1); }
inline SequenceModel * QtOpenSequences(char const *a0, int a1, void *a2, void (__cdecl*a3)(void *,char const *,int,bool), void (__cdecl*a4)(void *,char const *,int,float,float,float)) { return g_sfmHostApi->QtOpenSequences(a0, a1, a2, a3, a4); }
inline void QtOrbitSpeeds(float &a0, float &a1) { g_sfmHostApi->QtOrbitSpeeds(a0, a1); }
inline bool QtOverlayPreview(char const *a0, int a1, void *a2, void (__cdecl*a3)(void *,unsigned char const *,int,int,bool,int,int,float,bool)) { return g_sfmHostApi->QtOverlayPreview(a0, a1, a2, a3); }
inline bool QtParticleSheet(char const *a0, void *a1, void (__cdecl*a2)(void *,unsigned char const *,int,int,int,int const *,int const *,float const *,int)) { return g_sfmHostApi->QtParticleSheet(a0, a1, a2); }
inline void QtParticleSpan(QtLog const &a0, int a1, int a2) { g_sfmHostApi->QtParticleSpan(a0, a1, a2); }
inline void QtPhonemeDefaults(void *a0, void (__cdecl*a1)(void *,char const *)) { g_sfmHostApi->QtPhonemeDefaults(a0, a1); }
inline char const * QtPhonemeDescription(char const *a0, int &a1) { return g_sfmHostApi->QtPhonemeDescription(a0, a1); }
inline bool QtPlayScriptFrame(void *a0, int a1) { return g_sfmHostApi->QtPlayScriptFrame(a0, a1); }
inline int QtPlotPointTriangle() { return g_sfmHostApi->QtPlotPointTriangle(); }
inline void QtPreviewTempEnts(void * const *a0, int a1) { g_sfmHostApi->QtPreviewTempEnts(a0, a1); }
inline int QtProceduralBones(int a0, int *a1, int a2, bool &a3, PoseKey *a4 = nullptr) { return g_sfmHostApi->QtProceduralBones(a0, a1, a2, a3, a4); }
inline bool QtProcedureTracks(LiveChannels &a0, int a1, TransformRef const *a2, LiveTransform *a3) { return g_sfmHostApi->QtProcedureTracks(a0, a1, a2, a3); }
inline void QtReadAnchoredPresets(void *a0, int a1, void *a2, void (__cdecl*a3)(void *,char const *,char const *,char const *,bool,float const *), void (__cdecl*a4)(void *,char const *,char const *,char const *,int,float const *)) { g_sfmHostApi->QtReadAnchoredPresets(a0, a1, a2, a3, a4); }
inline void QtReadAnimatedPresets(void *a0, int a1, void *a2, void (__cdecl*a3)(void *,char const *,char const *,char const *,int,PoseKey const *,int)) { g_sfmHostApi->QtReadAnimatedPresets(a0, a1, a2, a3); }
inline bool QtReadAnimation(char const *a0, int a1, double a2, void *a3, void (__cdecl*a4)(void *,char const *,char const *,int,PoseKey const *,int,int const *,int,int const *,QtRawCurve const *)) { return g_sfmHostApi->QtReadAnimation(a0, a1, a2, a3, a4); }
inline bool QtReadBakeLayer(void const *a0, void *a1, void (__cdecl*a2)(void *,int,void const *,int,int)) { return g_sfmHostApi->QtReadBakeLayer(a0, a1, a2); }
inline void QtReadBoneStyle(QtBoneStyle &a0) { g_sfmHostApi->QtReadBoneStyle(a0); }
inline void QtReadFacePresets(void *a0, int a1, char const *a2, void *a3, void (__cdecl*a4)(void *,char const *,char const *,char const *,int,float const *), QtMountedReader const *a5) { g_sfmHostApi->QtReadFacePresets(a0, a1, a2, a3, a4, a5); }
inline bool QtReadLayerStack(void *a0, void const *a1, int a2, int a3, void *a4, void (__cdecl*a5)(void *,int,void const *,PoseKey const *), int a6 = 0) { return g_sfmHostApi->QtReadLayerStack(a0, a1, a2, a3, a4, a5, a6); }
inline MapHeaderInfo QtReadMapHeader(char const *a0) { return g_sfmHostApi->QtReadMapHeader(a0); }
inline void QtReadScenePresets(bool a0, void *a1, void (__cdecl*a2)(void *,char const *,char const *,char const *,int,float const *), QtMountedReader const &a3) { g_sfmHostApi->QtReadScenePresets(a0, a1, a2, a3); }
inline bool QtReadTFItems(void *a0, void (__cdecl*a1)(void *,char const *,char const *,char const *,char const *,int), void (__cdecl*a2)(void *,char const *,int)) { return g_sfmHostApi->QtReadTFItems(a0, a1, a2); }
inline void QtReadTransformBindings(void *a0, int a1, void *a2, void (__cdecl*a3)(void *,char const *,void const *,bool)) { g_sfmHostApi->QtReadTransformBindings(a0, a1, a2, a3); }
inline void QtReadTransformPresets(void *a0, int a1, void *a2, void (__cdecl*a3)(void *,char const *,char const *,void const *,bool,float const *)) { g_sfmHostApi->QtReadTransformPresets(a0, a1, a2, a3); }
inline bool QtRenderHardware(int &a0, int &a1, int &a2, int &a3) { return g_sfmHostApi->QtRenderHardware(a0, a1, a2, a3); }
inline bool QtResizableArray(void *a0, int a1, char const *a2, FieldData &a3) { return g_sfmHostApi->QtResizableArray(a0, a1, a2, a3); }
inline void QtRestoreScriptPlayback() { g_sfmHostApi->QtRestoreScriptPlayback(); }
inline void QtRestoreScriptReferencePose() { g_sfmHostApi->QtRestoreScriptReferencePose(); }
inline int QtRotationSamples(QtRotationPlan const &a0) { return g_sfmHostApi->QtRotationSamples(a0); }
inline bool QtSampleAudioListener(void *a0, void *a1, int a2, int a3, CameraPose &a4) { return g_sfmHostApi->QtSampleAudioListener(a0, a1, a2, a3, a4); }
inline bool QtSampleLayerDraft(void *a0, void const *a1, int a2, int a3, PoseKey const *a4, int a5, int const *a6, PoseKey *a7) { return g_sfmHostApi->QtSampleLayerDraft(a0, a1, a2, a3, a4, a5, a6, a7); }
inline bool QtSampleProcedures(int a0, void *a1, int a2, int a3, int a4, void *a5, void (__cdecl*a6)(void *,int,int,PoseKey const &)) { return g_sfmHostApi->QtSampleProcedures(a0, a1, a2, a3, a4, a5, a6); }
inline void QtScenePresetBindings(void *a0, void *a1, void (__cdecl*a2)(void *,void const *,bool,char const *,void const *,bool)) { g_sfmHostApi->QtScenePresetBindings(a0, a1, a2); }
inline int QtScriptAttachment(void *a0, char const *a1, float *a2, FieldData *a3, FieldData *a4, FieldData *a5) { return g_sfmHostApi->QtScriptAttachment(a0, a1, a2, a3, a4, a5); }
inline char const * QtScriptBakeHandles(void *a0, void *a1, double a2, ScriptBakeHandle const *a3, int a4, int &a5, void *a6, void (__cdecl*a7)(void *,int,int,PoseKey const &)) { return g_sfmHostApi->QtScriptBakeHandles(a0, a1, a2, a3, a4, a5, a6, a7); }
inline bool QtScriptBakeMotion(void *a0, void *a1, double a2, int a3, ScriptBakeOutput const *a4, int a5, void *a6, void (__cdecl*a7)(void *,int,PoseKey const &,PoseKey const &), int const *a8, int a9, int const *a10) { return g_sfmHostApi->QtScriptBakeMotion(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
inline bool QtScriptBeginRig(void *a0, char const *a1, FieldData &a2) { return g_sfmHostApi->QtScriptBeginRig(a0, a1, a2); }
inline bool QtScriptClock(void *a0, void *a1, double a2, int a3, int a4, bool a5, int &a6, int &a7, int &a8) { return g_sfmHostApi->QtScriptClock(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline char const * QtScriptControlledName(void *a0) { return g_sfmHostApi->QtScriptControlledName(a0); }
inline bool QtScriptCreateHandle(void *a0, void *a1, char const *a2, float const *a3, int a4, FieldData &a5, FieldData &a6) { return g_sfmHostApi->QtScriptCreateHandle(a0, a1, a2, a3, a4, a5, a6); }
inline void * QtScriptDagById(void *a0, void const *a1) { return g_sfmHostApi->QtScriptDagById(a0, a1); }
inline bool QtScriptDagElement(void *a0, void *a1, FieldData &a2) { return g_sfmHostApi->QtScriptDagElement(a0, a1, a2); }
inline int QtScriptFrame(int a0, float a1, int a2) { return g_sfmHostApi->QtScriptFrame(a0, a1, a2); }
inline bool QtScriptHandleLocal(void *a0, float *a1) { return g_sfmHostApi->QtScriptHandleLocal(a0, a1); }
inline bool QtScriptHasConstraint(void *a0) { return g_sfmHostApi->QtScriptHasConstraint(a0); }
inline bool QtScriptIK(void *a0, void *a1, void *a2, void *a3, void *a4, bool a5, float const *a6, float *a7, char const *a8, bool a9, FieldData &a10) { return g_sfmHostApi->QtScriptIK(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10); }
inline bool QtScriptMotion(void *a0, void *a1, double a2, int a3, ScriptMotion const *a4, int a5, void *a6, void (__cdecl*a7)(void *,void *,int,PoseKey const &)) { return g_sfmHostApi->QtScriptMotion(a0, a1, a2, a3, a4, a5, a6, a7); }
inline bool QtScriptMotionPose(ScriptMotion const *a0, int a1, void * *a2, int a3, int a4, void *a5, float *a6) { return g_sfmHostApi->QtScriptMotionPose(a0, a1, a2, a3, a4, a5, a6); }
inline bool QtScriptOffsets(int a0, void *a1, void * *a2, int a3, bool a4, float a5, float *a6, char const *a7, bool a8, float const *a9, void *a10, FieldData &a11) { return g_sfmHostApi->QtScriptOffsets(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11); }
inline bool QtScriptParentHandle(void *a0, void *a1, bool a2) { return g_sfmHostApi->QtScriptParentHandle(a0, a1, a2); }
inline bool QtScriptReferencePose(void *a0, void * *a1, int a2) { return g_sfmHostApi->QtScriptReferencePose(a0, a1, a2); }
inline bool QtScriptRigGroup(void *a0, char const *a1, FieldData &a2) { return g_sfmHostApi->QtScriptRigGroup(a0, a1, a2); }
inline bool QtScriptSceneDag(void *a0, char const *a1, bool a2, FieldData &a3, FieldData &a4) { return g_sfmHostApi->QtScriptSceneDag(a0, a1, a2, a3, a4); }
inline bool QtScriptSceneMove(void *a0, bool a1, float const *a2, int a3, void *a4, bool a5) { return g_sfmHostApi->QtScriptSceneMove(a0, a1, a2, a3, a4, a5); }
inline bool QtScriptSceneParent(void *a0, void *a1, bool a2) { return g_sfmHostApi->QtScriptSceneParent(a0, a1, a2); }
inline bool QtScriptSceneSolve(void *a0) { return g_sfmHostApi->QtScriptSceneSolve(a0); }
inline bool QtScriptSelectionPose(void * *a0, int a1, int a2, void *a3, float *a4) { return g_sfmHostApi->QtScriptSelectionPose(a0, a1, a2, a3, a4); }
inline bool QtScriptValue(void *a0, int a1, void const *a2, char const *a3, int a4, FieldData &a5) { return g_sfmHostApi->QtScriptValue(a0, a1, a2, a3, a4, a5); }
inline bool QtScriptVector(void *a0, float *a1) { return g_sfmHostApi->QtScriptVector(a0, a1); }
inline bool QtSequenceDrivePose(SequenceModel *a0, SequenceMix &a1, float a2, float a3) { return g_sfmHostApi->QtSequenceDrivePose(a0, a1, a2, a3); }
inline float QtSequenceDuration(SequenceModel *a0, SequenceMix const &a1) { return g_sfmHostApi->QtSequenceDuration(a0, a1); }
inline unsigned int QtSequencePoseMask(SequenceModel *a0, int a1) { return g_sfmHostApi->QtSequencePoseMask(a0, a1); }
inline bool QtSequenceSample(SequenceModel *a0, SequenceMix const &a1, float a2, float a3, BonePose *a4, int a5, BonePose *a6, SequenceRootState *a7, SequenceInput const *a8) { return g_sfmHostApi->QtSequenceSample(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline bool QtSetConVarFloat(char const *a0, float a1) { return g_sfmHostApi->QtSetConVarFloat(a0, a1); }
inline bool QtSetConVarInt(char const *a0, int a1) { return g_sfmHostApi->QtSetConVarInt(a0, a1); }
inline bool QtSetConVarString(char const *a0, char const *a1) { return g_sfmHostApi->QtSetConVarString(a0, a1); }
inline void QtSetExportTargetMbOverride(int a0) { g_sfmHostApi->QtSetExportTargetMbOverride(a0); }
inline bool QtSetMaterials(int a0, void const *a1, int a2) { return g_sfmHostApi->QtSetMaterials(a0, a1, a2); }
inline void QtSoundCatalog(void *a0, void (__cdecl*a1)(void *,char const *,char const *,char const *,float,int,int)) { g_sfmHostApi->QtSoundCatalog(a0, a1); }
inline void QtSpeechMap(void *a0, int a1, void *a2, void (__cdecl*a3)(void *,char const *,char const *)) { g_sfmHostApi->QtSpeechMap(a0, a1, a2, a3); }
inline int QtSpeechTick(QtLog const &a0, int a1) { return g_sfmHostApi->QtSpeechTick(a0, a1); }
inline void QtStandardPhonemes(void *a0, void (__cdecl*a1)(void *,char const *)) { g_sfmHostApi->QtStandardPhonemes(a0, a1); }
inline bool QtSurfaceTrace(float const *a0, float const *a1, int const *a2, int a3, float *a4, float *a5, int &a6) { return g_sfmHostApi->QtSurfaceTrace(a0, a1, a2, a3, a4, a5, a6); }
inline bool QtSurfaceTraceTriangle(float *a0) { return g_sfmHostApi->QtSurfaceTraceTriangle(a0); }
inline void QtSurfaceTriangles(int a0, void *a1, void (__cdecl*a2)(void *,float const *,int)) { g_sfmHostApi->QtSurfaceTriangles(a0, a1, a2); }
inline bool QtSwapImageBuffers(void * *a0, unsigned char const *a1, float const *a2, float const *a3, float const *a4, int a5, int a6, unsigned int a7) { return g_sfmHostApi->QtSwapImageBuffers(a0, a1, a2, a3, a4, a5, a6, a7); }
inline void QtSwitchSavedBiped(void *a0, LiveChannels const &a1, BipedBinding const *a2, int a3, bool a4) { g_sfmHostApi->QtSwitchSavedBiped(a0, a1, a2, a3, a4); }
inline bool QtTemporaryRigElement(void *a0, void const *a1) { return g_sfmHostApi->QtTemporaryRigElement(a0, a1); }
inline bool QtTemporaryScriptElement(void *a0, void const *a1) { return g_sfmHostApi->QtTemporaryScriptElement(a0, a1); }
inline bool QtTexturePreview(char const *a0, int a1, void *a2, void (__cdecl*a3)(void *,unsigned char const *,int,int,int,int,int)) { return g_sfmHostApi->QtTexturePreview(a0, a1, a2, a3); }
inline char const * QtTransformPath(void *a0, void *a1, void *a2, double a3, int const *a4, int a5, float *a6, bool a7 = false, float const *a8 = nullptr) { return g_sfmHostApi->QtTransformPath(a0, a1, a2, a3, a4, a5, a6, a7, a8); }
inline bool QtTrimLogLayer(void const *a0, int a1, int a2, void *a3, void (__cdecl*a4)(void *,int,void const *,int,int)) { return g_sfmHostApi->QtTrimLogLayer(a0, a1, a2, a3, a4); }
inline float QtTxformSensitivity() { return g_sfmHostApi->QtTxformSensitivity(); }
inline bool QtValidMap(char const *a0) { return g_sfmHostApi->QtValidMap(a0); }
inline bool QtVoidField(void *a0, int a1, char const *a2, FieldData &a3) { return g_sfmHostApi->QtVoidField(a0, a1, a2, a3); }
inline bool QtWorkshopPath(char const *a0, char *a1, int a2) { return g_sfmHostApi->QtWorkshopPath(a0, a1, a2); }
inline void QtWriteCurveKeys(QtLog const &a0, bool a1, int a2, PoseKey const *a3) { g_sfmHostApi->QtWriteCurveKeys(a0, a1, a2, a3); }

// Frontend callbacks implemented by this frontend DLL.
void QtAimWork(EditorRequest &);
void QtAnimationGroup(char const *, char const *, unsigned int);
void QtAnimationGroupStyle(char const *, unsigned int, unsigned int, int);
void QtAudioReadWarning(char const *, char const *);
void QtBindConsole(ConsoleService);
void QtBindConsoleFlush(void (__cdecl*)(void));
void QtBindFields(bool (__cdecl*)(void *,int,void const *,char const *,int,FieldData &,int,void const *), bool (__cdecl*)(void *,int,void const *,char const *,int,FieldAction,FieldData &));
void QtBoneGroup(void const *, char const *, unsigned int);
void QtBookmarks(QtMarkHost const &, void const *, int, int, QtMarkSet const *);
bool QtCacheSourceMap(char const *);
void QtCameraGroup(int, ShotCameraHost const &);
void QtCameraPose(CameraPose const &);
void QtChannelTarget(void const *, void const *, char const *);
void QtClip(int, char const *, char const *, QtClipRef const &, ClipState const &, char const *, char const *);
void QtClipsReady();
void QtCloseSession();
void QtConsoleExportImage(bool);
void QtConsoleLine(char const *, int, int, int, bool = false);
void QtConsoleReleaseMouseCapture();
void QtConsoleStyleSheet(int);
void QtConsoleWatchFileRemove(char const *);
void QtControlGroup(void const *, char const *, int, unsigned int);
char const * QtCurrentPath();
void QtDrivenField(void const *, char const *);
void QtElementId(int, void const *);
void QtEndScene();
void QtExportEye(unsigned char const *, int, int, int, int, float const *, float const *, float const *);
void QtEyeOwner(void const *, int);
void QtEyePoint(int, float const *, float const *);
void QtFilmOverlay(void const *, void const *);
bool QtFinishResolved(unsigned char const *, int, int, int, float const * = nullptr, float const * = nullptr, float const * = nullptr);
void QtFlex(int, char const *, float);
void QtFlushSoundSampleCache();
void QtFrustumResult(int, int, int, float, float, FrustumObject const *, int, int);
void QtGameClose();
GameCommand QtGameCommand(CameraPose &, bool &, bool &, GameRecordSettings &);
bool QtGameOpen(void *);
bool QtGamePump();
void QtGameStandby();
bool QtGameStartRequested();
void QtGameStatus(char const *);
void QtGraphBookmarks(void const *, int, int const *, int const * = nullptr, bool = false);
void QtInspect(void (__cdecl*)(int,char const *,int,void (__cdecl*)(void *,char const *,char const *,char const *,int,void const *,int),void *), int, int, int);
void QtItem(int, int, char const *, char const *, char const *, int = -1, void const * = nullptr);
void QtLight(void const *, void const *, int, char const *, LightState const &);
void QtLightComponent(void const *, void const *, char const *);
void QtLightDriven(void const *, char const *);
void QtMapLoaded(bool);
void QtMapUnloaded();
void QtModelHost(void const *, ModelHost const &, char const *);
void QtMotionDefaults(MotionRecipe const &);
void QtNarrationPath(char const *);
bool QtOpenEditable(char const *, char *, int, bool (__cdecl*)(char const *,char *,int));
void QtOpenError(char const *);
void QtOriginalModel(int, char const *, void const *, void const *, char const *, bool);
void QtParticleCatalog(IMovieParticleCatalog *);
bool QtParticleData(int, void const *, void const * &, void const * &, int &);
void QtParticleFactories(IMovieParticleFactories *);
void QtParticleInstances(IMovieParticleInstances *);
void QtParticleKeys(QtLog const &, void const *, int, int, char const *, char const *, void const *, int, void const *, int, int, int, int const *, float const *);
void QtParticleTransform(void const *, int, void const *);
char const * QtPendingSession(char const * *, int *, char const * *, char const * *);
void QtPresent(unsigned char const *, ViewFraming const &, int, bool = false, int = 1, int = 1);
void QtPreviewCommands(int, void const *);
void QtProgressiveSettings(int, int);
bool QtPump(EditorRequest &);
bool QtQueueResolved(int);
void QtRecordEnd(bool, char const *);
void QtRecordEntity(GameEntitySample const &);
void QtRecordGroup(int, char const *);
void QtRecordParticle(int, int, char const *, int, bool, int, GameEntityPose const *, int const *);
void QtRecordProgress(double, int);
void QtRecordSample(GameCameraSample const &);
void QtRecordSound(GameSoundEvent const &);
void QtRecordTemp(GameTempEvent const &);
void QtRefreshLens(EditorRequest &);
void QtRegisterLog(QtLog const &, int, int, char const *, char const *, void const *, int, int const *, float const *, float);
void QtRenderCapabilities(bool, bool);
void QtRenderError(char const *);
void QtRenderStatus(int, int);
char const * QtRequestedMap();
void QtRestoreMap(char const *);
char const * QtSessionMap();
void QtLoadHeartbeat(int);
void QtRigOwner(void const *, int);
void QtSampleProgress(int, int);
void QtScaleLayer(void const *, void const *, bool);
void QtScaledLens(void const *, void const *, char const *, int);
void QtScaledLightCone(void const *, void const *, char const *, int);
void QtScene(char const *, int, int, char const *, char const *, float, float);
void QtSceneCamera(int, int, char const *, void const *, void const *, bool);
void QtScriptPaths(char const *);
void * QtSessionFilm();
char const * QtSessionOpenError();
void QtSetOwner(void const *, void const *);
void QtStart(void *, char const *, char const *, int, double, int);
void QtStartHome();
bool QtStartupParticles(char const *);
void QtStereoControl(int, void const *, void const *, char const *);
void QtStop();
bool QtTakeMapReload();
bool QtTakeMapUnload();
void QtTimeSample(bool);
void QtTimelineElement(int, char const *, char const *, int, QtClipRef const &, ClipState const &, void const *, char const *);
void QtTimelineGroup(void const *, void const *, int, char const *, char const *, int, bool, bool, bool);
void QtTimelineTrack(int, char const *, char const *, SoundBinding const &, bool, bool, int);
void QtTrackHost(SoundTrackHost const &);
void QtTransform(void const *, int, int, char const *, int, TransformRef const &, PoseKey const &, PoseKey const &);
void QtTransformLayer(void const *, bool, QtLog const &, void const *, PoseKey const *, int, bool (__cdecl*)(QtLog const &,int), void const * = nullptr, int = 0, bool = false);
bool QtValidPresetBinary(char const *, int);
bool QtVisible(int);
bool QtWave(char const *, void const *, int);
float QtWeight(int, char const *, float);
void QtWorldHandle(void const *, void const *, float const *, float const *, float const *, float const *, char const *, int, bool);
