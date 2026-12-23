namespace SessionFile {
static QByteArray dropValues(const QByteArray &before,const QVector<DeleteField> &sources,
                             const QVector<QByteArray> &values,const DeleteField &target,
                             bool move,bool replace,int &focus){
    if(sources.isEmpty() || sources.size()!=values.size() || (replace && sources.size()!=1))
        throw std::runtime_error("Select compatible values to drop.");

    const bool targetArray=target.type>14;
    const int kind=targetArray?target.type-14:target.type;
    const int width=fieldWidth(kind);
    if((kind!=5 && !width) || (!targetArray && !replace))
        throw std::runtime_error("This destination does not accept primitive values.");

    if(before.size()>INT_MAX)throw std::runtime_error("The session is too large to edit.");
    const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    using Slot=QPair<int,QByteArray>;
    QHash<QString,int> owners;
    QSet<Slot> connected;
    for(int i=0;i<int(src.nodes.size());++i){
        const auto &node=src[i];
        const auto id=clipGuid(node.guid.data());
        owners.insert(id,owners.contains(id)?-1:i);
        if(node.type=="DmeChannel"){
            auto endpoint=[&](const char *element,const char *attribute){
                const int owner=node.ref(element);
                if(owner<0)return;
                const auto name=node.str(attribute);
                connected.insert({owner,QByteArray(name.data(),qsizetype(name.size())).toLower()});
            };
            endpoint("fromElement","fromAttribute");
            endpoint("toElement","toAttribute");
        }
    }
    auto locate=[&](const DeleteField &key){
        if(key.owner.size()!=16 || key.name.isEmpty() || key.name.contains('\0') || !key.reference.isEmpty())
            throw std::runtime_error("Invalid value selection.");
        const int owner=owners.value(clipGuid(key.owner.constData()),-1);
        if(owner<0)throw std::runtime_error("The attribute owner is missing or ambiguous.");
        const auto *field=src[owner].find(key.name.constData());
        if(!field || field->kind!=key.type || (field->kind>14?key.count!=int(field->count):key.count!=-1))
            throw std::runtime_error("The displayed attribute has changed. Refresh the Element Viewer.");
        if(src[owner].type=="DmeChannel" || connected.contains({owner,key.name.toLower()}))
            throw std::runtime_error("An animation channel uses a selected attribute.");
        return std::make_pair(Slot(owner,key.name),field);
    };
    auto value=[&](const dmx::Attr &field,int index){
        if(kind==5){
            const auto text=field.strings.at(index);
            return QByteArray(text.data(),qsizetype(text.size()));
        }
        return before.mid(qsizetype(field.data)+qsizetype(index)*width,width);
    };

    const auto [destination,destField]=locate(target);
    if(targetArray?(target.index<0 || target.index>target.count || (replace && target.index==target.count)):
                    target.index!=-1)
        throw std::runtime_error("The drop position is no longer available.");

    struct ArrayEdit {
        const dmx::Attr *field=nullptr;
        QSet<int> remove;
    };
    QMap<Slot,ArrayEdit> edits;
    QMap<Slot,QSet<int>> taken;
    for(int n=0;n<sources.size();++n){
        const auto &key=sources[n];
        const auto [slot,field]=locate(key);
        const bool array=field->kind>14;
        if(field->base()!=kind || (array?(key.index<0 || key.index>=key.count):key.index!=-1) ||
           value(*field,array?key.index:0)!=values[n])
            throw std::runtime_error("A dragged value is incompatible or has changed.");
        auto &positions=taken[slot];
        if(positions.contains(key.index) || (replace && slot==destination && key.index==target.index))
            throw std::runtime_error("The selected value overlaps another edit.");
        positions.insert(key.index);
        if(move && array){
            auto &edit=edits[slot];
            edit.field=field;
            edit.remove.insert(key.index);
        }
    }

    DmxWriter out;
    out.import(src,before);
    bool changed=false;
    focus=-1;
    if(targetArray){
        edits[destination].field=destField;
    }else if(value(*destField,0)!=values.front()){
        const QByteArray raw=kind==5?out.text(values.front()):values.front();
        out.replaceField(src,destination.first,destination.second.constData(),kind,raw);
        changed=true;
    }

    auto append=[&](QByteArray &data,const QByteArray &raw){
        data+=raw;
        if(kind==5)data+='\0';
    };
    qint64 resultSize=before.size();
    for(auto it=edits.cbegin();it!=edits.cend();++it){
        const bool isTarget=it.key()==destination;
        const auto &field=*it->field;
        const auto count=int(field.count);
        const auto &remove=it->remove;
        qint64 kept=qint64(count)-remove.size()+(isTarget?values.size()-int(replace):0);
        if(kept<0 || kept>INT_MAX)throw std::runtime_error("The resulting array is too large.");
        QByteArray data=word(int(kept));
        for(int i=0;i<count;++i){
            if(isTarget && i==target.index)
                for(const auto &raw:values)append(data,raw);
            if(remove.contains(i) || (isTarget && replace && i==target.index))continue;
            append(data,value(field,i));
        }
        if(isTarget){
            if(target.index==count)for(const auto &raw:values)append(data,raw);
            focus=target.index;
            for(int index:remove)if(index<target.index)--focus;
        }
        const auto &node=src[it.key().first];
        const auto *next=&field+1;
        const auto end=next==node.attrs.data()+node.attrs.size()?node.end:
                       next->data-5-(next->kind>14?4:0);
        const auto start=field.data-4;
        const auto length=qsizetype(end-start);
        if(data.size()==length && !memcmp(before.constData()+start,data.constData(),size_t(length)))continue;
        resultSize+=qint64(data.size())-length;
        out.replaceField(src,it.key().first,it.key().second.constData(),field.kind,data);
        changed=true;
    }
    if(resultSize>INT_MAX)throw std::runtime_error("The resulting session is too large.");
    if(!changed)return before;
    auto result=out.encode();
    if(result.size()>INT_MAX)throw std::runtime_error("The resulting session is too large.");
    return result;
}
}
// Native host bindings for the Element Viewer asset and binary editors
// (element_host.inl).
bool QtGameRelativePath(const char *full,char *out,int capacity);
bool QtVoidField(void *film,int owner,const char *name,FieldData &out);
