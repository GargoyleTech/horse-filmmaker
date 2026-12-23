#include "movieobjects/dmetransformcontrol.h"
#include "script_constraint_host.inl"

const char *QtScriptControlledName(void *ptr){
    auto dag=static_cast<CDmeDag*>(ptr);
    if(!dag)return nullptr;
    auto control=dag->FindTransformControl();
    return control?control->GetName():dag->GetName();
}

// Read-only access also covers topological fields. All writes go through
// the existing editor validation and undo path instead.
int QtScriptFrame(int ticks,float fps,int style){
    return DmeTime_t(ticks).CurrentFrame(DmeFramerate_t(fps),RoundStyle_t(style));
}
bool QtScriptValue(void *film,int handle,const void *guid,const char *name,int index,FieldData &out){
    auto root=FieldOwner(film,handle,guid);
    if(!root)return false;
    auto element=[&](CDmElement *e){
        out={};
        if(e && e->GetFileId()==root->GetFileId())
            out={&e->GetId(),e->GetTypeString(),nullptr,AT_ELEMENT,int(e->GetHandle())};
        return true;
    };
    if(!name)return element(root);
    if(!strcmp(name,"$isDag")){
        static const bool yes=true,no=false;
        out={&root->GetId(),root->GetTypeString(),CastElement<CDmeDag>(root)?&yes:&no,AT_BOOL,int(root->GetHandle())};
        return true;
    }
    if(!strcmp(name,"$dag")){
        if(auto t=CastElement<CDmeTransformControl>(root))return element(t->GetDag());
        if(auto t=CastElement<CDmeTransform>(root))return element(t->GetDag());
        if(auto t=CastElement<CDmeConstraintTarget>(root))return element(t->GetDag());
        if(auto t=CastElement<CDmeConstraintSlave>(root))return element(t->GetDag());
        return element(nullptr);
    }
    if(!strcmp(name,"$constraint")){
        if(auto t=CastElement<CDmeConstraintTarget>(root))return element(t->GetConstraint());
        if(auto t=CastElement<CDmeConstraintSlave>(root))return element(t->GetConstraint());
        return false;
    }
    if(!strcmp(name,"$weightChannel") || !strcmp(name,"$weightControl")){
        auto target=CastElement<CDmeConstraintTarget>(root);
        if(!target)return false;
        auto channel=target->FindWeightChannel();
        if(!channel || !strcmp(name,"$weightChannel"))return element(channel);
        return element(target->FindWeightControl());
    }
    if(!strcmp(name,"$dagParent")){
        auto dag=CastElement<CDmeDag>(root);
        return dag && element(dag->GetParent());
    }
    if(!strcmp(name,"$filmTrack")){
        auto clip=CastElement<CDmeFilmClip>(root);
        return clip && element(clip->GetFilmTrack());
    }
    if(!strcmp(name,"$parentTrack")){
        auto c=CastElement<CDmeClip>(root);return c && element(GetParentTrack(c));
    }
    if(!strcmp(name,"$parentGroup")){
        auto t=CastElement<CDmeTrack>(root);return t && element(GetParentTrackGroup(t));
    }
    if(!strcmp(name,"$parentClip")){
        auto g=CastElement<CDmeTrackGroup>(root);return g && element(GetParentClip(g));
    }
    // CDmElement.HasAttribute(name, type) and CDmElement.IsA(typeName).
    if(!strncmp(name,"$type:",6)){
        auto a=root->GetAttribute(name+6);
        if(!a)return false;
        static int type;type=int(a->GetType());
        out={&root->GetId(),root->GetTypeString(),&type,AT_INT,int(root->GetHandle())};
        return true;
    }
    if(!strncmp(name,"$isA:",5)){
        static const bool yes=true,no=false;
        out={&root->GetId(),root->GetTypeString(),name[5] && root->IsA(name+5)?&yes:&no,AT_BOOL,int(root->GetHandle())};
        return true;
    }
    // Read-only pseudo-arrays for vs.FindReferringElements (retail
    // datamodel_wrap_python27.cpp:3879, one entry per referring attribute,
    // optionally filtered by "$referrers:<attr>") and sfm.PrintDagOperators
    // (sfmscriptcommands.cpp:2321: CDmeDag::FindRelevantOperators or
    // FindLocalOperators). Only elements in the session file are exposed.
    const bool referrers=!strcmp(name,"$referrers") || !strncmp(name,"$referrers:",11);
    if(referrers || !strcmp(name,"$operators") || !strcmp(name,"$localOperators")){
        std::vector<CDmElement*> items;
        if(referrers){
            const char *filter=name[10]==':' && name[11]?name+11:nullptr;
            std::set<DmAttributeReferenceIterator_t> visited;
            for(auto it=g_pDataModel->FirstAttributeReferencingElement(root->GetHandle());
                it!=DMATTRIBUTE_REFERENCE_ITERATOR_INVALID && items.size()<65536;
                it=g_pDataModel->NextAttributeReferencingElement(it)){
                if(!visited.insert(it).second)break;
                auto attr=g_pDataModel->GetAttribute(it);
                auto owner=attr?attr->GetOwner():nullptr;
                if(!owner || owner->GetFileId()!=root->GetFileId())continue;
                if(filter && strcmp(attr->GetName(),filter))continue;
                items.push_back(owner);
            }
        }else{
            auto dag=CastElement<CDmeDag>(root);
            if(!dag)return false;
            CUtlVector<CDmeOperator*> ops;
            if(name[1]=='l')dag->FindLocalOperators(ops);
            else dag->FindRelevantOperators(ops);
            for(int i=0;i<ops.Count();++i)
                if(ops[i] && ops[i]->GetFileId()==root->GetFileId())items.push_back(ops[i]);
        }
        if(index<0){out={nullptr,nullptr,nullptr,AT_ELEMENT_ARRAY,int(items.size())};return true;}
        if(size_t(index)>=items.size())return false;
        return element(items[size_t(index)]);
    }
    auto a=root->GetAttribute(name);
    if(!a)return false;
    auto type=a->GetType();
    bool array=IsArrayType(type);
    if(array){
        int n=CDmrGenericArrayConst(a).Count();
        if(index<0){out={nullptr,nullptr,nullptr,int(type),n};return true;}
        if(index>=n)return false;
    }else if(index>=0)return false;
    auto kind=array?ArrayTypeToValueType(type):type;
    if(kind==AT_ELEMENT && !array)return element(a->GetValueElement<CDmElement>());
    if(kind==AT_VOID || kind==AT_UNKNOWN || kind>AT_VMATRIX)return false;
    auto v=array?CDmrGenericArrayConst(a).GetUntyped(index):a->GetValueUntyped();
    if(!v)return false;
    if(kind==AT_ELEMENT)return element(GetElement<CDmElement>(*static_cast<const DmElementHandle_t*>(v)));
    if(kind==AT_STRING)v=array?static_cast<const CUtlSymbolLarge*>(v)->String():a->GetValueString();
    out={&root->GetId(),root->GetTypeString(),v,int(kind),int(root->GetHandle())};
    return v!=nullptr;
}

bool QtScriptHasConstraint(void *ptr){
    if(!ptr)return false;
    CUtlVector<CDmeRigBaseConstraintOperator*> constraints;
    CDmeRigBaseConstraintOperator::FindDagConstraints(static_cast<CDmeDag*>(ptr),constraints);
    for(int i=0;i<constraints.Count();++i){
        auto op=constraints[i];
        if(CastElement<CDmeRigPointConstraintOperator>(op) || CastElement<CDmeRigOrientConstraintOperator>(op) ||
           CastElement<CDmeRigParentConstraintOperator>(op) || CastElement<CDmeRigAimConstraintOperator>(op))return true;
    }
    return false;
}
bool QtScriptDagElement(void *film,void *ptr,FieldData &out){
    auto dag=static_cast<CDmeDag*>(ptr);
    return dag && QtScriptValue(film,int(dag->GetHandle()),nullptr,nullptr,-1,out);
}
void *QtScriptDagById(void *film,const void *id){
    return CastElement<CDmeDag>(FieldOwner(film,-1,id));
}
bool QtScriptVector(void *reference,float *v){
    if(!reference)return false;
    auto t=ScaledDag::sample(static_cast<CDmeDag*>(reference));
    Vector a(v[0],v[1],v[2]),b;
    VectorRotate(a,t.rigid,b);
    if(!b.IsValid())return false;
    for(int i=0;i<3;++i)v[i]=b[i];
    return true;
}
