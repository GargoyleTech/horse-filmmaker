    if(op=="ikConstraint"){
        if(!window->scriptEvaluated())return fail("Wait for the current frame before creating IK.");
        ScriptConstraint c;c.kind=4;c.shot=window->scriptShot();c.rig=activeScriptRig;
        c.active=arg(0);c.name=arg(1).toUtf8();c.group=arg(2);c.groupId=arg(3);
        c.controls=args.value(4).toBool();c.upSpace=arg(6);
        if(c.name.contains('\0') || c.group.contains(QChar(0)))return fail("Invalid IK name or group.");
        auto pole=scriptDag(c.upSpace);
        if(!c.upSpace.isEmpty() && !pole)return fail("Missing IK pole target.");
        double length=0;
        for(int i=0;i<3;++i){c.up[i]=args.value(7+i).toFloat();length+=double(c.up[i])*c.up[i];}
        if(!std::isfinite(length) || (!pole && !length))return fail("Invalid IK pole vector.");
        // Keep the primary driven node last, as for other script constraints.
        c.dags<<arg(10)<<arg(13)<<arg(12)<<arg(11);
        auto goal=scriptDag(arg(10));
        if(!goal)return fail("Missing IK goal.");
        if(c.name.isEmpty())c.name=QByteArray("ikConstraint_")+QtScriptControlledName(goal);
        c.offsets.resize(29);
        if(!QtScriptIK(goal,pole,scriptDag(arg(11)),scriptDag(arg(12)),scriptDag(arg(13)),
                args.value(5).toBool(),c.up,c.offsets.data(),c.name.constData(),c.controls,v))
            return fail("IK requires a two-bone chain and independent goal and pole targets.");
        pendingConstraints<<c;
        return scriptValue(v);
    }
