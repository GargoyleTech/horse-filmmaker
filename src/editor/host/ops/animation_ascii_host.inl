// The rig export uses a standalone model 18 document. Use the animation
// scratch format to decode it without running a model format upgrade.
bool QtAnimationAscii(const void *bytes,int length,void *ctx,void (*send)(void*,const void*,int)){
    static const char binaryHeader[]="<!-- dmx encoding binary 5 format model 18 -->\n";
    static const char scratchHeader[]="<!-- dmx encoding binary 5 format sfm_qt_animation 1 -->\n";
    static const char textHeader[]="<!-- dmx encoding keyvalues2 1 format model 18 -->\n";
    static const char scratch[]="__sfm_qt_animation_ascii.dmx";
    if(!g_pDataModel || !bytes || !send || length<=int(sizeof binaryHeader) ||
       memcmp(bytes,binaryHeader,sizeof binaryHeader) ||
       g_pDataModel->GetFileId(scratch)!=DMFILEID_INVALID)return false;

    CDisableUndoScopeGuard undo;
    static AnimationFileFormat updater;
    if(!g_pDataModel->FindFormatUpdater(updater.GetName()))g_pDataModel->AddFormatUpdater(&updater);
    struct ScratchFile {
        const char *name;
        ~ScratchFile(){
            const auto id=g_pDataModel->GetFileId(name);
            if(id!=DMFILEID_INVALID)g_pDataModel->RemoveFileId(id);
        }
    } cleanup{scratch};

    CUtlBuffer binary;
    const int offset=int(sizeof binaryHeader);
    binary.PutString(scratchHeader);
    binary.Put(static_cast<const char*>(bytes)+offset,length-offset);
    DmElementHandle_t root=DMELEMENT_HANDLE_INVALID;
    if(!binary.IsValid() ||
       !g_pDataModel->Unserialize(binary,"binary",nullptr,nullptr,scratch,CR_FORCE_COPY,root))return false;
    const auto model=GetElement<CDmElement>(root);
    if(!model || model->GetFileId()!=g_pDataModel->GetFileId(scratch))return false;

    CUtlBuffer serialized(0,0,CUtlBuffer::TEXT_BUFFER);
    if(!g_pDataModel->Serialize(serialized,"keyvalues2",updater.GetName(),root) ||
       !serialized.IsValid() || serialized.TellPut()<=0)return false;
    const auto text=static_cast<const char*>(serialized.Base());
    const auto newline=static_cast<const char*>(memchr(text,'\n',serialized.TellPut()));
    if(!newline)return false;
    const int headerLength=int(newline-text)+1;
    if(headerLength==serialized.TellPut())return false;

    CUtlBuffer result(0,0,CUtlBuffer::TEXT_BUFFER);
    result.PutString(textHeader);
    result.Put(text+headerLength,serialized.TellPut()-headerLength);
    if(!result.IsValid())return false;
    send(ctx,result.Base(),result.TellPut());
    return true;
}
