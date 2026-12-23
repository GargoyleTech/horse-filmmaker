    if(op=="rigOperator"){
        ScriptOperator item;
        item.id=QUuid::createUuid().toRfc4122().toHex();
        item.kind=arg(0);item.set=arg(1);item.name=arg(2).toUtf8();item.rig=activeScriptRig;item.shot=window->scriptShot();
        if(!window->scriptEvaluated() || item.name.isEmpty() || item.name.contains('\0') ||
           arg(3).isEmpty() || arg(3).contains(QChar(0)))return fail("Invalid operator name, attribute or shot.");
        if(item.kind=="slider"){
            item.text=arg(3).toUtf8();item.value=args.value(4).toFloat();
            if(!std::isfinite(item.value) || item.text=="name" || item.text=="gameModel")return fail("Invalid control value or attribute.");
            item.channel=QUuid::createUuid().toRfc4122().toHex();
            item.control=QUuid::createUuid().toRfc4122().toHex();
            scriptOperators<<item;
            return ScriptResult::array()<<item.control<<item.id<<item.channel;
        }else if(item.kind=="expression")item.text=arg(3).toUtf8();
        else if(item.kind=="connection"){
            item.input={arg(3),arg(4).toUtf8()};
        }else if(item.kind=="rotation"){
            item.dag=arg(3);double length=0;
            for(int i=0;i<3;++i){auto &n=item.axis[i];n=args.value(i+4).toFloat();length+=double(n)*n;}
            // CDmeRigRotationConstraintOperator::AddAxis stores the axis as given.
            // Operate normalizes the resulting quaternion, so a non-unit axis
            // changes the effective angle. A zero axis is still rejected.
            if(!scriptDag(item.dag) || !(length>0) || !std::isfinite(length))return fail("Invalid rotation axis or DAG.");
        }else return fail("Unknown operator type.");
        scriptOperators<<item;
        return item.id;
    }
    if(op=="expressionInput" || op=="operatorOutput" || op=="sliderGroup"){
        for(auto &item:scriptOperators){
            if(op=="sliderGroup" && item.kind=="slider" && item.control==arg(0)){item.group=arg(1);return {};}
            if(item.id!=arg(0))continue;
            if(op=="expressionInput" && item.kind=="expression"){
                auto key=arg(1).toUtf8();float value=args.value(2).toFloat();
                if(key.isEmpty() || key.contains('\0') || key=="name" || key=="result" || key=="expr" || !std::isfinite(value))
                    return fail("Invalid expression input.");
                item.inputs[key]=value;return {};
            }
            if(op=="operatorOutput" && item.kind=="connection"){
                if(args.value(3).toInt()!=0)return fail("Only scalar outputs and single-axis rotations are supported.");
                item.outputs<<ScriptPort{arg(1),arg(2).toUtf8()};
                return {};
            }
        }
        return fail("This operation requires a newly created operator.");
    }
