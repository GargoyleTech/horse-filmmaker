// Full CQSFMNewWizardDialog(false), recovered in dialogs/cqsfmnewwizarddialog/ctor.cpp.
// Keep the x64 map picker on the frame-rate row before a level exists.
// ctor.cpp:44 blanks the title (" ") for the startup form too.
dialog.setWindowTitle(QStringLiteral(" "));
// Saved overrides load by id, as CreateFunctorAction_69d780 does; the
// tooltips name the bound keys rather than the defaults.
const QKeySequence createKey=savedShortcut(settings,"CreateSessionInWizard",QString(),QKeySequence("Ctrl+1"),true);
const QKeySequence recentKeys=savedShortcut(settings,"OpenRecentFileInWizard",QString(),QKeySequence("Ctrl+2"),true);
const QKeySequence openKeys=savedShortcut(settings,"OpenFileInWizard",QString(),QKeySequence("Ctrl+3"),true);
auto keyHint=[](const QString &text,const QKeySequence &key){
    return key.isEmpty()?text:QString("%1 (%2)").arg(text,key.toString(QKeySequence::NativeText));
};
group.setGeometry(6,94,788,105);
directory.setGeometry(70,48,520,23);
browse->setGeometry(596,48,80,23);
create->setParent(&group);create->setGeometry(682,48,100,23);create->show();
create->setDefault(true);create->setToolTip(keyHint(tr("Create session"),createKey));
bar.hide();camera.hide();
mapLabel.setGeometry(192,76,36,23);map.setGeometry(230,76,360,23);
auto recentGroup=new QGroupBox(tr(" Recent Session "),&dialog);
recentGroup->setGeometry(6,218,788,55);
auto choices=new QComboBox(recentGroup);
choices->setObjectName("RecentSession");
choices->setGeometry(10,20,666,23);
QStringList examples;
for(auto key:{"heavy","engineer","soldier"}){
    auto path=stockContentRoot("tf_movies")+QString("/elements/sessions/mtt_%1/mtt_%1.dmx").arg(key);
    if(QFileInfo(path).isFile())examples<<path;
}
for(auto path:recentSessions(settings)){
    if(examples.contains(path,Qt::CaseInsensitive))continue;
    choices->addItem(QDir::toNativeSeparators(path),path);
}
if(choices->count() && !examples.isEmpty())choices->insertSeparator(choices->count());
for(auto path:examples){
    auto who=QFileInfo(path).baseName().mid(4);
    who[0]=who[0].toUpper();
    choices->addItem(tr("Meet the %1").arg(who),path);
}
auto launch=new QPushButton(tr("Open Recent"),recentGroup);
launch->setGeometry(682,20,100,23);
choices->setPlaceholderText(tr("No recent documents"));
auto refreshRecent=[choices,launch,keyHint,recentKeys]{
    const auto path=choices->currentData().toString();
    bool missing=!path.isEmpty() && !QFileInfo(path).isFile();
    launch->setEnabled(!path.isEmpty());
    launch->setText(missing?tr("Locate..."):tr("Open Recent"));
    launch->setToolTip(keyHint(missing?tr("Find the missing session"):tr("Open recent session"),recentKeys));
    choices->setToolTip(QDir::toNativeSeparators(path));
};
connect(choices,&QComboBox::currentIndexChanged,&dialog,refreshRecent);
refreshRecent();
connect(launch,&QPushButton::clicked,&dialog,[&,choices,refreshRecent]{
    const auto path=choices->currentData().toString();
    if(path.isEmpty())return;
    if(QFileInfo(path).isFile())openInstead=path;
    else{
        refreshRecent();
        const QFileInfo missing(path);
        openInstead=sessionPicker(&dialog,settings,tr("Locate %1").arg(missing.fileName()),
            missing.dir().exists()?missing.absolutePath():settings.value("SessionFolder",directory.text()).toString(),false,"SessionDocument",true);
    }
    if(!openInstead.isEmpty())dialog.reject();
});
choices->setContextMenuPolicy(Qt::CustomContextMenu);
connect(choices,&QComboBox::customContextMenuRequested,&dialog,[&,choices,refreshRecent](QPoint pos){
    const auto path=choices->currentData().toString();
    auto paths=recentSessions(settings);
    int index=paths.indexOf(path);
    if(index<0)return;
    QMenu menu(choices);
    auto remove=menu.addAction(tr("Remove from Recent Sessions"));
    if(menu.exec(choices->mapToGlobal(pos))!=remove)return;
    paths.removeAt(index);settings.setValue("recent",paths);
    choices->removeItem(choices->currentIndex());refreshRecent();
});
auto files=new QGroupBox(tr(" Open Session "),&dialog);
files->setGeometry(6,292,788,55);
(new QLabel(tr("Open an existing session through a file dialog"),files))->setGeometry(10,20,300,23);
auto pick=new QPushButton(tr("Open..."),files);
pick->setGeometry(682,20,100,23);pick->setToolTip(keyHint(tr("Choose session"),openKeys));
connect(pick,&QPushButton::clicked,&dialog,[&]{
    // No document is open here: LoadDocument starts in <mod>/elements/sessions.
    openInstead=openDocumentPicker(&dialog,settings,tr("Open Document"),QString());
    if(!openInstead.isEmpty())dialog.reject();
});
auto more=new QGroupBox(tr(" More... "),&dialog);more->setGeometry(6,366,788,46);
QString links=tr("Additional information can be found on the internet")+": ";
const QList<QPair<QString,QString>> sites={
    {"YouTube","www.youtube.com/SourceFilmmaker"},{"Reddit","www.reddit.com/r/sfm"},
    {"Facebook","www.facebook.com/SourceFilmmaker"},{"Twitter","twitter.com/SourceFilmmaker"},
    {"FAQ","www.sourcefilmmaker.com/faq"},{"Wiki","developer.valvesoftware.com/wiki/Source_Filmmaker"}};
QStringList html;
for(const auto &site:sites)html<<QString("<a href=\"https://%1\" style=\"color:#bdae7b;\">%2</a>").arg(site.second,site.first);
auto label=new QLabel(links+html.join(" | "),more);
label->setOpenExternalLinks(true);label->setGeometry(12,12,772,30);
// Retail ctor.cpp registers these as the OpenRecentFileInWizard (0x184) and
// OpenFileInWizard (0x185) functor actions.
auto recentKey=new QShortcut(recentKeys,&dialog);
recentKey->setObjectName("OpenRecentFileInWizard");
connect(recentKey,&QShortcut::activated,launch,&QPushButton::click);
auto openKey=new QShortcut(openKeys,&dialog);
openKey->setObjectName("OpenFileInWizard");
connect(openKey,&QShortcut::activated,pick,&QPushButton::click);
name.selectAll();name.setFocus();
