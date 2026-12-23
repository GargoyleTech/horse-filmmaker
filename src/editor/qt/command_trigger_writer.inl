namespace SessionFile {

inline void addCommandTrigger(DmxWriter &out,const dmx::Document &src,int laneId,int tick,
                              double fps,const QByteArray &command,const QByteArray &guid){
    if(!qIsFinite(fps) || fps<1 || fps>10000)
        throw std::runtime_error("Invalid frame rate for a command trigger.");

    // DmeFramerate_t represents integer and NTSC rates as fractions.
    // DmeTime_t truncates each positive frame count independently.
    const float rate=float(fps);
    const float ntscRate=rate*1001.0f/1000.0f;
    const bool ntsc=qAbs(rate-qRound(rate))>=0.001f &&
                    qAbs(ntscRate-qRound(ntscRate))<0.001f;
    const int numerator=qRound(ntsc?ntscRate:rate);
    const int denominator=ntsc?10010:10000;
    const int oneFrame=denominator/numerator;
    const int twoFrames=(2*denominator)/numerator;
    const qint64 start=qint64(tick)-oneFrame;
    if(start<INT_MIN || start+twoFrames>INT_MAX)
        throw std::runtime_error("The command trigger is outside the supported time range.");

    const int clip=out.add("DmeChannelsClip","command channelsclip",guid);
    const int timeFrame=out.add("DmeTimeFrame","unnamed");
    const int channel=out.add("DmeChannel","activate command channel");
    const int log=out.add("DmeBoolLog","active log");
    const int layer=out.add("DmeBoolLogLayer","bool log");
    const int gameCommand=out.add("DmeGameCommand","command");

    out.set(timeFrame,"start",7,word(int(start)));
    out.set(timeFrame,"duration",7,word(twoFrames));
    out.set(timeFrame,"offset",7,word(0));
    out.set(timeFrame,"scale",3,real(1));

    out.set(clip,"timeFrame",1,word(timeFrame));
    out.set(clip,"color",8,word(0));
    out.set(clip,"text",5,out.text(""));
    out.set(clip,"mute",4,flag(false));
    out.set(clip,"trackGroups",15,refs({}));
    out.set(clip,"displayScale",3,real(1));
    out.set(clip,"channels",15,refs({channel}));

    out.set(channel,"fromElement",1,word(-1));
    out.set(channel,"fromAttribute",5,out.text(""));
    out.set(channel,"fromIndex",2,word(0));
    out.set(channel,"toElement",1,word(gameCommand));
    out.set(channel,"toAttribute",5,out.text("active"));
    out.set(channel,"toIndex",2,word(0));
    out.set(channel,"mode",2,word(3)); // CM_PLAY
    out.set(channel,"log",1,word(log));

    out.set(log,"layers",15,refs({layer}));
    out.set(log,"curveinfo",1,word(-1));
    out.set(log,"usedefaultvalue",4,flag(false));
    out.set(log,"defaultvalue",4,flag(false));
    out.set(log,"bookmarks",21,word(0));
    // The insertion tick is one frame into child media time. The preceding
    // tick keeps the command inactive until the requested time.
    out.set(layer,"times",21,word(2)+word(oneFrame-1)+word(oneFrame));
    out.set(layer,"curvetypes",16,word(0));
    out.set(layer,"values",18,word(2)+flag(false)+flag(true));
    out.set(layer,"compressed",6,word(0));

    out.set(gameCommand,"active",4,flag(false));
    out.set(gameCommand,"command",5,out.text(command));
    out.appendRefs(src,0,"miscBin",{gameCommand});
    out.appendRefs(src,laneId,"children",{clip});
}

} // namespace SessionFile
