// Retail "Add Particle to Load On Startup" (Unk_00184bd0, stock 0x184bd0;
// timeline action 0x127 AddParticleToLoadOnStartup, vgui clip menu "Add
// Particle File To Load On Startup"). A GAME-relative .pcf path is appended
// to the "particleFiles" string array of each selected film clip under the
// undo "Add Particle File To Load". Session load reads the same arrays
// (session.inl StartupParticleFiles, retail Unk_28bd80).
    // Retail FullPathToRelativePathEx(...,"GAME",...): the first mounted GAME
    // root containing the file wins. particleRoots holds <GAME path>/particles.
    QByteArray startupParticlePath(QString path)const{
        path=QDir::cleanPath(QFileInfo(path).absoluteFilePath());
        QStringList bases;
        for(const auto &root:particleRoots)bases<<QDir::cleanPath(root+"/..");
        bases<<QDir::cleanPath(QDir(s.modPath.isEmpty()?QString("usermod"):s.modPath).absolutePath());
        for(const auto &base:bases){
            if(base.isEmpty() || !path.startsWith(base+"/",Qt::CaseInsensitive))continue;
            auto relative=path.mid(base.size()+1);
            if(!relative.isEmpty() && !relative.contains(".."))return relative.toUtf8();
        }
        return {};
    }
    QByteArray chooseStartupParticleFile(){
        const auto elements=QDir(s.modPath.isEmpty()?QString("usermod"):s.modPath).absoluteFilePath("elements");
        auto path=editorFilePicker(this,settings,tr("Choose Particle File"),elements,false,"ParticleFile",
                                   tr("Particle Config File (*.pcf);;All Files (*.*)"),"pcf");
        if(path.isEmpty())return {};
        auto relative=startupParticlePath(path);
        // Retail returns silently here; say why nothing happened.
        if(relative.isEmpty())QMessageBox::warning(this,tr("Add Particle File To Load"),
            tr("%1 is not inside a mounted game folder.").arg(QDir::toNativeSeparators(path)));
        return relative;
    }
    // CDmrStringArray particleFiles(pClip,"particleFiles",true); skip clips
    // that already list the file, otherwise AddToTail.
    static QByteArray addStartupParticleFile(const QByteArray &before,const QStringList &ids,const QByteArray &file){
        using namespace SessionFile;
        const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
        DmxWriter out;out.import(src,before);
        bool changed=false;
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &node=src.nodes[i];
            if(node.type!="DmeFilmClip" || !ids.contains(clipGuid(node.guid.data())))continue;
            QList<QByteArray> names;
            auto old=node.find("particleFiles");
            if(old){
                if(old->kind!=19)throw std::runtime_error("A selected shot has an unsupported particleFiles attribute.");
                for(const auto &name:old->strings)names<<QByteArray(name.data(),int(name.size()));
            }
            if(names.contains(file))continue;
            names<<file;
            // Binary 5 string arrays store inline NUL-terminated strings.
            QByteArray data=word(int(names.size()));
            for(const auto &name:names)data+=name+'\0';
            if(old)out.replaceField(src,i,"particleFiles",19,data);
            else out.set(i,"particleFiles",19,data);
            changed=true;
        }
        return changed?out.encode():before;
    }
