// Shot List dialogs (retail CQShotListEditDialog and CQExportShotListDialog in dialogs_qt).
// Reads the film-track shots, creates or repairs each shot's "info" element, and edits
// attributes in place as a single "Change Attribute" undo step. Time columns use the
// DmeTimeFrame movie and child-media coordinates; DmeTime ticks are 1/10000 second.
#include <QTableWidget>
#include <QHeaderView>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QFont>
#include <QPointer>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>

struct ShotListRow {
    int id=-1,camera=-1,info=-1;
    qint64 start=0,end=0,duration=0,mediaStart=0,mediaEnd=0;
    QString guid;
    QColor color;
    QString name,text,description,status,work;
    bool done=false;
    float estimate=0,actual=0,shutter=0,dof=0,blur=0;
};
QPointer<QDialog> shotEditDialog,shotExportDialog;
QPointer<QTableWidget> shotEditTable,shotExportTable;
QPointer<QLabel> shotEditLabel,shotExportLabel;

static int shotPictureTrack(const dmx::Document &src,int group){
    int track=-1;
    for(int id:src[group].refs("tracks"))if(id>=0 && src.num(id,"clipType")==3){if(track>=0)return -2;track=id;}
    return track;
}
static QString formatShotTime(qint64 tms,double fps){
    return TimeDisplay::format(tms,fps,TimeDisplay::globalMode,true);
}
static QString shotString(const dmx::Document &src,int id,const char *field){
    auto v=src[id].str(field);
    return v.empty()?QString():QString::fromUtf8(v.data(),int(v.size()));
}
static bool parseShotList(const QByteArray &data,QVector<ShotListRow> &rows,QString *err){
    rows.clear();
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        int film=src[0].ref("activeClip");
        if(film<0){*err=tr("The session has no active clip.");return false;}
        int group=src[film].ref("subClipTrackGroup");
        if(group<0){*err=tr("The session has no track group.");return false;}
        int track=shotPictureTrack(src,group);
        if(track==-2){*err=tr("The movie has multiple picture tracks.");return false;}
        if(track<0){*err=tr("The movie has no picture track.");return false;}
        const int movieFrame=src[film].ref("timeFrame");
        auto movieField=[&](const char *key,double fallback){return movieFrame<0?fallback:src.num(movieFrame,key,fallback);};
        double speed=movieField("scale",1),origin=movieField("start",0),offset=movieField("offset",0);
        double length=movieField("duration",INT_MAX);
        auto ticks=[](double value){
            if(!qIsFinite(value) || qAbs(value)>double(INT_MAX)+1)throw std::runtime_error("Invalid shot time.");
            return qRound64(value);
        };
        if(!(speed>0) || !qIsFinite(speed) || !(length>=0))throw std::runtime_error("Invalid movie time frame.");
        auto global=[&](double t){return ticks(origin+qBound(0.,double(ticks(t/speed))-offset,length));};
        for(int id:src[track].refs("children")){
            if(id<0)continue;
            if(src[id].type!="DmeFilmClip"){*err=tr("Unsupported item on the film track.");return false;}
            ShotListRow r;r.id=id;r.guid=clipGuid(src[id].guid.data());
            if(auto color=src[id].find("color");color && color->kind==8){
                quint32 rgba=quint32(qint32(src.number(*color)));
                r.color=QColor(rgba&255,(rgba>>8)&255,(rgba>>16)&255,rgba>>24);
            }
            r.name=QString::fromUtf8(src[id].name.data(),int(src[id].name.size()));
            int tf=src[id].ref("timeFrame");
            if(tf>=0 && src[tf].type=="DmeTimeFrame"){
                double begin=src.num(tf,"start"),duration=src.num(tf,"duration");
                double localOffset=src.num(tf,"offset"),scale=src.num(tf,"scale",1);
                r.start=global(begin);r.end=global(begin+duration);r.duration=ticks(duration/speed);
                r.mediaStart=ticks(localOffset*scale);r.mediaEnd=ticks((localOffset+duration)*scale);
            }
            int cam=src[id].ref("camera");r.camera=cam;
            if(cam>=0){
                r.shutter=float(src.num(cam,"shutterSpeed",208)/10000.);
                r.dof=float(src.num(cam,"depthOfFieldQuality"));
                r.blur=float(src.num(cam,"motionBlurQuality"));
            }
            r.text=shotString(src,id,"text");
            int info=src[id].ref("info");r.info=info;
            if(info>=0){
                r.done=src[info].find("done")?src.num(info,"done")!=0:
                    shotString(src,info,"status").contains("complete",Qt::CaseInsensitive);
                r.description=shotString(src,info,"description");
                r.status=shotString(src,info,"status");
                r.work=shotString(src,info,"work needed");
                r.estimate=float(src.num(info,"estimateInDays"));
                r.actual=float(src.num(info,"actualInDays"));
            }
            rows<<r;
        }
        return true;
    }catch(const std::exception &ex){*err=QString::fromLocal8Bit(ex.what());return false;}
}
static void shotStatusFor(QTableWidget *table,QLabel *label){
    int rows=table->rowCount(),done=0;float est=0,act=0;
    for(int i=0;i<rows;++i){
        if(table->item(i,0) && table->item(i,0)->checkState()==Qt::Checked){done++;continue;}
        if(table->item(i,10))est+=table->item(i,10)->text().toFloat();
        if(table->item(i,11))act+=table->item(i,11)->text().toFloat();
    }
    float pct=rows>0?float(done)/rows*100.f:0.f;
    label->setText(tr("(%1%) - Status: Total %2 shots - Done: %3 In Progress: %4 - Estimated days: %5 Worked on: %6 Remaining work: %7")
        .arg(pct,0,'f',1).arg(rows).arg(done).arg(rows-done).arg(est).arg(act).arg(est-act));
}
static constexpr const char *shotColumns[13]={"","Shot Name","Description","Artist","Status","Duration","Global Start","Global End","Shot Start","Shot End","Anim Est (days)","Anim Actual","Work Needed"};
void saveShotSettings(const QString &obj,QTableWidget *table,QDialog *dlg,int cols){
    settings.beginGroup(obj);
    settings.setValue("geometry",dlg->saveGeometry());
    settings.setValue(QString("tableheader_%1").arg(cols),table->horizontalHeader()->saveState());
    settings.endGroup();
}
void restoreShotSettings(const QString &obj,QTableWidget *table,QDialog *dlg,int cols){
    settings.beginGroup(obj);
    dlg->restoreGeometry(settings.value("geometry").toByteArray());
    table->horizontalHeader()->restoreState(settings.value(QString("tableheader_%1").arg(cols)).toByteArray());
    settings.endGroup();
}
// Materialize missing metadata on the first edit, not when viewing or exporting.
static void writeShotValue(SessionFile::DmxWriter &out,const dmx::Document &src,int shot,
                           int col,const QString &text,bool checked){
    using namespace SessionFile;
    if(text.contains(QChar(0)))throw std::runtime_error("Invalid text.");
    if(col==1){
        if(text.trimmed().isEmpty())throw std::runtime_error("Enter a shot name.");
        out.rename(shot,text.toUtf8());return;
    }
    if(col==3){out.replaceField(src,shot,"text",5,out.text(text.toUtf8()));return;}
    auto numeric=[&]{
        bool ok=false;double value=text.toDouble(&ok);
        if(!ok || !qIsFinite(value) || value<0 || value>INT_MAX)throw std::runtime_error("Enter a non-negative number.");
        return value;
    };
    if(col>=5 && col<=7){
        int camera=src[shot].ref("camera");
        if(camera<0)throw std::runtime_error("The shot has no camera.");
        double value=numeric();
        if(col==5){
            if(value>INT_MAX/10000.)throw std::runtime_error("Shutter time is too large.");
            out.replaceField(src,camera,"shutterSpeed",7,word(qRound(value*10000.)));
        }else{
            if(std::floor(value)!=value)throw std::runtime_error("Quality must be a whole number.");
            out.replaceField(src,camera,col==6?"depthOfFieldQuality":"motionBlurQuality",2,word(int(value)));
        }
        return;
    }
    int info=src[shot].ref("info");
    bool fresh=info<0;
    if(fresh){
        if(auto attr=src[shot].find("info");attr && !attr->strings.empty())
            throw std::runtime_error("Cannot replace external shot metadata.");
        info=out.add("DmElement","info");out.replaceField(src,shot,"info",1,word(info));
    }
    auto field=[&](int index,const char *key,int kind,const QByteArray &value){
        if(fresh || !src[info].find(key))out.set(info,key,kind,value);
        else if(col==index)out.replaceField(src,info,key,kind,value);
    };
    bool legacy=!fresh && shotString(src,info,"status").contains("complete",Qt::CaseInsensitive);
    field(0,"done",4,flag(col==0?checked:legacy));
    field(2,"description",5,out.text(col==2?text.toUtf8():QByteArray()));
    field(4,"status",5,out.text(col==4?text.toUtf8():QByteArray()));
    field(12,"work needed",5,out.text(col==12?text.toUtf8():QByteArray()));
    field(10,"estimateInDays",3,real(col==10?float(numeric()):0.f));
    field(11,"actualInDays",3,real(col==11?float(numeric()):0.f));
}
void fillShotEdit(const QVector<ShotListRow> &rows){
    if(!shotEditDialog)buildShotEditDialog();
    auto *table=shotEditTable.data();
    table->blockSignals(true);
    table->setRowCount(rows.size());
    for(int i=0;i<rows.size();++i){
        const auto &r=rows[i];
        auto *done=new QTableWidgetItem;
        done->setFlags(Qt::ItemIsUserCheckable|Qt::ItemIsEnabled);
        done->setCheckState(r.done?Qt::Checked:Qt::Unchecked);
        done->setSizeHint(QSize(10,10));
        table->setItem(i,0,done);
        table->setItem(i,1,new QTableWidgetItem(r.name));
        table->setItem(i,2,new QTableWidgetItem(r.description));
        table->setItem(i,3,new QTableWidgetItem(r.text));
        table->setItem(i,4,new QTableWidgetItem(r.status));
        table->setItem(i,5,new QTableWidgetItem(QString::number(r.shutter)));
        // CreateAttributeItem_108b30 stores AT_INT qualities as EditRole ints,
        // so the cells edit with a spin box. Shutter stays text: a default
        // double spin box would round seconds to two decimals.
        for(int c:{6,7}){
            auto *quality=new QTableWidgetItem;
            quality->setData(Qt::EditRole,int(c==6?r.dof:r.blur));
            table->setItem(i,c,quality);
        }
        table->setItem(i,8,new QTableWidgetItem(r.work));
        done->setData(Qt::UserRole,r.guid);
        if(r.camera<0)for(int c=5;c<=7;++c){table->item(i,c)->setText({});table->item(i,c)->setFlags(Qt::NoItemFlags);}
        else table->item(i,5)->setToolTip(tr("Shutter time in seconds"));
    }
    table->blockSignals(false);
    shotEditLabel->setText(tr("Total %1 shots.").arg(rows.size()));
}
void fillShotExport(const QVector<ShotListRow> &rows){
    if(!shotExportDialog)buildShotExportDialog();
    auto *table=shotExportTable.data();
    table->blockSignals(true);
    table->setRowCount(rows.size());
    for(int i=0;i<rows.size();++i){
        const auto &r=rows[i];
        auto *done=new QTableWidgetItem;
        done->setFlags(Qt::ItemIsUserCheckable|Qt::ItemIsEnabled);
        done->setCheckState(r.done?Qt::Checked:Qt::Unchecked);
        done->setSizeHint(QSize(10,10));
        table->setItem(i,0,done);
        table->setItem(i,1,new QTableWidgetItem(r.name));
        table->setItem(i,2,new QTableWidgetItem(r.description));
        table->setItem(i,3,new QTableWidgetItem(r.text));
        table->setItem(i,4,new QTableWidgetItem(r.status));
        const qint64 ticks[]={r.duration,r.start,r.end,r.mediaStart,r.mediaEnd};
        for(int j=0;j<5;++j){
            auto cell=new QTableWidgetItem(formatShotTime(ticks[j],s.fps));
            cell->setData(Qt::UserRole,ticks[j]);
            table->setItem(i,5+j,cell);
        }
        // CreateAttributeItem_ef360 stores the AT_FLOAT day counts in EditRole,
        // giving the retail numeric spin box editor.
        for(int c:{10,11}){
            auto *days=new QTableWidgetItem;
            days->setData(Qt::EditRole,QString::number(c==10?r.estimate:r.actual).toDouble());
            table->setItem(i,c,days);
        }
        table->setItem(i,12,new QTableWidgetItem(r.work));
        done->setData(Qt::UserRole,r.guid);
        for(int c=1;c<13;++c){
            auto cell=table->item(i,c);
            cell->setForeground(r.done?QColor(138,149,186):QColor(182,182,182));
            if(c>=5 && c<=9)cell->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
        }
        if(r.color.isValid() && r.color.alpha())table->item(i,3)->setBackground(r.color);
    }
    table->blockSignals(false);
    shotStatusFor(table,shotExportLabel.data());
}
QString changeShotCell(QTableWidget *table,int row,int col,bool exporting){
    using namespace SessionFile;
    if(movie || openRequested)return tr("The session is busy.");
    if(!table || row<0 || !table->item(row,0) || !table->item(row,col))return {};
    if(exporting && col>=5 && col<=9)return {};
    int count=0;QMap<int,int> copies;
    QByteArray before,after;
    auto error=renderBase(after,nullptr,copies);
    if(!error.isEmpty())return error;
    try{
        dmx::Document src(dmx::Bytes(after.begin(),after.end()));
        int film=src[0].ref("activeClip"),group=src[film].ref("subClipTrackGroup");
        int track=shotPictureTrack(src,group);
        if(track<0)return tr("The movie has no picture track.");
        auto guid=table->item(row,0)->data(Qt::UserRole).toString();
        int shot=Transfer::find(src,guid);
        const auto &children=src[track].refs("children");
        if(shot<0 || src[shot].type!="DmeFilmClip" || std::count(children.begin(),children.end(),shot)!=1)
            return tr("The shot list has changed. Click Refresh.");
        DmxWriter out;out.import(src,after);
        writeShotValue(out,src,shot,!exporting && col==8?12:col,table->item(row,col)->text(),
                       table->item(row,0)->checkState()==Qt::Checked);
        before=after;after=out.encode();
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
    if(before==after)return {};
    error=encodeOverrides(before,count,copies);
    if(!error.isEmpty())return error;
    error=encodeOverrides(after,count,copies);
    if(!error.isEmpty())return error;
    ClipHistory::Change step;step.label=tr("Change Attribute"); // shotlistcell.cpp:23
    step.from.frame=s.frame;step.from.selection=step.to.selection=s.uid(s.shotId);
    if(cleanProject())step.from.generation=ClipHistory::journal.generation;
    return finishStructure(step,before,after,s.frame);
}
void shotSeek(QTableWidget *table,int row){
    if(!table || !table->item(row,0))return;
    auto guid=table->item(row,0)->data(Qt::UserRole).toString();
    for(const auto &clip:s.clips)if(!clip.lane && clip.id==guid){
        seek(qBound(0,clip.begin,s.count-1));return;
    }
}
QString refreshShotList(bool exportView){
    if(movie||openRequested)return tr("The session is busy.");
    QByteArray bytes;QMap<int,int> copies;
    auto error=renderBase(bytes,nullptr,copies);
    if(!error.isEmpty())return error;
    QVector<ShotListRow> rows;
    if(!parseShotList(bytes,rows,&error))return error;
    if(exportView)fillShotExport(rows);else fillShotEdit(rows);
    return {};
}
void bindShotList(QDialog *dlg,QTableWidget *table,bool exporting){
    auto save=[this,dlg,table,exporting]{saveShotSettings(dlg->objectName(),table,dlg,exporting?14:17);};
    dlg->addAction(undoClipAction);dlg->addAction(redoClipAction);
    connect(dlg,&QDialog::finished,this,save);
    connect(table,&QTableWidget::cellChanged,this,[this,table,dlg,exporting](int r,int c){
        auto error=changeShotCell(table,r,c,exporting);
        if(error.isEmpty()){
            if(exporting && (c==0 || c==10 || c==11))
                shotStatusFor(table,shotExportLabel.data());
            return;
        }
        QMessageBox::warning(dlg,tr("Shot List"),error);
        QTimer::singleShot(0,this,[this,exporting]{refreshShotList(exporting);});
    });
    connect(table->verticalHeader(),&QHeaderView::sectionClicked,this,[this,table](int r){shotSeek(table,r);});
}
void captureShotLists(){
    auto &j=ClipHistory::journal;
    j.shotLists=0;
    for(int i=0;i<2;++i){
        auto dlg=i?shotExportDialog:shotEditDialog;
        auto table=i?shotExportTable:shotEditTable;
        if(!dlg || !table || !dlg->isVisible())continue;
        j.shotLists|=1<<i;
        saveShotSettings(dlg->objectName(),table,dlg,i?14:17);
        j.shotScroll[i]=QPoint(table->horizontalScrollBar()->value(),table->verticalScrollBar()->value());
    }
}
void resumeShotLists(){
    auto &j=ClipHistory::journal;
    const int mask=j.shotLists;j.shotLists=0;
    for(int i=0;i<2;++i)if(mask&(1<<i)){
        auto error=refreshShotList(i!=0);
        if(!error.isEmpty()){statusBar()->showMessage(error,6000);continue;}
        auto dlg=i?shotExportDialog:shotEditDialog;
        auto table=i?shotExportTable:shotEditTable;
        dlg->setAttribute(Qt::WA_ShowWithoutActivating);dlg->show();
        dlg->setAttribute(Qt::WA_ShowWithoutActivating,false);
        table->horizontalScrollBar()->setValue(j.shotScroll[i].x());
        table->verticalScrollBar()->setValue(j.shotScroll[i].y());
    }
}
void setShotNumberDelegate(QTableWidget *table){
    // The default factory's QDoubleSpinBox keeps two decimals, which would
    // round day counts such as 0.125 on a no-op edit; widen it, refuse
    // negatives, and skip writing a value the user left unchanged.
    struct ShotNumberDelegate final:QStyledItemDelegate {
        using QStyledItemDelegate::QStyledItemDelegate;
        QWidget *createEditor(QWidget *owner,const QStyleOptionViewItem &option,const QModelIndex &index)const override{
            QWidget *editor=QStyledItemDelegate::createEditor(owner,option,index);
            if(auto *spin=qobject_cast<QDoubleSpinBox*>(editor)){spin->setDecimals(6);spin->setMinimum(0);}
            else if(auto *spin=qobject_cast<QSpinBox*>(editor))spin->setMinimum(0);
            return editor;
        }
        void setModelData(QWidget *editor,QAbstractItemModel *model,const QModelIndex &index)const override{
            if(auto *spin=qobject_cast<QDoubleSpinBox*>(editor)){
                double old=index.data(Qt::EditRole).toDouble();
                if(spin->value()==QString::number(old,'f',spin->decimals()).toDouble())return;
            }
            QStyledItemDelegate::setModelData(editor,model,index);
        }
    };
    table->setItemDelegate(new ShotNumberDelegate(table));
}
void buildShotEditDialog(){
    auto *dlg=new QDialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::WindowMinimizeButtonHint|Qt::CustomizeWindowHint|Qt::WindowCloseButtonHint);
    dlg->setWindowTitle(tr("Edit Shot List"));
    dlg->setObjectName("ShotListEditWindow");
    auto *layout=new QGridLayout(dlg);
    layout->setColumnMinimumWidth(0,300);
    auto *label=new QLabel(tr("Status"),dlg);
    label->setObjectName("StatusLabel");
    QFont f=label->font();f.setPixelSize(12);f.setWeight(QFont::Bold);
    label->setFont(f);
    layout->addWidget(label,1,0);
    auto *table=new QTableWidget(dlg);
    table->setFocusPolicy(Qt::NoFocus);
    table->setColumnCount(9);
    table->verticalHeader()->setDefaultSectionSize(20);
    static const char *headers[9]={"","Shot Name","Description","Artist","Status","Shutter Speed","Depth of Field","Motion Blur","Work Needed"};
    for(int c=0;c<9;++c)table->setHorizontalHeaderItem(c,new QTableWidgetItem(tr(headers[c])));
    table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Fixed);
    table->setColumnWidth(0,26);
    table->setColumnWidth(5,85);table->setColumnWidth(7,85);
    table->horizontalHeader()->setSectionResizeMode(8,QHeaderView::Stretch);
    table->setMinimumSize(700,400);
    layout->addWidget(table,2,0);
    auto *box=new QDialogButtonBox(Qt::Horizontal,dlg);
    auto *refresh=new QPushButton(tr("Refresh"),box);refresh->setAutoDefault(false);
    box->addButton(refresh,QDialogButtonBox::ActionRole);
    layout->addWidget(box,3,0);
    connect(refresh,&QPushButton::clicked,this,[this]{
        QString error=refreshShotList(false);
        if(!error.isEmpty())QMessageBox::critical(shotEditDialog.data(),tr("Shot List"),error);
    });
    setShotNumberDelegate(table);
    bindShotList(dlg,table,false);
    shotEditDialog=dlg;shotEditTable=table;shotEditLabel=label;
    restoreShotSettings("ShotListEditWindow",table,dlg,17);
}
void buildShotExportDialog(){
    auto *dlg=new QDialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::WindowMinimizeButtonHint|Qt::CustomizeWindowHint|Qt::WindowCloseButtonHint);
    dlg->setWindowTitle(tr("Export Shot List"));
    dlg->setObjectName("ExportShotListWindow");
    auto *layout=new QGridLayout(dlg);
    layout->setColumnMinimumWidth(0,300);
    auto *label=new QLabel(tr("Status"),dlg);
    label->setObjectName("StatusLabel");
    QFont f=label->font();f.setPixelSize(12);f.setWeight(QFont::Bold);
    label->setFont(f);
    layout->addWidget(label,1,0);
    auto *table=new QTableWidget(dlg);
    table->setFocusPolicy(Qt::NoFocus);
    table->setColumnCount(13);
    table->verticalHeader()->setDefaultSectionSize(20);
    for(int c=0;c<13;++c)table->setHorizontalHeaderItem(c,new QTableWidgetItem(tr(shotColumns[c])));
    table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Fixed);
    table->setColumnWidth(0,26);
    table->setColumnWidth(5,100);table->setColumnWidth(6,100);table->setColumnWidth(7,70);
    table->setColumnWidth(8,100);table->setColumnWidth(9,100);
    table->horizontalHeader()->setSectionResizeMode(10,QHeaderView::Fixed);
    table->setColumnWidth(10,100);
    table->horizontalHeader()->setSectionResizeMode(11,QHeaderView::Fixed);
    table->setColumnWidth(11,90);
    table->horizontalHeader()->setSectionResizeMode(12,QHeaderView::Stretch);
    table->setMinimumSize(700,400);
    layout->addWidget(table,2,0);
    auto *box=new QDialogButtonBox(Qt::Horizontal,dlg);
    auto *refresh=new QPushButton(tr("Refresh"),box);refresh->setAutoDefault(false);
    auto *csv=new QPushButton(tr("Export CSV"),box);csv->setAutoDefault(false);
    box->addButton(refresh,QDialogButtonBox::ActionRole);
    box->addButton(csv,QDialogButtonBox::ActionRole);
    layout->addWidget(box,3,0);
    connect(refresh,&QPushButton::clicked,this,[this]{
        QString error=refreshShotList(true);
        if(!error.isEmpty())QMessageBox::critical(shotExportDialog.data(),tr("Shot List"),error);
    });
    connect(csv,&QPushButton::clicked,this,[this]{exportShotCsv();});
    setShotNumberDelegate(table);
    bindShotList(dlg,table,true);
    shotExportDialog=dlg;shotExportTable=table;shotExportLabel=label;
    restoreShotSettings("ExportShotListWindow",table,dlg,14);
}
static QByteArray shotCsv(QTableWidget *table){
    QByteArray csv;
    for(int r=-1;r<table->rowCount();++r){
        for(int c=0;c<13;++c){
            if(c)csv+=',';
            auto item=r<0?nullptr:table->item(r,c);
            QString text=r<0?QString::fromLatin1(shotColumns[c]):!item?QString():
                c==0?(item->checkState()==Qt::Checked?"1":"0"):item->text();
            csv+='"';csv+=text.replace("\"","\"\"").toUtf8();csv+='"';
        }
        csv+="\r\n";
    }
    return csv;
}
void exportShotCsv(){
    auto *table=shotExportTable.data();
    if(!table)return;
    QString name=editorFilePicker(shotExportDialog.data(),settings,tr("Export Shot List as CSV"),
        "ExportShotListAsCSV.csv",true,"ExportShotListAsCSV",tr("CSV (*.csv);;All Files (*.*)"),"csv");
    if(name.isEmpty())return;
    QSaveFile file(name);
    auto csv=shotCsv(table);
    if(!file.open(QIODevice::WriteOnly) || file.write(csv)!=csv.size() || !file.commit())
        QMessageBox::warning(shotExportDialog.data(),tr("Export Shot List"),file.errorString());
}
void editShotList(){
    if(s.count<1){QMessageBox::information(this,tr("Shot List"),tr("Open a session first."));return;}
    if(!shotEditDialog)buildShotEditDialog();
    saveShotSettings("ShotListEditWindow",shotEditTable.data(),shotEditDialog.data(),17);
    QString error=refreshShotList(false);
    if(!error.isEmpty()){QMessageBox::critical(this,tr("Shot List"),error);return;}
    shotEditDialog->show();shotEditDialog->raise();
}
void exportShotList(){
    if(s.count<1){QMessageBox::information(this,tr("Shot List"),tr("Open a session first."));return;}
    if(!shotExportDialog)buildShotExportDialog();
    saveShotSettings("ExportShotListWindow",shotExportTable.data(),shotExportDialog.data(),14);
    QString error=refreshShotList(true);
    if(!error.isEmpty()){QMessageBox::critical(this,tr("Shot List"),error);return;}
    shotExportDialog->show();shotExportDialog->raise();
}
