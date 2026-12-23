    if(op=="sceneCreate"){
        ScriptSceneNode node;
        node.light=arg(0)=="DmeProjectedLight";node.name=arg(1);node.shot=window->scriptShot();
        FieldData control={};
        if(!window->scriptEvaluated() || (!node.light && arg(0)!="DmeDag") || node.name.contains(QChar(0)) ||
            !QtScriptSceneDag(s.film,node.name.toUtf8(),node.light,v,control))return fail("Unable to create a DAG in this shot.");
        node.id=clipGuid(v.id);node.control=clipGuid(control.id);
        pendingScene<<node;
        return ScriptResult::array()<<scriptValue(v)<<scriptValue(control);
    }
    if(op=="sceneSet" || op=="sceneField" || op=="scenePivot"){
        auto node=sceneNode(arg(0));
        if(!node)return fail("Expected a new scene node.");
        if(op=="sceneSet"){
            if(!node->set.isEmpty())return fail("The DAG already has a set.");
            if(!arg(2).isEmpty()){
                for(auto &other:pendingScene)if(other.set==arg(2) && !other.setName.isEmpty()){
                    node->set=other.set;return {};
                }
                return fail("Missing new animation set.");
            }
            if(arg(1).isEmpty() || arg(1).contains(QChar(0)))return fail("Expected an animation set name.");
            auto guid=[]()->QString{return QUuid::createUuid().toRfc4122().toHex();};
            node->setName=arg(1);node->set=guid();node->rootGroup=guid();
            auto result=ScriptResult::array();
            result<<node->set<<node->rootGroup;
            if(node->light){
                node->pack=guid();result<<node->pack;
                for(int i=0;i<3;++i){
                    node->colorControls[i]=guid();node->colorChannels[i]=guid();
                    result<<node->colorControls[i]<<node->colorChannels[i];
                }
            }
            return result;
        }
        if(op=="scenePivot"){
            for(int i=0;i<3;++i){
                node->pivot[i]=args.value(i+1).toFloat();
                if(!std::isfinite(node->pivot[i]))return fail("Invalid pivot offset.");
            }
        }else if(arg(1)=="color"){
            if(args.size()!=6)return fail("Expected RGBA.");
            QByteArray rgba;
            for(int i=2;i<6;++i)rgba.append(char(qBound(0,args.value(i).toInt(),255)));
            node->fields["color"]=rgba;
        }else node->fields[arg(1)]=args.value(2);
        return {};
    }
    if(op=="channelTarget"){
        auto target=ScriptPort{arg(1),arg(2).toUtf8()};
        for(const auto &item:scriptOperators)if(item.kind=="expression" && item.id==target.id && item.inputs.contains(target.field)){
            for(const auto &p:pendingRoutes.value(arg(0)))if(p.id==target.id && p.field==target.field)return {};
            pendingRoutes[arg(0)]<<target;return {};
        }
        return fail("Expected an input on a new expression.");
    }
    if(op=="editMotion"){
        ScriptMotion edit;
        edit.dag=scriptDag(arg(0));edit.kind=args.value(1).toInt();
        edit.reference=scriptDag(arg(2));edit.space=args.value(3).toInt();
        edit.relative=args.value(4).toBool();edit.offset=args.value(5).toBool();edit.maintain=args.value(6).toBool();
        if(!window->scriptEvaluated() || !edit.dag || (!arg(2).isEmpty() && !edit.reference) ||
           edit.kind<0 || edit.kind>2 || edit.space<0 || edit.space>3 || (edit.space==3 && !edit.reference))
            return fail("Invalid transform or reference.");
        for(int i=0;i<3;++i){
            edit.xyz[i]=args.value(7+i).toFloat();
            if(!std::isfinite(edit.xyz[i]))return fail("Expected a finite transform.");
        }
        auto node=sceneNode(arg(0));
        auto handle=newHandle(arg(0));
        if(node || handle){
            if(edit.kind==2){
                if(handle)return fail("Use the rig parenting command for new handles.");
                if(!QtScriptSceneParent(edit.dag,edit.reference,edit.maintain))return fail("Invalid scene parent.");
                node->parent=arg(2);
            }else{
                // A new handle uses the same temporary transform, control and
                // one-key logs as a scene DAG. A pending bake would overwrite
                // that pose when the script commits.
                if(handle && (handle->bake.pos || handle->bake.rot || !handle->attachmentParent.isEmpty()))
                    return fail("Position the handle before sampling or attaching it.");
                if(!QtScriptSceneMove(edit.dag,edit.kind==1,edit.xyz,edit.space,edit.reference,edit.relative))
                    return fail("Cannot transform this DAG.");
            }
        }else{
            if(newHandle(arg(2)) || sceneNode(arg(2)))
                return fail("Record motion on existing nodes in a separate script.");
            if(scriptClock.shot!=window->scriptShot())return fail("No active script shot.");
            edit.mediaTick=scriptClock.mediaTick;
            motionOps<<edit;
            if(!QtCaptureScriptMotion(motionOps.data(),int(motionOps.size()))){
                motionOps.removeLast();
                return fail("Could not sample this transform at the script frame.");
            }
        }
        return {};
    }
