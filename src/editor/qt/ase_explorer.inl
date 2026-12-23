    void showAseAssetInExplorer(const QString &displayName,const QString &mountedName,
                                bool (*loosePath)(const char*,char*,int)){
        char path[4096]={};
        const QFileInfo file([&]{
            if(mountedName.isEmpty() || mountedName.contains(QChar(0)) ||
               !loosePath(mountedName.toUtf8(),path,sizeof path))return QString();
            return QString::fromLocal8Bit(path);
        }());
        // Some mounts synthesize a full path for a packed asset. Explorer
        // needs an existing file on disk, even when GAME resolved the name.
        if(!file.isAbsolute() || !file.isFile()){
            statusBar()->showMessage(tr("No loose file for %1. The asset may be in a mounted archive.")
                                     .arg(displayName),6000);
            return;
        }
        selectAssetInExplorer(path);
    }
    void showGameModelInExplorer(const QString &modelName){
        const auto mounted=QDir::fromNativeSeparators(modelName.trimmed());
        showAseAssetInExplorer(mounted,mounted,QtLooseModelPath);
    }
    void showOverlayMaterialInExplorer(const QString &textureName){
        auto mounted=QDir::fromNativeSeparators(textureName.trimmed());
        const QString label=mounted;
        if(mounted.startsWith("materials/",Qt::CaseInsensitive))mounted.remove(0,10);
        if(mounted.endsWith(".vtf",Qt::CaseInsensitive))mounted.chop(4);
        // The Animation Set Editor's retail command selects the projected
        // light's gobo image, despite the "Overlay Material" action text.
        showAseAssetInExplorer(label,mounted,QtLooseTexturePath);
    }
