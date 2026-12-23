static QByteArray tauntQci(const TauntExport &t,const QVector<TauntSound> &){
    const qint64 count=qint64(t.end)-t.first;
    if(count<=0 || count>INT_MAX || !qIsFinite(t.fps) || t.fps<=0)return {};

    const QString stem=QFileInfo(QDir::fromNativeSeparators(t.file)).completeBaseName();
    if(stem.isEmpty() || stem.contains('"'))return {};
    bool quoteName=false;
    for(QChar c:stem){
        if(c.unicode()<32 || c.unicode()==127)return {};
        if(!c.isLetterOrNumber() && c!='_' && c!='-' && c!='.')quoteName=true;
    }

    const QByteArray name=stem.toUtf8(),layer="layer_"+name;
    const QByteArray animation='"'+name+".dmx\"";
    const auto token=[&](const QByteArray &value){return quoteName?'"'+value+'"':value;};
    const QByteArray rate=QByteArray::number(t.fps,'f',6);
    const int frames=int(count),last=frames-1;
    const int fadeIn=qBound(1,t.blendIn,frames)-1;
    const int fadeOut=qMax(fadeIn,frames-qBound(1,t.blendOut,frames));

    QByteArray result="$sequence "+token(layer)+' '+animation+" fps "+rate+" hidden\n";
    result+="$sequence "+token(name)+' '+animation+" fps "+rate+" noanimation {\n";
    result+=" numframes "+QByteArray::number(frames)+'\n';
    result+=" blendlayer "+token(layer)+" 0 "+QByteArray::number(fadeIn)+' '+
        QByteArray::number(fadeOut)+' '+QByteArray::number(last)+'\n';
    if(t.hide){
        const int unhide=qBound(0,t.hideEnd,last);
        const int hide=qBound(0,t.hideStart,qMax(0,unhide-1));
        result+=" event AE_WPN_HIDE "+QByteArray::number(hide)+'\n';
        result+=" event AE_WPN_UNHIDE "+QByteArray::number(unhide)+'\n';
    }
    // Retail puts sound metadata in the DMX; the QCI contains only animation
    // and weapon visibility directives.
    result+="}\n";
    return result;
}
