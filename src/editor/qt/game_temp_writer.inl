// The movie host triggers an active channel when its clip's first tick
// crosses the playhead, even if the short clip falls between two frames.
static int writeTempsForTake(DmxWriter &doc,const QVector<GameTempEvent> &events,const QVector<int> &ticks,
                             QMap<QByteArray,QVector<int>> &models,QMap<QByteArray,QVector<int>> &clips,
                             const QMap<int,int> &modelNodes){
    int count=0;
    for(const auto &event:events){
        int i=event.frame;
        if(i<0 || i>=ticks.size() || !(event.fraction>0 && event.fraction<=1))
            throw std::runtime_error("Invalid effect time in the game recording.");
        qint64 onset=ticks[i];
        if(i){
            qint64 previous=ticks[i-1];
            if(onset<=previous)throw std::runtime_error("Invalid recording clock for game effects.");
            onset=previous+qMax<qint64>(1,qRound64(event.fraction*(onset-previous)));
        }
        if(onset<=INT_MIN || onset>INT_MAX-29)
            throw std::runtime_error("Effect time exceeds the session limit.");

        auto label=QByteArray(event.name.c_str());
        int node=doc.add("DmeGameTempEnt",label),transform=doc.add("DmeTransform","unnamed");
        doc.set(transform,"position",10,real(0)+real(0)+real(0));
        doc.set(transform,"orientation",13,real(0)+real(0)+real(0)+real(1));
        doc.set(node,"transform",1,word(transform));doc.set(node,"shape",1,word(-1));
        doc.set(node,"visible",4,flag(true));doc.set(node,"children",15,word(0));
        for(const auto &entry:event.fields){
            auto attr=QByteArray(entry.first.c_str());
            auto &v=entry.second;
            switch(v.kind){
            case GameTempValue::Integer:doc.set(node,attr,2,word(v.integer));break;
            case GameTempValue::Number:
                if(!qIsFinite(v.number))throw std::runtime_error("Invalid numeric value in a recorded effect.");
                doc.set(node,attr,3,real(v.number));break;
            case GameTempValue::Text:doc.set(node,attr,5,doc.text(QByteArray(v.text.c_str())));break;
            case GameTempValue::Rgba:doc.set(node,attr,8,QByteArray(v.color,4));break;
            }
        }
        if(event.modelId>0 && modelNodes.contains(event.modelId))
            doc.set(node,"entindex",1,word(modelNodes.value(event.modelId)));

        ChannelWriter writer(doc,label+"_ChannelsClip");
        Series active;active.visibility(0,false);active.visibility(1,true);
        active.write(writer,node,"active",4,label+" channel");
        models["Effects"]<<node;
        clips["Effects"]<<writer.channelClip(int(onset-1),30,0);
        ++count;
    }
    return count;
}
