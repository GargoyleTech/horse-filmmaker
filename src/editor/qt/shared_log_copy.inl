// Detach one channel's shared log by copying its private animation data.
// Scalar, vector and orientation logs store bookmarks as arrays on the log.
namespace SharedLogs {
static QString detach(const dmx::Document &src,QByteArray &data,int channel){
    auto tr=[](const char *message){return QObject::tr(message);};
    try{
        const int count=int(src.nodes.size());
        if(channel<0 || channel>=count || src[channel].type!="DmeChannel")
            return tr("Select a valid animation channel.");
        const auto channelLog=src[channel].find("log");
        if(!channelLog || channelLog->kind!=1 || channelLog->refs.size()!=1 || channelLog->refs[0]<0)
            return tr("The channel does not have a local animation log.");
        const int log=channelLog->refs[0];
        const auto &owner=src[log];
        QByteArray expected;
        if(owner.type=="DmeFloatLog")expected="DmeFloat";
        else if(owner.type=="DmeVector3Log")expected="DmeVector3";
        else if(owner.type=="DmeQuaternionLog")expected="DmeQuaternion";
        else return tr("This animation log type cannot be made independent.");
        int users=0;
        for(const auto &node:src.nodes){
            if(node.type!="DmeChannel")continue;
            auto a=node.find("log");
            if(a && a->kind==1 && a->refs.size()==1 && a->refs[0]==log)++users;
        }
        if(users<2)return tr("The selected channel already has an independent animation log.");
        auto layers=owner.find("layers");
        if(!layers || layers->kind!=15 || layers->refs.empty() || !layers->strings.empty())
            return tr("The animation log has invalid layer references.");
        QSet<int> graph;graph.insert(log);
        for(int i:layers->refs){
            if(i<0 || i>=count || graph.contains(i) || src[i].type!=dmx::View((expected+"LogLayer").constData()))
                return tr("The animation log has missing, duplicated or incompatible layers.");
            graph.insert(i);
        }
        auto curve=owner.find("curveinfo");
        if(curve){
            if(curve->kind!=1 || curve->refs.size()!=1 || curve->refs[0]==-2)
                return tr("The animation log has unsupported curve information.");
            int i=curve->refs[0];
            if(i>=0){
                if(i>=count || graph.contains(i) || src[i].type!=dmx::View((expected+"CurveInfo").constData()))
                    return tr("The animation log has incompatible curve information.");
                graph.insert(i);
            }
        }
        // Unknown cross-graph and external references cannot safely become
        // independent. Internal element links are remapped below.
        for(int i:graph)for(const auto &a:src[i].attrs)if(a.base()==1){
            if((a.kind!=1 && a.kind!=15) || !a.strings.empty())
                return tr("The animation log contains external references.");
            for(int r:a.refs)if(r < -1 || (r>=0 && !graph.contains(r)))
                return tr("The animation log refers to an unsupported element.");
        }
        SessionFile::DmxWriter out;out.import(src,data);
        QMap<int,int> copies;
        // Keep order stable so the resulting data is easier to inspect.
        QList<int> ids=graph.values();std::sort(ids.begin(),ids.end());
        for(int i:ids)copies.insert(i,out.duplicateNode(i));
        for(int i:ids)for(const auto &a:src[i].attrs)if(a.base()==1){
            QByteArray value;if(a.kind==15)value=SessionFile::word(int(a.refs.size()));
            for(int r:a.refs)value+=SessionFile::word(r<0?r:copies.value(r));
            QByteArray name(a.name.data(),int(a.name.size()));
            out.replaceFieldFrom(src,i,copies.value(i),name.constData(),a.kind,value);
        }
        out.replaceField(src,channel,"log",1,SessionFile::word(copies.value(log)));
        data=out.encode();
        return {};
    }catch(const std::exception &e){
        return QObject::tr("Could not copy the animation log. %1").arg(QString::fromLocal8Bit(e.what()));
    }
}
}
