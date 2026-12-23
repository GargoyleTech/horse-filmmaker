// CQViewportArea::TraceAgainstWorldAndPuppets (0x1aa760).
// Query the live map first, then restrict studio intersections to that segment.
#include "toolframework/ienginetool.h"
#include "worldsize.h"
#include "cmodel.h"
#include "trace.h"
#include "engine/IEngineTrace.h"

namespace SurfacePick {
static IEngineTool *engine=nullptr;
struct Mesh {
    int skin=-1,body=-1;
    const studiohdr_t *header=nullptr;
    std::vector<matrix3x4a_t> pose;
    std::vector<Vector> positions;
    std::vector<unsigned> indices;
    bool prepare(MovieModel *m){
        if(header==m->hdr && body==m->body && skin==m->skin && pose.size()==m->bones.size() &&
           !memcmp(pose.data(),m->bones.data(),pose.size()*sizeof(matrix3x4a_t)))return !indices.empty();
        header=nullptr;positions.clear();indices.clear();
        auto hw=cache->GetHardwareData(m->lock);
        if(!hw || !hw->m_pLODs || hw->m_RootLOD<0 || hw->m_RootLOD>=hw->m_NumLODs)return false;
        DrawModelInfo_t draw={};
        draw.m_pStudioHdr=m->hdr;draw.m_pHardwareData=hw;
        draw.m_Lod=hw->m_RootLOD;draw.m_Skin=m->skin<0?0:m->skin;draw.m_Body=m->body;
        // StudioRender uses its own CRT heap. Never let IFM free renderer
        // allocations, including on validation failures or an empty batch.
        using Release=void (*)(GetTriangles_Output_t*);
        static auto release=reinterpret_cast<Release>(GetProcAddress(GetModuleHandleW(L"studiorender.dll"),"SfmReleaseTriangles"));
        if(!release)return false;
        GetTriangles_Output_t out;
        struct Guard {
            GetTriangles_Output_t *output;
            Release cleanup;
            ~Guard(){cleanup(output);}
        } guard{&out,release};
        pickerStudio->GetTriangles(draw,m->bones.data(),out);
        for(int i=0;i<out.m_MaterialBatches.Count();++i){
            const auto &batch=out.m_MaterialBatches[i];
            if(!batch.m_TriListIndices.Count() || !batch.m_Verts.Count())continue;
            unsigned base=unsigned(positions.size());
            for(int j=0;j<batch.m_Verts.Count();++j){
                const auto &v=batch.m_Verts[j];
                Vector p(0,0,0);
                if(v.m_NumBones<1 || v.m_NumBones>4)return false;
                for(int n=0;n<v.m_NumBones;++n){
                    int bone=v.m_BoneIndex[n];
                    if(bone<0 || bone>=m->hdr->numbones)return false;
                    Vector point;
                    VectorTransform(v.m_Position,out.m_PoseToWorld[bone],point);
                    p+=point*v.m_BoneWeight[n];
                }
                positions.push_back(p);
            }
            for(int j=0;j<batch.m_TriListIndices.Count();++j){
                int index=batch.m_TriListIndices[j];
                if(index<0 || index>=batch.m_Verts.Count())return false;
                indices.push_back(base+index);
            }
        }
        if(indices.empty())return false;
        header=m->hdr;skin=m->skin;body=m->body;pose=m->bones;
        return true;
    }
    bool cast(const Vector &origin,const Vector &direction,float &distance,Vector &normal,size_t *first=nullptr)const{
        bool hit=false;
        for(size_t i=0;i+2<indices.size();i+=3){
            const auto &a=positions[indices[i]];
            Vector e=positions[indices[i+1]]-a,f=positions[indices[i+2]]-a;
            Vector p,q;CrossProduct(direction,f,p);
            float det=DotProduct(e,p);
            if(fabsf(det)<1.e-8f)continue;
            Vector from=origin-a;
            float u=DotProduct(from,p)/det;
            if(u<0 || u>1)continue;
            CrossProduct(from,e,q);
            float v=DotProduct(direction,q)/det;
            if(v<0 || u+v>1)continue;
            float t=DotProduct(f,q)/det;
            if(!(t>0.001f && t<distance))continue;
            distance=t;hit=true;
            if(first)*first=i;
            CrossProduct(f,e,normal);
            if(DotProduct(normal,direction)>0)normal=-normal;
        }
        if(hit)VectorNormalize(normal);
        return hit;
    }
};
static std::unordered_map<int,Mesh> meshes;
// The puppet triangle behind the last trace (3dmovetransformtool.cpp m_Probe.m_Triangle).
static Vector hitTriangle[3];
static bool haveHitTriangle=false;
static bool nearRay(MovieModel *m,const Vector &origin,const Vector &dir,float limit){
    Vector lo,hi;m->GetRenderBoundsWorldspace(lo,hi);
    // The authored hull often omits extended limbs in animation.
    for(const auto &bone:m->bones)for(int i=0;i<3;++i){
        if(bone[i][3]-16<lo[i])lo[i]=bone[i][3]-16;
        if(bone[i][3]+16>hi[i])hi[i]=bone[i][3]+16;
    }
    float start=0;
    for(int i=0;i<3;++i){
        if(fabsf(dir[i])<1.e-8f){
            if(origin[i]<lo[i] || origin[i]>hi[i])return false;
        }else{
            float a=(lo[i]-origin[i])/dir[i],b=(hi[i]-origin[i])/dir[i];
            if(a>b)std::swap(a,b);
            if(a>start)start=a;
            if(b<limit)limit=b;
            if(start>limit)return false;
        }
    }
    return true;
}
}
void QtEndSurfaceTrace(){SurfacePick::meshes.clear();SurfacePick::haveHitTriangle=false;}
bool QtSurfaceTraceTriangle(float *corners){
    using namespace SurfacePick;
    if(!haveHitTriangle)return false;
    for(int i=0;i<3;++i)for(int k=0;k<3;++k)corners[3*i+k]=hitTriangle[i][k];
    return true;
}
// Skinned triangles of one live puppet, nine floats each, in batches.
void QtSurfaceTriangles(int model,void *ctx,void (*send)(void*,const float *corners,int count)){
    using namespace SurfacePick;
    if(!pickerStudio || !cache || !send)return;
    for(auto m:active){
        if(int(m->key)!=model)continue;
        if(!m->seen || m->brush || !m->hdr || m->lock==MDLHANDLE_INVALID || m->bones.empty() ||
           m->hdr->numbones>int(m->bones.size()) || m->hdr->numbones>MAXSTUDIOBONES || m->body<0 ||
           cache->IsErrorModel(m->lock))return;
        auto &mesh=meshes[model];
        if(!mesh.prepare(m))return;
        float batch[9*256];int n=0;
        for(size_t i=0;i+2<mesh.indices.size();i+=3){
            for(int c=0;c<3;++c){
                const auto &v=mesh.positions[mesh.indices[i+c]];
                for(int k=0;k<3;++k)batch[9*n+3*c+k]=v[k];
            }
            if(++n==256){send(ctx,batch,n);n=0;}
        }
        if(n)send(ctx,batch,n);
        return;
    }
}
bool QtSurfaceTrace(const float *eye,const float *ray,const int *skip,int count,float *point,float *axis,int &model){
    using namespace SurfacePick;
    model=-1;haveHitTriangle=false;
    Vector origin(eye[0],eye[1],eye[2]),dir(ray[0],ray[1],ray[2]);
    if(!engine || !origin.IsValid() || !dir.IsValid() || VectorNormalize(dir)<.001f)return false;
    float distance=float(MAX_TRACE_LENGTH);
    Ray_t query;query.Init(origin,origin+dir*distance);
    CTraceFilterWorldAndPropsOnly filter;
    CBaseTrace tr;
    engine->TraceRay(query,MASK_OPAQUE,&filter,&tr);
    if(tr.allsolid || tr.startsolid || !(tr.fraction>0 && tr.fraction<=1))return false;
    Vector normal(0,0,0);
    bool hit=tr.fraction<1;
    if(hit){distance*=tr.fraction;normal=tr.plane.normal;}
    if(pickerStudio && cache)for(auto m:active){
        if(!m->seen || m->brush || !m->hdr || m->lock==MDLHANDLE_INVALID || m->bones.empty() ||
           m->hdr->numbones>int(m->bones.size()) || m->hdr->numbones>MAXSTUDIOBONES || m->body<0)continue;
        int id=int(m->key);
        if(count && std::find(skip,skip+count,id)!=skip+count)continue;
        if(!nearRay(m,origin,dir,distance) || cache->IsErrorModel(m->lock))continue;
        auto &mesh=meshes[id];
        size_t first=0;
        if(mesh.prepare(m) && mesh.cast(origin,dir,distance,normal,&first)){
            model=id;hit=true;
            for(int c=0;c<3;++c)hitTriangle[c]=mesh.positions[mesh.indices[first+c]];
            haveHitTriangle=true;
        }
    }
    if(!hit || !normal.IsValid())return false;
    auto end=origin+dir*distance;
    if(!end.IsValid())return false;
    for(int i=0;i<3;++i){point[i]=end[i];axis[i]=normal[i];}
    return true;
}
