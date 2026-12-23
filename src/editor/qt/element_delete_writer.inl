namespace SessionFile {
struct DeleteField {
    QByteArray owner,name;
    int type,count,index;
    QByteArray reference;
};

// All offsets refer to the same binary-5 snapshot. Splice the affected
// ranges in order so deleting one cell cannot change another cell's index.
static QByteArray deleteFields(const QByteArray &before,const QVector<DeleteField> &requests,int &focus){
    if(requests.isEmpty())throw std::runtime_error("Select an editable attribute or array item.");
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    QHash<QByteArray,int> ids;
    using Slot=QPair<int,QByteArray>;
    QSet<Slot> connected;
    for(int i=0;i<int(src.nodes.size());++i){
        const auto &node=src[i];
        QByteArray id(node.guid.data(),16);
        ids.insert(id,ids.contains(id)?-1:i);
        if(node.type=="DmeChannel"){
            auto guard=[&](const char *element,const char *field){
                auto name=node.str(field);
                if(node.ref(element)>=0)connected.insert(Slot(node.ref(element),QByteArray(name.data(),int(name.size())).toLower()));
            };
            guard("fromElement","fromAttribute");guard("toElement","toAttribute");
        }
    }
    QMap<Slot,QSet<int>> selected;
    for(const auto &req:requests){
        int i=ids.value(req.owner,-1);
        if(i<0)throw std::runtime_error("The attribute owner is missing or ambiguous.");
        auto a=src[i].find(req.name.constData());
        if(!a || a->kind!=req.type || req.index< -1 ||
           (a->kind>14?(req.count!=int(a->count) || req.index>=req.count):req.index!=-1))
            throw std::runtime_error("The displayed selection has changed. Refresh the Element Viewer.");
        if(src[i].type=="DmeChannel" || connected.contains(Slot(i,req.name.toLower())))
            throw std::runtime_error("An animation channel uses a selected attribute.");
        if(a->base()==1){
            if(!a->strings.empty())throw std::runtime_error("Cannot modify external references.");
            if(a->kind==1 || req.index>=0){
                int child=a->refs[qMax(req.index,0)];
                if((child<0?!req.reference.isEmpty():req.reference!=QByteArray(src[child].guid.data(),16)))
                    throw std::runtime_error("A selected reference has changed.");
            }
        }
        selected[Slot(i,req.name)].insert(req.index);
    }
    struct Patch {qsizetype end;QByteArray bytes;};
    QMap<qsizetype,Patch> patches;
    QMap<int,int> removed;
    focus=-1;
    for(auto it=selected.cbegin();it!=selected.cend();++it){
        int owner=it.key().first;
        const auto &node=src[owner];
        const auto &a=*node.find(it.key().second.constData());
        const auto next=&a+1;
        qsizetype end=next==node.attrs.data()+node.attrs.size()?node.end:next->data-5-(next->kind>14?4:0);
        const auto &indices=it.value();
        if(!owner && it.key().second.toLower()=="clipbin" && node.ref("activeClip")>=0){
            bool kept=false;
            for(int i=0;i<int(a.refs.size());++i)
                if(!indices.contains(-1) && !indices.contains(i) && a.refs[i]==node.ref("activeClip"))kept=true;
            if(!kept)throw std::runtime_error("The active movie must remain in the clip bin.");
        }
        if(a.kind==1){
            patches[a.data]={end,word(-1)};
        }else if(a.kind<=14 || !a.count){
            patches[a.data-5-(a.kind>14?4:0)]={end,{}};
            ++removed[owner];
        }else{
            bool all=indices.contains(-1);
            int kept=all?0:int(a.count)-int(indices.size());
            QByteArray data=word(kept);
            if(!all){
                int width=a.kind==15?4:fieldWidth(a.base());
                if(!width && a.base()!=5)throw std::runtime_error("Unsupported array type.");
                qsizetype pos=a.data;
                for(int i=0;i<int(a.count);++i){
                    qsizetype length=a.base()==5?qsizetype(a.strings[i].size())+1:width;
                    if(pos+length>end)throw std::runtime_error("Invalid array bounds.");
                    if(!indices.contains(i))data.append(before.constData()+pos,length);
                    pos+=length;
                }
                if(pos!=end)throw std::runtime_error("Unexpected array data.");
                if(requests.first().owner==QByteArray(node.guid.data(),16) && requests.first().name==it.key().second)
                    focus=qMin(kept-1,*std::min_element(indices.cbegin(),indices.cend()));
            }
            patches[a.data-4]={end,data};
        }
    }
    for(auto it=removed.cbegin();it!=removed.cend();++it){
        const auto &node=src[it.key()];
        patches[node.begin]={qsizetype(node.begin)+4,word(int(node.attrs.size())-it.value())};
    }
    QByteArray result;result.reserve(before.size());
    qsizetype pos=0;
    for(auto it=patches.cbegin();it!=patches.cend();++it){
        if(it.key()<pos || it->end<it.key() || it->end>before.size())throw std::runtime_error("Invalid edit ranges.");
        result.append(before.constData()+pos,it.key()-pos);result+=it->bytes;pos=it->end;
    }
    result.append(before.constData()+pos,before.size()-pos);
    return result;
}
}
