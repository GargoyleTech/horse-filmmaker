// CQWorkshopUploadDialog 0x1bdc90 and CQInspectorWorkshopFile 0xe2670.
// Only the final, explicit confirmation can start the publishing process.
struct Category {QString tag,folder,patterns;};
static const QVector<Category> categories={
    {"Sound","sound","*.wav *.mp3"},{"Model","models","*.mdl"},{"Map","maps","*.bsp"},
    {"Particle","particles","*.pcf"},{"Script","scripts","*"},{"Material","materials","*.vmt"},
    {"Texture","materials","*.vtf"},{"Session","elements","*.dmx"},{"Shot","elements","*.dmx"},
    {"Animation","elements","*.dmx"}
};
static int categoryOf(const QJsonObject &item){
    auto tags=item.value("tags").toString().split(',');
    for(int i=0;i<categories.size();++i)if(tags.contains(categories[i].tag,Qt::CaseInsensitive))return i;
    return -1;
}
static QString checkAsset(const QDir &mod,const QString &name){
    if(!QDir::isRelativePath(name) || name.isEmpty() || name.contains(':') || name.contains('\\') ||
       name.contains(QChar(0)) || name.split('/').contains("..") || QDir::cleanPath(name)!=name ||
       name.size()>150 || name.toLocal8Bit().size()>150 || QString::fromLocal8Bit(name.toLocal8Bit())!=name)
        return QObject::tr("Invalid mod-relative path or longer than 150 characters: %1").arg(name);
    QFileInfo info(mod.filePath(name));auto absolute=info.canonicalFilePath();
    if(!info.isFile() || absolute.isEmpty() || absolute.compare(info.absoluteFilePath(),Qt::CaseInsensitive))
        return QObject::tr("Missing file or linked path outside the active mod: %1").arg(name);
    char buf[4096]={};
    if(!QtWorkshopPath(name.toLocal8Bit(),buf,sizeof buf) ||
       QFileInfo(QString::fromLocal8Bit(buf)).canonicalFilePath().compare(absolute,Qt::CaseInsensitive))
        return QObject::tr("The active game does not resolve this exact file: %1").arg(name);
    return {};
}
static QStringList modelFiles(const QDir &mod,const QString &mdl){
    auto stem=mdl.left(mdl.size()-4);QStringList result;
    for(auto ext:{".vvd",".dx90.vtx",".dx80.vtx",".sw.vtx",".vtx",".phy",".ani"})
        if(mod.exists(stem+ext))result<<stem+ext;
    return result;
}
static QString previewFile(const QString &path,const QString &dest,QImage &image){
    QImageReader reader(path);reader.setAutoTransform(true);
    auto size=reader.size();
    if(!size.isValid() || qint64(size.width())*size.height()>100000000)
        return QObject::tr("Choose a valid preview of at most 100 megapixels.");
    if(size.width()>1024 || size.height()>1024)reader.setScaledSize(size.scaled(1024,1024,Qt::KeepAspectRatio));
    image=reader.read();
    if(image.isNull())return reader.errorString();
    image=image.convertToFormat(QImage::Format_RGB32);
    for(int quality:{92,85,75,60}){
        if(!image.save(dest,"JPEG",quality))return QObject::tr("Could not write the preview JPEG.");
        if(QFileInfo(dest).size()<1024*1024)return {};
    }
    return QObject::tr("The preview must fit in 1 MiB. Choose a smaller image.");
}
static QJsonObject requestWorkshop(QWidget *parent,QString manifest={},QString token={},bool published=false){
    bool upload=!manifest.isEmpty();
    auto root=QCoreApplication::applicationDirPath();
    auto script=QDir::cleanPath(root+"/bin/scripts/"+(upload?"workshop_publish.py":"workshop_account.py"));
    auto python=QString::fromLocal8Bit(qgetenv("SFM_QT_PYTHON"));
    auto error=[](QString text){return QJsonObject{{"error",text}};};
    if(!QFileInfo(script).isFile() || python.isEmpty())return error(QObject::tr("Workshop helper is unavailable."));
    QProcess proc;proc.setWorkingDirectory(root);
    QStringList args{"-I","-B","-S",script,upload?manifest:QString("--identity")};
    if(!upload && published)args<<"--published";
    proc.start(python,args);
    if(!proc.waitForStarted(5000))return error(proc.errorString());
    if(upload)proc.write(token.toUtf8()+"\n");
    proc.closeWriteChannel();
    QProgressDialog wait(upload?QObject::tr("Sending reviewed files to Steam..."):QObject::tr("Checking the signed-in Steam account..."),
                         QString(),0,0,parent);
    wait.setCancelButton(nullptr);wait.setWindowModality(Qt::ApplicationModal);wait.setMinimumDuration(0);
    wait.setWindowFlag(Qt::WindowCloseButtonHint,false);wait.show();
    QElapsedTimer clock;clock.start();
    while(proc.state()!=QProcess::NotRunning && !proc.waitForFinished(50)){
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        if(clock.elapsed()>(upload?900000:published?120000:20000)){
            proc.kill();proc.waitForFinished();
            return error(QObject::tr("Steam timed out. Check published items before retrying."));
        }
    }
    auto prefix=QByteArray(upload?"SFM_PUBLISH ":"SFM_WORKSHOP ");
    for(auto line:proc.readAllStandardOutput().split('\n')){
        if(line.startsWith("SFM_ERROR "))return error(QString::fromUtf8(line.mid(10)).trimmed());
        if(line.startsWith(prefix))return QJsonDocument::fromJson(line.mid(prefix.size())).object();
    }
    return error(QObject::tr("Steam did not confirm the operation. Check published items before retrying."));
}
static bool compose(QWidget *parent,int index,QString id={},QJsonObject existing={},QString expected={}){
    auto tr=[](const char *text){return QCoreApplication::translate("WorkshopUpload",text);};
    bool updating=!id.isEmpty();
    if(index<0 || index>=categories.size() || (updating && (existing.value("truncated").toBool() ||
       existing.value("visibility").toInt(-1)<0 || existing.value("visibility").toInt()>2))){
        QMessageBox::warning(parent,tr("Update Published Item"),tr("This item's category, tags or visibility cannot be preserved. Use the Workshop page."));return false;
    }
    QDir mod(s.modPath);
    static const QStringList stock=QStringLiteral("platform hl2 tf tf_movies left4dead_movies dod csgo dota portal portal2 left4dead left4dead2 left4dead2_movies swarm lostcoast episodic ep2 workshop").split(' ');
    if(s.modPath.isEmpty() || !mod.exists() || stock.contains(mod.dirName(),Qt::CaseInsensitive) || mod.dirName().endsWith("_workshop",Qt::CaseInsensitive)){
        QMessageBox::warning(parent,tr("Workshop"),tr("Choose a custom mod for your own files."));return false;
    }
    auto cat=categories[index];
    // LoadSettings_1be630 and SaveSettings_1bd720 keep the last details per
    // type in group WorkshopUpload<type>. x64 keeps Private and a closed browser by default.
    auto group=QStringLiteral("WorkshopUpload")+cat.tag;
    if(!updating && uploadSettings){
        uploadSettings->beginGroup(group);
        auto shown=uploadSettings->value("Visibility",2).toInt();
        existing=QJsonObject{{"title",uploadSettings->value("Title").toString()},{"description",uploadSettings->value("Description").toString().trimmed()},
                             {"visibility",shown<0||shown>2?2:shown},{"tags",uploadSettings->value("Tags","SFM").toString()}};
        uploadSettings->endGroup();
    }
    QDialog dlg(parent);dlg.setWindowTitle(updating?tr("Update Workshop Item"):tr("Publish %1s to Steam").arg(cat.tag));
    dlg.setObjectName("QWorkshopUploadDialog");dlg.setMinimumSize(600,450);
    QVBoxLayout layout(&dlg);
    QFormLayout form;layout.addLayout(&form);
    QListWidget files;files.setSelectionMode(QAbstractItemView::ExtendedSelection);
    auto fileRow=new QHBoxLayout;fileRow->addWidget(&files,1);
    auto tools=new QVBoxLayout;fileRow->addLayout(tools);
    QPushButton add(tr("Add Files...")),support(tr("Add Support...")),remove(tr("Remove"));
    for(auto b:{&add,&support,&remove}){b->setAutoDefault(false);tools->addWidget(b);}
    tools->addStretch();form.addRow(cat.tag+"s:",fileRow);
    QLineEdit preview;preview.setPlaceholderText(tr("PNG or JPEG image"));QPushButton pick(tr("..."));pick.setAutoDefault(false);
    pick.setFixedWidth(26);pick.setToolTip(tr("Choose Preview Image"));
    auto pictures=new QHBoxLayout;pictures->addWidget(&preview,1);pictures->addWidget(&pick);form.addRow(tr("Preview Image:"),pictures);
    QLineEdit title(existing.value("title").toString());form.addRow(tr("Title:"),&title);
    // ValidateUpload_1c3380 appends "\n\nIncludes:\n" and the file list on every
    // upload. x64 rebuilds that block on update instead of stacking another copy.
    static const QString includes=QStringLiteral("\n\nIncludes:\n");
    auto authored=existing.value("description").toString().replace("\r\n","\n");
    // Retail stacks one block per upload, so strip every trailing block whose
    // file lines hold no blank line; authored text after the header is kept.
    for(qsizetype at;updating && (at=authored.lastIndexOf(includes))>=0 && !authored.mid(at+includes.size()).trimmed().contains("\n\n");)
        authored.truncate(at);
    QPlainTextEdit desc;desc.setPlainText(authored);desc.setTabChangesFocus(true);
    desc.setMinimumHeight(120);desc.setMaximumHeight(240);form.addRow(tr("Description:"),&desc);
    QComboBox visibility;visibility.addItems({tr("Public"),tr("Friends Only"),tr("Private")});visibility.setMinimumWidth(130);
    visibility.setCurrentIndex(existing.value("visibility").toInt(2));form.addRow(tr("Visibility:"),&visibility);
    // CQInspectorWorkshopFile 0xe1f20/0xe2fd0: s_WorkshopGames, the Sound and
    // Model sub-types and the per-game character lists, then a blank entry.
    static const QStringList games{"Team Fortress","Half-Life","Portal","Left 4 Dead","Dota","Counter-Strike","Day Of Defeat",
        "Ricochet","Alien Swarm","Blade Symphony","Dino D-Day","The Stanley Parable","Original IP"};
    static const QStringList soundTypes{"Dialog","Music","Effects"};
    static const QStringList modelTypes{"Character","Weapon","Clothing","Creature","Vehicle","Architecture","Industrial","Hand-held","Indoor","Outdoor"};
    static const QStringList modelTips{"Players, Heroes, NPCs","Melee, Guns, Ammo","Armor, Accessories, Hats","Animals, Zombies, Insects",
        "Cars, Bicycles, Aircraft","Buildings, Stairs, Statues","Machinery, Debris, Signs","Kitchenware, Toys, Food",
        "Furniture, Appliances, Computers","Landscapes, Boulders, Plants"};
    static const QMap<QString,QStringList> characters{
        {"Team Fortress",{"Scout","Soldier","Pyro","Demoman","Heavy","Engineer","Medic","Sniper","Spy","Announcer","Ms Pauling","Saxton Hale"}},
        {"Half-Life",{"Gordon Freeman","Alyx Vance","Barney Calhoun","The G-Man","Isaac Kleiner","Eli Vance","D0g","Father Grigori",
            "Wallace Breen","Judith Mossman","Arne Magnusson","Adrian Shephard"}},
        {"Left 4 Dead",{"Bill","Francis","Louis","Zoey","Coach","Ellis","Nick","Rochelle"}},
        {"Portal",{"Chell","Ratman","Cave Johnson","Caroline","GLaDOS","Wheatley","ATLAS","P-Body","Turret"}},
        {"Dota",{"Shopkeeper","Alchemist","Ancient Apparition","Anti-Mage","Axe","Bane","Batrider","Beastmaster","Bloodseeker","Brewmaster",
            "Broodmother","Centaur Warrunner","Chaos Knight","Chen","Clinkz","Clockwerk","Crystal Maiden","Dark Seer","Dazzle","Death Prophet",
            "Disruptor","Doom Bringer","Dragon Knight","Drow Ranger","Earthshaker","Enchantress","Enigma","Faceless Void","Gondar","Gyrocopter",
            "Huskar","Invoker","Jakiro","Juggernaut","Keeper of the Light","Kunkka","Leshrac","Lich","Lifestealer","Lina","Lion","Lone Druid",
            "Luna","Lycanthrope","Magnus","Medusa","Meepo","Mirana","Morphling","Naga Siren","Nature's Prophet","Necrolyte","Night Stalker",
            "Nyx Assassin","Ogre Magi","Omniknight","Outworld Destroyer","Phantom Assassin","Phantom Lancer","Puck","Pudge","Pugna",
            "Queen of Pain","Razor","Riki","Roshan","Rubick","Sand King","Shadow Demon","Shadow Fiend","Shadow Shaman","Silencer",
            "Skeleton King","Slardar","Slark","Sniper","Spectre","Spirit Breaker","Storm Spirit","Sven","Templar Assassin","Tidehunter",
            "Timbersaw","Tinker","Tiny","Treant Protector","Troll Warlord","Undying","Ursa","Vengeful Spirit","Venomancer","Viper","Visage",
            "Warlock","Weaver","Windrunner","Wisp","Witch Doctor","Zeus"}}};
    QComboBox game;game.addItems(games);game.addItem(QString());game.setCurrentIndex(games.size());game.setMinimumWidth(130);
    form.addRow(tr("Game:"),&game);
    const auto &subTypes=cat.tag=="Sound"?soundTypes:cat.tag=="Model"?modelTypes:QStringList();
    QComboBox kind;kind.addItems(subTypes);kind.addItem(QString());kind.setCurrentIndex(subTypes.size());kind.setMinimumWidth(130);
    for(int i=0;i<subTypes.size();++i)kind.setItemData(i,cat.tag=="Model"?modelTips[i]:subTypes[i],Qt::ToolTipRole);
    form.addRow(tr("Type:"),&kind);form.setRowVisible(&kind,!subTypes.isEmpty());
    QComboBox character;character.setMinimumWidth(130);form.addRow(tr("Character:"),&character);
    auto updateCharacter=[&]{
        auto chosen=character.currentText();character.clear();
        bool shown=(cat.tag=="Sound" && kind.currentText()=="Dialog") || (cat.tag=="Model" && kind.currentText()=="Character");
        shown&=characters.contains(game.currentText());
        if(shown){character.addItems(characters.value(game.currentText()));character.addItem(QString());}
        int kept=chosen.isEmpty()?-1:character.findText(chosen);
        character.setCurrentIndex(kept>=0?kept:character.count()-1);
        form.setRowVisible(&character,shown);
        kind.setToolTip(kind.currentData(Qt::ToolTipRole).toString());
    };
    QLineEdit tags;auto extra=existing.value("tags").toString().split(',',Qt::SkipEmptyParts);
    for(auto &tag:extra)tag=tag.trimmed();
    for(int i=extra.size()-1;i>=0;--i){
        if(extra[i].isEmpty() || extra[i].compare("SFM",Qt::CaseInsensitive)==0 || extra[i].compare(cat.tag,Qt::CaseInsensitive)==0)extra.removeAt(i);
    }
    auto claim=[&](QComboBox &box){
        if(box.currentIndex()!=box.count()-1)return;
        for(int i=0;i<extra.size();++i){
            int found=box.findText(extra[i],Qt::MatchFixedString);
            if(found>=0 && found<box.count()-1){box.setCurrentIndex(found);extra.removeAt(i);return;}
        }
    };
    claim(game);claim(kind);updateCharacter();
    if(character.count())claim(character);
    QObject::connect(&game,&QComboBox::currentIndexChanged,&dlg,[&]{updateCharacter();});
    QObject::connect(&kind,&QComboBox::currentIndexChanged,&dlg,[&]{updateCharacter();});
    tags.setText(extra.join(", "));tags.setPlaceholderText(tr("Other comma-separated tags"));form.addRow(tr("Tags:"),&tags);
    QLineEdit changes;if(updating)form.addRow(tr("Change notes:"),&changes);
    QLabel warning;warning.setTextFormat(Qt::PlainText);warning.setWordWrap(true);layout.addWidget(&warning);
    warning.setText(tr("Choose files under %1. Add any required materials, textures and other dependencies.").arg(mod.absolutePath()));
    // CreateUI_1bdc90 lower bar: the browser check box, a stretch, then
    // the default "Publish <type>"/"Update <type>" button and Cancel.
    QCheckBox openPage(tr("Open in Browser after Upload"));
    if(!updating && uploadSettings)openPage.setChecked(uploadSettings->value(group+"/OpenInBrowserAfterUpload",false).toBool());
    QDialogButtonBox buttons(QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Cancel)->setMinimumWidth(100);
    // Here the default button opens the review first; nothing is sent from this dialog.
    auto review=buttons.addButton((updating?tr("Update %1..."):tr("Publish %1...")).arg(cat.tag),QDialogButtonBox::ActionRole);
    review->setMinimumWidth(100);review->setAutoDefault(true);review->setDefault(true);
    auto lower=new QHBoxLayout;lower->addWidget(&openPage);lower->addStretch(1);lower->addWidget(&buttons);layout.addLayout(lower);
    auto select=[&](bool supporting){
        // ShowOpenDialog_1c0120 captions and filters, indexed like categories.
        static const QStringList filters{"Audio Files (*.mp3 *.wav)","Models (*.mdl)","Maps (*.bsp)","Particles (*.pcf)","All files (*)",
            "Materials (*.vmt)","Textures (*.vtf)","Sessions (*.dmx)","Shots (*.dmx)","Animations (*.dmx)"};
        auto paths=QFileDialog::getOpenFileNames(&dlg,supporting?tr("Choose Supporting Files"):tr("Choose %1").arg(cat.tag),
            supporting?mod.absolutePath():mod.filePath(cat.folder),supporting?tr("All files (*)"):filters.value(index,cat.tag+" ("+cat.patterns+")"));
        for(const auto &path:paths){
            auto rel=mod.relativeFilePath(path);
            if(!supporting && cat.tag!="Script" && (!rel.startsWith(cat.folder+"/",Qt::CaseInsensitive) ||
               !QDir::match(cat.patterns.split(' '),QFileInfo(rel).fileName()))){
                warning.setText(tr("Choose a %1 file under %2.").arg(cat.tag,cat.folder));continue;
            }
            QStringList batch{rel};
            if(rel.endsWith(".mdl",Qt::CaseInsensitive))batch+=modelFiles(mod,rel);
            for(const auto &name:batch){
                auto problem=checkAsset(mod,name);if(!problem.isEmpty()){warning.setText(problem);continue;}
                if(files.findItems(name,Qt::MatchFixedString).isEmpty())files.addItem(name);
            }
        }
    };
    QObject::connect(&add,&QPushButton::clicked,&dlg,[&]{select(false);});
    QObject::connect(&support,&QPushButton::clicked,&dlg,[&]{select(true);});
    QObject::connect(&remove,&QPushButton::clicked,&dlg,[&]{qDeleteAll(files.selectedItems());});
    QObject::connect(&pick,&QPushButton::clicked,&dlg,[&]{
        auto path=QFileDialog::getOpenFileName(&dlg,tr("Choose Preview Image"),
            preview.text().trimmed().isEmpty()?mod.absolutePath():QFileInfo(preview.text().trimmed()).absolutePath(),tr("Images (*.png *.jpg *.jpeg)"));
        if(!path.isEmpty())preview.setText(path);
    });
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
    QObject::connect(review,&QPushButton::clicked,&dlg,[&]{
        auto heading=title.text().trimmed(),body=desc.toPlainText().trimmed();
        // ValidateUpload_1c3380 checks the title and description before the files.
        if(heading.isEmpty()){warning.setText(tr("You must specify a title."));title.setFocus();return;}
        if(body.isEmpty()){warning.setText(tr("You must specify a description."));desc.setFocus();return;}
        if(files.count()==0){warning.setText(tr("You must specify files to publish."));return;}
        auto isPrimary=[&](const QString &name){
            return cat.tag=="Script" || (name.startsWith(cat.folder+"/",Qt::CaseInsensitive) && QDir::match(cat.patterns.split(' '),QFileInfo(name).fileName()));
        };
        QStringList names;bool primary=false;
        for(int i=0;i<files.count();++i){
            auto name=files.item(i)->text();auto problem=checkAsset(mod,name);
            if(!problem.isEmpty()){warning.setText(problem);return;}
            primary|=isPrimary(name);
            names<<name;
        }
        if(!primary){warning.setText(tr("Add at least one primary %1 file.").arg(cat.tag));return;}
        QStringList labels{"SFM",cat.tag};
        // ApplyEdits_0e2670 order: SFM, category, game, type, character.
        QStringList picked{game.currentText(),kind.currentText()};
        if(form.isRowVisible(&character))picked<<character.currentText();
        for(auto tag:picked+tags.text().split(',',Qt::SkipEmptyParts)){
            tag=tag.trimmed();if(!tag.isEmpty() && !labels.contains(tag,Qt::CaseInsensitive))labels<<tag;
        }
        if(heading.isEmpty() || heading.toUtf8().size()>128 || body.toUtf8().size()>7999 || labels.join(',').toUtf8().size()>1024){
            warning.setText(tr("UTF-8 limits are 128 bytes for the title, 7,999 for the description and 1,024 for tags."));return;
        }
        if(!updating && uploadSettings){
            uploadSettings->beginGroup(group);
            uploadSettings->setValue("Title",heading);uploadSettings->setValue("Description",body);
            uploadSettings->setValue("Visibility",visibility.currentIndex());
            uploadSettings->setValue("OpenInBrowserAfterUpload",openPage.isChecked());
            uploadSettings->setValue("Tags",labels.join(','));
            uploadSettings->endGroup();
        }
        // Retail lists each selected file after "Includes:", without the category
        // folder. Companions and support files stay out, as in retail. Lines that
        // would pass the 7,999-byte description limit are left off.
        // The header is added only when at least one file line fits.
        QString listed;
        for(const auto &name:names){
            if(!isPrimary(name))continue;
            auto line=(name.startsWith(cat.folder+"/",Qt::CaseInsensitive)?name.mid(cat.folder.size()+1):name)+"\n";
            if((body+includes+listed+line).toUtf8().size()>7999)break;
            listed+=line;
        }
        auto described=listed.isEmpty()?body:QString(body+includes+listed);
        // ValidateUpload_1c3380:93-133. For IsWorkshopCategoryType_1b3000 types
        // (models, maps, particles, materials, sessions, shots, animations) each
        // file is resolved to the installed Workshop item that provided it
        // (LoadMetadataFileNames_1b7270, FindSubscribedByFileName_1b57f0). The
        // selected files and "<details url> - <title>" per item are listed for
        // OK/Cancel and the same lines follow the file list in the description.
        // x64 gathers only DmeGameModel and DmeGameSound paths from binary DMX
        // sessions and shots, and matches local metadata without a subscription check.
        static const QStringList dependant{"Model","Map","Particle","Material","Session","Shot","Animation"};
        if(dependant.contains(cat.tag)){
            QApplication::setOverrideCursor(Qt::WaitCursor);
            QStringList paths,wanted;
            auto want=[&](const QString &full){
                auto key=QDir::cleanPath(full).toLower();
                if(!wanted.contains(key))wanted<<key;
            };
            for(const auto &name:names){
                auto full=QFileInfo(mod.filePath(name)).absoluteFilePath();
                paths<<QDir::toNativeSeparators(full);want(full);
            }
            auto resolve=[&](QString path,bool model){
                path=QDir::fromNativeSeparators(path.trimmed());
                if(!model)while(!path.isEmpty() && QStringLiteral("*?!#><^@)(}$").contains(path.front()))path.remove(0,1);
                if(path.isEmpty() || (model && !path.endsWith(".mdl",Qt::CaseInsensitive)))return;
                char full[4096]={};auto text=path.toUtf8();
                if(!(model?QtLooseModelPath:QtLooseSoundPath)(text.constData(),full,sizeof full))return;
                QFileInfo fi(QString::fromLocal8Bit(full));
                if(fi.isAbsolute() && fi.isFile())want(fi.absoluteFilePath());
            };
            for(const auto &name:names){
                if((cat.tag!="Session" && cat.tag!="Shot") || !name.endsWith(".dmx",Qt::CaseInsensitive))continue;
                QFile source(mod.filePath(name));
                if(!source.open(QIODevice::ReadOnly))continue;
                auto data=source.readAll();
                // Text DMX files are not read here; they are still uploaded.
                try{
                    dmx::Document doc(dmx::Bytes(data.begin(),data.end()));
                    for(const auto &node:doc.nodes){
                        bool model=node.type=="DmeGameModel";
                        if(!model && node.type!="DmeGameSound")continue;
                        auto value=node.str(model?"modelName":"soundname");
                        if(!value.empty())resolve(QString::fromUtf8(value.data(),qsizetype(value.size())),model);
                    }
                }catch(const std::exception &){}
            }
            auto folder=QDir::cleanPath(QDir(s.modPath).absoluteFilePath("../workshop/metadata"));
            if(uploadSettings)folder=QDir::cleanPath(uploadSettings->value("Workshop/metadata",folder).toString());
            QHash<QString,int> owners;QVector<Item> records;
            for(const auto &info:QDir(folder).entryInfoList({"*.dat"},QDir::Files|QDir::NoSymLinks,QDir::Name)){
                Item item;if(!read(info,item))continue;
                for(const auto &file:item.files){
                    auto key=file.toLower();
                    if(!owners.contains(key))owners.insert(key,records.size());
                }
                records.append(std::move(item));
            }
            QStringList found;QVector<int> used;
            for(const auto &key:wanted){
                auto at=owners.constFind(key);
                if(at==owners.cend() || used.contains(at.value()))continue;
                used<<at.value();const auto &item=records[at.value()];
                found<<QString("%1 - %2").arg(link(item.id),item.title);
            }
            QApplication::restoreOverrideCursor();
            QDialog listing(&dlg);listing.setWindowTitle(tr("Uploading Selected and Dependant Files"));
            QVBoxLayout column(&listing);
            QListWidget list;list.setSelectionMode(QAbstractItemView::NoSelection);
            list.addItems(paths);list.addItems(found);column.addWidget(&list);
            QDialogButtonBox answer(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,Qt::Horizontal);column.addWidget(&answer);
            QObject::connect(&answer,&QDialogButtonBox::accepted,&listing,&QDialog::accept);
            QObject::connect(&answer,&QDialogButtonBox::rejected,&listing,&QDialog::reject);
            if(listing.exec()!=QDialog::Accepted)return;
            QString suffix;auto head=listed.isEmpty()?QString(body+includes):described;
            for(const auto &line:found){
                if((head+suffix+line+"\n").toUtf8().size()>7999)break;
                suffix+=line+"\n";
            }
            if(!suffix.isEmpty())described=head+suffix;
        }
        auto shot=preview.text().trimmed();
        if(shot.isEmpty()){warning.setText(tr("You must specify a preview image."));return;}
        if(!QFileInfo(shot).isFile()){warning.setText(tr("Preview image does not exist: %1").arg(shot));return;}
        QTemporaryDir temp;if(!temp.isValid()){warning.setText(temp.errorString());return;}
        auto jpg=temp.filePath("preview.jpg"),zip=temp.filePath("item.zip");
        QImage image;auto problem=previewFile(shot,jpg,image);
        if(problem.isEmpty())problem=writeWorkshopZip(mod,names,zip);
        if(!problem.isEmpty()){warning.setText(problem);return;}
        QDialog check(&dlg);check.setWindowTitle(tr("Review Workshop Upload"));
        QVBoxLayout contents(&check);
        QLabel thumb;thumb.setPixmap(QPixmap::fromImage(image.scaled(320,175,Qt::KeepAspectRatio,Qt::SmoothTransformation)));
        thumb.setAlignment(Qt::AlignCenter);contents.addWidget(&thumb);
        QPlainTextEdit details;details.setReadOnly(true);
        details.setPlainText(heading+"\n"+visibility.currentText()+"\n"+labels.join(", ")+"\n\n"+described+"\n"+changes.text()+
            "\n\n"+tr("%1 files    %2").arg(names.size()).arg(QLocale().formattedDataSize(QFileInfo(zip).size()))+"\n"+names.join("\n"));
        contents.addWidget(&details,1);
        QDialogButtonBox choices(QDialogButtonBox::Cancel);
        auto send=choices.addButton(updating?tr("Update..."):tr("Publish..."),QDialogButtonBox::ActionRole);
        auto save=choices.addButton(tr("Save ZIP..."),QDialogButtonBox::ActionRole);
        contents.addWidget(&choices);
        QObject::connect(save,&QPushButton::clicked,&check,[&]{
            auto path=QFileDialog::getSaveFileName(&check,tr("Save Workshop archive"),QString(),tr("ZIP archive (*.zip)"),nullptr,QFileDialog::DontConfirmOverwrite);
            if(path.isEmpty())return;
            if(!path.endsWith(".zip",Qt::CaseInsensitive))path+=".zip";
            if(!QFile::copy(zip,path))QMessageBox::warning(&check,tr("Archive"),tr("Choose a new, writable file name."));
        });
        QObject::connect(send,&QPushButton::clicked,&check,&QDialog::accept);
        QObject::connect(&choices,&QDialogButtonBox::rejected,&check,&QDialog::reject);
        check.resize(560,510);
        if(check.exec()!=QDialog::Accepted)return;
        auto user=requestWorkshop(&dlg,{},{},!updating);auto account=user.value("account").toString();
        if(!account.toUInt() || (!expected.isEmpty() && account!=expected)){
            warning.setText(user.value("error").toString(tr("Steam account changed or unavailable. Refresh your published items.")));return;
        }
        // ValidateUpload_1c3380:163-172 looks the cloud file up in m_Published
        // and offers to update that item. x64 ZIPs have unique cloud names, as
        // retail multi-file uploads do, so an owned item of this category whose
        // last "Includes:" list names the same files counts as that file.
        auto target=id;
        if(!updating && !listed.isEmpty()){
            auto mine=user.value("published").toObject();
            if(user.contains("published")){publishedCache=mine;publishedAccount=account;}
            else if(publishedAccount==account)mine=publishedCache;
            auto fileSet=[](const QString &text){
                QStringList result;
                for(auto line:text.split('\n')){
                    line=line.trimmed();
                    if(!line.isEmpty() && !line.startsWith("http",Qt::CaseInsensitive) && !result.contains(line,Qt::CaseInsensitive))result<<line.toLower();
                }
                result.sort();return result;
            };
            auto ours=fileSet(listed);
            // Several matches: offer the most recently updated (then highest id).
            qint64 bestUpdated=-1;quint64 bestId=0;QString matchTitle;
            for(auto it=mine.constBegin();it!=mine.constEnd();++it){
                auto row=it.value().toObject();
                if(!row.value("eligible").toBool() || categoryOf(row)!=index)continue;
                auto text=row.value("description").toString().replace("\r\n","\n");
                auto at=text.lastIndexOf(includes);
                if(at<0)continue;
                auto block=text.mid(at+includes.size());
                auto gap=block.indexOf("\n\n");
                if(gap>=0)block.truncate(gap);
                if(fileSet(block)!=ours)continue;
                const qint64 updated=row.value("updated").toInteger(0);const quint64 number=it.key().toULongLong();
                if(target.isEmpty() || updated>bestUpdated || (updated==bestUpdated && number>bestId)){
                    target=it.key();bestUpdated=updated;bestId=number;matchTitle=row.value("title").toString().simplified();
                }
            }
            // x64 cloud names are unique, so publishing a new item stays possible.
            if(!target.isEmpty()){
                QMessageBox ask(QMessageBox::Question,tr("Steam Workshop"),
                    tr("You have previously uploaded this file to the Steam Workshop. Do you want to update the existing file?"),
                    QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel,&dlg);
                ask.setTextFormat(Qt::PlainText);ask.setDefaultButton(QMessageBox::Cancel);
                ask.setInformativeText(tr("Existing item: %1 (Workshop ID %2)\nYes updates it, No publishes a new item.")
                    .arg(matchTitle.isEmpty()?tr("untitled"):matchTitle,target));
                const int answer=ask.exec();
                if(answer==QMessageBox::No)target.clear();
                else if(answer!=QMessageBox::Yes)return;
            }
        }
        bool replacing=!target.isEmpty();
        auto prompt=replacing?tr("Replace the contents and metadata of Workshop item %1?").arg(target):tr("Publish this item to Steam Workshop?");
        QMessageBox confirm(QMessageBox::Question,tr("Steam Workshop"),prompt,QMessageBox::Yes|QMessageBox::Cancel,&dlg);
        confirm.setTextFormat(Qt::PlainText);confirm.setDefaultButton(QMessageBox::Cancel);
        confirm.setInformativeText(tr("%1 (%2)\n%3\n%4 • %5 files and a preview image").arg(user.value("persona").toString(),account,heading,visibility.currentText()).arg(names.size()));
        if(confirm.exec()!=QMessageBox::Yes)return;
        QJsonObject job{{"account",account},{"title",heading},{"description",described},{"id",target},{"visibility",visibility.currentIndex()},
                        {"category",cat.folder},{"tags",QJsonArray::fromStringList(labels)},{"zip",zip},{"preview",jpg},{"changes",changes.text()}};
        QSaveFile file(temp.filePath("item.json"));auto data=QJsonDocument(job).toJson();
        if(!file.open(QFile::WriteOnly) || file.write(data)!=data.size() || !file.commit()){warning.setText(file.errorString());return;}
        auto result=requestWorkshop(&dlg,file.fileName(),"publish "+account+" "+(replacing?target:"new"));
        auto published=result.value("id").toString();
        if(!result.value("ok").toBool() || !published.toULongLong() || (replacing && published!=target)){
            warning.setText(result.value("error").toString(tr("Steam did not confirm the upload.")));return;
        }
        // The Update Published Item menu reads this snapshot: drop the stale entry until the next refresh.
        if(replacing)publishedCache.remove(target);
        // A new item joins the snapshot so a later upload of the same files,
        // made while Steam's list is unavailable, still offers the update.
        else if(publishedAccount==account)
            publishedCache.insert(published,QJsonObject{{"title",heading},{"description",described},{"visibility",visibility.currentIndex()},
                {"tags",labels.join(',')},{"eligible",true},{"updated",QDateTime::currentSecsSinceEpoch()}});
        if(result.value("legal").toBool())QMessageBox::information(&dlg,tr("Steam Workshop"),tr("Steam requires your review of the Workshop agreement. Open the item page to continue."));
        if(openPage.isChecked())visit(&dlg,link(published));
        else QMessageBox::information(&dlg,tr("Steam Workshop"),tr("Steam confirmed item %1.").arg(published));
        dlg.accept();
    });
    dlg.resize(665,620);bool accepted=dlg.exec()==QDialog::Accepted;
    QObject::disconnect(&game,nullptr,&dlg,nullptr);QObject::disconnect(&kind,nullptr,&dlg,nullptr);
    return accepted;
}
