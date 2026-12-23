    if(op=="groupOrder" || op=="rigHideGroup"){
        if(op=="rigHideGroup" && (activeScriptRig.isEmpty() || activeScriptRig!=arg(2)))
            return fail("HideControlGroup requires the active rig.");
        ScriptGroup *g=nullptr;
        for(auto &group:pendingGroups)if(group.id==arg(1)){g=&group;break;}
        if(!g){ScriptGroup item;item.id=arg(1);item.set=arg(0);pendingGroups<<item;g=&pendingGroups.last();}
        if(g->set!=arg(0))return fail("A shared control group cannot be edited here.");
        if(op=="groupOrder"){
            g->ordered=true;g->order.clear();
            for(int i=2;i<args.size();++i)g->order<<arg(i);
        }else{
            if((!g->rig.isEmpty() && g->rig!=activeScriptRig) ||
               (!g->hiddenBy.isEmpty() && g->hiddenBy!=activeScriptRig))
                return fail("Another rig owns this control group.");
            g->hiddenBy=activeScriptRig;
            g->visible=0;
        }
        return {};
    }
