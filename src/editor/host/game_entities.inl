#include "toolframework/itoolframework.h"
#include "tools/bonelist.h"
#include "engine/ivmodelinfo.h"
#include "filesystem.h"
#include "materialsystem/imaterial.h"
#include "model_types.h"
#include "toolframework/isfmweaponpaint.h"
#include <algorithm>
#include <map>
#include <vector>
#include <string>

// Client tool messages borrow a scratch buffer until PostToolMessage returns.
// Keep the last two snapshots for interpolation onto the movie's frame grid.
struct GameEntities {
    struct Frame {
        bool visible=false,gaze=false,hasPortal=false;
        float target[3]={};
        int skin=0,body=0,sequence=0,flags=0;
        GameSpriteState sprite;
        GamePortalState portal;
        std::vector<GameEntityPose> poses;
        std::vector<float> flex;
    };
    struct WeaponAppearance {
        std::string texture,material;
        bool force=false;
        bool operator!=(const WeaponAppearance &other)const{
            return texture!=other.texture || material!=other.material || force!=other.force;
        }
    };
    struct Item {
        int id=0;
        bool player=false,viewModel=false,localPlayer=false,localAttachment=false,brush=false,sprite=false;
        std::string path;
        unsigned int paintRgb=0;
        std::vector<std::string> paintedMaterials;
        WeaponAppearance weapon;
        std::vector<std::string> names,flexNames;
        std::vector<int> parents,flexIndices;
        Frame last,now;
        // A jump since the last movie frame. EF_NOINTERP is only on for one
        // snapshot, so most of the time no movie frame falls on it.
        bool jumped=false,held=false;
        Vector heldAt;
    };
    IClientTools *client=nullptr;
    IVModelInfoClient *models=nullptr;
    std::map<HTOOLHANDLE,Item> items;
    int mask=0,serial=0,received=0,written=0,invalid=0;
    // entity_state messages carrying sfm_item_tint (ISfmGameModeHooks::GetRecordedItemTint), and the last value.
    int tintSamples=0;unsigned int lastTint=0;
    enum Rejection { ModelPath, SpriteState, Skeleton, Pose, LocalPose, PortalState, RejectionCount };
    struct Omission {int count=0,frame=0;std::string model;};
    Omission omissions[RejectionCount];
    void reject(Rejection reason,const char *path,int frame){
        auto &item=omissions[reason];
        if(!item.count){item.model=path;item.frame=frame;}
        ++item.count;++invalid;
    }
    void report(const char *map,int frames)const{
        if(!invalid)return;
        static const char *const reasons[]={"unsupported model path","invalid sprite state",
            "incompatible skeleton","invalid captured pose","invalid shot-space pose","invalid portal state"};
        std::string details;
        for(int i=0;i<RejectionCount;++i)if(omissions[i].count){
            const auto &item=omissions[i];
            char entry[360];
            _snprintf_s(entry,sizeof entry,_TRUNCATE," %s=%d (first '%.240s' at frame %d).",
                reasons[i],item.count,item.model.c_str(),item.frame);
            details+=entry;
        }
        MovieWarning("[SFM capture] map '%s', %d frames, requested entity categories 0x%x, %d rejected samples.%s",
            map,frames,mask,invalid,details.c_str());
    }
    int modelId(int index)const{
        if(index<=0 || !client || index>=MAX_EDICTS)return -1;
        auto it=items.find(client->GetToolHandleForEntityByIndex(index));
        return it!=items.end() && !it->second.sprite && it->second.id>0?it->second.id:-1;
    }
    void attach(HTOOLHANDLE handle){
        if(!handle || items.count(handle) || !client->ShouldRecord(handle))return;
        auto entity=client->GetEntity(handle);
        if(!entity)return;
        const char *name=client->GetClassname(handle);
        if(!name)name="";
        if(!_strnicmp(name,"class C_Func",12))return;
        for(auto skip:{"class C_World","class C_RopeKeyframe","beam","class C_LightGlow","class C_SpotlightEnd",
                       "class C_PrecipitationBlocker","class CClient_Precipitation"})
            if(!_stricmp(name,skip))return;
        using Opt=GameRecordSettings;
        bool player=client->IsPlayer(entity),view=client->IsViewModelOrAttachment(entity);
        bool sprite=client->IsSprite(entity);
        int category=sprite?Opt::Sprites:player || view || client->IsWeapon(entity)?Opt::Players:
            client->IsCombatCharacter(entity)?Opt::Combat:
            client->IsRagdoll(entity) || !_stricmp(name,"class C_Guts")?(Opt::Players|Opt::Combat):
            client->IsProp(entity)?Opt::Props:client->IsBrush(entity)?Opt::Brushes:Opt::Misc;
        if(!(mask&category))return;
        auto &item=items[handle];item.player=player;item.viewModel=view;item.sprite=sprite;
        client->SetRecording(handle,true);
    }
    bool start(CreateInterfaceFn clientFactory,CreateInterfaceFn factory,int categories){
        if(!categories)return true;
        auto ct=clientFactory?static_cast<IClientTools*>(clientFactory(VCLIENTTOOLS_INTERFACE_VERSION,nullptr)):nullptr;
        models=static_cast<IVModelInfoClient*>(factory(VMODELINFO_CLIENT_INTERFACE_VERSION,nullptr));
        if(!ct || !models || ct->IsInRecordingMode())return false;
        client=ct;mask=categories;serial=received=written=invalid=0;tintSamples=0;lastTint=0;
        for(auto &item:omissions)item={};
        client->EnableRecordingMode(true);
        for(auto ent=client->FirstEntity();ent;ent=client->NextEntity(ent))attach(client->AttachToEntity(ent));
        return true;
    }
    void stop(){
        if(!client)return;
        auto ct=client;client=nullptr;
        ct->EnableRecordingMode(false);
        for(auto &entry:items)if(ct->IsValidHandle(entry.first))ct->SetRecording(entry.first,false);
        items.clear();models=nullptr;
    }
    static bool pose(GameEntityPose &dst,const Vector &p,const Quaternion &q){
        float norm=QuaternionDotProduct(q,q);
        if(!p.IsValid() || !std::isfinite(norm) || norm<.00001f || norm>100)return false;
        float inv=1.f/std::sqrt(norm);
        for(int i=0;i<3;++i)dst.p[i]=p[i];
        for(int i=0;i<4;++i)dst.q[i]=q[i]*inv;
        return true;
    }
    void describe(Item &v,const char *path,studiohdr_t *hdr,bool flex){
        v.id=++serial;v.path=path;v.brush=*path=='*';v.last.visible=false;
        v.parents.clear();v.names.clear();v.flexNames.clear();v.flexIndices.clear();
        if(hdr){
            for(int i=0;i<hdr->numbones;++i){
                auto b=hdr->pBone(i);
                v.names.emplace_back(b->pszName());v.parents.push_back(b->parent);
            }
            if(flex)for(int i=0;i<hdr->numflexcontrollers;++i){
                auto f=hdr->pFlexcontroller(LocalFlexController_t(i));
                v.flexNames.emplace_back(f->pszName());v.flexIndices.push_back(f->localToGlobal);
            }
        }
    }
    void describePaint(Item &item,unsigned int rgb,const model_t *model,studiohdr_t *hdr){
        item.paintRgb=rgb;
        item.paintedMaterials.clear();
        if(!rgb || !model || !hdr || hdr->numtextures<=0 || hdr->numtextures>8192)return;
        std::vector<IMaterial*> materials(hdr->numtextures);
        models->GetModelMaterials(model,int(materials.size()),materials.data());
        for(auto *material:materials){
            if(!material || material->IsErrorMaterial())continue;
            bool found=false;
            material->FindVar("$colortint_base",&found,false);
            const char *name=material->GetName();
            if(!found || !name || !*name)continue;
            auto &names=item.paintedMaterials;
            if(std::find(names.begin(),names.end(),name)==names.end())names.emplace_back(name);
        }
    }
    static bool modelPath(const std::string &path){
        return path.size()>7 && path.size()<MAX_PATH && !_strnicmp(path.c_str(),"models/",7) &&
            path.back()!='/' && path.find("//")==std::string::npos && path.find("..")==std::string::npos &&
            path.find_first_of("\\:*?\"<>|\r\n\t")==std::string::npos;
    }
    static WeaponAppearance readWeapon(KeyValues *msg){
        auto name=msg->FindKey("sfm_weapon_paint");
        if(!name || name->GetDataType()!=KeyValues::TYPE_STRING || !MovieWeaponPaint::valid(name->GetString()))return {};
        auto target=msg->FindKey("sfm_weapon_material");
        if(!target || target->GetDataType()!=KeyValues::TYPE_STRING)return {};
        const char *material=target->GetString();
        auto overrideKey=msg->FindKey("sfm_weapon_override");
        if(overrideKey && overrideKey->GetDataType()!=KeyValues::TYPE_STRING)return {};
        const char *forced=overrideKey?overrideKey->GetString():"";
        if(*forced && strcmp(forced,material))return {};
        // GetName() is relative to materials/. A private TF2 VMT may
        // replace the original material even on a model shared with SFM.
        constexpr char mounted[]="__sfm_tf2/";
        const char *relative=material;
        if(!_strnicmp(relative,mounted,sizeof(mounted)-1))relative+=sizeof(mounted)-1;
        if(strlen(material)+sizeof("materials/.vmt")>MAX_PATH || !modelPath(relative))return {};
        return {name->GetString(),material,*forced!=0};
    }
    bool mountedWeapon(const WeaponAppearance &weapon,const char *path,const model_t *model)const{
        if(!model || models->GetModelType(model)!=mod_studio || !g_pFullFileSystem)return false;
        const auto *actual=models->GetModelName(model);
        if(!actual || _stricmp(actual,path))return false;
        std::string canonical(path);
        std::replace(canonical.begin(),canonical.end(),'\\','/');
        if(!modelPath(canonical) || !g_pFullFileSystem->FileExists(canonical.c_str(),"GAME"))return false;
        if(weapon.force){
            auto vmt="materials/"+weapon.material+".vmt";
            return g_pFullFileSystem->FileExists(vmt.c_str(),"GAME");
        }
        auto hdr=models->GetStudiomodel(model);
        if(!hdr || hdr->numtextures<=0 || hdr->numtextures>8192)return false;
        std::vector<IMaterial*> list(hdr->numtextures);
        models->GetModelMaterials(model,int(list.size()),list.data());
        for(auto *mat:list)
            if(mat && !mat->IsErrorMaterial() && !_stricmp(mat->GetName(),weapon.material.c_str()))return true;
        return false;
    }
    static bool readSprite(GameSpriteState &out,const SpriteRecordingState_t *s){
        if(!s || s->m_nRenderMode<0 || s->m_nRenderMode>=kRenderModeCount ||
           !std::isfinite(s->m_flRenderScale) || !std::isfinite(s->m_flFrame) ||
           !std::isfinite(s->m_flProxyRadius))return false;
        out.frame=s->m_flFrame;out.scale=s->m_flRenderScale;out.radius=s->m_flProxyRadius;
        out.mode=s->m_nRenderMode;out.fx=s->m_nRenderFX;
        out.color[0]=s->m_Color.r();out.color[1]=s->m_Color.g();
        out.color[2]=s->m_Color.b();out.color[3]=s->m_Color.a();
        return true;
    }
    static GameSpriteState blendSprite(const GameSpriteState &a,const GameSpriteState &b,float t){
        auto out=a; // Mode and render FX are discrete and change at the new sample.
        out.scale+=(b.scale-a.scale)*t;out.radius+=(b.radius-a.radius)*t;
        // A wrap to frame zero must not play all frames backwards.
        if(b.frame>=a.frame)out.frame+=(b.frame-a.frame)*t;
        for(int i=0;i<4;++i)
            out.color[i]=static_cast<unsigned char>(a.color[i]+(int(b.color[i])-a.color[i])*t+.5f);
        return out;
    }
    // The client fills a static PortalRecordingState_t (public itoolframework.h)
    // during the call; copy it before PostToolMessage returns.
    static bool readPortal(GamePortalState &out,const PortalRecordingState_t *s){
        if(!s)return false;
        for(float v:{s->m_fStaticAmount,s->m_fSecondaryStaticAmount,s->m_fOpenAmount,s->m_fHalfWidth,s->m_fHalfHeight})
            if(!std::isfinite(v))return false;
        if(s->m_fHalfWidth<0 || s->m_fHalfHeight<0 || s->m_fHalfWidth>65536 || s->m_fHalfHeight>65536)return false;
        out.id=s->m_nPortalId;out.linked=s->m_nLinkedPortalId;
        out.staticAmount=s->m_fStaticAmount;out.secondaryStatic=s->m_fSecondaryStaticAmount;
        out.open=s->m_fOpenAmount;out.halfWidth=s->m_fHalfWidth;out.halfHeight=s->m_fHalfHeight;
        out.isPortal2=s->m_bIsPortal2;
        out.propPortal=!s->m_portalType || _stricmp(s->m_portalType,"Flat Basic")!=0;
        return true;
    }
    static GamePortalState blendPortal(const GamePortalState &a,const GamePortalState &b,float t){
        auto out=b; // Ids, link and render target are discrete.
        out.staticAmount=a.staticAmount+(b.staticAmount-a.staticAmount)*t;
        out.secondaryStatic=a.secondaryStatic+(b.secondaryStatic-a.secondaryStatic)*t;
        out.open=a.open+(b.open-a.open)*t;
        out.halfWidth=a.halfWidth+(b.halfWidth-a.halfWidth)*t;
        out.halfHeight=a.halfHeight+(b.halfHeight-a.halfHeight)*t;
        return out;
    }
    void receive(HTOOLHANDLE handle,KeyValues *msg,int frame){
        if(!client || !handle || !msg)return;
        auto kind=msg->GetName();
        if(!_stricmp(kind,"created")){attach(handle);return;}
        if(!_stricmp(kind,"deleted")){items.erase(handle);return;}
        if(_stricmp(kind,"entity_state"))return;
        auto it=items.find(handle);if(it==items.end())return;
        ++received;
        auto &v=it->second;
        auto &f=v.now;f.visible=false;f.hasPortal=false;
        auto b=static_cast<BaseEntityRecordingState_t*>(msg->GetPtr("baseentity"));
        if(!b)return;
        // The flag can stay on for several frames after one jump.
        const bool hold=(b->m_fEffects&EF_NOINTERP)!=0;
        if(hold && (!v.held || (b->m_vecRenderOrigin-v.heldAt).LengthSqr()>1.f))v.jumped=true;
        v.held=hold;v.heldAt=b->m_vecRenderOrigin;
        // Third-person takes only have a world camera. A hidden pair of
        // hands and its attachment would otherwise produce unusable tracks.
        if(v.viewModel && client->IsRenderingThirdPerson())return;
        if(!b->m_bVisible || !b->m_pModelName)return;
        auto path=b->m_pModelName;
        size_t len=strlen(path);
        bool viewModel=v.viewModel;
        if(v.sprite){
            // CModelLoader::GetTypeFromName accepts all four sprite extensions.
            if(len<5){reject(ModelPath,path,frame);return;}
            const char *ext=path+len-4;
            if(_stricmp(ext,".spr") && _stricmp(ext,".vmt") && _stricmp(ext,".avi") && _stricmp(ext,".bik")){
                reject(ModelPath,path,frame);return;
            }
            if(!readSprite(f.sprite,static_cast<SpriteRecordingState_t*>(msg->GetPtr("sprite")))){reject(SpriteState,path,frame);return;}
            // CSprite already resolved the current attachment point in baseentity.
            viewModel=msg->GetInt("viewmodel")!=0;
        }else{
            if(*path!='*' && (len<12 || _strnicmp(path,"models",6) || _stricmp(path+len-4,".mdl"))){
                reject(ModelPath,path,frame);return;
            }
            if(*path=='*' && (!path[1] || path[1]=='0'))return;
        }
        auto a=static_cast<BaseAnimatingRecordingState_t*>(msg->GetPtr("baseanimating"));
        auto flex=static_cast<BaseFlexRecordingState_t*>(msg->GetPtr("baseflex"));
        auto bones=a?a->m_pBoneList:nullptr;
        int n=bones?bones->m_nBones:0;
        if(n>MAXSTUDIOBONES){reject(Skeleton,path,frame);return;}
        auto ent=client->GetEntity(handle),local=client->GetLocalPlayer();
        bool owner=false;
        if(local && ent){
            auto current=ent;
            for(int depth=0;current && depth<8;++depth){
                current=client->GetOwnerEntity(current);
                if(current==local){owner=true;break;}
            }
        }
        bool isLocal=local && ent==local;
        if(auto tint=msg->FindKey("sfm_item_tint")){++tintSamples;lastTint=unsigned(tint->GetInt())&0xffffff;}
        const unsigned int paint=owner?msg->GetInt("sfm_item_tint")&0xffffff:0;
        // A dropped weapon retains its finish without a player owner.
        auto weapon=!v.sprite && *path!='*' && !v.player?readWeapon(msg):WeaponAppearance{};
        const bool changed=v.path!=path || v.viewModel!=viewModel || v.localPlayer!=isLocal ||
            v.localAttachment!=owner || v.paintRgb!=paint || (n && int(v.parents.size())!=n);
        if(changed || v.weapon!=weapon){
            studiohdr_t *hdr=nullptr;
            const model_t *model=nullptr;
            if(n || !weapon.texture.empty()){
                // A first-person weapon swaps to its world model for the bone
                // sample, then restores the hand model before posting it.
                int modelIndex=msg->GetInt("worldmodel")?models->GetModelIndex(path):-1;
                model=models->GetModel(modelIndex>0?modelIndex:client->GetModelIndex(handle));
                if(n){
                    if(model && models->GetModelType(model)==mod_studio)hdr=models->GetStudiomodel(model);
                    if(!hdr || hdr->numbones!=n){reject(Skeleton,path,frame);return;}
                }
            }
            if(!weapon.texture.empty() && !mountedWeapon(weapon,path,model))weapon={};
            if(changed || v.weapon!=weapon){
                v.viewModel=viewModel;v.localPlayer=isLocal;v.localAttachment=owner;
                v.weapon=std::move(weapon);
                describe(v,path,hdr,flex!=nullptr);
                describePaint(v,paint,model,hdr);
            }
        }
        if(int(v.parents.size())!=n){reject(Skeleton,path,frame);return;}
        if(!v.sprite && msg->GetPtr("portal")){
            if(!readPortal(f.portal,static_cast<PortalRecordingState_t*>(msg->GetPtr("portal")))){reject(PortalState,path,frame);return;}
            f.hasPortal=true;
        }
        f.skin=a?a->m_nSkin:0;f.body=a?a->m_nBody:0;f.sequence=a?a->m_nSequence:0;
        f.flags=b->m_fEffects;f.poses.resize(n+1);
        Quaternion q;AngleQuaternion(b->m_vecRenderAngles,q);
        if(!pose(f.poses[0],b->m_vecRenderOrigin,q)){reject(Pose,path,frame);return;}
        for(int i=0;i<n;++i)
            if(!pose(f.poses[i+1],bones->m_vecPos[i],bones->m_quatRot[i])){reject(Pose,path,frame);return;}
        f.gaze=flex && flex->m_vecViewTarget.IsValid() && flex->m_nFlexCount>0;
        if(f.gaze){
            matrix3x4_t transform;Vector localTarget;
            QuaternionMatrix(q,b->m_vecRenderOrigin,transform);
            VectorITransform(flex->m_vecViewTarget,transform,localTarget);
            for(int i=0;i<3;++i)f.target[i]=localTarget[i];
        }
        f.flex.resize(v.flexIndices.size());
        for(int i=0;i<int(f.flex.size());++i){
            int j=v.flexIndices[i];
            float x=flex && flex->m_pDestWeight && j>=0 && j<flex->m_nFlexCount?flex->m_pDestWeight[j]:0.f;
            f.flex[i]=std::isfinite(x)?x:0;
        }
        f.visible=true;
    }
    void output(int frame,float t,CDmeFilmClip *shot){
        if(!client)return;
        matrix3x4_t inverse;
        if(shot){
            auto scene=shot->GetScene(false);if(!scene)return;
            matrix3x4_t parent;scene->GetAbsTransform(parent);MatrixInvert(parent,inverse);
        }
        std::vector<GameEntityPose> poses;
        std::vector<float> flex;
        std::vector<const char*> names,fields,materials;
        for(auto &entry:items){
            auto &item=entry.second;auto &a=item.last;auto &b=item.now;
            if(!b.visible)continue;
            poses=b.poses;flex=b.flex;
            auto sprite=b.sprite;
            auto portal=b.portal;
            float target[]={b.target[0],b.target[1],b.target[2]};
            if(t<1 && a.visible && !(b.flags&EF_NOINTERP) && a.poses.size()==poses.size() && a.flex.size()==flex.size()){
                if(a.hasPortal && b.hasPortal && a.portal.id==b.portal.id)portal=blendPortal(a.portal,b.portal,t);
                for(int i=0;i<int(poses.size());++i){
                    auto &p=poses[i];auto &old=a.poses[i];
                    Quaternion u,v,w;
                    for(int j=0;j<3;++j)p.p[j]=old.p[j]+(p.p[j]-old.p[j])*t;
                    for(int j=0;j<4;++j){u[j]=old.q[j];v[j]=p.q[j];}
                    QuaternionSlerp(u,v,t,w);
                    for(int j=0;j<4;++j)p.q[j]=w[j];
                }
                if(item.sprite)sprite=blendSprite(a.sprite,b.sprite,t);
                if(a.gaze && b.gaze)for(int i=0;i<3;++i)target[i]=a.target[i]+(target[i]-a.target[i])*t;
                for(int i=0;i<int(flex.size());++i)flex[i]=a.flex[i]+(flex[i]-a.flex[i])*t;
            }
            if(shot){
                auto &r=poses[0];
                Quaternion q(r.q[0],r.q[1],r.q[2],r.q[3]);Vector p(r.p[0],r.p[1],r.p[2]);
                matrix3x4_t m,local;QuaternionMatrix(q,p,m);ConcatTransforms(inverse,m,local);MatrixAngles(local,q,p);
                if(!pose(r,p,q)){reject(LocalPose,item.path.c_str(),frame);continue;}
            }
            names.clear();fields.clear();materials.clear();
            for(auto &name:item.names)names.push_back(name.c_str());
            for(auto &name:item.flexNames)fields.push_back(name.c_str());
            for(auto &name:item.paintedMaterials)materials.push_back(name.c_str());
            const int flags=item.jumped?b.flags|EF_NOINTERP:b.flags&~EF_NOINTERP;
            QtRecordEntity({item.id,frame,b.skin,b.body,b.sequence,flags,item.brush,item.player,item.viewModel,
                item.localPlayer,item.localAttachment,item.path.c_str(),int(names.size()),int(fields.size()),
                poses.data(),flex.data(),names.data(),item.parents.data(),fields.data(),b.gaze?target:nullptr,
                item.sprite?&sprite:nullptr,item.paintRgb,int(materials.size()),materials.data(),
                item.weapon.texture.c_str(),item.weapon.material.c_str(),item.weapon.force,
                b.hasPortal?&portal:nullptr});
            item.jumped=false;
            ++written;
        }
    }
    void advance(){
        for(auto &entry:items){
            std::swap(entry.second.now,entry.second.last);
            entry.second.now.visible=false;
        }
    }
};
