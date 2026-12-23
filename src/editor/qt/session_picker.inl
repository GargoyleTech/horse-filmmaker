// GetModSubdirectory (restoredialogstate_6998f0.cpp:11-18) resolves the MOD
// search path. s.modPath carries it once a session has loaded (and is reset
// with the session); before that the -game argument names the mod.
static QString activeModDirectory(){
    static QString known;
    if(!s.modPath.isEmpty())known=s.modPath;
    if(!known.isEmpty())return known;
    QString game;int count=0;
    if(auto argv=CommandLineToArgvW(GetCommandLineW(),&count)){
        for(int i=1;i+1<count;++i)
            if(!QString::fromWCharArray(argv[i]).compare(QLatin1String("-game"),Qt::CaseInsensitive))
                game=QString::fromWCharArray(argv[i+1]);
        LocalFree(argv);
    }
    if(!game.isEmpty() && QFileInfo(QDir(game).filePath("gameinfo.txt")).isFile())return QDir(game).absolutePath();
    return QDir("usermod").absolutePath();
}
// GetElementsDirectory_6996c0: GetModSubdirectory("elements") + "sessions/".
static QString sessionsDirectory(){
    return QDir(activeModDirectory()).absoluteFilePath("elements/sessions");
}
// CreateFunctorAction_69d780 (functor.cpp:99-114) loads a saved override for
// every functor action. Read the keys the Keyboard Shortcuts page writes
// (help_extras.inl registerBinding): grouped/ID-only commands use
// MenuBindings/<id>; the others ActionBindings/Desktop/<label>, then the
// legacy KeyboardShortcuts/<label>.
static QKeySequence savedShortcut(QSettings &prefs,const QString &id,const QString &label,
                                  const QKeySequence &fallback,bool byId=false){
    QStringList keys;
    if(byId){if(!id.isEmpty())keys<<"MenuBindings/"+id;}
    else if(!label.isEmpty())keys<<"ActionBindings/Desktop/"+label<<"KeyboardShortcuts/"+label;
    for(const auto &key:keys)if(prefs.contains(key))
        return QKeySequence::fromString(prefs.value(key).toString(),QKeySequence::PortableText);
    return fallback;
}
static void applySavedShortcut(QSettings &prefs,QAction *action,bool byId=false){
    if(!action || action->isSeparator() || action->menu() || action->text().isEmpty())return;
    const auto key=savedShortcut(prefs,action->objectName(),action->text(),action->shortcut(),byId);
    if(key!=action->shortcut())action->setShortcut(key);
}
// CQTabbedFileDialog::GetFileNames (0x69a340) and RestoreDialogState (0x6998f0).
// Keep Qt's view, sidebar and navigation history separate for each file type.
// directoryOnly is the DirectoryOnly/ShowDirsOnly form (newwizard.cpp OnBrowseDirectory).
static QString editorFilePicker(QWidget *parent,QSettings &prefs,const QString &caption,
                             const QString &initial,bool saving,const QString &key,
                             const QString &filters,const QString &suffix,bool ownOverwrite=false,
                             bool explicitDirectory=false,bool directoryOnly=false){
    const QString prefix="FileDialogs/"+key+"/";
    QFileDialog dialog(parent);
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setObjectName(key);
    dialog.setWindowTitle(caption);
    dialog.setWindowFlag(Qt::WindowContextHelpButtonHint,false);
    dialog.setWindowFlag(Qt::WindowMaximizeButtonHint,true);
    dialog.setAcceptMode(saving?QFileDialog::AcceptSave:QFileDialog::AcceptOpen);
    dialog.setFileMode(directoryOnly?QFileDialog::Directory:saving?QFileDialog::AnyFile:QFileDialog::ExistingFile);
    if(directoryOnly)dialog.setOption(QFileDialog::ShowDirsOnly);
    dialog.setOption(QFileDialog::DontConfirmOverwrite,ownOverwrite);
    dialog.setDefaultSuffix(suffix);
    dialog.setNameFilter(filters);
    const QString sessions=sessionsDirectory();
    const QFileInfo info(initial);
    const bool leafOnly=saving && info.isRelative() && info.path()==".";
    const QString suggested=initial.isEmpty() || leafOnly?QString():(saving?info.absolutePath():info.absoluteFilePath());
    const QString remembered=prefs.value(prefix+"directory_1").toString();
    const bool restored=dialog.restoreState(prefs.value(prefix+"dialogstate_1").toByteArray());
    if(!restored){
        auto places=dialog.sidebarUrls();
        for(const auto &dir:{sessions,stockContentRoot("tf_movies")+"/elements/sessions",suggested}){
            if(dir.isEmpty())continue;
            const auto url=QUrl::fromLocalFile(dir);
            if(QDir(dir).exists() && !places.contains(url))places.append(url);
        }
        dialog.setSidebarUrls(places);
        dialog.setViewMode(QFileDialog::Detail);
        dialog.setDirectory(sessions);
    }
    // Qt may substitute another dialog's last directory when restoring its state.
    // Keep the per-command directory separately, including navigation on Cancel.
    const bool validSuggestion=!suggested.isEmpty() && QDir(suggested).exists();
    if(explicitDirectory && validSuggestion)dialog.setDirectory(suggested);
    else if(!remembered.isEmpty() && QDir(remembered).exists())dialog.setDirectory(remembered);
    else if(validSuggestion && (!restored || !remembered.isEmpty()))dialog.setDirectory(suggested);
    if(saving && !initial.isEmpty())dialog.selectFile(info.fileName());
    if(!dialog.restoreGeometry(prefs.value(prefix+"windowgeometry_1").toByteArray()))
        dialog.resize(840,520);
    const bool accepted=dialog.exec()==QDialog::Accepted;
    prefs.setValue(prefix+"dialogstate_1",dialog.saveState());
    prefs.setValue(prefix+"windowgeometry_1",dialog.saveGeometry());
    prefs.setValue(prefix+"directory_1",dialog.directory().absolutePath());
    if(!accepted)return {};
    auto path=dialog.selectedFiles().value(0);
    // Retail 0x69a340 appends the required suffix even after another extension.
    // Confirm the resulting path as Qt only checked the originally typed name.
    if(saving && !path.isEmpty() && !suffix.isEmpty() && key!="ExportImage" &&
       QFileInfo(path).suffix().compare(suffix,Qt::CaseInsensitive)!=0){
        path+="."+suffix;
        if(!ownOverwrite && QFileInfo::exists(path) &&
           QMessageBox::question(parent,caption,QObject::tr("Replace %1?").arg(QDir::toNativeSeparators(path)),
               QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return {};
    }
    return path;
}

static QString sessionPicker(QWidget *parent,QSettings &prefs,const QString &caption,
                             const QString &initial,bool saving=false,const QString &key="SessionDocument",bool locate=false){
    // Save Session As confirms replacements and keeps backups. Export requires a fresh path.
    // Open uses the sfm_session format description, as LoadDocument_a0dd0 builds it.
    return editorFilePicker(parent,prefs,caption,initial,saving,key,
        saving?QObject::tr("DMX (*.dmx);;All Files (*.*)"):QObject::tr("SFM Session (*.dmx);;All Files (*.*)"),
        "dmx",saving,saving || locate);
}
// File > Open (loaddocument_a0dd0.cpp:21-27): the folder of the open session,
// else GetElementsDirectory_6996c0 (<mod>/elements/sessions).
// RestoreDialogState (restoredialogstate_6998f0.cpp:45-50) sets it over the
// restored state, so the folder last browsed in the dialog never wins.
static QString openDocumentPicker(QWidget *parent,QSettings &prefs,const QString &caption,const QString &current){
    const QString folder=current.isEmpty()?sessionsDirectory():QFileInfo(current).absolutePath();
    return sessionPicker(parent,prefs,caption,folder,false,"SessionDocument",true);
}
// sweep303 #32: the File commands use the retail captions (createmenus_aa9f0.cpp).
// Keys rebound under the earlier x64 captions keep working. The old key is
// moved, not copied, so a later Revert on the new caption stays reverted.
static void migrateFileMenuBindings(QSettings &prefs){
    static const char *const renamed[][2]={{"New Session...","New"},{"Open Session...","Open..."},
        {"&Save","Save"},{"Save Session &As...","Save As..."},{"Load Map...","Load Map"},{"Exit","Quit"}};
    for(const auto &pair:renamed)for(const char *root:{"ActionBindings/Desktop/","KeyboardShortcuts/"}){
        const QString from=QString::fromLatin1(root)+QLatin1String(pair[0]),to=QString::fromLatin1(root)+QLatin1String(pair[1]);
        if(!prefs.contains(from))continue;
        if(!prefs.contains(to))prefs.setValue(to,prefs.value(from));
        prefs.remove(from);
    }
}
// Menu reorganization: actions whose captions changed or that gained a binding
// group keep their saved shortcut. Old keys are moved, not copied.
static void migrateMenuReorgBindings(QSettings &prefs){
    static const char *const moves[][2]={
        {"Import Sequence...","MenuBindings/ImportSequence"},
        {"Import Model Animation...","MenuBindings/ImportModelAnimation"},
        {"Export Model Animation...","MenuBindings/ExportModelAnimation"},
        {"Import Shot Camera Animation...","MenuBindings/ImportShotCameraAnimation"},
        {"Export Shot Camera Animation...","MenuBindings/ExportShotCameraAnimation"},
        {"Set Active Viewport Tool To Selection","ActionBindings/Desktop/Selection Tool"},
        {"Set Active Viewport Tool To Translation","ActionBindings/Desktop/Translation Tool"},
        {"Set Active Viewport Tool To Global Translation","ActionBindings/Desktop/Global Translation Tool"},
        {"Set Active Viewport Tool To Rotation","ActionBindings/Desktop/Rotation Tool"},
        {"Set Active Viewport Tool To Global Rotation","ActionBindings/Desktop/Global Rotation Tool"},
        {"Set Active Viewport Tool To Screen","ActionBindings/Desktop/Screen Tool"},
        {"Screencast","ActionBindings/Desktop/Screencast Settings"},
        {"Hide ToolTips","ActionBindings/Desktop/Show ToolTips"},
        {"Hide Snap Marker","ActionBindings/Desktop/Show Snap Marker"},
        {"Hide Off Frame Warning","ActionBindings/Desktop/Show Off Frame Warning"}};
    for(const auto &pair:moves)for(const char *root:{"ActionBindings/Desktop/","KeyboardShortcuts/"}){
        const QString from=QString::fromLatin1(root)+QLatin1String(pair[0]),to=QLatin1String(pair[1]);
        if(!prefs.contains(from))continue;
        if(!prefs.contains(to))prefs.setValue(to,prefs.value(from));
        prefs.remove(from);
    }
}
#include "map_picker.inl"
