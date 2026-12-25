// Snapshot DMX values at evaluation time. Shader variables belong to the
// shared VMT, so change them only during this puppet's DrawModelEx.
struct PuppetMaterials {
    // Missing VMTs can trigger a filesystem search on every sample. Only
    // remember misses until the next event pump. Leave positive lookups,
    // animated paths and all variable/texture reads on the live material.
    static IMaterial *findMaterial(const char *path){
        if(preparingDraws && std::find(missingMaterials.begin(),missingMaterials.end(),path)!=missingMaterials.end()){
            if(RenderProfile::sampling)RenderProfile::add(RenderProfile::MaterialMissHits);
            return nullptr;
        }
        auto mat=modelMaterials->FindMaterial(path,TEXTURE_GROUP_MODEL,false);
        if(mat && !mat->IsErrorMaterial())return mat;
        if(preparingDraws)missingMaterials.emplace_back(path);
        return nullptr;
    }
    struct Value {
        IMaterialVar *var=nullptr;
        // Reloading a material replaces its variables, and not every reload
        // runs the release callback. Look them up again before each use.
        IMaterial *material=nullptr;
        const char *name=nullptr;
        unsigned token=0,colorToken=0;
        void bind(IMaterial *mat,IMaterialVar *src){
            material=mat;var=src;name=src->GetName();token=0;
        }
        bool rebind(){
            var=material?material->FindVarFast(name,&token):nullptr;
            return var!=nullptr;
        }
        MaterialVarType_t type=MATERIAL_VAR_TYPE_UNDEFINED;
        bool isColor2=false;
        int n=0;
        float v[16]={}; // scalar, vector or 4x4 texture transform
        std::string text;
        ITexture *texture=nullptr;
        // Keep the borrowed texture alive even after the client evicts it.
        std::shared_ptr<ITexture> weaponTexture;
        // The same for a plain override, which nothing else may reference.
        std::shared_ptr<ITexture> ownTexture;
        static std::shared_ptr<ITexture> hold(ITexture *t){
            t->IncrementReferenceCount();
            return {t,[](ITexture *t){t->DecrementReferenceCount();}};
        }
        void set()const{
            switch(type){
            case MATERIAL_VAR_TYPE_INT:var->SetIntValue(n);break;
            case MATERIAL_VAR_TYPE_FLOAT:var->SetFloatValue(v[0]);break;
            case MATERIAL_VAR_TYPE_VECTOR:var->SetVecValue(v,n);break;
            case MATERIAL_VAR_TYPE_MATRIX:{
                if(var->GetType()==type && !memcmp(var->GetMatrixValue().Base(),v,sizeof(v)))break;
                VMatrix m;memcpy(m.Base(),v,sizeof(v));
                var->SetMatrixValue(m);break;
            }
            case MATERIAL_VAR_TYPE_TEXTURE:var->SetTextureValue(texture);break;
            case MATERIAL_VAR_TYPE_STRING:var->SetStringValue(text.c_str());break;
            case MATERIAL_VAR_TYPE_UNDEFINED:var->SetUndefined();break;
            }
        }
        bool save(IMaterialVar *src){
            var=src;type=src->GetType();
            switch(type){
            case MATERIAL_VAR_TYPE_INT:n=src->GetIntValue();break;
            case MATERIAL_VAR_TYPE_FLOAT:v[0]=src->GetFloatValue();break;
            case MATERIAL_VAR_TYPE_VECTOR:
                n=src->VectorSize();if(n<1 || n>4)return false;
                src->GetVecValue(v,n);break;
            case MATERIAL_VAR_TYPE_MATRIX:memcpy(v,src->GetMatrixValue().Base(),sizeof(v));break;
            case MATERIAL_VAR_TYPE_TEXTURE:
                texture=src->GetTextureValue();if(!texture)return false;
                texture->IncrementReferenceCount();break;
            case MATERIAL_VAR_TYPE_STRING:text=src->GetStringValue();break;
            case MATERIAL_VAR_TYPE_UNDEFINED:break;
            default:return false;
            }
            return true;
        }
        bool read(CDmAttribute *a,const char *&reason){
            auto kind=var->GetType();
            const char *name=a->GetType()==AT_STRING?a->GetValueString():nullptr;
            if(MovieWeaponPaint::reserved(name) && !_stricmp(var->GetName(),"$basetexture")){
                reason="weapon paint unavailable";
                if(kind!=MATERIAL_VAR_TYPE_TEXTURE || !weaponPaintClient || !MovieWeaponPaint::valid(name))return false;
                if(!weaponTexture || text!=name || weaponTexture->IsError()){
                    auto *resolved=weaponPaintClient->ResolvePaintTexture(name);
                    if(!resolved || resolved->IsError())return false;
                    weaponTexture=hold(resolved);
                    text=name;
                }
                texture=weaponTexture.get();
                type=kind;
                return true;
            }
            weaponTexture.reset();
            if(kind==MATERIAL_VAR_TYPE_TEXTURE){
                if(!_stricmp(var->GetName(),"$envmap")){reason="environment map overrides are unsupported";return false;}
                if(!name || !*name)return false;
                texture=modelMaterials->FindTexture(name,TEXTURE_GROUP_MODEL,false);
                if(!texture || texture->IsError()){reason="replacement texture unavailable";return false;}
                if(ownTexture.get()!=texture)ownTexture=hold(texture);
                type=kind;return true;
            }
            if(kind==MATERIAL_VAR_TYPE_MATERIAL || kind==MATERIAL_VAR_TYPE_FOURCC)return false;
            if(kind==MATERIAL_VAR_TYPE_MATRIX && a->GetType()!=AT_VMATRIX)return false;
            switch(a->GetType()){
            case AT_STRING:{
                if(kind==MATERIAL_VAR_TYPE_STRING){text=name;type=kind;return true;}
                // Older recordings kept both Source material strings
                // (e.g. iris projections) and RecordFromKeyValues vectors.
                if(kind!=MATERIAL_VAR_TYPE_VECTOR && kind!=MATERIAL_VAR_TYPE_UNDEFINED)return false;
                char extra;
                if(*name=='[' || *name=='{'){
                    const char *p=name+1;
                    n=0;
                    while(n<4){
                        char *end=nullptr;
                        float f=strtof(p,&end);
                        if(end==p)break;
                        v[n++]=*name=='{'?f/255.f:f;
                        p=end;
                    }
                    char close;
                    if(!n || sscanf(p," %c %c",&close,&extra)!=1 || close!=(*name=='['?']':'}'))return false;
                }
                else if(sscanf(name,"vector4d: %f %f %f %f %c",v,v+1,v+2,v+3,&extra)==4)n=4;
                else if(sscanf(name,"vector3d: %f %f %f %c",v,v+1,v+2,&extra)==3)n=3;
                else if(sscanf(name,"vector2d: %f %f %c",v,v+1,&extra)==2)n=2;
                else return false;
                type=MATERIAL_VAR_TYPE_VECTOR;break;
            }
            case AT_VMATRIX:
                if(kind!=MATERIAL_VAR_TYPE_MATRIX && kind!=MATERIAL_VAR_TYPE_UNDEFINED)return false;
                memcpy(v,a->GetValueUntyped(),sizeof(v));type=MATERIAL_VAR_TYPE_MATRIX;break;
            case AT_FLOAT:v[0]=a->GetValue<float>();type=MATERIAL_VAR_TYPE_FLOAT;break;
            case AT_BOOL:n=a->GetValue<bool>()?1:0;type=MATERIAL_VAR_TYPE_INT;break;
            case AT_INT:n=a->GetValue<int>();type=MATERIAL_VAR_TYPE_INT;break;
            case AT_COLOR:{
                auto c=a->GetValue<Color>();n=kind==MATERIAL_VAR_TYPE_VECTOR && var->VectorSize()==4?4:3;
                for(int i=0;i<n;++i)v[i]=c[i]/255.f;
                type=MATERIAL_VAR_TYPE_VECTOR;break;
            }
            case AT_VECTOR2:case AT_VECTOR3:case AT_VECTOR4:
                type=MATERIAL_VAR_TYPE_VECTOR;n=2+int(a->GetType())-int(AT_VECTOR2);
                memcpy(v,a->GetValueUntyped(),n*sizeof(float));break;
            default:return false;
            }
            for(float f:v)if(!std::isfinite(f))return false;
            // A one-component VMT vector (e.g. "[ 0.6 ]" for phong
            // boost) and a numeric value describe the same scalar.
            if(kind==MATERIAL_VAR_TYPE_VECTOR &&
               (type==MATERIAL_VAR_TYPE_FLOAT || type==MATERIAL_VAR_TYPE_INT) && var->VectorSize()==1){
                if(type==MATERIAL_VAR_TYPE_INT)v[0]=float(n);
                n=1;type=kind;
            }
            if(kind==MATERIAL_VAR_TYPE_VECTOR && type!=kind)return false;
            return kind==MATERIAL_VAR_TYPE_UNDEFINED || kind==type ||
                ((kind==MATERIAL_VAR_TYPE_FLOAT || kind==MATERIAL_VAR_TYPE_INT) && type!=MATERIAL_VAR_TYPE_VECTOR);
        }
    };
    // TF paintable cosmetics select $colortint_base when there is no
    // inventory paint. Keep the VMT default separate from per-shot edits.
    std::vector<Value> paint,values,scratch;
    struct CachedBinding {
        int dstIndex=0;
        CDmAttribute *attr=nullptr;
    };
    struct BindingCache {
        uint64_t serial=0;
        std::string overridePath;
        IMaterial *forced=nullptr;
        bool alpha=false;
        int materialCount=-1;
        std::vector<CDmElement*> elements;
        std::vector<Value> templateValues;
        std::vector<CachedBinding> bindings;
        bool matches(uint64_t curSerial,const char *path,CDmrElementArray<CDmElement> &mats)const{
            if(!curSerial || serial!=curSerial)return false;
            const char *safePath=path?path:"";
            if(overridePath!=safePath)return false;
            const int n=mats.IsValid()?mats.Count():0;
            if(materialCount!=n || elements.size()!=size_t(n))return false;
            for(int i=0;i<n;++i)if(elements[i]!=mats[i])return false;
            return true;
        }
    } bindingCache;
    bool hasDynamicOverrides=false;
    unsigned generation=0;
    void prepare(const model_t *mdl,int textures){
        generation=movieMaterialGeneration;
        if(!modelMaterials || textures<=0 || textures>8192)return;
        // Cache resolved model materials; misses are never cached by material system.
        struct Resolved {std::string name;std::vector<IMaterial*> list;};
        static std::unordered_map<const model_t*,Resolved> resolved;
        static unsigned cachedGeneration=0;
        if(cachedGeneration!=generation){resolved.clear();cachedGeneration=generation;}
        const char *name=info->GetModelName(mdl);
        auto &entry=resolved[mdl];
        if(entry.list.size()!=size_t(textures) || entry.name!=(name?name:"")){
            entry.name=name?name:"";
            entry.list.assign(textures,nullptr);
            info->GetModelMaterials(mdl,textures,entry.list.data());
        }
        const auto &list=entry.list;
        for(auto mat:list)if(mat && !mat->IsErrorMaterial()){
            bool found=false;
            auto base=mat->FindVar("$colortint_base",&found,false);
            if(!found || !base)continue;
            Value tint;
            auto color2=mat->FindVar("$color2",&found,false);
            if(!found || !color2 || base->GetType()!=MATERIAL_VAR_TYPE_VECTOR || base->VectorSize()<3)continue;
            tint.isColor2=true;
            tint.bind(mat,color2);
            tint.type=MATERIAL_VAR_TYPE_VECTOR;tint.n=3;base->GetVecValue(tint.v,3);
            paint.push_back(tint);
        }
        values=paint;
        hasDynamicOverrides=false;
    }
    IMaterial *forced=nullptr;
    bool alpha=false;
    void sample(CDmeGameModel *model,const SfmMovieFrame &frame){
        if(!modelMaterials){
            values=paint;forced=nullptr;alpha=false;hasDynamicOverrides=false;
            return;
        }
        const char *path=model->GetValueString("materialOverride");
        CDmrElementArray<CDmElement> materials(model,"materials");
        const int matCount=materials.IsValid()?materials.Count():0;
        if((!path || !*path) && matCount==0){
            if(hasDynamicOverrides){
                values=paint;forced=nullptr;alpha=false;hasDynamicOverrides=false;
                bindingCache={};
            }
            return;
        }
        if(preparingDraws && bindingCache.matches(prepGroupSerial,path,materials)){
            values=bindingCache.templateValues;
            forced=bindingCache.forced;
            alpha=bindingCache.alpha;
            hasDynamicOverrides=true;
            bool complete=true;
            for(const auto &b:bindingCache.bindings){
                Value next=values[b.dstIndex];
                const char *ignored=nullptr;
                if(!next.rebind() || !next.read(b.attr,ignored)){complete=false;break;}
                values[b.dstIndex]=std::move(next);
            }
            // Rebuild without a failed replacement instead of reusing the
            // template's earlier texture for an animated or edited field.
            if(complete)return;
        }
        // The client can evict a finish between frames in a crowded shot.
        // Reuse this puppet's reference while its base texture is unchanged.
        Value previousWeapon;
        for(auto &v:values)if(v.weaponTexture){previousWeapon=std::move(v);break;}
        if(previousWeapon.weaponTexture)previousWeapon.rebind();
        values=paint;forced=nullptr;alpha=false;hasDynamicOverrides=true;
        for(auto &v:values)v.rebind();
        std::vector<CachedBinding> captured;
        bool cacheable=true;
        auto warn=[&](const char *material,const char *field,const char *reason,CDmAttribute *attribute=nullptr){
            const char *value=attribute && attribute->GetType()==AT_STRING?attribute->GetValueString():"";
            if(MovieWeaponPaint::reserved(value))value="<weapon paint>";
            const auto key=std::string(material)+"/"+field+"="+value;
            const int shot=frame.shot?int(frame.shot->GetHandle()):-1;
            if(MovieAssetWarnings().first(shot,int(model->GetHandle()),reason,key.c_str()))
                MovieWarning("[SFM material] actor '%s', VMT '%s', parameter '%s', DMX type %d, value '%s', shot '%s', frame %d: %s; kept original material value",
                    model->GetName(),material,field,attribute?int(attribute->GetType()):0,value,
                    frame.shot?frame.shot->GetName():"",frame.frame,reason);
        };
        if(path && *path){
            auto mat=findMaterial(path);
            if(mat)forced=mat;
            else warn(path,"materialOverride","forced material unavailable");
        }
        if(materials.IsValid()){
            auto recordSlot=[&](int slot,CDmAttribute *attr){
                if(!preparingDraws)return;
                for(auto &b:captured)if(b.dstIndex==slot){b.attr=attr;return;}
                captured.push_back({slot,attr});
            };
            for(int i=0;i<matCount;++i){
                auto e=materials[i];if(!e)continue;
                const char *name=e->GetValueString("mtlName");if(!name || !*name)continue;
                IMaterial *mat=nullptr;
                bool explicitTint=false;
                for(auto a=e->FirstAttribute();a;a=a->NextAttribute()){
                    const char *field=a->GetName();
                    if(*field!='$' || !_strnicmp(field,"$flags",6))continue;
                    if(!mat)mat=findMaterial(name);
                    if(!mat){warn(name,field,"override material unavailable");break;}
                    bool found=false;
                    auto var=mat->FindVar(field,&found,false);
                    if(!found || !var){warn(name,field,"shader parameter unavailable",a);continue;}
                    Value value;value.bind(mat,var);
                    if(previousWeapon.weaponTexture && var==previousWeapon.var)value=std::move(previousWeapon);
                    const char *reason="incompatible material parameter value";
                    if(!value.read(a,reason)){
                        if(a->GetType()==AT_STRING && MovieWeaponPaint::reserved(a->GetValueString()))cacheable=false;
                        warn(name,field,reason,a);continue;
                    }
                    // An authored texture on another node for this VMT
                    // takes precedence regardless of the material array order.
                    if(value.weaponTexture && std::any_of(values.begin(),values.end(),[&](const Value &v){
                        return v.var==value.var && !v.weaponTexture;
                    }))continue;
                    if(!_stricmp(field,"$alpha"))alpha=true;
                    if(!_stricmp(field,"$color2") || !_stricmp(field,"$colortint_base")){
                        bool direct=!_stricmp(field,"$color2");
                        if(!direct && explicitTint)continue;
                        if(value.type!=MATERIAL_VAR_TYPE_VECTOR || value.n<3)continue;
                        explicitTint=direct;
                        if(!direct){
                            var=mat->FindVar("$color2",&found,false);
                            if(!found || !var)continue;
                            value.bind(mat,var);
                        }
                        value.isColor2=true;
                        auto prior=std::find_if(values.begin(),values.end(),[&](const Value &v){return v.var==value.var;});
                        if(prior!=values.end()){
                            const int slot=int(prior-values.begin());
                            *prior=value;
                            recordSlot(slot,a);
                            continue;
                        }
                    }
                    const int slot=int(values.size());
                    values.push_back(std::move(value));
                    recordSlot(slot,a);
                }
            }
        }
        if(cacheable && preparingDraws && prepGroupSerial){
            bindingCache.serial=prepGroupSerial;
            bindingCache.overridePath=path?path:"";
            bindingCache.forced=forced;
            bindingCache.alpha=alpha;
            bindingCache.materialCount=matCount;
            bindingCache.elements.resize(matCount);
            for(int i=0;i<matCount;++i)bindingCache.elements[i]=materials[i];
            bindingCache.templateValues=values;
            bindingCache.bindings=std::move(captured);
        }else if(bindingCache.serial)bindingCache={};
    }
    struct DrawScope {
        // Hand the buffer back after restoration. A nested draw takes its
        // own empty buffer while the outer draw owns the previous contents.
        std::vector<Value> saved;
        std::vector<Value> &scratch;
        bool forced;
        // Fold tint delta into $color instead of rebuilding shared VMT snapshots
        // ($color2 is baked into instance commands unless $colortint_base is set).
        void tint(Value &value){
            if(value.type!=MATERIAL_VAR_TYPE_VECTOR || value.n<3 || !value.rebind())return;
            auto color=value.material->FindVarFast("$color",&value.colorToken);
            if(!color || color->GetType()!=MATERIAL_VAR_TYPE_VECTOR || color->VectorSize()<3)return;
            Value old;if(!old.save(color))return;
            float baked[3]={1,1,1};
            if(value.var->GetType()==MATERIAL_VAR_TYPE_VECTOR)value.var->GetVecValue(baked,3);
            auto next=old;
            // A proxy can clear the live tint after the shader recorded
            // its neutral scale (e.g. the blue HWM Scout head).
            for(int i=0;i<3;++i){
                next.v[i]*=value.v[i]/(fabsf(baked[i])>1.e-6f?baked[i]:1.f);
                if(!std::isfinite(next.v[i]))return;
            }
            saved.push_back(std::move(old));next.set();
        }
        explicit DrawScope(PuppetMaterials &m,bool worldNormal=false):scratch(m.scratch),forced(m.forced!=nullptr){
            saved.swap(scratch);
            if(m.generation!=movieMaterialGeneration){forced=false;return;}
            if(forced)renderer->ForcedMaterialOverride(m.forced);
            saved.reserve(m.values.size());
            for(auto &value:m.values){
                if(value.isColor2 || !value.rebind())continue;
                Value old;if(!old.save(value.var))continue;
                saved.push_back(std::move(old));value.set();
            }
            if(!worldNormal){
                for(auto &value:m.values)if(value.isColor2)tint(value);
            }
        }
        ~DrawScope(){
            for(auto i=saved.rbegin();i!=saved.rend();++i){
                i->set();
                if(i->texture)i->texture->DecrementReferenceCount();
            }
            if(forced)renderer->ForcedMaterialOverride(nullptr);
            saved.clear();
            saved.swap(scratch);
        }
    };
};
