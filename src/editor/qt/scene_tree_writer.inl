namespace SceneTree {
// Run after all generated models, cameras, lights and particles are in
// the file. Their runtime handles change across undo but the GUIDs do not.
static QString write(QByteArray &bytes){
    if(edits.empty())return {};
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
        DmxWriter doc;doc.import(src,bytes);
        QMap<int,int> channelClip;
        QSet<QString> used;
        for(int i=0;i<int(src.nodes.size());++i){
            used.insert(guid(src,i));
            if(src[i].type=="DmeChannelsClip")for(int ch:src[i].refs("channels"))if(ch>=0)channelClip[ch]=i;
        }
        auto counts=referenceCounts(src);
        QSet<int> patched;
        for(int i=0;i<int(src.nodes.size());++i){
            if(src[i].type!="DmeFilmClip" || src[i].ref("scene")<0)continue;
            Graph graph;graph.read(src,i,counts);
            if(!edits.apply(guid(src,i),graph))return QObject::tr("The animation set hierarchy has changed.");
            for(auto it=graph.nodes.begin();it!=graph.nodes.end();++it){
                auto &n=it.value();
                if(n.created){
                    if(used.contains(it.key()))return QObject::tr("Duplicate group identifier.");
                    used.insert(it.key());
                    n.index=doc.add("DmeDag",n.label.toUtf8(),QByteArray::fromHex(it.key().toLatin1()));
                    int t=doc.add("DmeTransform","unnamed");
                    auto zero=real(0)+real(0)+real(0);
                    doc.set(t,"position",10,zero);doc.set(t,"orientation",13,zero+real(1));
                    doc.set(n.index,"transform",1,word(t));doc.set(n.index,"shape",1,word(-1));doc.set(n.index,"visible",4,flag(true));
                }else if(edits.names.contains(it.key()) && it.key()!=graph.root && n.visible){
                    int target=n.set>=0?n.set:n.index;
                    if(target<0)continue;
                    doc.rename(target,n.label.toUtf8());
                    if(n.set<0)continue;
                    // Find the set's own animation clip by its controls.
                    // Extra rig, eye or scale clips keep their own names.
                    QMap<int,int> hits;
                    for(int c:src[n.set].refs("controls"))if(c>=0)
                        for(auto key:{"positionChannel","orientationChannel","channel","leftvaluechannel","rightvaluechannel"}){
                            int clip=channelClip.value(src[c].ref(key),-1);
                            if(clip>=0 && name(src[clip])==name(src[n.set]))++hits[clip];
                        }
                    int best=-1;
                    for(int clip:hits.keys())if(hits.value(clip)>hits.value(best))best=clip;
                    if(best>=0)doc.rename(best,n.label.toUtf8());
                }
            }
            // Orphaned groups must not keep a second parent reference
            // to children that have just moved up a level.
            for(int j:graph.detached)doc.replaceField(src,j,"children",15,word(0));
            for(auto id:graph.dirty)if(graph.nodes.contains(id)){
                auto n=graph.nodes.value(id);
                if(patched.contains(n.index))return QObject::tr("The same group belongs to multiple shots.");
                patched.insert(n.index);
                QVector<int> children;
                for(auto child:n.children){
                    int index=child.isEmpty()?-1:graph.nodes.value(child).index;
                    if(index<0 && !child.isEmpty())return QObject::tr("Missing scene child while saving groups.");
                    children<<index;
                }
                if(n.created)doc.set(n.index,"children",15,indexList(children));
                else doc.replaceField(src,n.index,"children",15,indexList(children));
            }
        }
        bytes=doc.encode();return {};
    }catch(const std::exception &err){return QString::fromLocal8Bit(err.what());}
}
}
