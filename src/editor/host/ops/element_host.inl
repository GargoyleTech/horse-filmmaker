// Re-resolve by object ID for undo and adjustment reload. Handles are only
// used to pick a value from the active inspection tree.
static CDmElement *FieldOwner(void *film,int handle,const void *guid){
    auto h=DmElementHandle_t(handle);
    if(guid){
        DmObjectId_t id;memcpy(&id,guid,sizeof(id));h=g_pDataModel->FindElement(id);
    }
    auto root=GetElement<CDmElement>(h);
    return root && film && root->GetFileId()==static_cast<CDmeFilmClip*>(film)->GetFileId()?root:nullptr;
}
static bool ChangeSchema(void *film,int handle,const void *guid,const char *name,int type,FieldAction action,FieldData &out){
    auto root=FieldOwner(film,handle,guid);
    if(!root)return false;
    auto a=root->GetAttribute(name);
    out={&root->GetId(),root->GetTypeString(),nullptr,a?int(a->GetType()):0,int(root->GetHandle())};
    if(action==CheckField)return true;
    if(type<=AT_ELEMENT || type==AT_VOID || type>AT_VMATRIX)return false;
    CDisableUndoScopeGuard scope;
    // Adding or removing the render settings' lightAverage or modelLod
    // changes what ResolveRenderSettings reads (default 0), as AccessField.
    auto resolve=[&]{
        if((!strcmp(name,"lightAverage") || !strcmp(name,"modelLod")) && root->HasAttribute("ProgressiveRefinement"))
            ResolveRenderSettings(root);
    };
    if(action==CreateField){
        if(a || !root->AddAttribute(name,DmAttributeType_t(type)))return false;
        resolve();return true;
    }
    if(!a || type!=a->GetType() || a->IsFlagSet(FATTRIB_EXTERNAL|FATTRIB_READONLY|FATTRIB_TOPOLOGICAL))return false;
    root->RemoveAttribute(name);
    if(root->GetAttribute(name))return false;
    resolve();return true;
}
static bool AccessField(void *film,int handle,const void *guid,const char *name,int index,
                        FieldData &out,int expected,const void *write){
    auto root=FieldOwner(film,handle,guid);
    if(!root)return false;
    auto a=root->GetAttribute(name);
    if(!a || a->IsFlagSet(FATTRIB_READONLY|FATTRIB_DONTSAVE))return false;
    bool rename=!strcmp(name,"name") && CastElement<CDmeClip>(root);
    if(a->IsFlagSet(FATTRIB_TOPOLOGICAL) && !rename)return false;
    auto type=a->GetType();
    bool array=IsArrayType(type);
    if((expected && type!=expected) || array!=(index>=0) || index<-1)return false;
    if(array && index>=CDmrGenericArrayConst(a).Count())return false;
    auto kind=array?ArrayTypeToValueType(type):type;
    if(kind<=AT_ELEMENT || kind==AT_VOID || kind>AT_VMATRIX)return false;
    if(write){
        CDisableUndoScopeGuard scope;
        if(kind==AT_STRING){
            if(rename)root->SetName((const char*)write);
            else if(array)CDmrGenericArray(a).SetFromString(index,(const char*)write);
            else a->SetValue(g_pDataModel->GetSymbol((const char*)write));
        }else{
            // The DMX value may start at an unaligned address.
            alignas(16) unsigned char value[64]={};
            const int width[]={0,0,4,4,1,0,0,4,4,8,12,16,12,16,64};
            memcpy(value,write,width[kind]);
            if(array)CDmrGenericArray(a).Set(index,kind,value);
            else a->SetValue(kind,value);
        }
        // Render settings edits re-run ResolveRenderSettings (session.inl),
        // as retail does after a property refresh (moviedoc.cpp:3124).
        if(!array && (!strcmp(name,"lightAverage") || !strcmp(name,"modelLod")) &&
           root->HasAttribute("ProgressiveRefinement"))
            ResolveRenderSettings(root);
    }
    const void *v=array?CDmrGenericArrayConst(a).GetUntyped(index):a->GetValueUntyped();
    if(!v)return false;
    if(kind==AT_STRING)v=array?static_cast<const CUtlSymbolLarge*>(v)->String():a->GetValueString();
    out={&root->GetId(),root->GetTypeString(),v,int(type),int(root->GetHandle())};
    return v!=nullptr;
}
// Referrer navigation can reach other open files. Only FieldOwner grants
// access to writable properties on the active document.
bool QtInspectInfo(int handle,const void *guid,FieldData &out){
    auto h=DmElementHandle_t(handle);
    if(guid){
        DmObjectId_t id;memcpy(&id,guid,sizeof(id));
        h=g_pDataModel->FindElement(id);
    }
    auto element=GetElement<CDmElement>(h);
    if(!element)return false;
    out={&element->GetId(),element->GetTypeString(),element->GetName(),AT_ELEMENT,int(h)};
    return true;
}
static CDmeDag *AnimationSetTarget(CDmeAnimationSet *set){
    for(auto field:{"camera","light","gameModel","particleSystem","particle system","dag"})
        if(auto dag=set->GetValueElement<CDmeDag>(field))return dag;
    return nullptr;
}
static CDmeChannelsClip *AnimationSetChannelClip(CDmeAnimationSet *set){
    auto &controls=set->GetControls();
    for(int i=0;i<controls.Count();++i){
        auto control=controls[i];if(!control)continue;
        CDmeChannel *channels[2]={};
        if(auto transform=CastElement<CDmeTransformControl>(control)){
            channels[0]=transform->GetPositionChannel();
            channels[1]=transform->GetOrientationChannel();
        }else if(IsStereoControl(control)){
            channels[0]=control->GetValueElement<CDmeChannel>("leftvaluechannel");
            channels[1]=control->GetValueElement<CDmeChannel>("rightvaluechannel");
        }else channels[0]=control->GetValueElement<CDmeChannel>("channel");
        for(auto channel:channels)if(channel)
            if(auto clip=FindAncestorReferencingElement<CDmeChannelsClip>(channel))return clip;
    }
    return nullptr;
}
// CQAnimationSetControlTree::AddElementViewerMenu (0x862e0) uses live set data.
void QtAnimationSetElements(int shot,const void *guid,ElementRow send,void *context){
    auto clip=GetElement<CDmeFilmClip>(DmElementHandle_t(shot));
    if(!clip || !guid || !send)return;
    DmObjectId_t id;memcpy(&id,guid,sizeof(id));
    auto handle=g_pDataModel->FindElement(id);
    if(handle==DMELEMENT_HANDLE_INVALID)return;
    auto &sets=clip->GetAnimationSets();
    for(int i=0;i<sets.Count();++i){
        auto set=sets[i];if(!set)continue;
        auto dag=AnimationSetTarget(set);
        if(set->GetHandle()!=handle && (!dag || dag->GetHandle()!=handle))continue;
        auto add=[&](const char *label,CDmElement *element){
            send(context,label,element->GetTypeString(),element->GetName(),
                int(element->GetHandle()),&element->GetId(),-1);
        };
        add("AnimationSet",set);
        if(dag){
            const char *label="Dag";
            if(dag->IsA("DmeCamera"))label="Camera";
            else if(dag->IsA("DmeLight"))label="Light";
            else if(dag->IsA("DmeGameModel"))label="Model";
            else if(dag->IsA("DmeGameParticleSystem"))label="Particle System";
            add(label,dag);
        }
        if(auto channels=AnimationSetChannelClip(set))add("ChannelsClip",channels);
        return;
    }
}
bool QtLinkRemovable(void *film,int owner,const char *name){
    auto root=FieldOwner(film,owner,nullptr);
    auto a=root && name?root->GetAttribute(name):nullptr;
    return a && !a->IsFlagSet(FATTRIB_EXTERNAL|FATTRIB_READONLY|FATTRIB_DONTSAVE|FATTRIB_HAS_CALLBACK);
}
bool QtElementNeverCopy(const void *guid,const char *field){
    if(!guid)return false;
    DmObjectId_t id;memcpy(&id,guid,sizeof(id));
    auto element=GetElement<CDmElement>(g_pDataModel->FindElement(id));
    if(!element)return false;
    if(!field)return element->IsShared();
    auto a=element->GetAttribute(field);
    return a && a->IsFlagSet(FATTRIB_NEVERCOPY);
}
// Retail CQPropertyEditorTreeView::OnAddItem (propeditor_r8.cpp:291) appends
// to any array attribute, including external ones such as CDmeFilmClip's
// convars/concommands (CDmaStringArray::Init adds them FATTRIB_EXTERNAL).
// FATTRIB_EXTERNAL only blocks rename/remove (canrename_12c850.cpp).
bool QtResizableArray(void *film,int owner,const char *name,FieldData &out){
    auto root=FieldOwner(film,owner,nullptr);
    auto a=root && name?root->GetAttribute(name):nullptr;
    if(!a || !IsArrayType(a->GetType()) ||
       a->IsFlagSet(FATTRIB_READONLY|FATTRIB_DONTSAVE|FATTRIB_TOPOLOGICAL|FATTRIB_HAS_CALLBACK))
        return false;
    const auto type=ArrayTypeToValueType(a->GetType());
    if(type<=AT_ELEMENT || type==AT_VOID || type>AT_VMATRIX)return false;
    out={&root->GetId(),root->GetTypeString(),nullptr,int(a->GetType()),int(root->GetHandle())};
    return true;
}
static void InspectElement(int handle,const char *array,int offset,ElementRow send,void *context){
    auto root=GetElement<CDmElement>(DmElementHandle_t(handle));if(!root)return;
    auto link=[&](const char *label,CDmElement *child){
        send(context,label,child?child->GetTypeString():"element",child?child->GetName():"<null>",
            child?int(child->GetHandle()):-1,child?&child->GetId():nullptr,-1);
    };
    char text[4096]={};
    if(!array){
        for(auto a=root->FirstAttribute();a;a=a->NextAttribute()){
            auto type=a->GetType();const char *name=a->GetName();
            if(type==AT_ELEMENT){link(name,a->GetValueElement<CDmElement>());continue;}
            int count=-1;text[0]=0;
            if(IsArrayType(type))count=CDmrGenericArrayConst(a).Count();
            // Retail Slot44_12e8b0: "%1 Byte(s)" for binary. The "4x4 matrix"
            // placeholder is applied by addField, which keeps the real value.
            else if(type==AT_VOID){
                const int length=a->GetValue<CUtlBinaryBlock>().Length();
                sprintf_s(text,length==1?"%d Byte":"%d Bytes",length);
            }
            else if(type==AT_STRING)strncpy_s(text,a->GetValueString(),_TRUNCATE);
            else if(type!=AT_UNKNOWN)a->GetValueAsString(text,sizeof(text)-1);
            text[sizeof(text)-1]=0;
            send(context,name,a->GetTypeString(),text,-1,nullptr,count);
        }
        return;
    }
    auto attr=root->GetAttribute(array);
    if(!attr || !IsArrayType(attr->GetType()) || offset<0)return;
    CDmrGenericArrayConst list(attr);
    for(int i=offset;i<list.Count() && i-offset<128;++i){
        char label[32];sprintf_s(label,"[%d]",i);
        if(attr->GetType()==AT_ELEMENT_ARRAY){
            auto h=static_cast<const DmElementHandle_t*>(list.GetUntyped(i));
            link(label,h?GetElement<CDmElement>(*h):nullptr);
        }else{
            text[0]=0;
            if(attr->GetType()==AT_VOID_ARRAY)strcpy_s(text,"<binary>");
            else list.GetAsString(i,text,sizeof(text)-1);
            text[sizeof(text)-1]=0;
            send(context,label,attr->GetTypeString(),text,-1,nullptr,-1);
        }
    }
}
// CQSFMFilenameWidget::OnShowEditor stores the chosen AVI/RAW file as
// FullPathToRelativePathEx on the GAME search path.
bool QtGameRelativePath(const char *full,char *out,int capacity){
    if(!g_pFullFileSystem || !full || !*full || !out || capacity<2)return false;
    *out=0;
    return g_pFullFileSystem->FullPathToRelativePathEx(full,"GAME",out,capacity) && *out;
}
// CQVoidLabel edits AT_VOID attributes. The bytes travel through the
// session snapshot; this reports the owner and whether it may be written.
bool QtVoidField(void *film,int owner,const char *name,FieldData &out){
    out={};
    auto root=FieldOwner(film,owner,nullptr);
    auto a=root && name?root->GetAttribute(name):nullptr;
    if(!a || a->GetType()!=AT_VOID)return false;
    const bool writable=!a->IsFlagSet(FATTRIB_READONLY|FATTRIB_DONTSAVE|FATTRIB_EXTERNAL|FATTRIB_HAS_CALLBACK);
    out={&root->GetId(),root->GetTypeString(),nullptr,writable?1:0,int(root->GetHandle())};
    return true;
}
