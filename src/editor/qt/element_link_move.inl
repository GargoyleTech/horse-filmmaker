    // Resolve all original indices before deleting any cells. Multiple
    // array attributes on one owner can be affected by a single gesture.
    QString detachDraggedLinks(const QVector<LinkTarget> &moving,const QVector<int> &values,
                               const dmx::Document &src,SessionFile::DmxWriter &out,
                               int owner,const QByteArray &name,QVector<int> &links,int &boundary){
        using Slot=QPair<int,QByteArray>;
        QMap<Slot,QSet<int>> removed;
        struct SourceField {int owner;const dmx::Attr *attr;};
        QMap<QPair<QByteArray,QByteArray>,SourceField> checked;
        if(moving.size()!=values.size())return tr("The drag selection has changed.");
        for(int i=0;i<moving.size();++i){
            auto from=moving[i];
            if(!linkInfo(from) || !from.array || !from.nullable || from.key.index<0 ||
               from.key.guid!=moving[i].key.guid || from.count!=moving[i].count ||
               from.current!=moving[i].current || !originalOwner(from.key.guid))
                return tr("A source row is no longer movable.");
            const auto key=qMakePair(from.key.guid,from.key.name);
            auto field=checked.constFind(key);
            if(field==checked.cend()){
                const int id=Transfer::find(src,clipGuid(from.key.guid.constData()));
                const auto *attr=src[id].find(from.key.name.constData());
                if(!attr || attr->kind!=15 || !attr->strings.empty() || channelUsesField(src,id,from.key.name))
                    return tr("A source array has changed or is animated.");
                field=checked.insert(key,SourceField{id,attr});
            }
            const auto *attr=field->attr;
            if(int(attr->count)!=from.count || from.key.index>=from.count ||
               attr->refs[from.key.index]!=values[i])return tr("A source array has changed or is animated.");
            auto &indices=removed[Slot(field->owner,from.key.name)];
            if(indices.contains(from.key.index))return tr("The same source row was selected twice.");
            indices.insert(from.key.index);
        }
        for(auto it=removed.cbegin();it!=removed.cend();++it){
            int id=it.key().first;
            const auto &field=it.key().second;
            const auto &refs=src[id].refs(field.constData());
            QVector<int> keep;
            int shift=0;
            for(int i=0;i<int(refs.size());++i){
                if(!it->contains(i))keep.append(refs[i]);
                else if(i<boundary)++shift;
            }
            if(id==owner && field==name){
                links=keep;boundary-=shift;
            }else{
                if(!id && field.toLower()=="clipbin" && src[0].ref("activeClip")>=0 &&
                   !keep.contains(src[0].ref("activeClip")))return tr("The active movie must remain in the clip bin.");
                out.replaceField(src,id,field.constData(),15,SessionFile::indexList(keep));
            }
        }
        return {};
    }
