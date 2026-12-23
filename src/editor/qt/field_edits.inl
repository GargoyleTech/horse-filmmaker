// Store the typed payload, not the rounded text shown by the inspector.
struct FieldKey {
    QByteArray guid,name;
    int index=-1;
    bool operator<(const FieldKey &b)const{
        if(guid!=b.guid)return guid<b.guid;
        if(name!=b.name)return name<b.name;
        return index<b.index;
    }
};
struct FieldChange {
    int type=0;
    QByteArray base,value;
    bool added=false;
    int kind()const{return type>14?type-14:type;}
};
using FieldMap=QMap<FieldKey,FieldChange>;
static FieldMap fieldEdits;
static QSet<QByteArray> materialOwners;
static FieldAccess fieldAccess=nullptr;
static FieldSchema fieldSchema=nullptr;
static QHash<QByteArray,QSet<QByteArray> > drivenFields;
static QSet<QByteArray> fieldOwners;
static int fieldRevision=0;
// The movie's film shots. Their mapname is an ordinary field edit (Change
// Shot Level); the movie's own mapname is session state (SessionMaps).
static QSet<QByteArray> shotGuids;
void QtBindFields(FieldAccess access,FieldSchema schema){fieldAccess=access;fieldSchema=schema;}
void QtDrivenField(const void *id,const char *field){
    if(field && *field)drivenFields[QByteArray((const char*)id,16)].insert(QByteArray(field).toLower());
}
static void clearFields(){
    fieldAccess=nullptr;fieldSchema=nullptr;fieldEdits.clear();fieldOwners.clear();drivenFields.clear();fieldRevision=0;
    shotGuids.clear();
}
static int fieldWidth(int kind){
    const int sizes[]={0,0,4,4,1,0,0,4,4,8,12,16,12,16,64};
    return kind>=0 && kind<=14?sizes[kind]:0;
}
static void syncGroupMute(const QString &guid,bool muted);
static bool timelineMuteField(const QByteArray &owner){
    return owner=="DmeTrackGroup" || owner=="DmeChannelsClip" || owner.endsWith("FXClip");
}
static bool fieldAllowed(const FieldKey &key,const QByteArray &owner){
    auto name=key.name.toLower();
    if(name=="overridepos" || name=="overriderot" || name=="overrideparent")return false;
    const bool clip=owner=="DmeFilmClip" || owner=="DmeSoundClip" || owner=="DmeChannelsClip" || owner.endsWith("FXClip");
    if(key.name=="name" && clip)return true;
    if(name.isEmpty() || name.contains('\0') || name=="name" || name=="id")return false;
    auto driven=drivenFields.constFind(key.guid);
    if(driven!=drivenFields.constEnd() && driven->contains(name))return false;
    if(key.name=="mute" && key.index<0 && timelineMuteField(owner))return true;
    if(clip && (key.name=="text" || key.name=="color"))return true;
    if(owner=="DmeFilmClip" && key.name=="mapname" && key.index<0 && shotGuids.contains(key.guid))return true;
    // Dedicated tools maintain additional state for these attributes.
    if(owner.endsWith("Log") || owner.endsWith("LogLayer") || owner=="DmeChannel" ||
       owner=="DmeTimeFrame" || owner=="DmeTransform" || owner=="DmeBookmark" ||
       owner=="DmeBookmarkSet" || owner=="DmeSound" || owner=="DmeSoundClip")return false;
    if((owner.endsWith("Clip") || owner=="DmeTrack" || owner=="DmeTrackGroup") &&
       (name=="mute" || name=="activebookmarkset" || name=="mapname"))return false;
    if(owner=="DmeProjectedLight" && (name=="color" || name=="intensity" || name=="horizontalfov" ||
       name=="verticalfov" || name=="maxdistance" || name=="mindistance" || name=="castsshadows" || name=="visible"))return false;
    if(owner=="DmeGameModel" && name=="modelname")return false;
    if(owner=="DmeParticleSystemDefinition" || owner=="DmeParticleOperator" || owner=="DmeParticleChild")return false;
    if(name=="framerate" || name=="frame_rate")return false;
    return true;
}
static bool originalOwner(const QByteArray &id){
    if(fieldOwners.isEmpty()){
        const auto &raw=s.basis;if(raw.isEmpty())return false;
        try{
            dmx::Document doc(dmx::Bytes(raw.begin(),raw.end()));
            for(const auto &n:doc.nodes)fieldOwners.insert(QByteArray(n.guid.data(),16));
        }catch(const std::exception &){return false;}
    }
    return fieldOwners.contains(id);
}
static bool fieldRead(int handle,FieldKey &key,FieldChange &field){
    if(!fieldAccess || (!key.guid.isEmpty() && key.guid.size()!=16))return false;
    FieldData data={};
    if(!fieldAccess(s.film,handle,key.guid.isEmpty()?nullptr:key.guid.constData(),key.name.constData(),
                    key.index,data,field.type,nullptr))return false;
    key.guid=QByteArray((const char*)data.id,16);
    if(!fieldAllowed(key,data.owner))return false;
    if(key.name=="mute" && timelineMuteField(data.owner) && data.type!=4)return false;
    field.type=data.type;
    field.value=field.kind()==5?QByteArray((const char*)data.value):QByteArray((const char*)data.value,fieldWidth(field.kind()));
    auto it=fieldEdits.constFind(key);
    field.base=it==fieldEdits.constEnd()?field.value:it->base;
    field.added=it!=fieldEdits.constEnd() && it->added;
    return true;
}
static bool validField(const FieldKey &key,const FieldChange &change){
    auto &raw=change.value;int kind=change.kind();
    if(key.name=="name" && (raw.trimmed().isEmpty() || raw.contains('\n') || raw.contains('\r')))return false;
    if(kind==5)return raw.size()<=1024*1024 && !raw.contains('\0');
    if(!fieldWidth(kind) || fieldWidth(kind)!=raw.size())return false;
    if(kind==4)return raw[0]==0 || raw[0]==1;
    if(kind==3 || kind>=9){
        double length=0;
        for(int i=0;i<raw.size();i+=4){
            float f;memcpy(&f,raw.constData()+i,4);
            if(!qIsFinite(f))return false;
            length+=double(f)*f;
            if(kind==3){
                auto name=key.name.toLower();
                if((name=="fieldofview" || name=="horizontalfov" || name=="verticalfov") && !(f>0 && f<180))return false;
                if((name=="znear" || name=="zfar") && f<=0)return false;
            }
        }
        if(kind==13 && fabs(length-1)>.0001)return false;
    }
    return true;
}
static void readClipLabel(Clip &c){
    auto id=QByteArray::fromHex(c.id.toLatin1());
    FieldKey note={id,"text"},color={id,"color"};
    FieldChange v;v.type=5;
    if(!c.lane){
        shotGuids.insert(id);
        FieldKey map={id,"mapname"};FieldChange level;level.type=5;
        if(fieldRead(-1,map,level))c.level=QString::fromUtf8(SessionFile::levelName(level.value));
    }
    if(fieldRead(-1,note,v))c.note=QString::fromUtf8(v.value);
    v.type=8;
    if(fieldRead(-1,color,v)){
        auto p=(const unsigned char*)v.value.constData();c.tint=QColor(p[0],p[1],p[2],p[3]);
    }
}
static bool checkNewField(int owner,FieldKey &key,int type,const QSet<QByteArray> &generated=materialOwners){
    if(!fieldSchema || type<2 || type>14 || type==6 || key.index!=-1 ||
       key.name.size()>255 || key.name.trimmed().isEmpty() || key.name.contains('\0') ||
       key.name.toLower()=="name" || key.name.contains('\n') || key.name.contains('\r'))return false;
    FieldData info={};
    if(!fieldSchema(s.film,owner,key.guid.isEmpty()?nullptr:key.guid.constData(),key.name.constData(),type,CheckField,info))return false;
    key.guid=QByteArray((const char*)info.id,16);
    if(key.name=="mute" && timelineMuteField(info.owner))return false;
    if(!fieldAllowed(key,info.owner) || (!generated.contains(key.guid) && !originalOwner(key.guid)))return false;
    return !info.type || (owner==-1 && info.type==type && fieldEdits.value(key).added);
}
static bool applyField(const FieldKey &key,const FieldChange &field){
    FieldData result={};
    auto schema=[&](int type,FieldAction action){
        return fieldSchema && fieldSchema(s.film,-1,key.guid.constData(),key.name.constData(),type,action,result);
    };
    if(!field.type){
        auto old=fieldEdits.value(key);
        if(!old.added || !schema(old.type,RemoveField))return false;
        fieldEdits.remove(key);++fieldRevision;++s.revision;return true;
    }
    bool create=field.added && !fieldEdits.contains(key);
    if(create && !schema(field.type,CreateField))return false;
    if(!fieldAccess || !fieldAccess(s.film,-1,key.guid.constData(),key.name.constData(),key.index,
                                  result,field.type,field.value.constData())){if(create)schema(field.type,RemoveField);return false;}
    QByteArray actual=field.kind()==5?QByteArray((const char*)result.value):
        QByteArray((const char*)result.value,fieldWidth(field.kind()));
    if(actual!=field.value){if(create)schema(field.type,RemoveField);return false;}
    if(!field.added && field.base==field.value)fieldEdits.remove(key);else fieldEdits.insert(key,field);
    if(key.name=="mute" && field.type==4 && timelineMuteField(result.owner)){
        const auto id=clipGuid(key.guid.constData());
        bool muted=field.value.at(0)!=0;
        if(QByteArray(result.owner)=="DmeTrackGroup"){
            if(id==s.pictureGroupId){s.pictureGroupMuted=muted;++s.audioRevision;}
            syncGroupMute(id,muted);
        }else{
            for(auto &lane:s.tracks)for(auto &clip:lane.elements)
                if(clip.id==id)clip.state.muted=muted;
        }
        ++s.clipRevision;
    }
    if(QByteArray(result.owner).endsWith("Clip") && (key.name=="name" || key.name=="text" || key.name=="color")){
        const auto id=clipGuid(key.guid.constData());
        auto updateLabel=[&](Clip &c){
            if(c.id!=id)return;
            if(key.name=="name")c.name=QString::fromUtf8(field.value);
            else if(key.name=="text")c.note=QString::fromUtf8(field.value);
            else if(field.value.size()==4){
                auto p=reinterpret_cast<const unsigned char*>(field.value.constData());
                c.tint=QColor(p[0],p[1],p[2],p[3]);
            }
            if(!c.lane && c.id==s.uid(s.shotId))s.shot=c.name;
        };
        for(auto &c:s.clips)updateLabel(c);
        for(auto &lane:s.tracks)for(auto &c:lane.elements)updateLabel(c);
        ++s.clipRevision;
    }
    if(key.name=="mapname" && QByteArray(result.owner)=="DmeFilmClip"){
        const auto id=clipGuid(key.guid.constData());
        for(auto &c:s.clips)if(!c.lane && c.id==id)c.level=QString::fromUtf8(SessionFile::levelName(field.value));
        SessionMaps::autoFailed.clear();SessionMaps::pinned.clear();
    }
    ++s.revision;++fieldRevision;
    return true;
}
class FieldCommand:public QUndoCommand {
    FieldKey key;
    FieldChange before,after;
    bool first=true;
public:
    FieldCommand(const FieldKey &k,const FieldChange &current,const FieldChange &next):key(k),before(current),after(next){
        setText((!current.type?QObject::tr("Add %1"):!next.type?QObject::tr("Remove %1"):QObject::tr("Edit %1")).arg(QString::fromUtf8(key.name)));
    }
    void undo(){applyField(key,before);}
    void redo(){if(!first)applyField(key,after);first=false;}
};
static void storeFields(QSettings &out){
    out.beginWriteArray("ElementFields",fieldEdits.size());int i=0;
    for(auto it=fieldEdits.constBegin();it!=fieldEdits.constEnd();++it){
        auto &key=it.key();out.setArrayIndex(i++);
        out.setValue("owner",key.guid);out.setValue("field",key.name);out.setValue("index",key.index);
        out.setValue("type",it->type);out.setValue("data",it->value);out.setValue("added",it->added);
    }
    out.endArray();
}
static bool readFields(QSettings &in,FieldMap &pending,const QSet<QByteArray> &generated){
    int count=in.beginReadArray("ElementFields");
    if(count<0 || count>1000000)return false;
    for(int i=0;i<count;++i){
        in.setArrayIndex(i);
        FieldKey key={in.value("owner").toByteArray(),in.value("field").toByteArray(),in.value("index").toInt()};
        FieldChange field;field.type=in.value("type").toInt();
        field.added=in.value("added",false).toBool();
        if(key.guid.size()!=16 || (!generated.contains(key.guid) && !originalOwner(key.guid)) || pending.contains(key))return false;
        if(field.added){if(!checkNewField(-1,key,field.type,generated))return false;}
        else if(!fieldRead(-1,key,field) || field.added)return false;
        field.value=in.value("data").toByteArray();
        if(!validField(key,field))return false;
        pending.insert(key,field);
    }
    in.endArray();return in.status()==QSettings::NoError;
}
static bool restoreFields(const FieldMap &pending){
    auto current=fieldEdits;
    for(auto it=current.constBegin();it!=current.constEnd();++it)if(!pending.contains(it.key())){
        auto change=it.value();if(change.added)change=FieldChange();else change.value=change.base;
        if(!applyField(it.key(),change))return false;
    }
    for(auto it=pending.constBegin();it!=pending.constEnd();++it)if(!applyField(it.key(),it.value()))return false;
    return true;
}
// Rebuild changed array payloads once per field. Strings in an array are
// inline UTF-8, while a standalone string refers to the symbol table.
static void writeFields(SessionFile::DmxWriter &out,const dmx::Document &src,const QByteArray &raw){
    if(fieldEdits.isEmpty())return;
    QHash<QByteArray,int> owners;
    for(int i=0;i<int(src.nodes.size());++i)owners.insert(QByteArray(src[i].guid.data(),16),i);
    auto it=fieldEdits.constBegin();
    while(it!=fieldEdits.constEnd()){
        auto key=it.key();int id=owners.value(key.guid,-1),kind=it->kind(),type=it->type;
        if(id<0 && materialOwners.contains(key.guid)){++it;continue;}
        if(id<0)throw std::runtime_error("Missing edited element.");
        if(key.name=="name"){out.rename(id,it->value);++it;continue;}
        auto a=src[id].find(key.name.constData());
        if(a && a->kind!=type)throw std::runtime_error("Attribute type changed.");
        QByteArray data;
        if(key.index<0){
            data=kind==5?out.text(it->value):it->value;
            ++it;
        }else{
            if(!a || a->count<=size_t(key.index))throw std::runtime_error("Missing array entry.");
            data=SessionFile::word(int(a->count));
            int size=fieldWidth(kind);
            if(kind!=5)data+=raw.mid(int(a->data),int(a->count)*size);
            int j=0;
            for(;it!=fieldEdits.constEnd() && it.key().guid==key.guid && it.key().name==key.name;++it){
                int index=it.key().index;
                if(index<0 || size_t(index)>=a->count)throw std::runtime_error("Array length changed.");
                if(kind==5){
                    for(;j<index;++j)data+=QByteArray(a->strings[j].data(),int(a->strings[j].size()))+'\0';
                    data+=it->value+'\0';++j;
                }else data.replace(4+size*index,size,it->value);
            }
            if(kind==5)for(;j<int(a->count);++j)data+=QByteArray(a->strings[j].data(),int(a->strings[j].size()))+'\0';
        }
        out.replaceField(src,id,key.name.constData(),type,data);
    }
}
static QString fieldText(const FieldChange &change){
    auto &bytes=change.value;int kind=change.kind();
    if(kind==5)return QString::fromUtf8(bytes);
    if(kind==4)return bytes[0]?"true":"false";
    if(kind==2 || kind==7){
        int v;memcpy(&v,bytes.constData(),4);
        return kind==7?QString::number(v/10000.,'f',4):QString::number(v);
    }
    QStringList parts;
    if(kind==8)for(char v:bytes)parts<<QString::number((unsigned char)v);
    else for(int i=0;i<bytes.size();i+=4){float v;memcpy(&v,bytes.constData()+i,4);parts<<QString::number(v,'g',9);}
    return parts.join(" ");
}
static bool parseField(const QString &text,FieldChange &field){
    using namespace SessionFile;
    auto &raw=field.value;int kind=field.kind();
    if(kind==5){raw=text.toUtf8();return true;}
    auto trimmed=text.trimmed().toLower();
    bool ok=false;
    if(kind==4){
        bool yes=trimmed=="true" || trimmed=="1";
        if(!yes && trimmed!="0" && trimmed!="false")return false;
        raw=flag(yes);return true;
    }
    if(kind==2){raw=word(trimmed.toInt(&ok));return ok;}
    if(kind==7){
        double value=trimmed.toDouble(&ok)*10000;
        if(!ok || !qIsFinite(value) || value<INT_MIN || value>INT_MAX)return false;
        raw=word(int(qRound64(value)));return true;
    }
    QStringList parts=trimmed.split(QRegularExpression("[,\\s]+"),Qt::SkipEmptyParts);
    if(parts.size()!=(kind==8?4:fieldWidth(kind)/4))return false;
    raw.clear();double len=0;
    for(auto &part:parts){
        if(kind==8){
            int n=part.toInt(&ok);if(!ok || n<0 || n>255)return false;
            raw+=char(n);
        }else{
            float v=part.toFloat(&ok);if(!ok || !qIsFinite(v))return false;
            raw+=real(v);len+=double(v)*v;
        }
    }
    if(kind==13 && fabs(len-1)>.000001){
        if(len<1.e-12)return false;
        raw.clear();for(auto &part:parts)raw+=real(float(part.toDouble()/sqrt(len)));
    }
    return true;
}
