// CQPropertyEditorWidget::Slot67_13adf0 lists direct owners across files.
// Only navigation crosses file boundaries. FieldOwner still guards writes.
bool QtElementReferrers(void *film,int handle,ElementRow send,void *context){
    if(!film || !send || handle==-1)return false;
    auto target=GetElement<CDmElement>(DmElementHandle_t(handle));
    if(!target)return false;
    std::set<DmAttributeReferenceIterator_t> visited;
    std::set<CDmElement*> owners;
    std::vector<CDmAttribute*> refs;
    CDmAttribute *preferred=nullptr;
    bool complete=true;
    for(auto it=g_pDataModel->FirstAttributeReferencingElement(target->GetHandle());
        it!=DMATTRIBUTE_REFERENCE_ITERATOR_INVALID;it=g_pDataModel->NextAttributeReferencingElement(it)){
        if(!visited.insert(it).second){complete=false;break;}
        auto attr=g_pDataModel->GetAttribute(it);
        if(!attr)continue;
        auto owner=attr->GetOwner();
        if(!owner || GetElement<CDmElement>(owner->GetHandle())!=owner)continue;
        const bool first=owners.insert(owner).second;
        if(first && refs.size()>=4096){complete=false;break;}
        // Test every attribute, since the preferred
        // owning link may follow a different link from the same element.
        if(!preferred && attr->IsFlagSet(FATTRIB_EXTERNAL) && !attr->IsFlagSet(FATTRIB_NEVERCOPY))
            preferred=attr;
        if(first)refs.push_back(attr);
    }
    auto report=[&](CDmAttribute *attr){
        auto owner=attr->GetOwner();
        send(context,attr->GetName(),owner->GetTypeString(),owner->GetName(),
             int(owner->GetHandle()),&owner->GetId(),-1);
    };
    if(preferred)report(preferred);
    for(auto attr:refs)if(!preferred || attr->GetOwner()!=preferred->GetOwner())report(attr);
    return complete;
}
