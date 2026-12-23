// Standalone PET documents are isolated from the live session and its journal.
// Preserve imported indices, dependency sharing, IDs and unknown attributes.
namespace PetFile {
using namespace SessionFile;
using ParticleDefs::raw;
static constexpr auto listKey="particleSystemDefinitions";
// ParticleFunctionType_t order (CDmeParticleSystemDefinition::OnConstruction).
static const QStringList groups={"renderers","operators","initializers","emitters","children","forces","constraints"};
static QByteArray empty(){
    DmxWriter out;
    int root=out.add("DmElement","particles");
    out.set(root,"editorType",5,out.text("particleSystemDefinitionList"));
    out.set(root,listKey,15,word(0));
    return out.encode("pcf 2");
}
static QString name(const dmx::Element &node){return QString::fromUtf8(raw(node.name));}
static void check(const dmx::Document &src){
    const auto a=src[0].find(listKey);
    if(src.header.find("format pcf 2 -->")==dmx::View::npos || !a || a->kind!=15)
        throw std::runtime_error("Expected a PCF particle system definition list.");
    for(auto id:a->refs)if(id<1 || src[id].type!="DmeParticleSystemDefinition")
        throw std::runtime_error("Invalid particle definition in the file list.");
}
static QByteArray readBytes(QString path){
    QFile f(path);
    if(!f.open(QIODevice::ReadOnly) || f.size()<32 || f.size()>128*1024*1024)
        throw std::runtime_error("Cannot read this particle file or its size is outside the supported range.");
    auto bytes=f.readAll();
    if(bytes.size()!=f.size())throw std::runtime_error("Incomplete particle file.");
    return bytes;
}
static QByteArray decode(QByteArray bytes,bool &converted){
    converted=!bytes.startsWith("<!-- dmx encoding binary 5 format pcf 2 -->");
    if(converted){
        if(!bytes.left(128).contains("format pcf "))throw std::runtime_error("Expected a PCF file.");
        QTemporaryDir dir(QDir("../").absoluteFilePath("pet-convert-XXXXXX"));
        QFile input(dir.filePath("source.pcf"));
        if(!dir.isValid() || !input.open(QIODevice::WriteOnly) || input.write(bytes)!=bytes.size() || !input.flush())
            throw std::runtime_error("Could not prepare a temporary copy of the particle file.");
        input.close();
        QProcess worker;worker.setWorkingDirectory(dir.path());
        worker.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *a){a->flags|=CREATE_NO_WINDOW;});
        worker.start(QCoreApplication::applicationDirPath()+"/bin/sfm_session_convert.exe",{"--pcf","source.pcf","result.pcf"});
        if(!worker.waitForStarted() || !worker.waitForFinished(60000) || worker.exitStatus()!=QProcess::NormalExit || worker.exitCode()){
            auto why=worker.readAllStandardError().right(500);
            throw std::runtime_error((QByteArray("Could not upgrade this particle file. ")+why).constData());
        }
        bytes=readBytes(dir.filePath("result.pcf"));
    }
    dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));check(src);
    return bytes;
}
static QByteArray load(QString path,bool &converted){return decode(readBytes(path),converted);}
static void verifyName(const dmx::Document &src,QString label,int except=-1){
    if(label.trimmed().isEmpty() || label.contains(QChar(0)) || label.toUtf8().size()>=256)
        throw std::runtime_error("Choose a name between 1 and 255 UTF-8 bytes.");
    for(auto id:src[0].refs(listKey))if(id!=except && !name(src[id]).compare(label,Qt::CaseInsensitive))
        throw std::runtime_error("This particle system name is already in use.");
}
static int create(DmxWriter &out,const dmx::Document &src,QString label,int source=-1,bool publish=true){
    verifyName(src,label);
    int id;
    if(source<0){
        id=out.add("DmeParticleSystemDefinition",label.toUtf8());
        out.set(id,"max_particles",2,word(1000));
        out.set(id,"initial_particles",2,word(0));
        out.set(id,"material",5,out.text("particle/particle_smokegrenade"));
        out.set(id,"radius",3,real(5.f));
        out.set(id,"color",8,QByteArray(4,char(255)));
        for(auto group:groups)out.set(id,group.toUtf8(),15,word(0));
    }else{
        id=out.duplicateNode(source);out.rename(id,label.toUtf8());
        // Independent operators, shared named child definitions.
        for(auto group:groups){
            auto key=group.toUtf8();
            auto field=src[source].find(key.constData());
            if(!field)continue;
            QByteArray refs=word(int(field->refs.size()));
            for(int op:field->refs){
                if(op<0)throw std::runtime_error("External particle operator reference.");
                refs+=word(out.duplicateNode(op));
            }
            out.replaceFieldFrom(src,source,id,key.constData(),15,refs);
        }
    }
    if(publish)out.appendRefs(src,0,listKey,{id});
    return id;
}
static void remove(DmxWriter &out,const dmx::Document &src,const QSet<int> &ids){
    // Only live child links can block deletion. Detached wrappers left by
    // property edits must not keep deleted systems or their operators alive.
    QSet<int> unused;
    for(int i=1;i<int(src.nodes.size());++i)unused.insert(i);
    QVector<int> work{0};
    while(!work.isEmpty()){
        int i=work.takeLast();
        for(const auto &a:src[i].attrs)for(int r:a.refs){
            if(ids.contains(r)){
                if(i || a.name!=listKey)throw std::runtime_error("Another particle system still refers to this definition. Remove its child link first.");
            }else if(unused.remove(r))work.append(r);
        }
    }
    out.eraseElements(src,unused);
}
// CDmeParticleSystemDefinition::OverrideAttributesFromOtherDefinition.
// The PCF holds scalar strings in a document-specific symbol table. Array
// strings are inline. Never copy graph indices between PCF documents.
static void overrideProperties(DmxWriter &out,const dmx::Document &dest,int target,
                               const dmx::Element &node,const QByteArray &bytes){
    for(const auto &field:node.attrs){
        auto key=raw(field.name);
        if(field.base()==1 || key.toLower()=="name")continue;
        auto old=dest[target].find(key.constData());
        if(old && old->kind!=field.kind)
            throw std::runtime_error(("Incompatible particle property type for "+key).constData());
        QByteArray value;
        if(field.kind==5)value=out.text(raw(field.strings.at(0)));
        else{
            auto next=&field+1;
            auto end=next==node.attrs.data()+node.attrs.size()?int(node.end):
                     int(next->data)-5-(next->kind>14?4:0);
            auto start=int(field.data)-(field.kind>14?4:0);
            if(start<0 || end<start || end>bytes.size())throw std::runtime_error("Invalid particle property span.");
            value=bytes.mid(start,end-start);
        }
        out.replaceField(dest,target,key.constData(),field.kind,value);
    }
}
static bool write(QString path,const QByteArray &data,QString &error){
    dmx::Document src(dmx::Bytes(data.begin(),data.end()));check(src);
    DmxWriter out;out.import(src,data);
    out.rename(0,QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath()).toUtf8());
    auto bytes=out.encode("pcf 2");
    dmx::Document verify(dmx::Bytes(bytes.begin(),bytes.end()));check(verify);
    QSaveFile file(path);
    if(!file.open(QIODevice::WriteOnly) || file.write(bytes)!=bytes.size() || !file.commit()){
        error=file.errorString();return false;
    }
    return true;
}
}
