    struct FaceposerImport {
        QMap<QString,QPair<float,float>> ranges;
        QMap<QString,QString> mapping;
        QMap<QString,UserPresets::Pose> poses;
        QStringList order,keys;
        bool weighted=false,normalized=false;

        static bool tokens(QString line,QStringList &result){
            static const QRegularExpression token("\"([^\"]*)\"|[^\"\\s]+");
            qsizetype offset=0;
            while(offset<line.size()){
                if(line.at(offset).isSpace()){++offset;continue;}
                if(line.at(offset)==';' || line.at(offset)=='#' || line.mid(offset,2)=="//")break;
                auto match=token.match(line,offset,QRegularExpression::NormalMatch,QRegularExpression::AnchorAtOffsetMatchOption);
                if(!match.hasMatch())return false;
                result<<match.captured(match.capturedStart(1)>=0?1:0);
                offset=match.capturedEnd();
            }
            return true;
        }

        bool read(const QByteArray &data,const FaceLibrary &library,int &lineNumber){
            for(const auto &raw:data.split('\n')){
                ++lineNumber;
                QStringList columns;
                auto line=QString::fromUtf8(raw);
                if(lineNumber==1 && line.startsWith(QChar(0xfeff)))line.remove(0,1);
                if(!tokens(line,columns))return false;
                if(columns.isEmpty())continue;
                auto label=columns.first(),key=label.toLower();
                if(key=="$keys"){
                    if(!keys.isEmpty() || columns.size()<2 || columns.size()>1025)return false;
                    for(int i=1;i<columns.size();++i)keys<<columns[i].toLower();
                    continue;
                }
                if(key=="$hasweighting"){weighted=true;continue;}
                if(key=="$normalized"){normalized=true;continue;}
                if(key=="$group" || key=="$groupname")continue;
                const int stride=weighted?2:1;
                if(keys.isEmpty() || !UserPresets::validName(label) || columns.size()!=3+stride*keys.size())return false;
                if(poses.contains(key))continue;
                UserPresets::Pose pose;
                pose.name=label;
                for(int i=0;i<keys.size();++i){
                    bool valid=false;
                    float value=columns[2+i*stride].toFloat(&valid);
                    if(!valid || !qIsFinite(value))return false;
                    if(weighted){
                        float weight=columns[3+i*stride].toFloat(&valid);
                        // The Faceposer loader reads weights but writes preset values directly.
                        if(!valid || !qIsFinite(weight))return false;
                    }
                    auto input=keys[i];
                    auto target=library.channels.value(input);
                    // For raw Faceposer pairs the retail loader assigns the first
                    // (right) column to leftValue. SFM's normalized text export
                    // instead names the columns from the saved value fields.
                    if(!normalized && input.startsWith("right_") && i+1<keys.size() && keys[i+1]=="left_"+input.mid(6)){
                        auto left=library.channels.value(keys[i+1]);
                        if(!left.isEmpty() && stereoPeer(target)==left)target=left;
                    }else if(!normalized && input.startsWith("left_") && i>0 && keys[i-1]=="right_"+input.mid(5)){
                        auto right=library.channels.value(keys[i-1]);
                        if(!right.isEmpty() && stereoPeer(target)==right)target=right;
                    }
                    auto channel=curveFor(target);
                    if(!channel)continue;
                    auto range=ranges.value(input);
                    if(!normalized && range.first!=range.second)value=(value-range.first)/(range.second-range.first);
                    pose.weights.insert(channel->name,qBound(0.f,value,1.f));
                }
                if(poses.size()>=4096)return false;
                poses.insert(key,pose);order<<key;
            }
            return !keys.isEmpty();
        }
    };

    void importFaceposer(int model,bool phonemes,bool hl2=false){
        QString owner=s.uid(model),shot=s.uid(s.shotId);
        auto film=s.film;
        if(!UserPresets::models.contains(owner) && !addedModels.contains(owner)){
            if(hl2)warnPreset(tr("Select an editable character animation set in the current shot."));
            return;
        }
        pause();
        // OnImportHL2PhonemePresets 0x144ff0 wraps 0x228710 in its own undo label.
        const auto title=hl2?tr("Import HL2 Phoneme Mappings"):phonemes?tr("Import Phoneme Presets"):tr("Import Expression Presets");
        const QString category=phonemes?"phoneme":"expressions";
        QByteArray data;
        if(hl2){
            if(!QtHL2Phonemes(&data,[](void *ctx,const char *bytes,int n){
                *static_cast<QByteArray*>(ctx)=QByteArray(bytes,n);
            })){
                warnPreset(tr("Could not read expressions/phonemes.txt from the mounted game content. You can also import Faceposer Phonemes from a file in the Animation Set Editor."));
                return;
            }
        }else{
            auto path=editorFilePicker(this,settings,title,QFileInfo(s.file).absolutePath(),false,
                phonemes?"ImportPhonemePresets":"ImportExpressionPresets",
                tr("Faceposer Expression File (*.txt);;All Files (*.*)"),QString());
            if(path.isEmpty() || film!=s.film || shot!=s.uid(s.shotId) || owner!=s.uid(model))return;
            QFile file(path);
            const qint64 sizeLimit=16*1024*1024;
            if(!file.open(QIODevice::ReadOnly) || file.size()>sizeLimit){warnPreset(tr("Cannot read this Faceposer file or it exceeds 16 MiB."));return;}
            data=file.read(sizeLimit+1);
            if(file.error()!=QFileDevice::NoError || data.size()>sizeLimit || data.contains('\0')){
                warnPreset(tr("Select a Faceposer expression text file."));return;
            }
        }
        FaceLibrary library;
        // A local expressions group shadows the entire mounted group,
        // including its non-facial poses.
        library.load(model,true);
        FaceposerImport input;
        bool existing=false;
        if(!QtFaceposerModel(cameraGroups.value(shot).host.shot,model,phonemes,existing,&input,
            [](void *ctx,const char *name,float min,float max){
                if(name && *name && qIsFinite(min) && qIsFinite(max))
                    static_cast<FaceposerImport*>(ctx)->ranges.insert(utf(name).toLower(),qMakePair(min,max));
            },[](void *ctx,const char *raw,const char *name){
                if(raw && *raw && name && *name)static_cast<FaceposerImport*>(ctx)->mapping.insert(utf(raw).toLower(),utf(name));
            })){
            warnPreset(tr("Could not read the selected model's facial controllers."));return;
        }
        auto book=UserPresets::current(owner);
        int group=UserPresets::find(book,category);
        if((library.hasMounted(category) && library.groupIndex(category)<0) || UserPresets::find(UserPresets::protectedGroups.value(owner),category)>=0 ||
           (group<0 && existing && UserPresets::find(UserPresets::base.value(owner),category)<0)){
            warnPreset(tr("The %1 group is read-only on this model.").arg(category));return;
        }
        int line=0;
        if(!input.read(data,library,line)){
            warnPreset(tr("Invalid Faceposer expression file near line %1.").arg(qMax(1,line)));return;
        }
        if(group<0){
            group=book.size();
            int mounted=library.groupIndex(category);
            if(mounted>=0){
                auto copy=library.copyGroup(library.groups[mounted]);
                int catalog=UserPresets::find(library.mounted,category);
                if(catalog>=0){
                    for(const auto &label:library.mounted[catalog].names)
                        if(UserPresets::find(copy.poses,label)<0){
                            if(QMessageBox::question(this,title,
                                tr("The mounted group %1 contains unresolved presets including %2. A local copy will hide those entries. Continue with resolved controls only?")
                                    .arg(category,label),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
                            break;
                        }
                }
                book.append(copy);
            }
            else book.append(UserPresets::Group{category,{},{}});
        }
        auto &poses=book[group].poses;
        QSet<QString> names;
        for(const auto &pose:poses)names.insert(pose.name.toLower());
        int added=0;
        auto append=[&](const QString &key,const QString &name){
            if(names.contains(name.toLower()))return;
            auto pose=input.poses.value(key);
            pose.name=name;
            if(!UserPresets::validPose(pose))return;
            names.insert(name.toLower());poses.append(pose);++added;
        };
        if(phonemes){
            for(auto it=input.mapping.constBegin();it!=input.mapping.constEnd();++it)append(it.key(),it.value());
        }else for(const auto &key:input.order)append(key,input.poses.value(key).name);
        if(!added){warnPreset(tr("This file has no new presets with compatible controls for the selected model."));return;}
        if(book.size()>4096 || poses.size()>4096){warnPreset(tr("The preset group or model has too many presets."));return;}
        Floating::finish(history);
        preferredGroup=book[group].name;
        history.push(new UserPresets::Change(owner,book,title));
        selectControl();
        statusBar()->showMessage(tr("Imported %n preset(s).",nullptr,added),5000);
    }
