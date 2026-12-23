// File > Import / Export settings submenus (retail CQSFMController::ExportSettings_9f240,
// ImportSettings_9e4b0 and CMovieDoc::ImportRenderSettings / ImportMovieSettings).
// The export file is an sfm_settings DMX whose node 0 is the settings element, rebuilt
// byte-for-byte with its original name, type and guid so a re-import keeps the identity.
// Imported elements instead get new guids so the old and new trees stay distinct.
#include <QFileDialog>
#include <QFile>
#include <QTemporaryFile>
#include <QFileInfo>
#include <QMessageBox>
#include <functional>

static QByteArray dmxSettings(const dmx::Document &src,const QByteArray &data,int target){
    using namespace SessionFile;
    const int count=int(src.nodes.size());
    QVector<char> keep(count,0);
    QVector<int> order;order.reserve(count);order.append(target);keep[target]=1;
    for(int head=0;head<order.size();++head)
        for(const auto &a:src[order[head]].attrs)
            if(a.kind==1 || a.kind==15)
                for(int r:a.refs)if(r>0 && r<count && !keep[r]){keep[r]=1;order.append(r);}
    QVector<int> map(count,-1);
    for(int i=0;i<order.size();++i)map[order[i]]=i;
    const int start=int(src.header.size())+1;
    int original=0;std::memcpy(&original,data.constData()+start,4);
    std::vector<const char *> symbols(original);
    const char *cursor=data.constData()+start+4;
    for(int i=0;i<original;++i){symbols[i]=cursor;cursor+=int(strlen(cursor))+1;}
    QMap<QString,int> lookup;
    for(int i=0;i<original;++i)if(!lookup.contains(symbols[i]))lookup.insert(symbols[i],i);
    QVector<int> remap(original,-1);
    QByteArray names;
    int symbolCount=0;
    auto symbol=[&](const char *str)->QByteArray{
        const int old=lookup.value(str);
        if(remap[old]<0){remap[old]=symbolCount++;names+=str;names+='\0';}
        return word(remap[old]);
    };
    QByteArray bodies;
    for(int id:order){
        const auto &e=src[id];
        bodies+=symbol(e.type.data())+symbol(e.name.data())+QByteArray(e.guid.data(),int(e.guid.size()));
        bodies+=word(int(e.attrs.size()));
        for(size_t i=0;i<e.attrs.size();++i){
            const auto &a=e.attrs[i];
            bodies+=symbol(a.name.data())+char(a.kind);
            if(a.kind>14)bodies+=word(int(a.count));
            int len=int(e.end-a.data);
            if(i+1<e.attrs.size()){
                const auto &next=e.attrs[i+1];
                len=int(next.data-a.data)-5-(next.kind>14?4:0);
            }
            if(a.base()==1){
                const char *raw=data.constData()+a.data;
                QByteArray value;
                for(size_t r=0;r<a.count;++r){
                    int ref;std::memcpy(&ref,raw,4);raw+=4;
                    if(ref==-2){value+=word(ref)+QByteArray(raw,int(strlen(raw))+1);raw+=int(strlen(raw))+1;}
                    else value+=word(map.at(ref));
                }
                bodies+=value;
            }else if(a.kind==5){
                const char *raw=data.constData()+a.data;
                for(size_t r=0;r<a.count;++r){
                    int old;std::memcpy(&old,raw,4);raw+=4;
                    bodies+=symbol(symbols[old]);
                }
            }else bodies+=data.mid(int(a.data),len);
        }
    }
    QByteArray out("<!-- dmx encoding binary 5 format sfm_settings -->\n");out+='\0';
    return out+word(symbolCount)+names+word(int(order.size()))+bodies;
}
void exportSettings(bool movie){
    // Retail DOC_SLOT(OnExportRenderSettings/OnExportMovieSettings): the action stays enabled.
    if(s.count<1){QMessageBox::critical(this,tr("No Document available"),tr("You can not export settings without a document."));return;}
    const QString name=movie?tr("Movie Settings"):tr("Render Settings");
    // Retail holds a busy cursor around SaveToFile and restores it before any error box.
    struct Busy{
        bool on=false;
        void start(){if(!on){QApplication::setOverrideCursor(Qt::BusyCursor);on=true;}}
        void stop(){if(on){QApplication::restoreOverrideCursor();on=false;}}
        ~Busy(){stop();}
    } busy;
    auto notSaved=[&](const QString &detail){busy.stop();QMessageBox::critical(this,tr("%1 were not saved").arg(name),detail);};
    // exportsettings_9f240.cpp:20-22 passes no file name and no directory:
    // the dialog opens in its restored folder with nothing pre-filled.
    QString path=editorFilePicker(this,settings,tr("Export %1").arg(name),QString(),true,name,tr("DMX (*.dmx);;All Files (*.*)"),"dmx");
    if(path.isEmpty())return;
    path=QFileInfo(path).absoluteFilePath();
    if(!path.endsWith(".dmx",Qt::CaseInsensitive))path+=".dmx";
    if(!forceWritable(path)){
        notSaved(tr("%1 were not saved because the file exists and was read-only and the file is not writable now.").arg(name));
        return;
    }
    using namespace SessionFile;
    busy.start();
    QByteArray bytes;QMap<int,int> copies;
    QString error=renderBase(bytes,nullptr,copies);
    if(!error.isEmpty()){busy.stop();QMessageBox::warning(this,tr("Export"),error);return;}
    QByteArray file;
    try{
        dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
        const int settingsId=src[0].ref("settings");
        const int target=settingsId<=0?-1:src[settingsId].ref(movie?"movieSettings":"renderSettings");
        if(target<=0 || target==settingsId)throw std::runtime_error("settings");
        file=dmxSettings(src,bytes,target);
    }catch(const std::exception &){}
    if(file.isEmpty()){
        notSaved(tr("%1 were not saved because there was an error writing the file.").arg(name));
        return;
    }
    QTemporaryFile temp(path+".XXXXXX");
    // Close the temp before moving it (an open Qt temp lacks FILE_SHARE_DELETE).
    // An existing file is swapped by ReplaceFileW, so it is never removed first.
    bool written=temp.open() && temp.write(file)==file.size() && temp.flush();
    const QString tempName=temp.fileName();
    temp.close();
    if(written)written=QFileInfo::exists(path)
        ?ReplaceFileW((LPCWSTR)path.utf16(),(LPCWSTR)tempName.utf16(),nullptr,0,nullptr,nullptr)!=0
        :temp.rename(path);
    if(!written){
        QFile::remove(tempName);
        notSaved(tr("%1 were not saved because there was an error writing the file.").arg(name));
        return;
    }
    temp.setAutoRemove(false);
    busy.stop();
}
void importSettings(bool movie){
    // Retail DOC_SLOT(OnImportRenderSettings/OnImportMovieSettings): the action stays enabled.
    if(s.count<1){QMessageBox::critical(this,tr("No Document available"),tr("You can not import settings without a document."));return;}
    const QString name=movie?tr("Movie Settings"):tr("Render Settings");
    const char *key=movie?"movieSettings":"renderSettings";
    // Retail import builds its filter from the sfm_settings format ("SFM Settings", dmx);
    // export keeps the literal DMX filter.
    QString path=editorFilePicker(this,settings,tr("Import %1").arg(name),QString(),false,name,tr("SFM Settings (*.dmx);;All Files (*.*)"),"dmx");
    if(path.isEmpty())return;
    path=QFileInfo(path).absoluteFilePath();
    const QString native=QDir::toNativeSeparators(path);
    // Retail holds a busy cursor around the import and restores it before any error box.
    struct Busy{
        bool on=false;
        void start(){if(!on){QApplication::setOverrideCursor(Qt::BusyCursor);on=true;}}
        void stop(){if(on){QApplication::restoreOverrideCursor();on=false;}}
        ~Busy(){stop();}
    } busy;
    auto notOpened=[&](const QString &detail){busy.stop();QMessageBox::critical(this,tr("%1 were not opened").arg(name),detail);};
    const QString readError=tr("File was not opened because there was an error reading the file \n\n%1").arg(native);
    if(!QFileInfo::exists(path)){
        notOpened(tr("File was not opened because it does not exist:\n\n%1").arg(native));
        return;
    }
    busy.start();
    QByteArray file;
    {
        QFile in(path);
        if(!in.open(QIODevice::ReadOnly)){notOpened(readError);return;}
        file=in.readAll();
    }
    bool bad=false;
    try{
        dmx::Document imp(dmx::Bytes(file.begin(),file.end()));
        if(QString::fromUtf8(imp[0].name.data(),int(imp[0].name.size())).compare(key,Qt::CaseInsensitive))bad=true;
    }catch(const std::exception &){bad=true;}
    if(bad){notOpened(readError);return;}
    using namespace SessionFile;
    QByteArray after;int privateCount=0;QMap<int,int> copies;
    QString error=renderBase(after,nullptr,copies);
    if(!error.isEmpty()){busy.stop();QMessageBox::warning(this,tr("Import"),error);return;}
    try{
        dmx::Document src(dmx::Bytes(after.begin(),after.end()));
        int settingsId=src[0].ref("settings");
        if(settingsId<=0)throw std::runtime_error("settings");
        const int count=int(src.nodes.size());
        const int oldId=src[settingsId].ref(key);
        // The old element's private graph, minus nodes other referrers still reach:
        // poster and movie settings may share one element.
        QSet<int> erased;
        if(oldId>0 && oldId!=settingsId){
            QVector<char> inOld(count,0),reachable(count,0);
            QVector<int> queue{oldId};inOld[oldId]=1;
            for(size_t head=0;head<queue.size();++head)
                for(const auto &a:src[queue[head]].attrs)
                    if(a.kind==1 || a.kind==15)
                        for(int r:a.refs)if(r>0 && r<count && !inOld[r]){inOld[r]=1;queue.append(r);}
            queue.clear();queue.append(0);reachable[0]=1;
            for(size_t head=0;head<queue.size();++head){
                const int node=queue[head];
                for(const auto &a:src[node].attrs){
                    if(a.kind!=1 && a.kind!=15)continue;
                    if(node==settingsId && a.name==key)continue;
                    for(int r:a.refs)if(r>0 && r<count && !reachable[r]){reachable[r]=1;queue.append(r);}
                }
            }
            for(int i=1;i<count;++i)
                if(inOld[i] && !reachable[i] && i!=settingsId)erased.insert(i);
        }
        DmxWriter out;out.import(src,after);
        dmx::Document imp(dmx::Bytes(file.begin(),file.end()));
        QMap<int,int> cloned;
        std::function<int(int)> clone;
        clone=[&](int id)->int{
            auto it=cloned.constFind(id);
            if(it!=cloned.constEnd())return it.value();
            const auto &e=imp[id];
            const int dest=out.add(QByteArray(e.type.data(),int(e.type.size())),
                                   QByteArray(e.name.data(),int(e.name.size())));
            cloned.insert(id,dest);
            static const int axes[15]={0,0,1,1,0,0,0,0,0,2,3,4,3,4,0};
            for(const auto &a:e.attrs){
                QByteArray value;
                int external=0;
                if(a.base()==1){
                    for(size_t i=0;i<a.count;++i){
                        const int r=a.refs[i];
                        if(r==-2)value+=word(r)+QByteArray(a.strings[external++].data(),int(a.strings[external-1].size())+1);
                        else value+=word(clone(r));
                    }
                }else if(a.base()==5){
                    for(size_t i=0;i<a.count;++i)
                        value+=a.kind==5?out.text(QByteArray(a.strings[i].data(),int(a.strings[i].size())))
                                        :QByteArray(a.strings[i].data(),int(a.strings[i].size())+1);
                }else if(a.base()==6){
                    const auto blob=imp.binary(a);
                    value+=word(int(blob.size()))+QByteArray(blob.data(),int(blob.size()));
                }else if(a.base()==4){
                    for(size_t i=0;i<a.count;++i)value+=char(imp.number(a,i)!=0);
                }else if(a.base()==2 || a.base()==7 || a.base()==8){
                    for(size_t i=0;i<a.count;++i)value+=word(int(imp.number(a,i)));
                }else if(axes[a.base()]){
                    for(size_t i=0;i<a.count;++i)
                        for(int axis=0;axis<axes[a.base()];++axis)value+=real(float(imp.number(a,i,axis)));
                }else throw std::runtime_error("attribute");
                out.set(dest,QByteArray(a.name.data(),int(a.name.size())),a.kind,value);
            }
            return dest;
        };
        const int root=clone(0);
        if(root!=count)throw std::runtime_error("clone");
        auto field=src[settingsId].find(key);
        if(field && field->kind==1)out.replaceFieldFrom(src,settingsId,settingsId,key,1,word(root));
        else out.set(settingsId,key,1,word(root));
        out.eraseElements(src,erased);
        QByteArray before=after;
        after=out.encode();
        error=encodeOverrides(before,privateCount,copies);
        if(!error.isEmpty())throw std::runtime_error(error.toLocal8Bit());
        error=encodeOverrides(after,privateCount,copies);
        if(!error.isEmpty())throw std::runtime_error(error.toLocal8Bit());
        ClipHistory::Change step;
        step.label=movie?tr("Import Movie Settings"):tr("Import Render Settings");
        step.from.frame=s.frame;step.from.selection=step.to.selection=s.uid(s.shotId);
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        error=finishStructure(step,before,after,s.frame);
        if(error.isEmpty())exportSizesRead=false;
    }catch(const std::exception &){
        notOpened(readError);
        return;
    }
    busy.stop();
    if(!error.isEmpty())QMessageBox::warning(this,tr("Import"),error);
}
