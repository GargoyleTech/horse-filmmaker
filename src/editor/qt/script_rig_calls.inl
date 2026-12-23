    if(op=="rigBegin"){
        if(!window->scriptEvaluated() || !activeScriptRig.isEmpty())return fail("Select an evaluated shot and end the previous rig.");
        ScriptRig rig;rig.shot=window->scriptShot();rig.set=arg(0);rig.name=arg(1);
        if(rig.name.contains(QChar(0)) || !QtScriptBeginRig(s.film,rig.name.toUtf8(),v))return fail("Cannot create this rig.");
        rig.temporary=clipGuid(v.id);rig.id=arg(2).isEmpty()?rig.temporary:arg(2);
        activeScriptRig=rig.id;pendingRigs<<rig;
        return scriptValue(v);
    }
    if(op=="rigEnd"){activeScriptRig.clear();return {};}
    if(op=="rigHandle"){
        if(!window->scriptEvaluated())return fail("Wait for the current shot before creating handles.");
        ScriptRig *rig=nullptr;
        for(auto &item:pendingRigs)if(item.id==activeScriptRig && item.set==arg(0)){rig=&item;break;}
        if(!rig){
            ScriptRig next;
            next.set=arg(0);next.shot=window->scriptShot();
            if(!activeScriptRig.isEmpty()){
                for(const auto &item:pendingRigs)if(item.id==activeScriptRig){
                    next.id=item.id;next.temporary=item.temporary;next.name=item.name;break;
                }
                if(next.id.isEmpty())return fail("Invalid rig context.");
            }
            pendingRigs<<next;rig=&pendingRigs.last();
        }
        ScriptHandle h;h.name=arg(1);h.group=arg(2);h.parts=args.value(3).toInt();
        float pose[6];for(int i=0;i<6;++i)pose[i]=args.value(4+i).toFloat();
        FieldData control={};
        if(h.name.contains(QChar(0)) || !QtScriptCreateHandle(s.film,scriptDag(rig->temporary),h.name.toUtf8(),pose,h.parts,v,control))
            return fail("Unable to create this rig handle.");
        h.id=clipGuid(v.id);if(control.type)h.control=clipGuid(control.id);
        rig->handles<<h;
        return ScriptResult::array()<<scriptValue(v)<<scriptValue(control);
    }
    if(op=="rigParent"){
        ScriptRig *rig=nullptr,*other=nullptr;
        auto h=newHandle(arg(0),&rig);
        if(!h || (!arg(1).isEmpty() && (!newHandle(arg(1),&other) || other!=rig)))
            return fail("Parenting requires new handles in the same rig and animation set.");
        int mode=args.value(3).toInt();
        if(mode!=1 && mode!=3 && (mode || h->bake.pos || h->bake.rot))return fail("Use overwrite or maintain-world for sampled handles.");
        if(!QtScriptParentHandle(scriptDag(h->id),scriptDag(arg(1).isEmpty()?rig->temporary:arg(1)),args.value(2).toBool()))
            return fail("Invalid parent or cyclic dependency.");
        h->parent=arg(1);
        if(mode==1)h->bake=ScriptBakeHandle();
        return {};
    }
    if(op=="rigVector"){
        float xyz[3];for(int i=0;i<3;++i)xyz[i]=args.value(i+1).toFloat();
        if(!QtScriptVector(scriptDag(arg(0)),xyz))return fail("Invalid reference for handle offset.");
        return ScriptResult::array()<<double(xyz[0])<<double(xyz[1])<<double(xyz[2]);
    }
    if(op=="rigSamples" || op=="sampleParentDrivers"){
        for(int i=op=="rigSamples"?2:0;i<args.size();++i){
            ScriptRig *owner=nullptr;auto h=newHandle(arg(i),&owner);
            if(!h)return fail("GenerateSamples currently supports new rig handles.");
            auto bake=h->bake;
            bool pos=args.value(0).toBool(),rot=args.value(1).toBool();
            if(op=="sampleParentDrivers"){
                // A parent may still be driven by the original skeleton, as
                // with the stock biped foot helpers. Use that motion when
                // solving its children's local keys without dropping drivers.
                pos=!bake.pos;rot=!bake.rot;
            }
            if(pos)bake.pos=nullptr;
            if(rot)bake.rot=nullptr;
            for(const auto &c:pendingConstraints)if(c.kind>=0 && c.dags.last()==h->id){
                bool p=pos && (c.kind==0 || c.kind==2),r=rot && c.kind!=0;
                if(!p && !r)continue;
                ScriptRig *other=nullptr;auto src=scriptDag(c.dags.first());
                if(c.dags.size()!=2 || c.weight!=1 || c.kind==3 || !src || (p && bake.pos) || (r && bake.rot) ||
                   (newHandle(c.dags.first(),&other) && other!=owner))
                    return fail("Sampling needs a single full-weight point, orient or parent driver per component.");
                if(p){bake.pos=src;memcpy(bake.offset,c.offsets.constData()+7,12);bake.parentSpace=c.kind==2;}
                if(r){bake.rot=src;memcpy(bake.offset+3,c.offsets.constData()+10,16);}
            }
            h->bake=bake;
        }
        return {};
    }
    if(op=="rigGroup"){
        ScriptGroup g;g.created=true;g.set=arg(0);g.parent=arg(1);g.name=arg(2);g.rig=activeScriptRig;
        if(g.name.contains(QChar(0)) || !QtScriptRigGroup(s.film,g.name.toUtf8(),v))return fail("Invalid group name.");
        g.id=clipGuid(v.id);pendingGroups<<g;
        return scriptValue(v);
    }
    if(op=="groupSettings"){
        ScriptGroup *g=nullptr;
        for(auto &group:pendingGroups)if(group.id==arg(1)){g=&group;break;}
        if(!g){ScriptGroup item;item.id=arg(1);item.set=arg(0);pendingGroups<<item;g=&pendingGroups.last();}
        if(arg(2)=="visible")g->visible=args.value(3).toBool();
        else if(arg(2)=="selectable")g->selectable=args.value(3).toBool();
        else if(arg(2)=="snappable")g->snappable=args.value(3).toBool();
        else if(arg(2)=="groupColor" || arg(2)=="controlColor"){
            QByteArray rgba;
            for(int i=3;i<7;++i)rgba.append(char(args.value(i).toInt()));
            (arg(2)=="groupColor"?g->color:g->controlColor)=rgba;
        }else return fail("Unknown group setting.");
        return {};
    }
    if(op=="handleGroup"){
        auto h=newHandle(arg(0));if(!h || h->control.isEmpty())return fail("Expected a new rig control.");
        h->group=arg(1);return {};
    }
