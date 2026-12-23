        if(op=="className")return object->metaObject()->className();
        if(op=="inherits")return object->inherits(arg(0).toLatin1().constData());
        if(op=="childObjects"){
            auto list=ScriptResult::array();
            for(auto child:object->children())list<<objectInfo(child);
            return list;
        }
        if(op=="readProperty"){
            const auto name=arg(0).toLatin1();
            if(object==window && name=="windowTitle")return editorFrame->windowTitle();
            // Restrict lookup to declared scalar properties. Reading some
            // complex Qt properties causes resources to be created lazily.
            auto meta=object->metaObject();
            int i=meta->indexOfProperty(name.constData());
            if(i<0)return {};
            const auto p=meta->property(i);
            if(!p.isReadable())return {};
            switch(p.typeId()){
            case QMetaType::QString:return p.read(object).toString();
            case QMetaType::Bool:return p.read(object).toBool();
            case QMetaType::Int:return p.read(object).toInt();
            case QMetaType::Double:return p.read(object).toDouble();
            default:return {};
            }
        }
        if(auto target=qobject_cast<QWidget*>(object)){
            if(op=="widgetWindow")return objectInfo(target->window());
            if(op=="parentWidget")return objectInfo(target==window?nullptr:target->parentWidget());
            if(op=="isAncestorOf")return target->isAncestorOf(qobject_cast<QWidget*>(resolve(args.value(0).toInt())));
            if(op=="hasFocus")return target->hasFocus();
            if(op=="isActiveWindow")return target->isActiveWindow();
            if(op=="postKey" || op=="sendKey"){
                int kind=args.value(0).toInt(),count=args.value(5).toInt();
                if(args.size()!=8 || count<1 || count>65535 ||
                   (kind!=QEvent::KeyPress && kind!=QEvent::KeyRelease && kind!=QEvent::ShortcutOverride))
                    return fail("Invalid keyboard event");
                if(!get(id) && target!=window)return fail("Use the editor window or a script widget as the key target");
                if(target==window && (window->openRequested || window->inGame || window->take || window->movie ||
                   QApplication::activeModalWidget()))return fail("Editor input is currently unavailable");
                if(target==window && op=="sendKey")return fail("Use postEvent for editor shortcuts so the script can finish first");
                QKeyEvent key(QEvent::Type(kind),args[1].toInt(),Qt::KeyboardModifiers::fromInt(args[2].toInt()),
                              arg(3),args[4].toBool(),ushort(count));
                key.setAccepted(args[6].toBool());
                if(op=="postKey"){
                    QCoreApplication::postEvent(target,key.clone(),args[7].toInt());
                    return {};
                }
                const bool delivered=QCoreApplication::sendEvent(target,&key);
                return ScriptResult::array()<<delivered<<key.isAccepted();
            }
        }
