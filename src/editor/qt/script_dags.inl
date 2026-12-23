// Keep only GUIDs between calls into the native editor. A structural edit
// replaces the graph and invalidates every live DAG address.
struct ScriptConstraint {
    QString shot;
    int kind;
    float weight=1.f;
    QStringList dags;
    QVector<float> offsets;
    QByteArray name;
    bool controls=false;
    QString group,active,groupId,upSpace,rig,targetGuid;
    float up[3]={0,0,1};
};
static QVector<ScriptConstraint> pendingConstraints;
struct ScriptHandle {
    QString id,control,parent,name,group,attachmentParent;
    bool hasDefault=false;
    float defaults[7]={};
    int parts=0;
    float local[7]={0,0,0,0,0,0,1};
    QVector<PoseKey> samples[2];
    ScriptBakeHandle bake;
};
struct ScriptRig {
    QString shot,set,id,name;
    QVector<ScriptHandle> handles;
    QString temporary;
};
struct ScriptGroup {
    QString id,set,parent,name,rig;
    int visible=-1,selectable=-1,snappable=-1;
    QByteArray color,controlColor;
    bool created=false;
    QStringList order; bool ordered=false; QString hiddenBy;
};
static QVector<ScriptRig> pendingRigs;
static QVector<ScriptGroup> pendingGroups;
static QString activeScriptRig;
struct ScriptSceneNode {
    QString id,shot,parent,name,set,setName,rootGroup,control,pack;
    bool light=false;
    float local[7]={0,0,0,0,0,0,1}, pivot[3]={};
    QMap<QString,QVariant> fields;
    QString colorChannels[3],colorControls[3];
};
static QVector<ScriptSceneNode> pendingScene;
static ScriptSceneNode *sceneNode(const QString &id){
    for(auto &node:pendingScene)if(node.id==id)return &node;
    return nullptr;
}
// Only existing session nodes are retained during a motion transaction.
static QVector<ScriptMotion> motionOps;
#include "script_operators.inl"
static void resetRigState(){
    scriptOperators.clear();pendingScene.clear();motionOps.clear();pendingRoutes.clear();
    activeScriptRig.clear();pendingRigs.clear();pendingGroups.clear();
}
static void *scriptDag(const QString &id){
    auto guid=QByteArray::fromHex(id.toLatin1());
    return guid.size()==16?QtScriptDagById(s.film,guid.constData()):nullptr;
}
static ScriptHandle *newHandle(const QString &id,ScriptRig **owner=nullptr){
    for(auto &rig:pendingRigs)for(auto &h:rig.handles)if(id==h.id){
        if(owner)*owner=&rig;
        return &h;
    }
    return nullptr;
}
#include "script_rig_writer.inl"
#include "script_rig_groups.inl"
#include "script_weights.inl"
#include "script_constraint_writer.inl"
#include "script_ik.inl"
#include "script_constraint_remove.inl"
#include "script_rig_remove.inl"
#include "script_bake.inl"
#include "script_motion.inl"
#include "script_scene_writer.inl"
