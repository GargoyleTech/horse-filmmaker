    if(op.startsWith("input:")){
        bool ok=false;
        // The caller's parent handle comes first (scriptDialogHost is in
        // script_message_calls.inl). Drop it so the indices below are fixed.
        QWidget *host=scriptDialogHost(args.value(0));
        const QVariantList options=args.mid(1);
        auto arg=[&](int i){return options.value(i).toString();};
        if(op=="input:text" && options.size()==6){
            int echo=options[2].toInt();
            if(echo<0 || echo>3)return fail("Invalid line edit echo mode");
            auto value=QInputDialog::getText(host,arg(0),arg(1),static_cast<QLineEdit::EchoMode>(echo),arg(3),&ok,
                Qt::WindowFlags::fromInt(options[4].toInt()),Qt::InputMethodHints::fromInt(options[5].toInt()));
            return ScriptResult::array()<<value<<ok;
        }
        if(op=="input:multi" && options.size()==5){
            auto value=QInputDialog::getMultiLineText(host,arg(0),arg(1),arg(2),&ok,
                Qt::WindowFlags::fromInt(options[3].toInt()),Qt::InputMethodHints::fromInt(options[4].toInt()));
            return ScriptResult::array()<<value<<ok;
        }
        if(op=="input:int" && options.size()==7){
            int value=options[2].toInt(),minimum=options[3].toInt(),maximum=options[4].toInt(),step=options[5].toInt();
            if(minimum>maximum || step<=0)return fail("Invalid integer input range or step");
            value=QInputDialog::getInt(host,arg(0),arg(1),value,minimum,maximum,step,&ok,
                Qt::WindowFlags::fromInt(options[6].toInt()));
            return ScriptResult::array()<<value<<ok;
        }
        if(op=="input:double" && options.size()==7){
            double value=options[2].toDouble(),minimum=options[3].toDouble(),maximum=options[4].toDouble();
            int decimals=options[5].toInt();
            if(!std::isfinite(value) || !std::isfinite(minimum) || !std::isfinite(maximum) ||
               minimum>maximum || decimals<0 || decimals>323)return fail("Invalid double input range or precision");
            value=QInputDialog::getDouble(host,arg(0),arg(1),value,minimum,maximum,decimals,&ok,
                Qt::WindowFlags::fromInt(options[6].toInt()));
            return ScriptResult::array()<<value<<ok;
        }
        if(op=="input:item" && options.size()>=6){
            QStringList items;for(int i=6;i<options.size();++i)items<<arg(i);
            auto value=QInputDialog::getItem(host,arg(0),arg(1),items,options[2].toInt(),options[3].toBool(),&ok,
                Qt::WindowFlags::fromInt(options[4].toInt()),Qt::InputMethodHints::fromInt(options[5].toInt()));
            return ScriptResult::array()<<value<<ok;
        }
        return fail("Invalid input dialog arguments");
    }
