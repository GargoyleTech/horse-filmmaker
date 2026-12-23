#include "filesystem.h"
#include "tier1/KeyValues.h"
// LoadVMT (0x1efc00) expands patch materials with the materialsystem rules
// (cmaterial.cpp): insert keys are set, replace keys only overwrite.
static void QtVmtInsert(KeyValues &dst,KeyValues &src,bool existing,bool recursive=false){
    for(auto var=src.GetFirstSubKey();var;var=var->GetNextKey()){
        if(existing && !dst.FindKey(var->GetName()))continue;
        switch(var->GetDataType()){
        case KeyValues::TYPE_STRING:dst.SetString(var->GetName(),var->GetString());break;
        case KeyValues::TYPE_INT:dst.SetInt(var->GetName(),var->GetInt());break;
        case KeyValues::TYPE_FLOAT:dst.SetFloat(var->GetName(),var->GetFloat());break;
        case KeyValues::TYPE_PTR:dst.SetPtr(var->GetName(),var->GetPtr());break;
        case KeyValues::TYPE_NONE:if(auto sub=dst.FindKey(var->GetName(),true))QtVmtInsert(*sub,*var,existing,true);break;
        default:break;
        }
    }
    if(recursive && !dst.GetFirstSubKey())dst.SetInt("__vmtpatchdummy",1);
    if(existing)for(auto scan=dst.GetFirstTrueSubKey();scan;scan=scan->GetNextTrueSubKey()){
        auto from=src.FindKey(scan->GetName());
        if(from && from->GetDataType()==KeyValues::TYPE_NONE)QtVmtInsert(*scan,*from,existing);
    }
}
static void QtVmtMerge(KeyValues &src,KeyValues &dst){
    for(auto kv=src.GetFirstValue();kv;kv=kv->GetNextValue())switch(kv->GetDataType()){
    case KeyValues::TYPE_STRING:dst.SetString(kv->GetName(),kv->GetString());break;
    case KeyValues::TYPE_INT:dst.SetInt(kv->GetName(),kv->GetInt());break;
    case KeyValues::TYPE_FLOAT:dst.SetFloat(kv->GetName(),kv->GetFloat());break;
    case KeyValues::TYPE_PTR:dst.SetPtr(kv->GetName(),kv->GetPtr());break;
    default:break;
    }
    for(auto kv=src.GetFirstTrueSubKey();kv;kv=kv->GetNextTrueSubKey())
        if(auto sub=dst.FindKey(kv->GetName(),true))QtVmtMerge(*kv,*sub);
}
// Returns the final material keys or null, as LoadVMT does on a failed include.
static KeyValues *QtLoadVmt(const char *file){
    auto kv=new KeyValues("vmt");
    if(!g_pFullFileSystem || !kv->LoadFromFile(g_pFullFileSystem,file,"GAME")){kv->deleteThis();return nullptr;}
    if(V_stricmp(kv->GetName(),"patch"))return kv;
    auto patches=new KeyValues("vmt_patches");
    auto insert=new KeyValues("insert"),replace=new KeyValues("replace");
    patches->AddSubKey(insert);patches->AddSubKey(replace);
    for(int depth=0;depth<10 && !V_stricmp(kv->GetName(),"patch");++depth){
        if(auto from=kv->FindKey("insert"))QtVmtMerge(*from,*insert);
        if(auto from=kv->FindKey("replace"))QtVmtMerge(*from,*replace);
        // A missing include reads as "" and fails to load, as in retail.
        std::string next=kv->GetString("include");
        kv->Clear();
        if(!kv->LoadFromFile(g_pFullFileSystem,next.c_str(),"GAME")){kv->deleteThis();patches->deleteThis();return nullptr;}
    }
    QtVmtInsert(*kv,*insert,false);QtVmtInsert(*kv,*replace,true);
    patches->deleteThis();return kv;
}
// ReadKVColor (0x8cc40): "{r g b}" bytes, "[r g b]" unit floats, otherwise
// KeyValues::GetColor. The bracket forms are opaque.
static void QtVmtColor(KeyValues *key,unsigned char rgba[4]){
    if(!key)return;
    if(key->GetDataType()==KeyValues::TYPE_STRING){
        if(const char *text=key->GetString()){
            int i[3];float f[3];
            if(sscanf(text,"{%d %d %d}",i,i+1,i+2)==3){
                for(int c=0;c<3;++c)rgba[c]=static_cast<unsigned char>(i[c]);
                rgba[3]=255;return;
            }
            if(sscanf(text,"[%f %f %f]",f,f+1,f+2)==3){
                for(int c=0;c<3;++c){
                    float v=f[c]*255.999f;
                    rgba[c]=static_cast<unsigned char>(std::isfinite(v) && v>-2e9f && v<2e9f?int(v):0);
                }
                rgba[3]=255;return;
            }
        }
    }
    Color c=key->GetColor();
    for(int i=0;i<4;++i)rgba[i]=static_cast<unsigned char>(c[i]);
}
// GetModelMaterials resolves the studio texture directories in mount order
// and includes alternate skins, even if they are not currently visible.
bool QtMaterialNames(int handle,void *context,MaterialNameFn send){
    auto g=GetElement<CDmeGameModel>(DmElementHandle_t(handle));if(!g || !info)return false;
    auto mdl=MovieModelForName(g->GetModelName());
    if(!mdl || info->GetModelType(mdl)!=mod_studio)return false;
    auto hdr=info->GetStudiomodel(mdl);
    if(!hdr || hdr->numtextures<=0 || hdr->numtextures>8192)return false;
    std::vector<IMaterial*> list(hdr->numtextures);
    info->GetModelMaterials(mdl,int(list.size()),list.data());
    for(auto mat:list)if(mat && !mat->IsErrorMaterial()){
        const char *name=mat->GetName();if(!name || !*name)continue;
        send(context,name,nullptr,0,nullptr);
        std::string path=std::string("materials/")+name+".vmt";
        if(auto kv=QtLoadVmt(path.c_str())){
            if(kv->GetInt("$cloakPassEnabled",0)){
                float f=kv->GetFloat("$cloakfactor",0.f);send(context,name,"$cloakfactor",AT_FLOAT,&f);
                unsigned char rgba[4]={255,255,255,255};
                QtVmtColor(kv->FindKey("$cloakcolortint",false),rgba);
                send(context,name,"$cloakcolortint",AT_COLOR,rgba);
            }
            if(auto tint=kv->FindKey("$colortint_base",false)){
                unsigned char rgba[4]={255,255,255,255};
                QtVmtColor(tint,rgba);rgba[3]=255;
                send(context,name,"$colortint_base",AT_COLOR,rgba);
            }
            kv->deleteThis();
        }
    }
    return true;
}
static CDmElement *MaterialById(const char *bytes){
    DmObjectId_t id;memcpy(&id,bytes,16);
    return GetElement<CDmElement>(g_pDataModel->FindElement(id));
}
bool QtMaterialNode(void *film,const void *bytes,const char *name,const char *path){
    if(!film)return false;
    auto file=static_cast<CDmElement*>(film)->GetFileId();
    if(auto e=MaterialById(static_cast<const char*>(bytes)))
        return e->GetFileId()==file && CastElement<CDmeMaterial>(e) && !strcmp(e->GetName(),name);
    CDisableUndoScopeGuard scope;
    DmObjectId_t id;memcpy(&id,bytes,16);
    auto m=CreateElement<CDmeMaterial>(name,file,&id);if(!m)return false;
    m->SetMaterial(path);return true;
}
int QtGetMaterials(int handle,void *bytes,int capacity){
    auto model=GetElement<CDmeGameModel>(DmElementHandle_t(handle));if(!model)return -1;
    if(!model->HasAttribute("materials"))return 0;
    CDmrElementArray<CDmElement> array(model,"materials");
    if(!array.IsValid())return -1;
    if(bytes){
        if(capacity<array.Count())return -1;
        for(int i=0;i<array.Count();++i){
            auto m=array[i];if(!m)return -1;
            memcpy(static_cast<char*>(bytes)+16*i,&m->GetId(),16);
        }
    }
    return array.Count();
}
bool QtSetMaterials(int handle,const void *bytes,int count){
    auto model=GetElement<CDmeGameModel>(DmElementHandle_t(handle));if(!model)return false;
    std::vector<CDmElement*> list;
    for(int i=0;i<count;++i){
        auto e=MaterialById(static_cast<const char*>(bytes)+i*16);
        if(!e || e->GetFileId()!=model->GetFileId())return false;
        list.push_back(e);
    }
    CDisableUndoScopeGuard scope;
    if(!count){if(model->HasAttribute("materials"))model->RemoveAttribute("materials");return true;}
    CDmrElementArray<CDmElement> array(model,"materials",true);
    if(!array.IsValid())return false;
    array.RemoveAll();
    for(auto e:list)array.AddToTail(e);
    return true;
}
