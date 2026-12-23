    void exportExpressions(QWidget *parent,const UserPresets::Group &group,const FaceLibrary &lib,bool binary){
        FaceposerExport::Table table;
        int skipped=0;
        auto error=FaceposerExport::collect(group,lib,binary,table,skipped);
        if(!error.isEmpty()){warnPreset(error);return;}
        QString title=binary?tr("Export Expression File"):tr("Export Faceposer Expression File");
        if(skipped && QMessageBox::question(parent,title,
            tr("Export %1 expressions and omit %2 animated or incompatible presets? Only facial weights are included.").arg(table.rows.size()).arg(skipped),
            QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
        auto suffix=binary?QString(".vfe"):QString(".txt");
        auto stem=group.name;stem.replace(QRegularExpression("[^a-zA-Z0-9_-]"),"_");
        // Retail SetupFileOpenDialog titles both exports "Export Preset File", starts in
        // <mod>/expressions and offers All Files after the selected expression filter.
        auto folder=QFileInfo(s.file).absolutePath();
        if(!s.modPath.isEmpty() && QDir(s.modPath).exists("expressions"))folder=QDir(s.modPath).absoluteFilePath("expressions");
        auto path=editorFilePicker(parent,settings,tr("Export Preset File"),folder+"/"+stem+suffix,true,
            binary?"ExportExpressionFile":"ExportFaceposerExpressionFile",
            (binary?tr("Expression File (*.vfe)"):tr("Faceposer Expression File (*.txt)"))+";;"+tr("All Files (*.*)"),suffix.mid(1),true);
        if(path.isEmpty())return;
        if(!path.endsWith(suffix,Qt::CaseInsensitive))path+=suffix;
        if(QFileInfo::exists(path) && QMessageBox::question(parent,title,tr("Replace %1?").arg(QDir::toNativeSeparators(path)),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        auto stored=QDir::fromNativeSeparators(path);
        if(!s.modPath.isEmpty()){
            auto rel=QDir(s.modPath).relativeFilePath(path);
            if(!rel.startsWith("../") && !QDir::isAbsolutePath(rel))stored=rel;
        }
        auto bytes=binary?FaceposerExport::vfe(table,stored):FaceposerExport::txt(table);
        if(bytes.isEmpty()){warnPreset(tr("Unable to encode these expressions."));return;}
        QSaveFile out(path);
        if(!out.open(QIODevice::WriteOnly) || out.write(bytes)!=bytes.size() || !out.commit()){
            warnPreset(out.errorString());return;
        }
        statusBar()->showMessage(tr("Exported %1 expressions with %2 controls to %3").arg(table.rows.size()).arg(table.columns.size()).arg(path),8000);
    }
