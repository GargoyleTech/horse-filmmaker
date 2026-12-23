    // PySide 1 / Qt 4 reserves bit 3 for DontUseSheet. Qt 6 removed
    // that flag and shifted all subsequent file dialog options down.
    auto fileOptions=[](int flags){
        return QFileDialog::Options::fromInt((flags & 7) | ((flags & 0xf0)>>1));
    };
    if(op=="file:open" || op=="file:opens" || op=="file:save"){
        auto filter=arg(3);
        auto options=fileOptions(args.value(4).toInt());
        if(op=="file:opens"){
            auto paths=QFileDialog::getOpenFileNames(parent,arg(0),arg(1),arg(2),&filter,options);
            auto list=ScriptResult::array();
            for(const auto &path:paths)list<<path;
            if(paths.isEmpty())filter.clear();
            return ScriptResult::array()<<list<<filter;
        }
        auto path=op=="file:open"?QFileDialog::getOpenFileName(parent,arg(0),arg(1),arg(2),&filter,options):
            QFileDialog::getSaveFileName(parent,arg(0),arg(1),arg(2),&filter,options);
        if(path.isEmpty())filter.clear();
        return ScriptResult::array()<<path<<filter;
    }
    if(op=="file:directory")
        return QFileDialog::getExistingDirectory(parent,arg(0),arg(1),fileOptions(args.value(2).toInt()));
