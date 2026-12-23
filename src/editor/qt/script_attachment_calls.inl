    if(op=="findAttachment" || op=="attachmentPosition" || op=="attachmentHandle"){
        bool create=op=="attachmentHandle",position=op=="attachmentPosition";
        if((create || position) && !window->scriptEvaluated())return fail("Wait for the shot to display before reading its attachments.");
        if(arg(1).contains(QChar(0)))return fail("Invalid attachment name.");
        float world[3]={};
        FieldData control={},bone={};
        auto index=QtScriptAttachment(scriptDag(arg(0)),arg(1).toUtf8(),position?world:nullptr,
            create?&v:nullptr,&control,&bone);
        if(index<0)return fail("Unable to read this game model attachment.");
        if(position)return ScriptResult::array()<<double(world[0])<<double(world[1])<<double(world[2]);
        if(!create)return index;
        if(!index)return {};
        ScriptRig *rig=nullptr;
        for(auto &r:pendingRigs)if(r.id==activeScriptRig && r.set==arg(2)){rig=&r;break;}
        if(!rig){
            ScriptRig next;
            next.shot=window->scriptShot();next.set=arg(2);
            if(!activeScriptRig.isEmpty()){
                for(const auto &r:pendingRigs)if(r.id==activeScriptRig){
                    next.id=r.id;next.temporary=r.temporary;next.name=r.name;break;
                }
                if(next.id.isEmpty())return fail("Missing attachment rig.");
            }
            pendingRigs<<next;
            rig=&pendingRigs.last();
        }
        ScriptHandle h;h.name="attach_"+arg(1);h.parts=1;
        h.id=clipGuid(v.id);h.control=clipGuid(control.id);h.attachmentParent=clipGuid(bone.id);
        rig->handles<<h;
        return ScriptResult::array()<<scriptValue(v)<<scriptValue(control);
    }
