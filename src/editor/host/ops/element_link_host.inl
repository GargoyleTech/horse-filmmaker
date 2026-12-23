#include "datamodel/dmelementfactoryhelper.h"

// GetParent() is not populated by this branch's InstallFactories. Follow
// the declared base class symbols, without constructing temporary elements
// or invoking their OnConstruction callbacks just to populate a picker.
bool QtLinkAccepts(const char *expected,const char *candidateType){
    if(!g_pDataModel || !candidateType || !*candidateType)return false;
    // The default DMX factory also constructs unknown classes as DmElement.
    if(!expected || !*expected || !_stricmp(expected,"DmElement"))return true;
    auto helper=g_pDataModel->GetElementFactoryHelper(candidateType);
    for(int depth=0;helper && depth<128;++depth){
        if(!_stricmp(expected,helper->GetClassname()))return true;
        auto factory=helper->GetFactory();
        if(!factory)return false;
        auto parent=factory->GetParentElementTypeSymbol();
        if(!parent.IsValid())return false;
        if(!_stricmp(expected,parent.String()))return true;
        helper=g_pDataModel->GetElementFactoryHelper(parent.String());
    }
    return false;
}

void QtLinkTypes(const char *expected,void *context,void (*send)(void*,const char*)){
    if(!g_pDataModel || !send)return;
    for(int i=g_pDataModel->GetFirstFactory();g_pDataModel->IsValidFactory(i);
        i=g_pDataModel->GetNextFactory(i)){
        auto name=g_pDataModel->GetFactoryName(i);
        if(!name || !*name || !_stricmp(name,"DmeElement"))continue; // legacy spelling
        auto helper=g_pDataModel->GetElementFactoryHelper(name);
        auto factory=helper?helper->GetFactory():nullptr;
        if(factory && !factory->IsAbstract() && QtLinkAccepts(expected,name))send(context,name);
    }
}

// Every registered class with its declared base and abstract flag, so the
// editor can rebuild retail's Add/Set Element class tree (AddElementTypeTree
// 0x1012f2c0). Declared at block scope by element_links.inl.
void QtElementClasses(void *context,void (*send)(void*,const char*,const char*,bool)){
    if(!g_pDataModel || !send)return;
    for(int i=g_pDataModel->GetFirstFactory();g_pDataModel->IsValidFactory(i);
        i=g_pDataModel->GetNextFactory(i)){
        auto name=g_pDataModel->GetFactoryName(i);
        if(!name || !*name || !_stricmp(name,"DmeElement"))continue; // legacy spelling
        auto helper=g_pDataModel->GetElementFactoryHelper(name);
        auto factory=helper?helper->GetFactory():nullptr;
        if(!factory)continue;
        auto parent=factory->GetParentElementTypeSymbol();
        send(context,name,parent.IsValid()?parent.String():"",factory->IsAbstract());
    }
}

// Inspect links without changing the live graph. The caller commits the
// structural edit to a new session snapshot. A null candidate means query.
// index -1 denotes either a scalar or the array header, not the last entry.
bool QtLinkInfo(void *film,int owner,const char *name,int index,const void *candidate,
                FieldData &out,const char *&expected,int &count,bool &nullable){
    out={};expected=nullptr;count=0;nullable=false;
    if(!film || owner==-1 || !name || !*name || index< -1)return false;
    auto root=FieldOwner(film,owner,nullptr);
    auto attr=root?root->GetAttribute(name):nullptr;
    if(!attr || attr->IsFlagSet(FATTRIB_READONLY|FATTRIB_DONTSAVE|FATTRIB_HAS_CALLBACK))return false;
    auto kind=attr->GetType();
    bool array=kind==AT_ELEMENT_ARRAY;
    if(!array && (kind!=AT_ELEMENT || index!=-1))return false;

    // All element attributes are FATTRIB_TOPOLOGICAL, including custom
    // fields. Native members, on the other hand, can have side conditions
    // such as parent ownership and parallel arrays that IsA cannot check.
    auto field=[&](const char *key){return !_stricmp(attr->GetName(),key);};
    auto symbol=attr->GetElementTypeSymbol();
    expected=symbol.IsValid()?symbol.String():"DmElement";
    // The binary DMX attribute type retains AT_ELEMENT but loses the
    // dynamic CDmeDag restriction added by the retail property delegate.
    if(root->IsA("DmeGameModel") && field("illumPositionDag")){
        if(array)return false;
        expected="DmeDag";
    }
    nullable=true;
    bool session=root->GetHandle()==g_pDataModel->GetFileRoot(root->GetFileId()) ||
                 root->GetValueElement<CDmElement>("activeClip")==film;
    if(session){
        if(field("activeClip") || field("settings"))return false;
        // document/session_init.cpp sets these types on the original bins.
        // The binary serializer only retains the element-array type code.
        if(field("cameraBin"))expected="DmeCamera";
        if(field("clipBin"))expected="DmeClip";
    }
    if(attr->IsFlagSet(FATTRIB_EXTERNAL)){
        bool filmClip=root->IsA("DmeFilmClip");
        bool camera=filmClip && field("camera");
        bool optional=(filmClip && (field("monitorCameras") || field("materialOverlay"))) ||
                      (root->IsA("DmeDag") && field("shape")) ||
                      (root->IsA("DmeAnimationSet") && (field("presetGroups") || field("phonememap"))) ||
                      (root->IsA("DmePresetGroup") && field("presets") && !root->GetValue<bool>("readonly"));
        if(!camera && !optional)return false;
        nullable=optional;
    }else{
        // Some SFM-owned fields are initialized dynamically rather than as
        // C++ members. Their associated edit commands also repair other nodes.
        for(auto key:{"timeSelection","graphEditorState","proceduralPresets",
                      "renderSettings","posterSettings","movieSettings","sharedPresetGroupSettings",
                      "presetGroupInfos","progressiveRefinementSettings","rootControlGroup","rigs",
                      "controlGroup","positionChannel","orientationChannel","channel","leftValueChannel",
                      "rightValueChannel","multiChannel","fromElement","toElement","log","layers",
                      "transform","operators","controls","bones","animationSets","trackGroups",
                      "channels","subClipTrackGroup","timeFrame"})
            if(field(key))return false;
        if(field("children") && (root->IsA("DmeControlGroup") || root->IsA("DmeDag") ||
           root->IsA("DmeTrack")))return false;
        if(root->IsA("DmeAnimationSet") && (field("gameModel") || field("camera") || field("light") ||
           field("particleSystem") || field("dag")))return false;
    }

    DmElementHandle_t link=DMELEMENT_HANDLE_INVALID;
    if(array){
        CDmrGenericArrayConst values(attr);
        count=values.Count();
        if(index>=count)return false;
        if(index>=0){
            auto entry=static_cast<const DmElementHandle_t*>(values.GetUntyped(index));
            if(!entry)return false;
            link=*entry;
        }
    }else link=attr->GetValue<DmElementHandle_t>();
    auto current=link==DMELEMENT_HANDLE_INVALID?nullptr:FieldOwner(film,int(link),nullptr);
    if(link!=DMELEMENT_HANDLE_INVALID && !current)return false;
    if(candidate){
        auto target=FieldOwner(film,-1,candidate);
        // Match CQPropertyEditorTreeView's retail ClassifyDrop_132c20.
        if(!target || (symbol.IsValid() && !target->IsA(symbol)) || !target->IsA(expected))return false;
    }
    out={&root->GetId(),root->GetTypeString(),current?&current->GetId():nullptr,int(kind),int(root->GetHandle())};
    return true;
}
