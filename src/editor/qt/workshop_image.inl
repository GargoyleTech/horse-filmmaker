// Community > Publish Image to Steam (createmenus_aa9f0.cpp SharePosterOnWorkshop,
// UPLOAD_FUNCTOR(0)): CQWorkshopUploadDialog file type 0. Retail picks one
// PNG, JPEG or TGA file (workshopupload_open.cpp), derives the preview from it
// (PreparePreviewImage_1bf370) and publishes it as k_EWorkshopFileTypeArt.
// As with the ZIP categories, nothing is sent before the review and the final
// explicit confirmation.
// The staged Qt runtime has no TGA image plugin (see clip_thumbnail.inl), so
// poster exports are decoded here at full size: 8-bit grey or 24/32-bit
// true-color, raw or RLE, either scan direction. Alpha is dropped for JPEG.
static QImage readTarga(const QString &file,QString &error){
    QFile input(file);
    if(!input.open(QIODevice::ReadOnly)){error=input.errorString();return {};}
    if(input.size()>512ll*1024*1024){error=QCoreApplication::translate("WorkshopUpload","The image file is too large.");return {};}
    const auto data=input.readAll();
    auto bad=[&]{error=QCoreApplication::translate("WorkshopUpload","Unsupported or damaged TGA file.");return QImage();};
    if(data.size()<18)return bad();
    auto h=reinterpret_cast<const uchar*>(data.constData());
    const int type=h[2],bits=h[16];
    const qint64 w=h[12]+256*h[13],height=h[14]+256*h[15];
    const bool grey=type==3||type==11,rle=type==10||type==11;
    if(h[1] || !(type==2||type==3||type==10||type==11) || (grey?bits!=8:(bits!=24&&bits!=32)) || (h[17]&0xc0) || !w || !height)return bad();
    if(w*height>100000000){error=QCoreApplication::translate("WorkshopUpload","Choose an image of at most 100 megapixels.");return {};}
    const int stride=bits/8;const qint64 total=w*height;
    QImage image(int(w),int(height),QImage::Format_RGB32);
    if(image.isNull()){error=QCoreApplication::translate("WorkshopUpload","Not enough memory for the image.");return {};}
    qint64 offset=18+h[0],n=0;
    while(n<total){
        qint64 count=total-n;bool run=false;
        if(rle){
            if(offset>=data.size())return bad();
            int packet=h[offset++];count=(packet&127)+1;run=(packet&128)!=0;
        }
        qint64 bytes=(run?1:count)*stride;
        if(count>total-n || offset+bytes>data.size())return bad();
        for(qint64 i=0;i<count;++i,++n){
            const auto src=h+offset+(run?0:i*stride);
            int x=int(n%w),y=int(n/w);
            auto row=reinterpret_cast<QRgb*>(image.scanLine((h[17]&32)?y:int(height)-1-y));
            row[(h[17]&16)?int(w)-1-x:x]=grey?qRgb(src[0],src[0],src[0]):qRgb(src[2],src[1],src[0]);
        }
        offset+=bytes;
    }
    return image;
}
static bool composeImage(QWidget *parent){
    auto tr=[](const char *text){return QCoreApplication::translate("WorkshopUpload",text);};
    static const QString group=QStringLiteral("WorkshopUploadImage");
    QJsonObject last;
    if(uploadSettings){
        uploadSettings->beginGroup(group);
        auto shown=uploadSettings->value("Visibility",2).toInt();
        last=QJsonObject{{"title",uploadSettings->value("Title").toString()},{"description",uploadSettings->value("Description").toString().trimmed()},
                         {"visibility",shown<0||shown>2?2:shown},{"tags",uploadSettings->value("Tags","SFM").toString()},
                         {"folder",uploadSettings->value("Folder").toString()}};
        uploadSettings->endGroup();
    }
    QDialog dlg(parent);dlg.setWindowTitle(tr("Publish Image to Steam"));
    dlg.setObjectName("QWorkshopUploadDialog");dlg.setMinimumSize(560,380);
    QVBoxLayout layout(&dlg);
    QFormLayout form;layout.addLayout(&form);
    QLineEdit file;file.setPlaceholderText(tr("PNG, JPEG or TGA image"));
    QPushButton pick(tr("..."));pick.setAutoDefault(false);pick.setFixedWidth(26);pick.setToolTip(tr("Choose Image"));
    auto fileRow=new QHBoxLayout;fileRow->addWidget(&file,1);fileRow->addWidget(&pick);form.addRow(tr("Image:"),fileRow);
    QLineEdit title(last.value("title").toString());form.addRow(tr("Title:"),&title);
    QPlainTextEdit desc;desc.setPlainText(last.value("description").toString());desc.setTabChangesFocus(true);
    desc.setMinimumHeight(120);desc.setMaximumHeight(240);form.addRow(tr("Description:"),&desc);
    QComboBox visibility;visibility.addItems({tr("Public"),tr("Friends Only"),tr("Private")});visibility.setMinimumWidth(130);
    visibility.setCurrentIndex(last.value("visibility").toInt(2));form.addRow(tr("Visibility:"),&visibility);
    // CQInspectorWorkshopFile s_WorkshopGames and s_ImageSubTypes, then a blank entry.
    static const QStringList games{"Team Fortress","Half-Life","Portal","Left 4 Dead","Dota","Counter-Strike","Day Of Defeat",
        "Ricochet","Alien Swarm","Blade Symphony","Dino D-Day","The Stanley Parable","Original IP"};
    static const QStringList imageTypes{"Poster","Wallpaper"};
    QComboBox game;game.addItems(games);game.addItem(QString());game.setCurrentIndex(games.size());game.setMinimumWidth(130);
    form.addRow(tr("Game:"),&game);
    QComboBox kind;kind.addItems(imageTypes);kind.addItem(QString());kind.setCurrentIndex(imageTypes.size());kind.setMinimumWidth(130);
    for(int i=0;i<imageTypes.size();++i)kind.setItemData(i,imageTypes[i],Qt::ToolTipRole);
    form.addRow(tr("Type:"),&kind);
    auto extra=last.value("tags").toString().split(',',Qt::SkipEmptyParts);
    for(auto &tag:extra)tag=tag.trimmed();
    for(int i=extra.size()-1;i>=0;--i)
        if(extra[i].isEmpty() || !extra[i].compare("SFM",Qt::CaseInsensitive) || !extra[i].compare("Image",Qt::CaseInsensitive))extra.removeAt(i);
    for(auto box:{&game,&kind}){
        for(int i=0;i<extra.size();++i){
            int found=box->findText(extra[i],Qt::MatchFixedString);
            if(found>=0 && found<box->count()-1){box->setCurrentIndex(found);extra.removeAt(i);break;}
        }
    }
    QLineEdit tags(extra.join(", "));tags.setPlaceholderText(tr("Other comma-separated tags"));form.addRow(tr("Tags:"),&tags);
    QLabel warning;warning.setTextFormat(Qt::PlainText);warning.setWordWrap(true);layout.addWidget(&warning);
    warning.setText(tr("Export a poster or image first, then choose it here. The preview is made from the image."));
    QCheckBox openPage(tr("Open in Browser after Upload"));
    if(uploadSettings)openPage.setChecked(uploadSettings->value(group+"/OpenInBrowserAfterUpload",false).toBool());
    QDialogButtonBox buttons(QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Cancel)->setMinimumWidth(100);
    auto review=buttons.addButton(tr("Publish Image..."),QDialogButtonBox::ActionRole);
    review->setMinimumWidth(100);review->setAutoDefault(true);review->setDefault(true);
    auto lower=new QHBoxLayout;lower->addWidget(&openPage);lower->addStretch(1);lower->addWidget(&buttons);layout.addLayout(lower);
    QObject::connect(&pick,&QPushButton::clicked,&dlg,[&]{
        auto start=file.text().trimmed().isEmpty()?last.value("folder").toString():QFileInfo(file.text().trimmed()).absolutePath();
        auto path=QFileDialog::getOpenFileName(&dlg,tr("Choose Image"),start,tr("Images (*.png *.jpg *.jpeg *.tga)"));
        if(!path.isEmpty())file.setText(QDir::toNativeSeparators(path));
    });
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
    QObject::connect(review,&QPushButton::clicked,&dlg,[&]{
        auto heading=title.text().trimmed(),body=desc.toPlainText().trimmed();
        if(heading.isEmpty()){warning.setText(tr("You must specify a title."));title.setFocus();return;}
        if(body.isEmpty()){warning.setText(tr("You must specify a description."));desc.setFocus();return;}
        auto source=QDir::fromNativeSeparators(file.text().trimmed());
        if(source.isEmpty()){warning.setText(tr("You must specify a file to publish."));return;}
        if(!QFileInfo(source).isFile()){warning.setText(tr("File does not exist: %1").arg(QDir::toNativeSeparators(source)));return;}
        QStringList labels{"SFM","Image"};
        for(auto tag:QStringList{game.currentText(),kind.currentText()}+tags.text().split(',',Qt::SkipEmptyParts)){
            tag=tag.trimmed();if(!tag.isEmpty() && !labels.contains(tag,Qt::CaseInsensitive))labels<<tag;
        }
        if(heading.toUtf8().size()>128 || body.toUtf8().size()>7999 || labels.join(',').toUtf8().size()>1024){
            warning.setText(tr("UTF-8 limits are 128 bytes for the title, 7,999 for the description and 1,024 for tags."));return;
        }
        if(uploadSettings){
            uploadSettings->beginGroup(group);
            uploadSettings->setValue("Title",heading);uploadSettings->setValue("Description",body);
            uploadSettings->setValue("Visibility",visibility.currentIndex());
            uploadSettings->setValue("OpenInBrowserAfterUpload",openPage.isChecked());
            uploadSettings->setValue("Tags",labels.join(','));
            uploadSettings->setValue("Folder",QFileInfo(source).absolutePath());
            uploadSettings->endGroup();
        }
        QTemporaryDir temp;if(!temp.isValid()){warning.setText(temp.errorString());return;}
        // Upload a private copy so the picture cannot change during the transfer.
        // PNG and JPEG go as they are; anything else (TGA) becomes a JPEG, as in retail.
        QFile in(source);QByteArray magic;
        if(in.open(QFile::ReadOnly)){magic=in.read(8);in.close();}
        bool png=magic=="\x89PNG\r\n\x1a\n",jpeg=magic.startsWith("\xff\xd8\xff");
        auto art=temp.filePath(png?"image.png":"image.jpg");
        if(png || jpeg){
            if(!QFile::copy(source,art)){warning.setText(tr("Unable to read file '%1'.").arg(QDir::toNativeSeparators(source)));return;}
        }else{
            QImage picture;QString error;
            if(!QFileInfo(source).suffix().compare("tga",Qt::CaseInsensitive))picture=readTarga(source,error);
            else{
                QImageReader reader(source);auto size=reader.size();
                if(size.isValid() && qint64(size.width())*size.height()>100000000){warning.setText(tr("Choose an image of at most 100 megapixels."));return;}
                picture=reader.read();
                if(picture.isNull())error=reader.errorString();
            }
            if(picture.isNull()){
                warning.setText(tr("Unable to read image '%1': %2").arg(QDir::toNativeSeparators(source),error));return;
            }
            if(!picture.convertToFormat(QImage::Format_RGB32).save(art,"JPEG",95)){
                warning.setText(tr("Unable to write converted image '%1'.").arg(QDir::toNativeSeparators(art)));return;
            }
        }
        auto jpg=temp.filePath("preview.jpg");
        QImage image;auto problem=previewFile(art,jpg,image);
        if(!problem.isEmpty()){warning.setText(problem);return;}
        QDialog check(&dlg);check.setWindowTitle(tr("Review Workshop Upload"));
        QVBoxLayout contents(&check);
        QLabel thumb;thumb.setPixmap(QPixmap::fromImage(image.scaled(320,175,Qt::KeepAspectRatio,Qt::SmoothTransformation)));
        thumb.setAlignment(Qt::AlignCenter);contents.addWidget(&thumb);
        QPlainTextEdit details;details.setReadOnly(true);
        details.setPlainText(heading+"\n"+visibility.currentText()+"\n"+labels.join(", ")+"\n\n"+body+"\n\n"+
            QDir::toNativeSeparators(source)+"\n"+QLocale().formattedDataSize(QFileInfo(art).size()));
        contents.addWidget(&details,1);
        QDialogButtonBox choices(QDialogButtonBox::Cancel);
        auto send=choices.addButton(tr("Publish..."),QDialogButtonBox::ActionRole);
        contents.addWidget(&choices);
        QObject::connect(send,&QPushButton::clicked,&check,&QDialog::accept);
        QObject::connect(&choices,&QDialogButtonBox::rejected,&check,&QDialog::reject);
        check.resize(560,470);
        if(check.exec()!=QDialog::Accepted)return;
        auto user=requestWorkshop(&dlg);auto account=user.value("account").toString();
        if(!account.toUInt()){warning.setText(user.value("error").toString(tr("Steam account unavailable.")));return;}
        QMessageBox confirm(QMessageBox::Question,tr("Steam Workshop"),tr("Publish this image to Steam?"),QMessageBox::Yes|QMessageBox::Cancel,&dlg);
        confirm.setTextFormat(Qt::PlainText);confirm.setDefaultButton(QMessageBox::Cancel);
        confirm.setInformativeText(tr("%1 (%2)\n%3\n%4").arg(user.value("persona").toString(),account,heading,visibility.currentText()));
        if(confirm.exec()!=QMessageBox::Yes)return;
        QJsonObject job{{"account",account},{"title",heading},{"description",body},{"id",QString()},{"visibility",visibility.currentIndex()},
                        {"category","images"},{"art",true},{"tags",QJsonArray::fromStringList(labels)},{"zip",art},{"preview",jpg},{"changes",QString()}};
        QSaveFile manifest(temp.filePath("item.json"));auto data=QJsonDocument(job).toJson();
        if(!manifest.open(QFile::WriteOnly) || manifest.write(data)!=data.size() || !manifest.commit()){warning.setText(manifest.errorString());return;}
        auto result=requestWorkshop(&dlg,manifest.fileName(),"publish "+account+" new");
        auto published=result.value("id").toString();
        if(!result.value("ok").toBool() || !published.toULongLong()){
            warning.setText(result.value("error").toString(tr("Steam did not confirm the upload.")));return;
        }
        if(result.value("legal").toBool())QMessageBox::information(&dlg,tr("Steam Workshop"),tr("Steam requires your review of the Workshop agreement. Open the item page to continue."));
        if(openPage.isChecked())visit(&dlg,link(published));
        else QMessageBox::information(&dlg,tr("Steam Workshop"),tr("Steam confirmed item %1.").arg(published));
        dlg.accept();
    });
    dlg.resize(600,470);
    return dlg.exec()==QDialog::Accepted;
}
