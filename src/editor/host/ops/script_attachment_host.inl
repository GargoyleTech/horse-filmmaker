#include "datacache/imdlcache.h"
#include "studio.h"

IMDLCache *QtScriptModelCache();

// Sample the evaluated bone DAG and the studio attachment's full local pose.
// A null output checks only whether the model defines the named attachment.
bool QtModelAttachmentPose(int model,const char *name,ModelPose *world){
    auto game=GetElement<CDmeGameModel>(DmElementHandle_t(model));
    if(!game || !name || !*name)return false;
    auto cache=QtScriptModelCache();
    const char *path=game->GetModelName();
    if(!cache || !path || !*path)return false;
    auto handle=cache->FindMDL(path);
    if(handle==MDLHANDLE_INVALID)return false;
    struct LockedModel {
        IMDLCache *cache;
        MDLHandle_t handle;
        const studiohdr_t *hdr;
        ~LockedModel(){if(hdr)cache->UnlockStudioHdr(handle);cache->Release(handle);}
    } locked={cache,handle,cache->LockStudioHdr(handle)};
    if(!locked.hdr || cache->IsErrorModel(handle))return false;
    CStudioHdr hdr(locked.hdr,cache);
    if(!hdr.SequencesAvailable())return false;
    int index=0,count=hdr.GetNumAttachments();
    while(index<count && stricmp(hdr.pAttachment(index).pszName(),name))++index;
    if(index>=count)return false;
    if(!world)return true;
    int bone=hdr.GetAttachmentBone(index);
    auto transform=bone>=0 && unsigned(bone)<game->NumBones()?game->GetBone(bone):nullptr;
    auto owner=transform?transform->GetDag():nullptr;
    if(!owner || owner->GetFileId()!=game->GetFileId())return false;
    auto frame=ScaledDag::sample(owner);
    matrix3x4_t local,result;
    MatrixCopy(hdr.pAttachment(index).local,local);
    for(int i=0;i<3;++i)local[i][3]*=frame.scale;
    ConcatTransforms(frame.rigid,local,result);
    for(int i=0;i<3;++i)for(int j=0;j<4;++j)if(!IsFinite(result[i][j]))return false;
    Vector position;QAngle angles;
    MatrixAngles(result,angles,position);
    if(!position.IsValid() || !IsFinite(angles.x) || !IsFinite(angles.y) || !IsFinite(angles.z))return false;
    *world={position.x,position.y,position.z,angles.x,angles.y,angles.z,0,0};
    return true;
}

// FindAttachment returns a one-based index. ComputeAttachmentPosition and
// CreateDagForAttachment both use the attachment's bone-local translation.
// Resolve included models through CStudioHdr, as in the sequence editor.
int QtScriptAttachment(void *model,const char *name,float *world,FieldData *dag,FieldData *control,FieldData *parent){
    auto game=CastElement<CDmeGameModel>(static_cast<CDmeDag*>(model));
    if(!game || !name || (dag && (!control || !parent)))return -1;
    auto cache=QtScriptModelCache();
    const char *path=game->GetModelName();
    if(!cache || !path || !*path || !*name)return 0;
    auto handle=cache->FindMDL(path);
    if(handle==MDLHANDLE_INVALID)return 0;
    struct LockedModel {
        IMDLCache *cache;
        MDLHandle_t handle;
        const studiohdr_t *hdr;
        ~LockedModel(){
            if(hdr)cache->UnlockStudioHdr(handle);
            cache->Release(handle);
        }
    } locked={cache,handle,cache->LockStudioHdr(handle)};
    if(!locked.hdr || cache->IsErrorModel(handle))return 0;
    CStudioHdr hdr(locked.hdr,cache);
    if(!hdr.SequencesAvailable())return 0;
    int index=0,count=hdr.GetNumAttachments();
    while(index<count && stricmp(hdr.pAttachment(index).pszName(),name))++index;
    if(index>=count)return 0;
    if(!world && !dag)return index+1;
    int bone=hdr.GetAttachmentBone(index);
    auto transform=bone>=0 && unsigned(bone)<game->NumBones()?game->GetBone(bone):nullptr;
    auto owner=transform?transform->GetDag():nullptr;
    if(!owner || owner->GetFileId()!=game->GetFileId())return 0;
    Vector local;
    MatrixPosition(hdr.pAttachment(index).local,local);
    if(!local.IsValid())return -1;
    if(world){
        matrix3x4_t matrix;
        ScaledDag::sample(owner).matrix(matrix);
        Vector position;
        VectorTransform(local,matrix,position);
        if(!position.IsValid())return -1;
        for(int i=0;i<3;++i)world[i]=position[i];
    }
    if(dag){
        // The temporary parent link makes GetParent and pose queries work
        // immediately. QtClearScriptRigs detaches it on success or failure.
        CDisableUndoScopeGuard undo;
        ScriptRigs::Node node;
        auto file=game->GetFileId();
        std::string label=std::string("attach_")+name;
        auto child=node.add(CreateElement<CDmeDag>(label.c_str(),file));
        if(!child || !child->GetTransform()){node.release();return -1;}
        child->GetTransform()->SetName(label.c_str());
        child->SetVisible(true);
        node.control=node.add(CreateElement<CDmeTransformControl>(label.c_str(),file));
        if(!node.control || !node.connect(child,false,node.position)){node.release();return -1;}
        node.pose(child,local,quat_identity);
        if(owner->AddChild(child)<0){node.release();return -1;}
        *dag=ScriptRigs::element(child);
        *control=ScriptRigs::element(node.control);
        *parent=ScriptRigs::element(owner);
        ScriptRigs::install(child,node);
    }
    return index+1;
}
