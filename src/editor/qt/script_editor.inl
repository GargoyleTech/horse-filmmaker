static QStringList scriptRoots,scriptRemoved;
// Retail RunScript_95e00 (animation_set_editor_controller_r15d.cpp:66-90)
// runs Load Rig Script and the Rig/DAG menu scripts under the undo scope
// "Run script on animation set". Python errors show a modal warning and
// Abort() the scope. animSetScriptPath survives a deferred run.
static QString animSetScriptPath,scriptErrorText;
static bool animSetScriptRun=false;
// Main-menu, Rig and DAG runs (executeMenuScript). Retail never raises the
// Script Editor for these; failures reach the Console only.
static bool menuScriptRun=false;
static void scheduleStartupScripts();
void QtScriptPaths(const char *paths){
    scriptRoots.clear();
    auto roots=QString::fromLocal8Bit(paths).split(';',Qt::SkipEmptyParts);
    roots<<"usermod"<<"platform";
    for(auto base:roots){
        auto path=QDir::cleanPath(QDir(base).absoluteFilePath("scripts/sfm/mainmenu"));
        if(!scriptRoots.contains(path,Qt::CaseInsensitive))scriptRoots<<path;
    }
    scheduleStartupScripts();
}
static ScriptWindow *scriptPanel(){
    if(!scripts)scripts=new ScriptWindow(nullptr);
    return scripts;
}
void Editor::showScripts(){
    workspace->open(PanelWorkspace::Scripts);
    if(scripts)scripts->setFocus(Qt::ActiveWindowFocusReason);
}
// script_folder_r17.cpp ShowScriptDirectoryInExplorer: explorer /select on
// scripts\sfm\mainmenu, so Explorer opens scripts\sfm with mainmenu selected.
// The shell API does the same without spawning a process; only a menu click
// reaches it. Fall back to opening the folder itself.
static void revealScriptFolder(const QString &dir){
    const auto native=QDir::toNativeSeparators(QDir::cleanPath(QFileInfo(dir).absoluteFilePath()));
    PIDLIST_ABSOLUTE item=nullptr;
    HRESULT result=SHParseDisplayName((LPCWSTR)native.utf16(),nullptr,&item,0,nullptr);
    if(SUCCEEDED(result)){
        result=SHOpenFolderAndSelectItems(item,0,nullptr,0);
        CoTaskMemFree(item);
    }
    if(FAILED(result))QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}
void Editor::scriptFolder(){
    if(auto action=qobject_cast<QAction*>(sender()))revealScriptFolder(action->data().toString());
}
void Editor::runMenuScript(){
    auto action=qobject_cast<QAction*>(sender());
    auto path=action->data().toString();
    if(action->property("sfmAnimSetScript").toBool())animSetScriptPath=path;
    executeMenuScript(path);
}
void Editor::loadRigScript(QString modelPath){
    pause();
    auto shot=s.uid(s.shotId);
    auto target=QPersistentModelIndex(sets->currentIndex());
    if(!target.isValid() || shot.isEmpty())return;
    QStringList roots;
    for(auto root:modelRoots){
        QString content=root;
        int game=root.lastIndexOf("/game/",-1,Qt::CaseInsensitive);
        if(game>=0)roots<<content.replace(game,6,"/content/");
    }
    roots<<modelRoots;
    QString folder;
    if(modelPath.startsWith("models/",Qt::CaseInsensitive) && modelPath.endsWith(".mdl",Qt::CaseInsensitive)
       && !modelPath.contains("..")){
        QString stem=modelPath.mid(7).chopped(4);
        for(auto tail:{stem+"/scripts/sfm",stem,QString()}){
            for(const auto &root:roots){
                QString candidate=QDir(root).filePath(tail);
                if(QFileInfo(candidate).isDir()){folder=candidate;break;}
            }
            if(!folder.isEmpty())break;
        }
    }
    if(folder.isEmpty())folder=settings.value("LoadRigScript/Directory").toString();
    auto path=editorFilePicker(this,settings,tr("Load Rig Script"),folder,false,"LoadRigScript",
        tr("Python or Animation Files (*.py *.dmx);;All Files (*.*)"),QString());
    if(path.isEmpty())return;
    if(!target.isValid() || target!=sets->currentIndex() || shot!=s.uid(s.shotId)){
        statusBar()->showMessage(tr("The selected animation set changed. Select it again before loading a rig."),6000);
        return;
    }
    settings.setValue("LoadRigScript/Directory",QFileInfo(path).absolutePath());
    // Retail 0x961f0 passes text to Python regardless of the file suffix.
    QFile source(path);
    if(!source.open(QIODevice::ReadOnly) || source.peek(4096).contains('\0') || source.peek(128).trimmed().startsWith("<!-- dmx")){
        QMessageBox::warning(this,tr("Load Rig Script"),tr("Choose a readable Python script. Animation data belongs in Import Animation."));
        return;
    }
    source.close();
    animSetScriptPath=path;
    executeMenuScript(path);
}
// Models inserted this session exist only in the live preview until the next
// structure edit writes them. Their live IDs differ from the IDs the script
// commit writers read, so write them first and run the script after reload.
bool Editor::deferForInsertedModels(const QString &path){
    const QString shot=scriptShot();
    bool inserted=false;
    for(const auto &m:addedModels)if(m.shot==shot)inserted=true;
    if(!inserted || !deferredScript.isEmpty() || movie || openRequested || take || inGame || scriptRunning || !s.film)return false;
    QByteArray bytes;int privateCount=0;
    if(!renderSession(bytes,privateCount).isEmpty())return false;
    ClipHistory::Change step;
    step.label=tr("Prepare Script");
    step.from.frame=s.frame;
    if(cleanProject())step.from.generation=ClipHistory::journal.generation;
    const QString object=scriptObject();
    if(!finishStructure(step,bytes,bytes,s.frame).isEmpty())return false;
    deferredScript=path;deferredObject=object;deferredFilm=s.film;deferredTicks=0;
    return true;
}
void Editor::runDeferredScript(){
    if(++deferredTicks>2000){
        deferredScript.clear();
        QMessageBox::warning(this,tr("Run Script"),tr("The session did not reload, so the script was not run."));
        return;
    }
    if(openRequested || movie || scriptRunning || s.film==deferredFilm || !scriptEvaluated())return;
    const QString path=deferredScript,object=deferredObject;
    deferredScript.clear();
    if(!object.isEmpty())for(QTreeWidgetItemIterator t(sets);*t;++t)if(objectId(*t)==object){
        sets->clearSelection();sets->setCurrentItem(*t);(*t)->setSelected(true);break;
    }
    executeMenuScript(path);
}
void Editor::executeMenuScript(const QString &path){
    if(deferForInsertedModels(path))return;
    const bool animSet=!animSetScriptPath.isEmpty() && path==animSetScriptPath;
    animSetScriptPath.clear();
    CQPythonTextEdit file;
    QString shown=QDir::cleanPath(path);
    const int rel=shown.lastIndexOf("/scripts/sfm/",-1,Qt::CaseInsensitive);
    if(rel>=0)shown=shown.mid(rel+1);
    shown=QDir::toNativeSeparators(shown);
    if(!scriptPanel()->readFile(path,&file)){
        // runscript.cpp:31-43 / RunScriptFile_961f0: Console Warning, no panel.
        // The Script Editor output keeps readFile's detailed reason.
        if(consoleFlush)consoleFlush();
        const bool found=QFileInfo(path).isFile();
        QtConsoleLine(QString(found && !animSet?"Couldn't open python script file '%1'\n":"Couldn't load python script file '%1'\n")
            .arg(shown).toUtf8().constData(),255,140,90,true);
        return;
    }
    // Retail echoes source only on Script Editor Submit (OnExecuteCommand).
    // RunScriptFile (0x15c060): Msg("%d> Running script '%s' ...\n") with the
    // GAME-relative path; Rig/DAG/Load Rig Script runs (RunScriptFile_961f0)
    // print nothing and do not advance the run counter.
    if(!animSet){
        if(consoleFlush)consoleFlush();
        QtConsoleLine(QString("%1> Running script '%2' ...\n").arg(scripts->nextRun()).arg(shown)
            .toUtf8().constData(),212,212,212,true);
    }
    animSetScriptRun=animSet;
    menuScriptRun=true;
    runEditorScript(file.toPlainText(),path,1);
}
// Main Scripts menu only (buildscriptmenus_1600c0.cpp). Retail sorts every
// mainmenu\**\*.py path with V_stricmp, makes one submenu per first folder
// (raw folder name) when its first file sorts in, flattens deeper files into
// that submenu and appends root files after all submenus. Discovery only
// lists file names; nothing is read or executed here.
struct MainMenuScript{QString rel,path;};
static void collectMainMenuScripts(const QString &dir,const QString &rel,int depth,
                                   QList<MainMenuScript> &list,QSet<QString> &seen){
    if(depth>16 || list.size()>=4096)return;
    for(const auto &f:QDir(dir).entryInfoList(QDir::Dirs|QDir::Files|QDir::NoDotAndDotDot|QDir::NoSymLinks)){
        const auto name=rel.isEmpty()?f.fileName():rel+'\\'+f.fileName();
        if(f.isDir()){collectMainMenuScripts(f.absoluteFilePath(),name,depth+1,list,seen);continue;}
        // x64 keeps skipping package markers; retail would list "  init  ".
        if(!f.fileName().endsWith(".py",Qt::CaseInsensitive) ||
           !f.fileName().compare("__init__.py",Qt::CaseInsensitive))continue;
        // GAME search-path lookup keeps the first mounted copy of a path.
        const auto key=name.toLower();
        if(seen.contains(key) || list.size()>=4096)continue;
        seen.insert(key);list<<MainMenuScript{name,f.absoluteFilePath()};
    }
}
static void addMainMenuScripts(QMenu *root,const QStringList &roots){
    QList<MainMenuScript> list;QSet<QString> seen;
    for(const auto &dir:roots)collectMainMenuScripts(dir,QString(),0,list,seen);
    std::stable_sort(list.begin(),list.end(),[](const MainMenuScript &a,const MainMenuScript &b){
        return a.rel.compare(b.rel,Qt::CaseInsensitive)<0;
    });
    // buildscriptmenus_1600c0.cpp:48-97: subfolder scripts fill their
    // submenus in the first loop; root files (otherFiles) follow afterwards.
    QHash<QString,QMenu*> menus;
    for(int pass=0;pass<2;++pass)for(const auto &script:list){
        const auto parts=script.rel.split('\\');
        if((parts.size()>1)!=(pass==0))continue;
        QMenu *menu=root;
        if(parts.size()>1){
            auto &sub=menus[parts.first().toLower()];
            if(!sub)sub=root->addMenu(QString(parts.first()).replace("&","&&"));
            menu=sub;
        }
        auto label=parts.last().chopped(3).replace('_',' ').replace("&","&&");
        if(!parts.last().compare("create_lights_contstrained.py",Qt::CaseInsensitive))
            label=QObject::tr("create lights constrained");
        auto action=menu->addAction(label,window,SLOT(runMenuScript()));
        action->setData(script.path);
        // x64: flattened folders can repeat a label, so name the file on hover.
        action->setStatusTip(QDir::toNativeSeparators(script.path));
    }
}
// addanimationsetitems_871c0.cpp:86-100 adds one action per animset script
// straight to the Rig menu, after its separator (no cascade).
// AddFilesToList (tier2/fileutils.cpp:239-290) lists one directory across the
// GAME search path (first mounted copy of a name wins), files before the
// subfolders it then recurses into, all into one flat list. The label is
// V_FileBase of the lower-cased path: underscores and case as on disk lowered.
// x64 keeps skipping __init__.py package markers, as in the main Scripts menu.
static void collectAnimSetScripts(const QStringList &dirs,int depth,QStringList &list){
    if(depth>16 || list.size()>=4096)return;
    QStringList files;QMap<QString,QStringList> folders;QStringList folderOrder;
    QSet<QString> seenFiles;
    for(const auto &path:dirs){
        for(const auto &f:QDir(path).entryInfoList(QDir::Dirs|QDir::Files|QDir::NoDotAndDotDot|QDir::NoSymLinks,
                                                   QDir::Name|QDir::IgnoreCase)){
            const auto key=f.fileName().toLower();
            if(f.isDir()){
                if(!folders.contains(key))folderOrder<<key;
                folders[key]<<f.absoluteFilePath();
                continue;
            }
            if(!key.endsWith(".py") || key=="__init__.py" || seenFiles.contains(key))continue;
            seenFiles.insert(key);files<<f.absoluteFilePath();
        }
    }
    for(const auto &file:files){if(list.size()>=4096)return;list<<file;}
    for(const auto &key:folderOrder)collectAnimSetScripts(folders.value(key),depth+1,list);
}
void Editor::addAnimSetScripts(QMenu *menu){
    QStringList folders,list;
    for(auto path:scriptRoots)folders<<QDir::cleanPath(path+"/../animset");
    collectAnimSetScripts(folders,0,list);
    for(const auto &path:list){
        const auto label=QFileInfo(path).completeBaseName().toLower().replace("&","&&");
        auto action=menu->addAction(label,this,SLOT(runMenuScript()));
        action->setData(path);
        // Retail RunScriptFile_961f0 with bShowErrors=true.
        action->setProperty("sfmAnimSetScript",true);
        // x64: subfolder scripts can repeat a label, so name the file on hover.
        action->setStatusTip(QDir::toNativeSeparators(path));
    }
}
// addtransformitems_87810.cpp: the transform-control branch adds a
// "DAG Utilities Menu" (dag\exact\countN, plus dag\multi for several DAGs)
// only when scripts exist. Constraints live at the menu's end (element_slots).
void Editor::addDagScripts(QMenu &menu){
    auto ids=scriptDags();
    if(ids.isEmpty())return;
    // AddDagScriptMenus_91810: AddFilesToList(dag\multi) first when more than
    // one DAG is selected, then dag\exact\countN, appended with no merging.
    // AddTransformItems_87810 labels each V_FileBase of the lower-cased path,
    // one flat list (subfolder scripts are flattened, as on the Rig menu).
    QStringList multi,exact,list;
    for(auto path:scriptRoots){
        if(ids.size()>1)multi<<QDir::cleanPath(path+"/../dag/multi");
        exact<<QDir::cleanPath(path+QString("/../dag/exact/count%1").arg(ids.size()));
    }
    if(!multi.isEmpty())collectAnimSetScripts(multi,0,list);
    collectAnimSetScripts(exact,0,list);
    if(list.isEmpty())return;
    auto sub=menu.addMenu(tr("DAG Utilities Menu"));
    for(const auto &path:list){
        auto action=sub->addAction(QFileInfo(path).completeBaseName().toLower().replace("&","&&"),this,SLOT(runMenuScript()));
        action->setData(path);
        // Animset and DAG menu scripts (bShowErrors=true in retail).
        action->setProperty("sfmAnimSetScript",true);
        // x64: subfolder scripts can repeat a label, so name the file on hover.
        action->setStatusTip(QDir::toNativeSeparators(path));
    }
}
void Editor::fillScripts(){
    // Rebuild only on open. Menu discovery must never execute Python.
    QList<QAction*> extensions;
    for(auto a:scriptMenu->actions())if(a->property("sfmScriptAction").toBool()){
        extensions<<a;scriptMenu->removeAction(a);
    }
    scriptMenu->clear();
    for(auto child:scriptMenu->children())if(auto sub=qobject_cast<QMenu*>(child))
        if(!sub->menuAction()->property("sfmScriptAction").toBool())delete sub;
    // buildscriptmenus_1600c0.cpp:98-103: scripts first, then Show in Explorer.
    addMainMenuScripts(scriptMenu,scriptRoots);
    scriptMenu->addActions(extensions);
    scriptMenu->addSeparator();
    QStringList existing;
    for(auto dir:scriptRoots)if(QDir(dir).exists())existing<<dir;
    if(existing.size()==1){
        auto show=scriptMenu->addAction(tr("Show in Explorer"),this,SLOT(scriptFolder()));
        show->setData(existing.first());show->setObjectName("ShowScriptDirectoryInExplorer");
    }else{
        auto folders=scriptMenu->addMenu(tr("Show in Explorer"));
        for(auto dir:existing)folders->addAction(QDir::toNativeSeparators(dir),this,SLOT(scriptFolder()))->setData(dir);
        folders->setEnabled(!folders->isEmpty());
    }
    scriptMenu->addAction(tr("Script Editor"),this,SLOT(showScripts()));
    // RescanMenusFinished is emitted by the rescanMenus op only, not on
    // every aboutToShow rebuild (script_widgets.inl).
}
static ScriptResult scriptValue(const FieldData &v){
    if(!v.type)return ScriptResult::array()<<0<<0;
    if(v.type==1)return ScriptResult::array()<<"element"<<clipGuid(v.id)<<utf(v.owner);
    if(v.type>14)return ScriptResult::array()<<"array"<<v.handle;
    if(v.type==7){int ticks;memcpy(&ticks,v.value,4);return ScriptResult::array()<<7<<ticks;}
    FieldChange value;value.type=v.type;
    value.value=v.type==5?QByteArray((const char*)v.value):QByteArray((const char*)v.value,fieldWidth(v.type));
    return ScriptResult::array()<<v.type<<fieldText(value);
}
// The script context owns its own shot-relative time. sfmApp continues
// to expose the document head, even while scripts are sampling other poses.
static struct ScriptClock {
    QString shot;
    int movieTick=0,mediaTick=0,number=-1;
    bool playing=false;
    void begin(){
        *this=ScriptClock();
        shot=window->scriptShot();
        if(shot.isEmpty() || !QtScriptClock(s.film,cameraGroups.value(shot).host.shot,s.fps,s.frame,0,false,
                                            movieTick,mediaTick,number))shot.clear();
    }
    bool change(int frame,bool seek,bool play){
        if(!seek && !play){playing=false;return true;}
        if(shot.isEmpty() || shot!=window->scriptShot())return false;
        auto take=cameraGroups.value(shot).host.shot;
        auto next=*this;
        if(seek && !QtScriptClock(s.film,take,s.fps,s.frame,frame,true,next.movieTick,next.mediaTick,next.number))
            return false;
        if(play && (!seek || next.movieTick!=movieTick)){
            if(!window->scriptEvaluated())return false;
            QtRestoreScriptReferencePose();
            if(!QtPlayScriptFrame(take,next.mediaTick))return false;
        }
        next.playing=play;
        *this=next;
        return true;
    }
} scriptClock;

#include "script_widgets.inl"
static void scriptAppSignal(const char *name){ScriptForms::appSignal(name);}
static ScriptResult scriptCall(const QString &op,const QVariantList &args,QString &error){
    auto arg=[&](int i){return args.value(i).toString();};
    auto fail=[&](const QString &why){error=why;return ScriptResult();};
    if(op=="stdout"){scripts->appendOutput(arg(0));return {};}
    if(op=="stderr"){
        if(scriptErrorText.size()<65536)scriptErrorText+=arg(0);
        scripts->appendError(arg(0));
        // Retail ScriptPy_Stderr (shell_qt/script_cb_r20.cpp): ScriptStderr(text), then Msg(text),
        // so tracebacks and StderrMsg also reach the Console. Stdout is not mirrored.
        if(!arg(0).isEmpty()){
            if(consoleFlush)consoleFlush();
            QtConsoleLine(arg(0).toUtf8().constData(),212,212,212,true);
        }
        return {};
    }
    if(op=="clear"){scripts->clearOutput();return {};}
    if(op=="echo"){scripts->setEcho(args.value(0).toBool());return {};}
    auto parent=scripts->isVisible()?static_cast<QWidget*>(scripts):static_cast<QWidget*>(window);
    if(op=="widget"){
        if(!ScriptForms::active || args.size()<2)return fail("No script form context");
        return ScriptForms::active->invoke(parent,args[0].toInt(),arg(1),args.mid(2),error);
    }
#include "script_message_calls.inl"
#include "script_input_calls.inl"
#include "script_file_calls.inl"
#include "script_color_calls.inl"
    if(op=="flattenLayers"){
        bool validThreshold=false,validFlags=false,validBase=false;
        double threshold=args.value(1).toDouble(&validThreshold);
        int flags=args.value(2).toInt(&validFlags),base=args.value(3).toInt(&validBase);
        if(!validThreshold || !std::isfinite(threshold) || !std::isfinite(float(threshold)) ||
           !validFlags || (flags&~3) || !validBase || base<0)return fail("Invalid flatten arguments");
        auto id=arg(0);
        for(const auto &item:pendingFlatten)if(item.id==id)return fail("A log can only be flattened once per script submission");
        pendingFlatten.append({id,float(threshold),flags,base});
        return {};
    }
    if(op=="session")return scriptSession;
    if(op=="has")return s.film!=nullptr;
    // sfmApp.Version, ScriptPy_Version_15a480: this fork's version, in retail's form.
    if(op=="version")return SfmVersionString();
    // sfmApp.ExecuteGameCommand (SfmPy_ConsoleCommand_15b8e0) and sfm.console:
    // enginetools->Command appends to the engine command buffer, which runs
    // after control returns to the engine.
    if(op=="gameCommand"){
        auto raw=arg(0).toLocal8Bit();
        if(raw.contains('\0'))return fail("Embedded null character in console command");
        raw.replace('\r','\n');
        QList<QByteArray> lines;
        for(const auto &line:raw.split('\n')){
            const auto command=line.trimmed();
            if(command.isEmpty())continue;
            if(command.size()>510)return fail("Console commands are limited to 510 bytes per line");
            lines<<command;
        }
        if(consoleService.submit)for(const auto &command:lines)consoleService.submit(command.constData());
        return {};
    }
    // sfmApp.ProcessEvents, ScriptPy_ProcessEvents_15bc90: RenderFrameBegin,
    // then qApp->processEvents. x64: engine frames render only between Qt
    // pumps, so the viewports repaint and user input waits for the script.
    if(op=="processEvents"){
        static bool pumping=false;
        if(pumping)return {};
        pumping=true;
        for(auto view:{window->viewport,window->secondary})if(view)view->update();
        QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        pumping=false;
        return {};
    }
    // sfmApp document and map requests (script_document_host.inl).
    // A structural edit commits as a session reload, which drops queued
    // document work: refuse here so the script sees 0, not an accepted request.
    if((op=="newDocument" || op=="openDocument" || op=="saveDocument" || op=="closeDocument" || op=="loadMap") &&
       (!pendingFlatten.isEmpty() || !pendingScene.isEmpty() || !motionOps.isEmpty() || !scriptOperators.isEmpty() ||
        !pendingConstraints.isEmpty() || !pendingRigs.isEmpty() || !pendingGroups.isEmpty() || !scriptRemoved.isEmpty())){
        scripts->appendError("Run document requests in a separate script from rig, constraint, motion, scene or shot edits.\n");
        if(op=="closeDocument")return {};
        return 0;
    }
    if(op=="newDocument")return window->scriptNewDocument(arg(0),arg(1),args.value(2).toDouble(),args.value(4).toBool());
    if(op=="openDocument")return window->scriptOpenDocument(arg(0),args.value(1).toBool());
    if(op=="saveDocument")return window->scriptSaveDocument(arg(0),args.value(1).toBool());
    if(op=="closeDocument"){window->scriptCloseDocument();return {};}
    if(op=="loadMap")return window->scriptLoadMap(arg(0),args.value(1).toBool());
    if(op=="fps")return double(s.fps);
    if(op=="frame")return s.frame;
    if(op=="frameAt"){
        double fps=args.value(1).toDouble();int style=args.value(2).toInt();
        if(!(fps>=1 && fps<=1000) || style<0 || style>3)return fail("Invalid framerate or rounding mode");
        return QtScriptFrame(args.value(0).toInt(),float(fps),style);
    }
    if(op=="seek"){window->seek(args.value(0).toInt());return {};}
    if(op=="mode")return window->timeline->mode==0?3:window->timeline->mode==1?2:4;
    if(op=="setMode"){
        switch(args.value(0).toInt()){
            case 2:window->motionMode();break;
            case 3:window->clipMode();break;
            case 4:window->graphMode();break;
            default:return fail("Expected Motion, Clip or Graph Editor");
        }
        return {};
    }
    if(op=="scriptFrame")return scriptClock.number;
    if(op=="setScriptFrame"){
        bool valid=false;
        int frame=args.value(0).toInt(&valid);
        if(!valid || !scriptClock.change(frame,true,scriptClock.playing))
            return fail("Cannot set the script frame. Check the frame range and current shot.");
        return {};
    }
    if(op=="scriptMode"){
        if(!scriptClock.change(0,false,arg(0)=="play" || arg(0)=="record"))
            return fail("Wait for the active shot before playing its channels.");
        return {};
    }
    FieldData v={};
#include "script_bookmark_calls.inl"
#include "script_rig_calls.inl"
#include "script_scene_calls.inl"
#include "script_group_calls.inl"
#include "script_attachment_calls.inl"
#include "script_ik_calls.inl"
#include "script_operator_calls.inl"
    if(op=="referencePose"){
        if(!window->scriptEvaluated())return fail("Wait for the current shot before setting its reference pose.");
        QVector<void*> nodes;
        for(const auto &id:args)nodes<<scriptDag(id.toString());
        if(!nodes.isEmpty() && !QtScriptReferencePose(cameraGroups.value(window->scriptShot()).host.shot,nodes.data(),nodes.size()))
            return fail("Unable to apply the reference pose to this selection.");
        return {};
    }
    if(op=="defaultPose"){
        for(const auto &id:args){
            auto h=newHandle(id.toString());
            if(!h || !QtScriptHandleLocal(scriptDag(h->id),h->defaults))
                return fail("SetDefault requires newly created rig handles.");
            h->hasDefault=true;
        }
        return {};
    }
    if(op=="selection" || op=="activeObject"){
        auto rows=ScriptResult::array();
        auto ids=op=="selection"?window->scriptDags():QStringList()<<window->scriptObject();
        for(const auto &id:ids){
            auto guid=QByteArray::fromHex(id.toLatin1());
            // Models inserted this session keep an editor uid that differs from
            // their live DmeGameModel GUID; resolve those through the element handle.
            const int added=addedModels.contains(id)?addedModels.value(id).handle:-1;
            if(!(guid.size()==16 && QtScriptValue(s.film,-1,guid.constData(),nullptr,-1,v)) &&
               !(added!=-1 && QtScriptValue(s.film,added,nullptr,nullptr,-1,v)))continue;
            if(op=="activeObject")return scriptValue(v);
            rows<<scriptValue(v);
        }
        return op=="selection"?rows:ScriptResult();
    }
    if(op=="removeConstraints"){
        if(!window->scriptEvaluated())return fail("Wait for the new frame before removing constraints.");
        ScriptConstraint c;c.kind=-1;c.shot=window->scriptShot();
        for(const auto &id:args){
            if(!newHandle(id.toString()) && !sceneNode(id.toString())){c.dags<<id.toString();continue;}
            for(int i=pendingConstraints.size()-1;i>=0;--i){
                const auto &driver=pendingConstraints.at(i);
                if(driver.kind>=0 && driver.dags.last()==id.toString())pendingConstraints.remove(i);
            }
            QtDropScriptDrivers(scriptDag(id.toString()));
        }
        if(!c.dags.isEmpty())pendingConstraints<<c;
        return {};
    }
    if(op=="dagPose" || op=="constraint"){
        if(!window->scriptEvaluated())return fail("Wait for the new frame to display before sampling transforms.");
        auto dag=[&](int i)->void*{
            auto guid=QByteArray::fromHex(arg(i).toLatin1());
            return guid.size()==16?QtScriptDagById(s.film,guid.constData()):nullptr;
        };
        if(op=="dagPose"){
            float pose[6];
            QVector<void*> nodes;
            for(int i=2;i<args.size();++i){nodes<<dag(i);if(!nodes.last())return fail("Missing DAG.");}
            if((!arg(1).isEmpty() && !dag(1)) || !(motionOps.isEmpty()?
                QtScriptSelectionPose(nodes.data(),nodes.size(),args.value(0).toInt(),dag(1),pose):
                QtScriptMotionPose(motionOps.constData(),motionOps.size(),nodes.data(),nodes.size(),args.value(0).toInt(),dag(1),pose)))
                return fail("Cannot sample this DAG.");
            auto values=ScriptResult::array();
            for(float n:pose)values<<double(n);
            return values;
        }
        ScriptConstraint c;c.shot=window->scriptShot();c.kind=args.value(0).toInt();c.rig=activeScriptRig;c.name=arg(2).toUtf8();
        QVector<void*> targets;
        c.weight=args.value(3).toFloat();
        if(!std::isfinite(c.weight))return fail("Invalid constraint weight.");
        c.controls=args.value(4).toBool();c.group=arg(5);c.active=arg(6);
        if(c.kind<0 || c.kind>3 || c.name.contains('\0') || c.group.contains(QChar(0)))
            return fail("Invalid constraint name, type or group.");
        c.groupId=arg(7);c.upSpace=arg(8);
        auto upSpace=dag(8);
        if(!c.upSpace.isEmpty() && !upSpace)return fail("Invalid up-vector reference.");
        double length=0;
        for(int i=0;i<3;++i){c.up[i]=args.value(9+i).toFloat();length+=double(c.up[i])*c.up[i];}
        if(!(length>0) || !std::isfinite(length))return fail("Expected a finite non-zero up vector.");
        for(auto &n:c.up)n=float(n/std::sqrt(length));
        for(int i=12;i<args.size();++i){c.dags<<arg(i);targets<<dag(i);}
        if(targets.size()<2)return fail("Select the target DAGs, then the DAG to constrain.");
        c.offsets.resize(7*targets.size()+4);
        auto slave=targets.last();targets.pop_back();
        if(!slave)return fail("Invalid constrained DAG.");
        static const char *prefix[]={"pointConstraint_","orientConstraint_","parentConstraint_","aimConstraint_"};
        if(c.name.isEmpty())c.name=QByteArray(prefix[c.kind])+QtScriptControlledName(slave);
        if(!QtScriptOffsets(c.kind,slave,targets.data(),targets.size(),args.value(1).toBool(),c.weight,c.offsets.data(),
                            c.name.constData(),c.controls,c.up,upSpace,v))
            return fail("Invalid constraint. Check for duplicate nodes, cycles or missing transforms.");
        if(sceneNode(c.dags.last()) && !QtScriptSceneSolve(slave))return fail("Failed to position the new DAG.");
        c.targetGuid=clipGuid(v.id);
        pendingConstraints<<c;
        return scriptValue(v);
    }
    if(op=="movie" || op=="root"){
        if(!QtScriptValue(s.film,op=="movie"?inspectFilm:inspectRoot,nullptr,nullptr,-1,v))return {};
        return scriptValue(v);
    }
    // sfmApp.GetElementForHandle with an Element.GetId() string (x64).
    if(op=="element"){
        auto guid=QByteArray::fromHex(arg(0).toLatin1());
        if(guid.size()!=16 || !QtScriptValue(s.film,-1,guid.constData(),nullptr,-1,v))return {};
        return scriptValue(v);
    }
    if(op=="shots" || op=="current" || op=="selected" || op=="selectedShots"){
        auto rows=ScriptResult::array();
        for(const auto &clip:s.clips){
            if((clip.lane && op!="selected") || scriptRemoved.contains(clip.id))continue;
            if(op.startsWith("selected") && !window->timeline->hasClip(clip.id))continue;
            if(op=="current" && !(clip.begin<=s.frame && s.frame<clip.end))continue;
            auto guid=QByteArray::fromHex(clip.id.toLatin1());
            if(guid.size()==16 && QtScriptValue(s.film,-1,guid.constData(),nullptr,-1,v))rows<<scriptValue(v);
        }
        return rows;
    }
    if(op=="remove"){
        for(const auto &c:s.clips)if(!c.lane && c.trackId==arg(0) && c.id==arg(1)){
            if(scriptRemoved.contains(c.id))return false;
            scriptRemoved<<c.id;return true;
        }
        return fail("Expected a shot on this film track");
    }
    if(op=="read" || op=="write"){
        auto id=QByteArray::fromHex(arg(0).toLatin1()),key=arg(1).toUtf8();
        if(id.size()!=16 || key.isEmpty() || key.contains('\0'))return fail("Invalid element or attribute");
        if(op=="read"){
            if(!QtScriptValue(s.film,-1,id.constData(),key.constData(),args.value(2).toInt(),v))return {};
            return scriptValue(v);
        }
        if(arg(2).contains(QChar(0)))return fail("Embedded null character in field value");
        if(QtTemporaryRigElement(s.film,id.constData()))return fail("Use the rig creation arguments to set initial values.");
        if(QtTemporaryScriptElement(s.film,id.constData()))return fail("Use the constraint arguments to set initial values.");
        if(!window->writeScriptField({id,key},arg(2)))return fail("Invalid value or read-only field: "+arg(1));
        return {};
    }
    return fail("Unknown editor command: "+op);
}
static bool runEditorScript(const QString &source,const QString &filename,int firstLine){
    const bool animSet=animSetScriptRun;animSetScriptRun=false;
    const bool menuRun=menuScriptRun;menuScriptRun=false;
    if(!window || scriptRunning)return false;
    scriptPanel();
    if(window->movie || window->openRequested || window->inGame){
        scripts->appendError("Finish the current operation before running a script.\n");
        if(!menuRun)window->showScripts();
        else{
            if(consoleFlush)consoleFlush();
            QtConsoleLine("Finish the current operation before running a script.\n",255,140,90,true);
        }
        return false;
    }
    if(firstLine!=0)window->stopPlayback();
    const int historyBefore=window->history.index();
    const int documentRun=++window->scriptDocumentRun;
    scriptErrorText.clear();
    scriptRunning=true;scriptMacro=false;scriptRemoved.clear();pendingConstraints.clear();pendingFlatten.clear();
    resetRigState();
    scriptClock.begin();
    bool ok=false;
    {
        ScriptForms::begin(filename,firstLine==0);
        ok=executePython(source,filename,firstLine,scriptCall);
        ScriptForms::active=nullptr;
    }
    QString diagnostic=ok?QString():QObject::tr("Python execution failed. See the Script Editor traceback.");
    const bool pythonFailed=!ok;
    QtRestoreScriptReferencePose();
    QtRestoreScriptPlayback();
    QtClearScriptConstraints();
    if(ok && (!pendingRigs.isEmpty() || !pendingScene.isEmpty())){
        auto error=window->sampleScriptRigs();
        if(!error.isEmpty()){scripts->appendError(error+"\n");diagnostic=QObject::tr("Sampling failed. %1").arg(error);ok=false;}
    }
    QtClearScriptRigs();
    if(scriptMacro){window->history.endMacro();scriptMacro=false;}
    if(ok && (!pendingFlatten.isEmpty() || !pendingScene.isEmpty() || !motionOps.isEmpty() || !scriptOperators.isEmpty() || !pendingConstraints.isEmpty() || !pendingRigs.isEmpty() || !pendingGroups.isEmpty())){
        QString error=scriptRemoved.isEmpty()?window->commitScriptConstraints():
            QString("Run constraint creation and shot deletion in separate scripts.");
        if(!error.isEmpty()){scripts->appendError(error+"\n");diagnostic=QObject::tr("Committing script edits failed. %1").arg(error);ok=false;}
    }
    pendingConstraints.clear();pendingFlatten.clear();resetRigState();
    if(ok && !scriptRemoved.isEmpty()){
        auto error=window->removeScriptShots(scriptRemoved);
        if(!error.isEmpty()){scripts->appendError(error+"\n");diagnostic=QObject::tr("Removing shots failed. %1").arg(error);ok=false;}
    }
    scriptRemoved.clear();scriptRunning=false;
    // Edits made after a document request still commit as a reload, which
    // would drop the queued request: report it instead of dropping silently.
    // Only this script's requests: earlier scripts' may still be waiting.
    if(window->openRequested && window->dropScriptDocumentWork(documentRun)){
        const QString error=QObject::tr("Document requests were not run: the script's edits reload the session. Run them in a separate script.");
        scripts->appendError(error+"\n");editorWarning("script",error);
    }
    if(animSet){
        const QString label=QObject::tr("Run script on animation set");
        if(ok){
            for(int i=historyBefore;i<window->history.index();++i)
                if(auto step=const_cast<QUndoCommand*>(window->history.command(i)))step->setText(label);
            // A committed rig, constraint or motion edit is a pending reload.
            if(window->openRequested && ClipHistory::journal.pending.action==1)
                ClipHistory::journal.pending.step.label=label;
        }else if(!window->openRequested){
            // guard.Abort(): roll back the edits the script already applied.
            const bool applied=window->history.index()>historyBefore;
            while(window->history.index()>historyBefore && window->history.canUndo())window->history.undo();
            // Abort discards the scope: an obsolete push drops the redo tail
            // (QUndoStack deletes it, then deletes the obsolete command).
            if(applied && window->history.canRedo()){
                auto discard=new QUndoCommand;discard->setObsolete(true);
                window->history.push(discard);
            }
        }
    }
    if(!ok){
        // runscript.cpp:48-60: a menu run's failure is the PyErr_Print traceback,
        // which the stderr op already mirrors to the Console. Add the x64 line
        // only when nothing reached the Console (commit or sampling errors).
        if(!menuRun || !pythonFailed || scriptErrorText.trimmed().isEmpty())
            editorWarning("script",QObject::tr("'%1', shot '%2', frame %3: %4").arg(filename,s.shot).arg(s.frame).arg(diagnostic));
        if(animSet){
            const QString errors=scriptErrorText.trimmed().isEmpty()?diagnostic:scriptErrorText.trimmed();
            QMessageBox::warning(window,QObject::tr("Errors Running Script"),errors);
        }else if(!menuRun)window->showScripts();
    }
    scriptErrorText.clear();
    return ok;
}
// Retail CQSFMController::Unk_a5ea0 (controller_qt/sfm_controller_r8i.cpp),
// run once when the main window is first activated: scripts/sfm/sfm_init.py
// from GAME, else PLATFORM, then -sfm_startup_script or
// scripts/sfm/sfm_init_local.py the same way, under the undo label
// "Execute script at startup". x64: the first session must be ready, and
// unattended exports and probes (SFM_QT_MOVIE, SFM_QT_SILENT, HDR jobs),
// autolayoff and SFM_NO_STARTUP_SCRIPTS skip the scripts.
static QString startupArgument(const QString &name,bool *found=nullptr){
    QString value;bool present=false;
    int count=0;
    if(auto argv=CommandLineToArgvW(GetCommandLineW(),&count)){
        for(int i=1;i<count;++i){
            if(QString::fromWCharArray(argv[i]).compare(name,Qt::CaseInsensitive))continue;
            present=true;
            if(i+1<count){
                const auto next=QString::fromWCharArray(argv[i+1]);
                if(!next.startsWith('-') && !next.startsWith('+'))value=next;
            }
        }
        LocalFree(argv);
    }
    if(found)*found=present;
    return value;
}
static bool startupScriptsDisabled(){
    bool autolayoff=false;startupArgument("-sfm_autolayoff",&autolayoff);
    return autolayoff || gOptions.disableStartupScripts || qEnvironmentVariableIsSet("SFM_NO_STARTUP_SCRIPTS") ||
        !qEnvironmentVariableIsEmpty("SFM_QT_MOVIE") || !qEnvironmentVariableIsEmpty("SFM_QT_SILENT") ||
        !qEnvironmentVariableIsEmpty("SFM_QT_HDR_JOB");
}
// GenerateFullPath(GAME), then PLATFORM. scriptRoots lists the GAME search
// paths first and platform last, each as <base>/scripts/sfm/mainmenu.
// Returns the found file, or in *shown the PLATFORM candidate retail reports.
static QString startupScriptPath(QString relative,QString *shown){
    relative=QDir::fromNativeSeparators(relative);
    if(QDir::isAbsolutePath(relative)){
        *shown=QDir::toNativeSeparators(relative);
        return QFileInfo(relative).isFile()?relative:QString();
    }
    QString last;
    for(const auto &root:scriptRoots){
        last=QDir::cleanPath(QDir(QDir::cleanPath(root+"/../../..")).absoluteFilePath(relative));
        if(QFileInfo(last).isFile()){*shown=QDir::toNativeSeparators(last);return last;}
    }
    *shown=QDir::toNativeSeparators(last.isEmpty()?relative:last);
    return {};
}
static bool readStartupScript(const QString &path,QString &source){
    QFile file(path);
    if(path.isEmpty() || file.size()>(8<<20) || !file.open(QIODevice::ReadOnly))return false;
    source=QString::fromUtf8(file.readAll());
    return true;
}
static void runStartupScripts(){
    const int before=window->history.index();
    QString shown,source;
    auto warn=[](const QString &text){
        QtConsoleLine((text+"\n").toUtf8().constData(),255,140,90,true);
    };
    auto path=startupScriptPath("scripts/sfm/sfm_init.py",&shown);
    if(!readStartupScript(path,source))warn(QString("Couldn't load initialization python script file '%1'").arg(shown));
    else runEditorScript(source,path,1);
    bool custom=false;
    const auto user=startupArgument("-sfm_startup_script",&custom);
    custom=custom && !user.isEmpty();
    path=startupScriptPath(custom?user:QString("scripts/sfm/sfm_init_local.py"),&shown);
    source.clear();
    if(!readStartupScript(path,source)){
        if(custom)warn(QString("Couldn't load user initialization python script file '%1'").arg(user));
    }else if(!window->movie && !window->openRequested)runEditorScript(source,path,1);
    // Scripts group their edits under "Execute Script"; retail labels the
    // startup guard differently. The Edit menu rereads the text when shown.
    for(int i=before;i<window->history.count();++i){
        auto step=const_cast<QUndoCommand*>(window->history.command(i));
        if(step && step->text()==QObject::tr("Execute Script"))step->setText(QObject::tr("Execute script at startup"));
    }
}
static void scheduleStartupScripts(){
    static bool scheduled=false;
    if(scheduled)return;
    scheduled=true;
    if(startupScriptsDisabled())return;
    auto timer=new QTimer(qApp);
    timer->setInterval(100);
    QObject::connect(timer,&QTimer::timeout,timer,[timer]{
        // No deadline: retail runs them on first activation, and a long
        // export, game mode or map load must not skip them for good.
        static int readyTicks=0;
        if(!window || !window->isVisible() || !s.film || window->movie || window->openRequested || window->inGame ||
           window->take || scriptRunning){readyTicks=0;return;}
        // Let the first frame display, as deferred scripts do, but do not
        // wait forever on a session that never shows a shot. The grace
        // period counts only while the editor is otherwise ready.
        if(!window->scriptEvaluated() && ++readyTicks<50)return;
        timer->stop();timer->deleteLater();
        runStartupScripts();
    });
    timer->start();
}
