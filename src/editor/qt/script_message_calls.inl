    // Static PySide dialogs pass the caller's parent handle first (0 for
    // none). Prefer that visible script or editor widget over the heuristic.
    // script_input_calls.inl also uses scriptDialogHost.
    auto scriptDialogHost=[&](const QVariant &handle)->QWidget*{
        if(int n=handle.toInt();n>0 && ScriptForms::active){
            QString ignored;
            auto host=ScriptForms::active->invoke(parent,n,"dialogHost",{},ignored);
            if(auto w=qobject_cast<QWidget*>(host.scalar.value<QObject*>()))return w;
        }
        return ScriptForms::dialogHost(parent);
    };
    if(op=="message:about"){QMessageBox::about(scriptDialogHost(args.value(0)),arg(1),arg(2));return {};}
    if(op=="message:aboutQt"){QMessageBox::aboutQt(scriptDialogHost(args.value(0)),arg(1));return {};}
    if(op=="message:button" || op=="message:exec"){
        const bool describe=op=="message:button";
        // message:exec carries the parent handle first. Drop it so the
        // option indices below are unchanged.
        const QVariantList options=describe?args:args.mid(1);
        auto arg=[&](int i){return options.value(i).toString();};
        const int icon=describe?0:options.value(0).toInt();
        const int mask=options.value(describe?0:5).toInt();
        const int format=options.value(8).toInt();
        if(icon<0 || icon>4 || (mask & ~0xffffc00) || format<0 || format>2)
            return fail("Invalid message box options");
        // Heap-allocated behind a QPointer: the host may be a borrowed editor
        // widget that is destroyed during exec(), and its destructor would
        // delete a stack box (double delete). Same guard as Qt's static helpers.
        QPointer<QMessageBox> boxPtr=new QMessageBox(QMessageBox::Icon(icon),QString(),QString(),
            QMessageBox::StandardButtons::fromInt(mask),describe?parent:scriptDialogHost(args.value(0)));
        struct BoxOwner{QPointer<QMessageBox> &p;~BoxOwner(){delete p.data();}} boxOwner{boxPtr};
        QMessageBox &box=*boxPtr;
        if(describe){
            auto b=box.button(QMessageBox::StandardButton(mask));
            if(!b)return fail("Invalid standard button");
            return ScriptResult::array()<<b->text()<<int(box.buttonRole(b));
        }
        if(options.size()<9 || (options.size()-9)%3)return fail("Malformed message box options");
        box.setWindowTitle(arg(1));box.setTextFormat(Qt::TextFormat(format));box.setText(arg(2));
        if(!arg(3).isEmpty())box.setInformativeText(arg(3));
        if(!arg(4).isEmpty())box.setDetailedText(arg(4));
        QMap<int,QPushButton*> custom;
        for(int i=9;i<options.size();i+=3){
            int code=options[i].toInt(),role=options[i+2].toInt();
            if(code<0){
                if(role<0 || role>=QMessageBox::NRoles || custom.contains(code))return fail("Invalid button role or ID");
                custom[code]=box.addButton(arg(i+1),QMessageBox::ButtonRole(role));
            }else if(auto b=box.button(QMessageBox::StandardButton(code)))b->setText(arg(i+1));
            else return fail("Unknown message box button");
        }
        auto resolve=[&](int n)->QPushButton*{
            return n<0?custom.value(n):qobject_cast<QPushButton*>(box.button(QMessageBox::StandardButton(n)));
        };
        if(auto b=resolve(options[6].toInt()))box.setDefaultButton(b);
        if(auto b=resolve(options[7].toInt()))box.setEscapeButton(b);
        auto result=box.exec();
        if(!boxPtr)return ScriptResult::array()<<result<<0;
        auto b=box.clickedButton();
        int code=b?int(box.standardButton(b)):0;
        if(b && !code)code=custom.key(qobject_cast<QPushButton*>(b),0);
        return ScriptResult::array()<<result<<code;
    }
