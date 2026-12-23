// "Create Animation Sets for Map Entities". The BSP entity lump is the source
// of truth: it holds every authored entity at its spawn transform (world space,
// also for parented ones), including template entities the server removes. The
// running server only supplies what the game code decides: the model of
// entities without a "model" key, and whether an entity is currently hidden.
#include "engine/ivmodelinfo.h"
#include "toolframework/itoolentity.h"
#include "iserverentity.h"
#include <map>

static IVModelInfoClient *qtMapModelInfo=nullptr;

typedef std::map<std::string,std::string> MapEntityKeys;

// VBSP writes { "key" "value" ... } blocks. Values may contain braces.
static std::vector<MapEntityKeys> ParseMapEntities(const char *p){
    std::vector<MapEntityKeys> result;
    auto quoted=[&](std::string &out){
        const char *end=strchr(p+1,'"');
        if(!end)return false;
        out.assign(p+1,end);p=end+1;return true;
    };
    bool open=false;
    std::string key,value;
    while(*p){
        if(*p=='{'){result.emplace_back();open=true;++p;}
        else if(*p=='}'){open=false;++p;}
        else if(*p=='"' && open){
            if(!quoted(key))break;
            while(*p && *p!='"' && *p!='}')++p;
            if(*p!='"')continue;
            if(!quoted(value))break;
            for(char &c:key)c=char(tolower((unsigned char)c));
            // Outputs repeat their key; no key read here does.
            result.back().emplace(key,value);
        }else ++p;
    }
    return result;
}

static const char *MapKey(const MapEntityKeys &entity,const char *key){
    auto it=entity.find(key);
    return it==entity.end()?"":it->second.c_str();
}

static bool MapStudioModel(std::string &path){
    std::replace(path.begin(),path.end(),'\\','/');
    return path.size()>11 && path.size()<260 && !_strnicmp(path.c_str(),"models/",7) &&
        !_stricmp(path.c_str()+path.size()-4,".mdl");
}

static void ReportSceneModels(CDmeDag *dag,const matrix3x4_t &inverse,int depth,void *context,
    void (*existing)(void *,const void *,const char *,const float *)){
    for(int i=0;depth<64 && i<dag->GetChildCount();++i){
        auto child=dag->GetChild(i);
        if(!child)continue;
        if(auto model=CastElement<CDmeGameModel>(child)){
            matrix3x4_t world;model->GetAbsTransform(world);
            Vector origin,local;MatrixGetColumn(world,3,origin);VectorTransform(origin,inverse,local);
            existing(context,&model->GetId(),model->GetValueString("modelName"),local.Base());
        }
        ReportSceneModels(child,inverse,depth+1,context,existing);
    }
}

static bool QtMapModels(void *owner,const char *map,void *context,
    void (*existing)(void *,const void *,const char *,const float *),
    void (*report)(void *,const MapModelEntity &)){
    auto film=static_cast<CDmeFilmClip*>(owner);
    auto scene=film?film->GetScene(false):nullptr;
    std::vector<byte> text;
    if(!scene || !MovieMapEntities(map,text) || text.empty())return false;
    text.push_back(0);
    matrix3x4_t parent,inverse;scene->GetAbsTransform(parent);MatrixInvert(parent,inverse);
    ReportSceneModels(scene,inverse,0,context,existing);

    const auto entities=ParseMapEntities((const char*)text.data());
    // A point_template without "Don't remove template entities" (1) deletes
    // its templates at map start. Names may end in a wildcard.
    std::vector<std::string> templates;
    std::map<std::string,const MapEntityKeys*> named;
    for(const auto &e:entities){
        if(*MapKey(e,"targetname"))named.emplace(MapKey(e,"targetname"),&e);
        if(_stricmp(MapKey(e,"classname"),"point_template") || (atoi(MapKey(e,"spawnflags"))&1))continue;
        for(int i=1;i<=16;++i){
            char key[16];V_snprintf(key,sizeof key,"template%02d",i);
            if(*MapKey(e,key))templates.emplace_back(MapKey(e,key));
        }
    }
    auto templated=[&](const char *name){
        if(!*name)return false;
        for(const auto &t:templates){
            const bool wild=t.back()=='*';
            if(wild?!_strnicmp(name,t.c_str(),t.size()-1):!_stricmp(name,t.c_str()))return true;
        }
        return false;
    };

    CreateInterfaceFn serverFactory=nullptr;
    if(qtMapEngine)qtMapEngine->GetServerFactory(serverFactory);
    auto tools=serverFactory?static_cast<IServerTools*>(serverFactory(VSERVERTOOLS_INTERFACE_VERSION,nullptr)):nullptr;

    for(const auto &e:entities){
        const char *type=MapKey(e,"classname");
        if(!_stricmp(type,"worldspawn") || !_stricmp(type,"prop_static"))continue;
        MapModelEntity out={};
        out.hammerId=atoi(MapKey(e,"hammerid"));
        void *live=tools && out.hammerId>0?tools->FindEntityByHammerID(out.hammerId):nullptr;
        char value[64]={};
        const bool noDraw=live && tools->GetKeyValue(live,"effects",value,sizeof value) && (atoi(value)&EF_NODRAW);
        std::string path=MapKey(e,"model");
        if(path.empty()){
            // Code-assigned models (items, control points, test elements).
            // GetKeyValue cannot return strings, so go through the index.
            if(!live || noDraw || !qtMapModelInfo)continue;
            // CBaseEntity's primary base is IServerEntity.
            const int index=static_cast<IServerEntity*>(live)->GetModelIndex();
            const model_t *model=index>0?qtMapModelInfo->GetModel(index):nullptr;
            if(!model)continue;
            path=qtMapModelInfo->GetModelName(model);
        }
        if(!MapStudioModel(path))continue;
        V_strncpy(out.path,path.c_str(),sizeof out.path);

        const MapEntityKeys *place=&e;
        if(!_stricmp(type,"prop_dynamic_ornament")){
            // Bone merged onto its owner; its own origin is meaningless.
            const char *owner=*MapKey(e,"initialowner")?MapKey(e,"initialowner"):MapKey(e,"parentname");
            auto it=named.find(owner);
            if(it!=named.end())place=it->second;
        }
        auto &p=out.pose;
        sscanf_s(MapKey(*place,"origin"),"%f %f %f",&p.x,&p.y,&p.z);
        sscanf_s(MapKey(*place,"angles"),"%f %f %f",&p.pitch,&p.yaw,&p.roll);
        matrix3x4_t world,local;
        AngleMatrix(QAngle(p.pitch,p.yaw,p.roll),Vector(p.x,p.y,p.z),world);
        ConcatTransforms(inverse,world,local);
        QAngle angles;Vector origin;MatrixAngles(local,angles,origin);
        p.x=origin.x;p.y=origin.y;p.z=origin.z;p.pitch=angles.x;p.yaw=angles.y;p.roll=angles.z;

        // Keyfields of CBaseAnimating and CDynamicProp.
        p.skin=atoi(*MapKey(e,"skin")?MapKey(e,"skin"):MapKey(e,"modelskin"));
        p.body=atoi(*MapKey(e,"body")?MapKey(e,"body"):MapKey(e,"setbodygroup"));
        if(live && !*MapKey(e,"model")){
            if(tools->GetKeyValue(live,"ModelSkin",value,sizeof value))p.skin=atoi(value);
            if(tools->GetKeyValue(live,"body",value,sizeof value))p.body=atoi(value);
        }
        out.scale=float(atof(MapKey(e,"modelscale")));
        if(!(out.scale>0 && out.scale<=1000))out.scale=1;
        V_strncpy(out.animation,MapKey(e,"defaultanim"),sizeof out.animation);
        out.sequence=atoi(MapKey(e,"sequence"));
        out.cycle=float(atof(MapKey(e,"cycle")));
        if(!(out.cycle>=0 && out.cycle<=1))out.cycle=0;
        const int renderMode=atoi(MapKey(e,"rendermode"));
        out.hidden=noDraw || atoi(MapKey(e,"startdisabled"))==1 || (atoi(MapKey(e,"effects"))&EF_NODRAW) ||
            renderMode==kRenderNone || (renderMode && *MapKey(e,"renderamt") && !atoi(MapKey(e,"renderamt"))) ||
            templated(MapKey(e,"targetname"));
        report(context,out);
    }
    return true;
}
