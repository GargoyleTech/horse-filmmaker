// The caller commits both arrays after adding the particle clips as well.
static void writeAseFxMedia(SessionFile::DmxWriter &doc,int /*parentDag*/,int /*trackGroup*/,int start,
                            const ModelPose *flash,const ModelPose &origin,const QString &sound,int soundDuration,
                            QVector<int> &children,QVector<int> &tracks){
    using namespace SessionFile;
    auto addTrack=[&](const QByteArray &name,int type,int clip){
        int track=doc.add("DmeTrack",name);
        doc.set(track,"children",15,refs({clip}));doc.set(track,"clipType",2,word(type));
        doc.set(track,"collapsed",4,flag(type==0));doc.set(track,"synched",4,flag(true));
        doc.set(track,"mute",4,flag(false));doc.set(track,"volume",3,real(1));
        doc.set(track,"displayScale",3,real(1));
        tracks<<track;
    };
    const auto &pose=flash?*flash:origin;
    const QVector3D pos(pose.x,pose.y,pose.z);
    const auto rotation=QQuaternion::fromAxisAndAngle(0,0,1,pose.yaw)
                       *QQuaternion::fromAxisAndAngle(0,1,0,pose.pitch)
                       *QQuaternion::fromAxisAndAngle(1,0,0,pose.roll);
    if(flash){
        if(start>INT_MAX-30)throw std::runtime_error("Light clip exceeds the session time limit.");
        const auto light=pos+rotation.rotatedVector(QVector3D(1,1,0));
        const QByteArray label="TE_DynamicLight";
        int node=doc.add("DmeGameTempEnt",label),transform=doc.add("DmeTransform","unnamed");
        doc.set(transform,"position",10,real(0)+real(0)+real(0));
        doc.set(transform,"orientation",13,real(0)+real(0)+real(0)+real(1));
        doc.set(node,"transform",1,word(transform));doc.set(node,"shape",1,word(-1));
        doc.set(node,"visible",4,flag(true));doc.set(node,"children",15,refs({}));
        doc.set(node,"te",2,word(0));doc.set(node,"duration",3,real(250));
        doc.set(node,"originx",3,real(light.x()));doc.set(node,"originy",3,real(light.y()));
        doc.set(node,"originz",3,real(light.z()));
        doc.set(node,"radius",3,real(105));doc.set(node,"decay",3,real(2100));
        doc.set(node,"color",8,QByteArray::fromHex("ffc04000"));doc.set(node,"exponent",2,word(5));
        doc.set(node,"lightindex",2,word(0x40000005));
        // CreateTempEnt starts one tick before activation, at the insertion tick.
        ChannelWriter writer(doc,label+"_ChannelsClip");
        GameEntityFile::Series active;
        active.visibility(0,false);active.visibility(1,true);
        active.write(writer,node,"active",4,label+" channel");
        children<<node;
        addTrack("Effects",0,writer.channelClip(start,30,0));
    }
    if(soundDuration<=0 || sound.isEmpty())return;
    if(start>INT_MAX-soundDuration)throw std::runtime_error("Sound clip exceeds the session time limit.");
    const auto name=QFileInfo(sound).completeBaseName().toUtf8();
    int clip=doc.add("DmeSoundClip",name),tf=doc.add("DmeTimeFrame","unnamed"),snd=doc.add("DmeGameSound",name);
    doc.set(tf,"start",7,word(start));doc.set(tf,"duration",7,word(soundDuration));
    doc.set(tf,"offset",7,word(0));doc.set(tf,"scale",3,real(1));
    doc.set(clip,"timeFrame",1,word(tf));doc.set(clip,"sound",1,word(snd));
    doc.set(clip,"mute",4,flag(false));doc.set(clip,"trackGroups",15,refs({}));doc.set(clip,"showwave",4,flag(true));
    doc.set(clip,"fadeIn",7,word(0));doc.set(clip,"fadeOut",7,word(0));
    doc.set(clip,"displayScale",3,real(1));doc.set(clip,"color",8,word(0));doc.set(clip,"text",5,doc.text(""));
    doc.set(snd,"soundname",5,doc.text(sound.toUtf8()));doc.set(snd,"gameSoundName",5,doc.text(sound.toUtf8()));
    doc.set(snd,"volume",3,real(.75f));doc.set(snd,"level",2,word(150));
    doc.set(snd,"pitch",2,word(100));doc.set(snd,"static",4,flag(false));
    doc.set(snd,"channel",2,word(1));doc.set(snd,"flags",2,word(0));
    const auto dir=rotation.rotatedVector(QVector3D(1,0,0));
    doc.set(snd,"origin",10,real(pos.x())+real(pos.y())+real(pos.z()));
    doc.set(snd,"direction",10,real(dir.x())+real(dir.y())+real(dir.z()));
    addTrack("sound",1,clip);
}
