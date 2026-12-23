#pragma once
// Pure C/C++ POD types shared across the ifm.dll <-> frontend DLL boundary.
// Zero Qt headers and zero STL headers.

// Engine-owned strings are copied at the UI boundary.
struct CameraPose {
    float x,y,z,pitch,yaw,roll,fov,focus;
};
using TFItemFn=void(*)(void*,const char*,const char*,const char*,const char*,int);
using MaterialNameFn=void(*)(void*,const char*,const char*,int,const void*);
struct MapHeaderInfo {
    enum Status { InvalidName, Missing, BadHeader, BadDirectory, BadCompression, UnsupportedVersion, Ready };
    Status status=InvalidName;
    int version=0,minimum=0,maximum=0,compressed=0,lump=-1;
    bool hdr=false,ldr=false;
};
enum GameCommand { NoGameCommand,EnterGame,TeleportToView,ResetPlayer,RecordGameCamera };
struct GameRecordSettings {
    enum {Position=1,Rotation=2,Fov=4};
    enum {Players=1,Combat=2,Props=4,Misc=8,Brushes=16,Sprites=32,Effects=64,Particles=128};
    int parts=0,first=0,count=0,lead=5,tail=5,entities=0;
    bool skipStationary=false,sounds=false;
    char demo[260]={},demoMap[260]={};
    bool append=false,snap=false,playerView=true,thirdPerson=false,noclip=false;
    bool waitForStart=false,statusSounds=true;
    double fps=0;
};
static const char *const lensFields[]={"fieldOfView","focalDistance","toneMapScale","bloomScale","aperture","bloomWidth","SSAOBias","SSAOStrength","SSAORadius",
                                      "eyeSeparation","zeroParallaxDistance"};
struct GameEntityPose {float p[3],q[4];};
struct GameSpriteState {
    float frame=0,scale=0,radius=0;
    int mode=0,fx=0;
    unsigned char color[4]={};
};
// PortalRecordingState_t of a recorded portal entity (CPortalRenderable_FlatBasic).
// id and linked are the client entity indices at record time. A Flat Basic portal
// has no Portal 2 look (propPortal false).
struct GamePortalState {
    int id=-1,linked=-1;
    float staticAmount=0,secondaryStatic=0,open=1,halfWidth=0,halfHeight=0;
    bool isPortal2=false,propPortal=true;
};
// The host owns these spans for the duration of the callback.
struct GameEntitySample {
    int id,frame,skin,body,sequence,flags;
    bool brush,player,viewModel,localPlayer,localAttachment;
    const char *path;
    int bones,flexCount;
    const GameEntityPose *poses;
    const float *flex;
    const char *const *boneNames;
    const int *parents;
    const char *const *flexNames;
    const float *target;
    const GameSpriteState *sprite=nullptr;
    unsigned int paintRgb=0;
    int paintedMaterialCount=0;
    const char *const *paintedMaterials=nullptr;
    const char *weaponPaint=nullptr;
    const char *weaponMaterial=nullptr;
    bool weaponOverride=false; // The forced VMT is the same as weaponMaterial.
    const GamePortalState *portal=nullptr;
};
struct GameCameraSample {
    int tick=0;
    bool thirdPerson=false;
    CameraPose pose;
    float lens[sizeof(lensFields)/sizeof(*lensFields)];
};
// Retail posterlayoff_ui.cpp validates the two dimensions independently.
constexpr int QtPosterMaxWidth=32000,QtPosterMaxHeight=18000;
#include "exr_passes.h"
#include "view_framing.h"
struct ExportFramePlan;
struct EditorRequest {
    unsigned exrPasses=0;
    int frame, revision, clipRevision;
    int pendingReadback=-1,exportStop=0;
    // Shared exports (export_team.h). The host fills exportPlan for the frames
    // from exportPlanFirst and sets exportPlanned. A new exportSegment starts at
    // a cut, away from the last frame; exportEvents says which skipped frames
    // leave decals behind. exportHold keeps the renderer idle.
    ExportFramePlan *exportPlan=nullptr;
    int exportPlanFirst=0,exportPlanCount=0,exportSegment=0,exportFirst=0;
    const unsigned char *exportEvents=nullptr;
    char *exportVars=nullptr;
    int exportVarsSize=0;
    bool exportPlanned=false,exportHold=false;
    const void *edgeClip=nullptr;
    int edgeGlobal=0,edgeMedia=0;
    void *previewElement=nullptr;
    int previewStart=0,previewDuration=0,previewOffset=0;
    int frustumQuery;
    bool lightingEnabled=true,rebuildingThumbnail=false;
    bool triggerEffectsInReverse=false,scrubbing=false,showViewTargets=false;
    int outputWidth,outputHeight;
    bool stereo,stereoFlip,floatColor,depth,poster=false,imageSequence=false;
    int previewEye;
    float fov,tone;
    CameraPose work,secondaryPose;
    int draftLight=-1;
    CameraPose draftPose={};
    float draftFovDelta=0;
    bool distinctViews,primaryLight,secondaryLight;
    bool useWork,showSecondary,secondaryWork,secondPass,refine,exporting;
    // Set by a frontend that wants each viewport image at its on-screen size.
    // Without it both views use the backbuffer, as in Game Mode.
    bool fitViews=false;
    ViewSurface surfaces[2];    // Primary and secondary viewport.
    // A one-off picture of one viewport's camera frame at a chosen size.
    int still=0,stillWidth=0,stillHeight=0;
    bool stillSecondary=false;
};
struct FrustumObject {
    unsigned char guid[16];
    float mins[3],maxs[3];
};
struct ClipState {
    int start,duration,offset;
    bool muted,trackMuted;
    int end()const{return start+duration;}
    bool operator==(const ClipState &o)const{
        return start==o.start && duration==o.duration && offset==o.offset && muted==o.muted && trackMuted==o.trackMuted;
    }
    bool operator!=(const ClipState &o)const{return !(*this==o);}
};
struct QtClipRef {
    void *film,*track,*clip;
    const void *clipId,*timeId,*trackId;
    int (*tick)(void*,int);
    int (*global)(void*,int);
    void (*write)(const QtClipRef&,const ClipState&);
    float scale,parentScale,volume;
    int fadeIn,fadeOut;
    float sourceGain=1.f;
    void *ownerShot=nullptr;
    float pitch=1.f;
    bool looping=false;
    // Authored CDmeGameSound source metadata. The current PCM mixer does not
    // yet spatialize these sounds.
    bool gameSound=false,soundStatic=false;
    int soundLevel=0,soundChannel=0,soundFlags=0;
    float soundOrigin[3]={},soundDirection[3]={};
    bool (*mediaRange)(void*,int&,int&)=nullptr;
    const void *soundSource=nullptr;
    bool showWave=false;
    void (*setWaveVisible)(void*,bool)=nullptr;
    void *triggerGroup=nullptr;
    bool (*triggerAt)(const QtClipRef&,int,const char*)=nullptr;
};

// Session-owned objects stay valid until QtStop. Time conversion goes through
// the native film and channel transforms, plus the shot for shot-level tracks.
struct QtLog {
    void *film,*shot,*clip,*layer;
    double fps;
    int (*tick)(const QtLog&,int);
    double (*frame)(const QtLog&,int);
    void (*write)(const QtLog&,int,const int*,const float*);
    // Scalar curve words store the inbound and outbound interpolation
    // together. A zero word inherits the log default.
    int (*curveWord)(const QtLog&,int)=nullptr;
    void (*writeCurve)(const QtLog&,int,const int*,const float*,const int*)=nullptr;
    float (*sampleCurve)(const QtLog&,int)=nullptr;
    bool (*sampleTransform)(const QtLog&,int,float*)=nullptr;
    int defaultCurve=0,curveRightTick=0;
    float curveMin=0,curveMax=1;
    bool curveEdges=false,validLeftEdge=true;
    int layerCount=1;
    bool (*below)(const QtLog&,int,float*)=nullptr;
    void (*lowerTicks)(const QtLog&,int,int,void*,void(*)(void*,int))=nullptr;
    bool movieLevel=false;
};

struct ModelPose {float x,y,z,pitch,yaw,roll;int skin,body;};
struct BonePose {int parent;char name[128];float x,y,z,qx,qy,qz,qw;};
struct ModelPreview {
    int width=400,height=400,skin=0,body=0;
    float pitch=6,yaw=18,distance=1,panX=0,panY=0;
    // mdlpickerrender.res options with CMDLPanel defaults. eye* is the view
    // the eyes keep while Look At Camera is off.
    bool wireframe=false,collision=false,ground=false,lookAtCamera=true;
    float eyePitch=6,eyeYaw=18,eyeDistance=1,eyePanX=0,eyePanY=0;
    // CPotteryWheelPanel Ctrl+drag light manipulator: degrees added to the
    // camera-relative key light.
    float lightYaw=0,lightPitch=0;
};
struct SequenceModel;
struct SequenceMix {
    int index[4]={-1,-1,-1,-1};
    float weight[4]={1,1,1,1};
    float pose[24]={};
};
// Optional root is both the starting transform and the output of extracted motion.
struct SequenceRootState {float previous[4]={};BonePose accumulated={};};
struct SequenceInput {float pos[3],rot[4];unsigned mask;};
struct FlexPose {char name[128];float neutral;};
// A stereo control owns two independent channels with a shared neutral.
struct LightState {
    ModelPose pose;
    float intensity,fov,vertical,distance,nearZ;
    int red,green,blue;
    bool shadows,visible;
};
#include "light_parameters.h"
// Sprite sheet of a particle material (texture_host.inl). False without a sheet.
enum LightDriver {DriveIntensity=1,DriveHorizontal=2,DriveVertical=4,DriveColor=8,DriveNear=16,DriveFar=32,DriveVisibility=64,DriveShadow=128};
struct LiveLight;
struct LiveModel;
struct LiveParticle;
struct ParticleSpec {
    const char *name,*type,*file;
    int count,seed;
    unsigned long long mask;
    float scale;
    const ModelPose *poses;
};
struct IMovieParticleCatalog;
struct IMovieParticleInstances;
struct IMovieParticleFactories;
// Load and precache every definition of a GAME-relative PCF (clip/animation set "particleFiles").
enum class ModelRead { Ok, MissingModel, InvalidModel, MissingVvd, InvalidVvd, MissingVtx, InvalidVtx };
// One model entity of the loaded map (map_entities_host.inl). The pose is
// local to the shot's scene, like an inserted model's.
struct MapModelEntity {
    char path[260];
    char animation[128]; // DefaultAnim; empty selects sequence
    ModelPose pose;
    float scale,cycle;
    int sequence,hammerId;
    bool hidden;         // not drawn when the map starts
};
struct ModelHost {
    void *shot;
    int (*particle)(void*,int,const ParticleSpec*,LiveParticle&);
    void (*particleScale)(int,float);
    ModelRead (*read)(const char *path,void *data,void (*receive)(void *,const char *,int));
    int (*apply)(void *shot,int handle,const char *name,const char *path,const ModelPose *pose,const BonePose *bones,int count,const FlexPose *flex,int numFlex,LiveModel&);
    int (*light)(void *shot,int handle,const char *name,bool created,const LightState *state,LiveLight&,int);
    // Reports the game models already in the shot's scene (element id and
    // scene-local position), then the model entities of the map's BSP.
    bool (*mapModels)(void *shot,const char *map,void *context,
        void (*existing)(void *,const void *id,const char *path,const float *position),
        void (*entity)(void *,const MapModelEntity &));
};

using QtFaceValue=void(*)(void*,const char*,const char*,const char*,int,const float*);
using QtMountedPreset=void(*)(void*,const char* path,const char* group,bool visible,const char* pose);
struct QtMountedReader;
// Embedded static controls, one callback per XYZ position or XYZW rotation.
// The GUID and value pointers are borrowed until the callback returns.
using QtTransformPresetValue=void(*)(void*,const char*,const char*,const void*,bool,const float*);
using QtTransformBinding=void(*)(void*,const char *name,const void *transformId,bool rotation);
using QtImportedTransformValue=void(*)(void*,const char *group,const char *label,const char *control,bool rotation,const float *data);
struct PoseKey {int tick;float v[4];int curve=0;};
// High byte inbound, low byte outbound. A zero word inherits the log
// default. Exponential decay implements only the scalar result.
inline bool QtValidTransformWord(int word){
    return !(unsigned(word)&~0x0f0fu) && (word&255)!=14 && (word>>8)!=14;
}
inline int QtHeldSide(int left,int right){return (left&255)==15?-1:(right>>8)==15?1:0;}
// Animated preset keys use signed shot ticks relative to the captured head.
// Kind 0 is a scalar, 1 a position, 2 an XYZW orientation. Borrowed data.
using QtAnimatedValue=void(*)(void*,const char*,const char*,const char*,int,const PoseKey*,int);
// Absolute XYZ and XYZW. The anchor precedes the selected controls, and
// appears a second time as a target when it is part of controlValues.
// Sample each distinct DAG and ancestor once, starting with its live local XYZ/XYZW.
// Null saved and world capture count+1 world poses. Supply both to resolve count local targets.
using QtAnchorValue=void(*)(void*,const char *group,const char *pose,const char *control,bool anchor,const float *data);
struct QtMountedReader {
    QtMountedPreset info;
    void *values;
    QtImportedTransformValue transform;
    QtAnimatedValue animated;
    QtAnchorValue anchor;
    QtFaceValue anchorFace;
    void (*finish)(void*,void*,bool);
};
// DmeTimeSelection is document-wide. Keep native ticks across shot
// changes and frame rounding. Infinite sides store the sentinel twice.
struct MotionRange {
    int ticks[4]={-2147483647,-2147483647,2147483647,2147483647};
    bool enabled=false,relative=false;
    static const char *field(int i){
        static const char *const names[]={"falloff_left","hold_left","hold_right","falloff_right"};
        return names[i];
    }
    bool operator==(const MotionRange &other)const{
        for(int i=0;i<4;++i)if(ticks[i]!=other.ticks[i])return false;
        return enabled==other.enabled && relative==other.relative;
    }
    bool operator!=(const MotionRange &other)const{return !(*this==other);}
    bool valid()const{
        for(int i=1;i<4;++i)if(ticks[i]<ticks[i-1])return false;
        return ticks[0]>=-2147483647 && ticks[1]<2147483647 && ticks[2]>-2147483647 &&
               (ticks[0]==-2147483647)==(ticks[1]==-2147483647) &&
               (ticks[2]==2147483647)==(ticks[3]==2147483647);
    }
};
struct MotionRecipe {
    float jitter=1,smooth=1,positionJitter=2.5f,positionSmooth=2.5f;
    int jitterPasses=5,smoothPasses=5,stagger=833,interval=100;
    int falloff[2]={6,6};
    MotionRange selection;
};
struct MotionFilter {
    int preset,seed,edge[4],interval,frame,iterations,stagger;
    int falloff[2]={6,6};
    float scale;
};
// Optional unbaked scalar or transform keys. The receiver copies them before the
// temporary animation document is removed from the native data model.
struct QtRawCurve {
    const PoseKey *data=nullptr;
    int count=0,defaultCurve=0;
    float low=0,high=1;
};
// Transform bookmarks are concatenated X, Y, Z with a count for each component.
using QtAnimationReceiver=void(*)(void*,const char*,const char*,int,const PoseKey*,int,const int*,int,const int*,const QtRawCurve*);
struct QtBoneAxes {float pos[3],before[4],after[4];};
struct TransformRef {
    void *transform,*dag;
    void (*sample)(void*,ModelPose&);
    bool (*local)(void*,const CameraPose&,ModelPose&);
    void (*write)(void*,bool,const PoseKey&);
    float pivot[3]={};
    int pivotHandle=-1;
    bool (*setPivot)(int,const float*)=nullptr;
    // Display links are transform identities, independent of edit-space parenting.
    const void *displayParent=nullptr,*displayTarget=nullptr;
    char displayName[96]={};
    bool skeletonShape=false;
};
// Nested DAG controls use their animation set's root handle as owner. Roots use bone -1.
enum { QtDagBone=-4, QtSceneRoot=-5 };

// A tree request only borrows UTF-8 strings during the row callback.
// Field pointers are borrowed only until the next data model operation.
// A negative index denotes a scalar. The attribute type includes the array bit.
struct FieldData {
    const void *id;
    const char *owner;
    const void *value;
    int type,handle;
};
struct ScriptBakeOutput { void *dag; bool rotation; const void *slaveId=nullptr; };
struct ScriptMotion {
    void *dag=nullptr,*reference=nullptr;
    int kind=0,space=0;
    bool relative=false,offset=false,maintain=true;
    float xyz[3]={};
    int mediaTick=0;
    bool captured=false;
    float local[7]={};
};
struct ScriptBakeHandle {
    void *dag=nullptr,*pos=nullptr,*rot=nullptr;
    int parent=-1;
    bool parentSpace=false;
    float offset[7]={0,0,0,0,0,0,1};
};
typedef bool (*FieldAccess)(void *film,int handle,const void *id,const char *name,int index,
                            FieldData &out,int expected,const void *write);
enum FieldAction { CheckField, CreateField, RemoveField };
typedef bool (*FieldSchema)(void *film,int handle,const void *id,const char *name,int type,FieldAction action,FieldData &out);
typedef void (*ElementRow)(void *context,const char *name,const char *kind,const char *value,
                           int element,const void *guid,int count);
struct QtRotationPlan { float axis[3],seconds[4],speed[4]; };
typedef void (*ReadElement)(int handle,const char *array,int offset,ElementRow send,void *context);

struct QtMark {unsigned char guid[16];int time,duration;const char *note,*name;};
struct QtMarkSet {unsigned char guid[16];const char *name;int count;const QtMark *marks;};
struct QtMarkHost {
    void *film,*clip;
    int (*convert)(const QtMarkHost&,int,bool);
    void (*write)(void*,int,int,const QtMarkSet*);
};

struct SoundSettings {
    float gain=1;
    int fadeIn=0,fadeOut=0;
    bool operator==(const SoundSettings &o)const{return gain==o.gain && fadeIn==o.fadeIn && fadeOut==o.fadeOut;}
};
struct SoundBinding {
    QtClipRef base;
    bool muted;
    void (*load)(const char *);
    bool (*insert)(QtClipRef&,const char*,const ClipState&,const SoundSettings&,const char*,int,int);
    void (*remove)(const QtClipRef&);
    void (*mix)(const QtClipRef&,const SoundSettings&);
    float groupGain=1.f,trackGain=1.f;
    void (*setTrack)(void*,float,bool)=nullptr;
    const void *groupId=nullptr;
    int groupHandle=-1,trackHandle=-1;
    void (*solo)(void*,bool)=nullptr;
    float auditionParentGain=1.f;
    bool groupMuted=false;
};

struct SoundTrackHost {
    SoundBinding prototype;
    const void *filmId,*groupId,*narrationGroupId;
    bool (*attach)(SoundBinding&,const char *group,const char *name);
    void (*detach)(const SoundBinding&,const char *group,bool createdGroup);
};

// A generated channel clip uses shot media time directly. Its bounds move
// with the shot, while a slip changes which original samples are visible.
struct LiveChannels {
    QtLog clock;
    int group=-1,start=0,duration=0;
    void (*sync)(LiveChannels&);
    bool (*active)(const QtLog&,int);
};
struct LiveTransform {
    TransformRef ref;
    PoseKey position,orientation;
    QtLog parts[2];
};
// The shell owns the descriptor array. Native references are valid only
// while this set is attached to its original shot.
struct BipedPart {
    enum Role {Follow, Pivot, Hips, Pole, Limb};
    char name[48]={};
    int parent=-1,bone=-1,role=Follow,start=-1,mid=-1,pole=-1;
    char roll[40]={};
    float heel[3]={},toe[3]={};
    // The two rotations are mutually exclusive. Applying the heel first
    // lets the toe inherit only heel motion, retaining its local animation.
    const char *helper(int j)const{
        return j==0?"rig_heel":j==1?"rig_footHelper":j==2?"rig_reverseHeel":"rig_footIK";
    }
    float offset(int j,int axis)const{return (j&1?-1.f:1.f)*(j<2?heel:toe)[axis];}
    const char *expression(int k)const{
        return k?"max(0, (footRoll - 0.5)) * 140":"max(0, (0.5 - footRoll)) * -100";
    }
};
struct BipedBinding {
    LiveTransform pose={};
    QtLog offsets[2]={};
    QtLog roll={};
    void *ops[4]={};
};
using BipedSample=void (*)(void*,int,int,const PoseKey&);
struct BipedOutput {void *dag,*clip;bool rotation;};
struct LiveEyes {
    LiveTransform target;
    QtLog local,convergence;
};
struct LiveModel {
    LiveChannels channels;
    LiveTransform *parts;
    QtLog *flex;
    LiveEyes *eyes=nullptr;
    float scale=1.f; // static root scale of a new model (map "modelscale")
};
struct LiveParticle {
    LiveChannels channels;
    LiveTransform *parts;
    QtLog gates[3];
};
struct LiveLight {
    LiveChannels channels;
    LiveTransform transform;
    QtLog values[LightParamCount];
    bool full;
    const char *texture;
    bool uber,volumetric,frustum;
    int tableAge;   // lightTableAge(): slider table of a restored light
};
// Snapshot taken at the clip head. The pose carries FOV and focus, and
// extra follows lensFields[2..10] for both live channels and the DMX writer.
struct CameraOptics {
    float extra[9]={1.f,.28f,.2f,9.f,.0005f,1.f,15.f,.75f,75.f};
    float nearZ=3.f,farZ=28377.9f;
    int shutterTicks=208;
};
struct LiveCamera {
    CameraOptics optics;
    int createdRoot=-1;
    // Match CDmeCamera::OnConstruction for both live and saved sets.
    static constexpr float EyeSeparation=.75f,ZeroParallaxDistance=75.f;
    LiveChannels channels;
    LiveTransform transform;
    QtLog lens[11];
};
struct ShotCameraHost {
    void *shot;
    bool (*select)(void*,int);
    bool (*local)(void*,CameraPose&);
    int (*insert)(void*,const char*,const CameraPose&,LiveCamera&);
    void (*remove)(void*,int,int);
    bool (*syncRoot)(void*,int&,bool);
    bool (*sampleOptics)(void*,CameraOptics&);
};

// These matrices are sampled on the editor thread and copied immediately.

// The engine owns the console sink. Drain queued messages on the Qt thread.
typedef void (*ConsoleResult)(void *context,const char *name,const char *value,const char *help);
struct ConsoleService {
    void (*submit)(const char *);
    void (*complete)(const char *,ConsoleResult,void *);
    void (*clear)();
};
struct QtBoneStyle {
    enum { Right,Left,Center,Misc,Highlight,Selection };
    int color[6][4]={{255,96,96,255},{128,255,128,255},{255,224,128,255},{192,96,192,255},{0,192,255,255},{255,255,255,255}};
    float radius=2;
    bool solid=true;
};

// Resolve a mounted sound to a loose file, when one exists.
using SoundCatalogSink=void (*)(void*,const char*,const char*,const char*,float,int,int);
// Queue the DmeGameTempEnt targets of these channels clips (QtClipRef::clip)
// for one trigger at the next scene apply (Preview Sound Clips, L).

// Pure-POD views for QtRecordSound / QtRecordTemp (zero STL across the DLL boundary).
struct GameSoundEventView {
    const char *name;
    double time, stop;
    float duration, delay, volume, origin[3], direction[3];
    int pitch, channel, flags, level;
    bool isStatic, looping, stopped, narration;
};
struct GameTempFieldView {
    const char *key;
    int kind; // GameTempValue::Kind
    int integer;
    float number;
    const char *text;
    char color[4];
};
struct GameTempEventView {
    const char *name;
    const GameTempFieldView *fields;
    int fieldCount;
    int frame, modelId;
    double fraction;
};
