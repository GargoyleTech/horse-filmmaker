// Clipboard/export snapshots own their entire graph. Copying across sessions
// cannot retain live handles, serialized symbol indices or external references.
namespace ElementLinkCopy {
using SessionFile::DmxWriter;
using SessionFile::word;

static QByteArray bytes(dmx::View view){
    return QByteArray(view.data(),qsizetype(view.size()));
}

// CDmElement::CopyAttributesTo(TD_DEEP) does not traverse NEVERCOPY links or
// shared children. A target also reached via an owning edge must still be
// remapped to the copy, as in CDmElement::FixupReferences.
static QBitArray ownedFromRoots(const dmx::Document &src,const QVector<int> &roots){
    QBitArray owned(qsizetype(src.nodes.size()));
    QVector<int> queue;
    for(int root:roots){
        if(owned.testBit(root))continue;
        owned.setBit(root);queue.append(root);
    }
    for(int i=0;i<queue.size();++i){
        const auto &node=src[queue[i]];
        for(const auto &attr:node.attrs){
            // Newly materialized channels may have no matching live handle.
            if(node.type=="DmeChannel" && (attr.name=="fromElement" || attr.name=="toElement"))continue;
            if(attr.refs.empty() || QtElementNeverCopy(node.guid.data(),bytes(attr.name).constData()))continue;
            for(int child:attr.refs){
                if(child<0 || owned.testBit(child) || QtElementNeverCopy(src[child].guid.data(),nullptr))continue;
                owned.setBit(child);queue.append(child);
            }
        }
    }
    return owned;
}

static QBitArray ownedNodes(const dmx::Document &src,int root){
    return ownedFromRoots(src,{root});
}

// Reserve all selected roots before following any edges. This ensures a
// root reached through a borrowed link still receives its own copy.
static QVector<int> transferGraph(DmxWriter &out,const dmx::Document &src,const QByteArray &data,
                                  const QVector<int> &roots,bool snapshot,
                                  const QHash<QByteArray,int> &reuse,QSet<QByteArray> *borrowed){
    if(roots.isEmpty())throw std::runtime_error("Missing element roots.");
    QSet<int> selected;
    for(int root:roots){
        if(root<0 || size_t(root)>=src.nodes.size())throw std::runtime_error("Missing element root.");
        selected.insert(root);
    }
    QBitArray owned;
    if(borrowed)owned=ownedFromRoots(src,roots);
    QVector<int> order;
    QHash<int,int> dest;
    QSet<QByteArray> ids;
    auto reserveNode=[&](int index){
        if(index==-1 || dest.contains(index))return;
        if(index==-2)throw std::runtime_error("Cannot copy a graph with unresolved external references.");
        const auto &node=src[index];
        auto id=bytes(node.guid);
        if(ids.contains(id))throw std::runtime_error("Duplicate element ID in copied graph.");
        ids.insert(id);
        auto shared=reuse.constFind(id);
        if(!selected.contains(index) && shared!=reuse.cend()){
            dest.insert(index,shared.value());
            return;
        }
        if(borrowed && !owned.testBit(index))borrowed->insert(id);
        dest.insert(index,out.add(bytes(node.type),bytes(node.name),
                                  snapshot?id:QUuid::createUuid().toRfc4122()));
        order.append(index);
    };
    for(int root:roots)reserveNode(root);
    for(int i=0;i<order.size();++i)
        for(const auto &attr:src[order[i]].attrs)
            for(int child:attr.refs)reserveNode(child);

    for(int index:order){
        const auto &node=src[index];
        for(const auto &attr:node.attrs){
            QByteArray value;
            if(attr.base()==1){
                if(attr.kind==15)value=word(int(attr.count));
                for(int ref:attr.refs)value+=word(ref==-1?-1:dest.value(ref));
            }else if(attr.kind==5){
                value=out.text(bytes(attr.strings.at(0)));
            }else{
                // Numeric bits, binary payloads and inline strings in arrays
                // have no symbol-table dependencies. Include the array count.
                auto next=&attr+1;
                size_t end=next==node.attrs.data()+node.attrs.size()?node.end:
                           next->data-5-(next->kind>14?4:0);
                size_t start=attr.data-(attr.kind>14?4:0);
                value=data.mid(qsizetype(start),qsizetype(end-start));
            }
            out.set(dest.value(index),bytes(attr.name),attr.kind,value);
        }
    }
    QVector<int> result;
    result.reserve(roots.size());
    for(int root:roots)result.append(dest.value(root));
    return result;
}

static QVector<int> rootIndices(const dmx::Document &src,const QVector<QByteArray> &guids){
    QHash<QByteArray,int> byGuid;
    for(const auto &guid:guids){
        if(guid.size()!=16)throw std::runtime_error("Invalid element identifier.");
        byGuid.insert(guid,-1);
    }
    for(int i=0;i<int(src.nodes.size());++i){
        auto it=byGuid.find(bytes(src[i].guid));
        if(it==byGuid.end())continue;
        if(it.value()>=0)throw std::runtime_error("Ambiguous selected element ID.");
        it.value()=i;
    }
    QVector<int> roots;
    roots.reserve(guids.size());
    for(const auto &guid:guids){
        const int index=byGuid.value(guid,-1);
        if(index<0)throw std::runtime_error("The selected element is missing from the document.");
        roots.append(index);
    }
    return roots;
}

static QByteArray captureMany(const QByteArray &session,const QVector<QByteArray> &guids,
                              QSet<QByteArray> *borrowed){
    if(session.size()>INT_MAX)throw std::runtime_error("Invalid element source.");
    dmx::Document src(dmx::Bytes(session.begin(),session.end()));
    DmxWriter out;
    QSet<QByteArray> shared;
    transferGraph(out,src,session,rootIndices(src,guids),true,{},borrowed?&shared:nullptr);
    // CQSFMController::ExportElements writes the generic movieobjects format.
    auto payload=out.encode("movieobjects 18");
    if(borrowed)borrowed->swap(shared);
    return payload;
}

static QByteArray capture(const QByteArray &session,const QByteArray &guid,QSet<QByteArray> *borrowed=nullptr){
    return captureMany(session,{guid},borrowed);
}

static QHash<QByteArray,int> borrowedTargets(const dmx::Document &src,const dmx::Document *sameDocument,
                                            const QSet<QByteArray> &borrowed){
    QHash<QByteArray,int> reuse;
    if(sameDocument && !borrowed.isEmpty()){
        // Only reuse explicitly borrowed nodes in the same document. Deleted
        // dependencies fall back to independent copies from the snapshot.
        for(int i=0;i<int(sameDocument->nodes.size());++i){
            auto id=bytes((*sameDocument)[i].guid);
            if(!borrowed.contains(id))continue;
            if(reuse.contains(id))throw std::runtime_error("Ambiguous shared element ID.");
            reuse.insert(id,i);
        }
        for(const auto &node:src.nodes){
            auto it=reuse.constFind(bytes(node.guid));
            if(it!=reuse.cend() && (*sameDocument)[it.value()].type!=node.type)
                throw std::runtime_error("Shared element type has changed.");
        }
    }
    return reuse;
}

static QVector<int> pasteMany(DmxWriter &out,const QByteArray &payload,const QVector<QByteArray> &guids,
                              const dmx::Document *sameDocument,const QSet<QByteArray> &borrowed){
    if(payload.size()>INT_MAX)throw std::runtime_error("Element file is too large.");
    dmx::Document src(dmx::Bytes(payload.begin(),payload.end()));
    return transferGraph(out,src,payload,rootIndices(src,guids),false,
                         borrowedTargets(src,sameDocument,borrowed),nullptr);
}

// Empty IDs represent null array entries. They have a position but no graph root.
static QVector<QByteArray> populated(const QVector<QByteArray> &ids){
    QVector<QByteArray> out;
    for(const auto &id:ids)if(!id.isEmpty())out.append(id);
    return out;
}
static QVector<int> pasteSlots(DmxWriter &out,const QByteArray &payload,const QVector<QByteArray> &ids,
                               const dmx::Document *sameDocument,const QSet<QByteArray> &borrowed){
    const auto live=populated(ids);
    if(live.isEmpty())return QVector<int>(ids.size(),-1);
    auto copied=pasteMany(out,payload,live,sameDocument,borrowed);
    if(copied.size()!=live.size())throw std::runtime_error("Incomplete clipboard graph.");
    if(live.size()==ids.size())return copied;
    QVector<int> result;
    int i=0;
    for(const auto &id:ids)result.append(id.isEmpty()?-1:copied[i++]);
    return result;
}

static int paste(DmxWriter &out,const QByteArray &payload,const dmx::Document *sameDocument=nullptr,
                 const QSet<QByteArray> &borrowed={}){
    if(payload.size()>INT_MAX)throw std::runtime_error("Element file is too large.");
    dmx::Document src(dmx::Bytes(payload.begin(),payload.end()));
    return transferGraph(out,src,payload,{0},false,borrowedTargets(src,sameDocument,borrowed),nullptr).front();
}
}
