    // Per open document. A confirmed or cancelled export dialog keeps its
    // state for the next save, like retail OnCancel (UpdateDocumentFromUI,
    // SaveSettings_1590b0); merely opening a dialog changes nothing.
    QSize exportDimensions[2]={QSize(1280,720),QSize(1920,1080)};
    int posterResolution=300,exportLayout=0;
    int exportVideoTarget=6,exportAudioTarget=-1;
    // Session MovieCodec (retail id, -1 when absent) and the x64 codec id.
    int exportMovieCodec=-1;
    QString exportCodecId;
    QString exportFileBase,posterFileBase,posterFormat;
    bool posterDepth=false,posterTga=true,posterLock=true,posterPixels=true,posterOptionsChosen=false;
    int exportDuration=0,exportTimeUnits=0;
    QPair<double,double> customSeconds={-1.,-1.};
    bool exportRangeChosen=false,customRangeChosen=false;
    bool exportWriteDepth=false;
    bool exportSizesRead=false,exportChosen[2]={};
    QByteArray exportSettingIds[3]; // settings, movieSettings, posterSettings
    // CQMovieLayoffSettingsDialog Post-Render Commands tab: [0] is the post
    // render command and [1] the show after render command.
    struct RenderCommand { bool use=false; QString command,arguments; };
    RenderCommand renderCommands[2];
    // Armed only by a confirmed Export Movie dialog. Consumed by the next
    // completed user export; batch renders never run commands.
    RenderCommand pendingRenderCommands[2];
    bool renderCommandsChosen=false,exportClearDecals=false;

    void readExportSizes(){
        if(exportSizesRead)return;
        exportSizesRead=true;
        if(s.basis.isEmpty())return;
        try{
            const auto &bytes=s.basis;
            dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
            int settingsId=src[0].ref("settings");
            if(settingsId<=0)return;
            for(int i=0;i<2;++i){
                int node=src[settingsId].ref(i?"posterSettings":"movieSettings");
                if(node<=0 || node==settingsId)continue;
                const auto &e=src[node];
                auto positive=[&](const char *key,int fallback){
                    auto field=e.find(key);
                    if(!field || field->kind!=2)return fallback;
                    int value=int(src.number(*field));
                    return value>0?value:fallback;
                };
                exportDimensions[i]=QSize(positive("width",exportDimensions[i].width()),
                                          positive("height",exportDimensions[i].height()));
                auto text=[&](const char *key){
                    auto value=e.str(key);return QString::fromUtf8(value.data(),int(value.size()));
                };
                if(i){
                    posterResolution=positive("DPI",posterResolution);
                    posterFileBase=text("filename");posterFormat=text("format").toUpper();
                    auto enabled=[&](const char *name){
                        auto f=e.find(name);return !f || f->kind!=4 || src.number(*f)!=0;
                    };
                    posterTga=enabled("x64KeepTga");
                    auto depth=e.find("x64WriteDepth");
                    posterDepth=depth && depth->kind==4 && src.number(*depth)!=0;
                    posterLock=enabled("constrainAspect");posterPixels=enabled("widthInPixels");
                }
                else{
                    auto flag=[&](const char *key){
                        auto field=e.find(key);
                        return field && field->kind==4 && src.number(*field)!=0;
                    };
                    auto rangeField=[&](const char *name,int kind,double fallback){
                        auto f=e.find(name);
                        if(!f || f->kind!=kind)return fallback;
                        double value=src.number(*f);return qIsFinite(value)?value:fallback;
                    };
                    exportDuration=qBound(0,int(rangeField("TimeRangeDurationFormat",2,0)),2);
                    exportTimeUnits=qBound(0,int(rangeField("TimeRangeFormat",2,0)),1);
                    customSeconds={rangeField("TimeRangeStartTime",3,-1),rangeField("TimeRangeEndTime",3,-1)};
                    exportAudioTarget=int(rangeField("audioTarget",2,-1));
                    exportFileBase=text("filename");
                    auto target=e.find("videoTarget");
                    if(target && target->kind==2)exportVideoTarget=int(src.number(*target));
                    exportMovieCodec=int(rangeField("MovieCodec",2,-1));
                    exportCodecId=text("x64MovieCodec");
                    exportWriteDepth=flag("writeDepth");
                    exportClearDecals=flag("clearDecals");
                    renderCommands[0]={flag("UseMoviePostRenderCommand"),text("MoviePostRenderCommand"),text("MoviePostRenderArguments")};
                    renderCommands[1]={flag("UseMovieAfterRenderCommand"),text("MovieAfterRenderCommand"),text("MovieAfterRenderArguments")};
                    exportLayout=!flag("stereoscopic")?0:!flag("stereoSingleFile")?1:flag("stereoSquashed")?3:2;
                }
            }
        }catch(const std::exception &){
            // A session without readable binary settings still has an export dialog.
        }
    }
    QSize exportSize(bool poster){
        readExportSizes();
        return exportDimensions[poster];
    }
    int exportDpi(){
        readExportSizes();
        return posterResolution;
    }
    int exportStereoLayout(){
        readExportSizes();
        return exportLayout;
    }
    void rememberExportSize(bool poster,int width,int height,int dpi,int layout=0,int videoTarget=6,bool depth=false){
        if(width<1 || height<1)return;
        readExportSizes();
        exportDimensions[poster]=QSize(width,height);
        if(poster && dpi>0)posterResolution=dpi;
        if(!poster){
            exportLayout=layout;
            exportVideoTarget=videoTarget;
            exportWriteDepth=videoTarget!=6 && depth;
        }
        exportChosen[poster]=true;
    }

    QString writeExportSizes(QByteArray &output){
        if(!exportChosen[0] && !exportChosen[1])return {};
        try{
            dmx::Document src(dmx::Bytes(output.begin(),output.end()));
            SessionFile::DmxWriter out;
            out.import(src,output);
            const int count=int(src.nodes.size());
            bool changed=false;
            auto put=[&](int node,const char *key,int kind,double value){
                const QByteArray data=kind==4?QByteArray(1,char(value)):kind==3?SessionFile::real(float(value)):SessionFile::word(int(value));
                if(node<count){
                    const auto field=src[node].find(key);
                    if(field && field->kind!=kind)throw std::runtime_error("Unexpected export setting type.");
                    if(field && (kind==2 || kind==4) && src.number(*field)==value)return;
                    out.replaceField(src,node,key,kind,data);
                }else out.set(node,key,kind,data);
                changed=true;
            };
            auto putText=[&](int node,const char *key,const QString &text){
                auto bytes=out.text(text.toUtf8());
                if(node<count){
                    auto f=src[node].find(key);
                    if(f && f->kind!=5)throw std::runtime_error("Unexpected export text type.");
                    out.replaceField(src,node,key,5,bytes);
                }else out.set(node,key,5,bytes);
                changed=true;
            };
            auto child=[&](int parent,const char *key,int slot){
                const auto field=parent<count?src[parent].find(key):nullptr;
                if(field && field->kind!=1)throw std::runtime_error("Invalid export settings reference.");
                int id=field?src[parent].ref(key):-1;
                if(id==-1){
                    // Repeated saves are materialized from the same original basis.
                    auto &guid=exportSettingIds[slot];
                    if(guid.isEmpty())guid=QUuid::createUuid().toRfc4122();
                    id=out.add("DmElement",slot?key:"sessionSettings",guid);
                    put(parent,key,1,id);
                }else if(id<=0 || id==parent || src[id].type!="DmElement")
                    throw std::runtime_error("Unsupported export settings reference.");
                return id;
            };
            int settingsId=child(0,"settings",0);
            if(settingsId<count && src[settingsId].ref("movieSettings")>0 &&
               src[settingsId].ref("movieSettings")==src[settingsId].ref("posterSettings"))
                return tr("Movie and poster settings share one element. Their dimensions cannot be saved separately.");
            for(int i=0;i<2;++i)if(exportChosen[i]){
                int node=child(settingsId,i?"posterSettings":"movieSettings",i+1);
                put(node,"width",2,exportDimensions[i].width());
                put(node,"height",2,exportDimensions[i].height());
                if(i){
                    put(node,"DPI",2,posterResolution);
                    if(posterOptionsChosen){
                        put(node,"x64KeepTga",4,posterTga);put(node,"x64WriteDepth",4,posterDepth);
                        put(node,"constrainAspect",4,posterLock);
                        put(node,"widthInPixels",4,posterPixels);put(node,"heightInPixels",4,posterPixels);
                        putText(node,"filename",posterFileBase);putText(node,"format",posterFormat);
                    }
                }
                else{
                    if(exportRangeChosen){
                        // Current Shot is an x64 convenience. Persist its
                        // explicit bounds as Custom for other SFM builds.
                        put(node,"TimeRangeDurationFormat",2,qMin(exportDuration,2));
                        put(node,"TimeRangeFormat",2,exportTimeUnits);
                        if(exportAudioTarget>=0)put(node,"audioTarget",2,exportAudioTarget);
                        if(!exportFileBase.isEmpty())putText(node,"filename",exportFileBase);
                        if(customRangeChosen){
                            put(node,"TimeRangeStartTime",3,customSeconds.first);
                            put(node,"TimeRangeEndTime",3,customSeconds.second);
                        }
                    }
                    put(node,"videoTarget",2,exportVideoTarget);
                    // moviesettings_todoc.cpp:93-101 SetSessionMovieCodec.
                    if(!exportCodecId.isEmpty() && (exportVideoTarget==1 || exportVideoTarget==6 || exportVideoTarget==7)){
                        for(const auto &c:movieCodecs)if(exportCodecId==c.id)put(node,"MovieCodec",2,c.retailCodec());
                        putText(node,"x64MovieCodec",exportCodecId);
                    }
                    put(node,"writeDepth",4,exportWriteDepth);
                    put(node,"clearDecals",4,exportClearDecals);
                    put(node,"stereoscopic",4,exportLayout!=0);
                    put(node,"stereoSingleFile",4,exportLayout>=2);
                    put(node,"stereoSquashed",4,exportLayout==3);
                    if(renderCommandsChosen){
                        // CMovieDoc::SetSessionMovie*RenderCommand attribute names.
                        const char *keys[2][3]={{"UseMoviePostRenderCommand","MoviePostRenderCommand","MoviePostRenderArguments"},
                                                {"UseMovieAfterRenderCommand","MovieAfterRenderCommand","MovieAfterRenderArguments"}};
                        for(int c=0;c<2;++c){
                            put(node,keys[c][0],4,renderCommands[c].use);
                            putText(node,keys[c][1],renderCommands[c].command);
                            putText(node,keys[c][2],renderCommands[c].arguments);
                        }
                    }
                }
            }
            if(changed)output=out.encode();
        }catch(const std::exception &ex){
            return tr("Could not save export settings. %1").arg(QString::fromLocal8Bit(ex.what()));
        }
        return {};
    }
