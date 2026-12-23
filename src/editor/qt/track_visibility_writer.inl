namespace TrackGroupEdit {
static QByteArray setVisibility(const QByteArray &before,QString filmId,
                                const QMap<QString,bool> &visibility,
                                const QMap<QString,QString> &names){
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    if(src.nodes.empty())throw std::runtime_error("The session is empty.");
    const int film=filmId.isEmpty()?src[0].ref("activeClip"):Transfer::find(src,filmId);
    if(film<0 || src[film].type!="DmeFilmClip")
        throw std::runtime_error("Could not find the selected movie or shot.");
    const auto groups=readList(src,film,"trackGroups");
    const int subClip=src[film].ref("subClipTrackGroup");
    auto target=[&](const QString &id){
        const int group=Transfer::find(src,id);
        if(group<0 || src[group].type!="DmeTrackGroup" ||
           (group!=subClip && std::find(groups.begin(),groups.end(),group)==groups.end()))
            throw std::runtime_error("Could not find the selected track group in this clip.");
        return group;
    };
    QMap<int,bool> changes;
    QMap<int,QByteArray> labels;
    for(auto it=visibility.constBegin();it!=visibility.constEnd();++it)
        changes.insert(target(it.key()),it.value());
    for(auto it=names.constBegin();it!=names.constEnd();++it){
        const int group=target(it.key());
        const QByteArray label=it.value().toUtf8();
        if(it.value().trimmed().isEmpty() || label.contains('\0'))
            throw std::runtime_error("Enter a name for the timeline row.");
        labels.insert(group,label);
    }
    if(changes.isEmpty() && labels.isEmpty())return before;
    DmxWriter out;
    out.import(src,before);
    for(auto it=changes.constBegin();it!=changes.constEnd();++it)
        out.replaceField(src,it.key(),"visible",4,flag(it.value()));
    for(auto it=labels.constBegin();it!=labels.constEnd();++it)
        out.rename(it.key(),it.value());
    return out.encode();
}
}

