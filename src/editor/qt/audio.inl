#include "audio_spatial_math.h"
static bool audioListenerAt(qint64 sample,CameraPose &pose,QString *shotIdentity);
// PCM sources are read from Source's mounted filesystem. The mix is streamed
// in short blocks, so changing a clip never requires rendering a whole WAV.
struct Pcm {
    QByteArray bytes,sentence;
    int rate=0,channels=0,loopStart=-1;
    QVector<int> peaks;
    // Whole-file |sample| maximum. CWaveFormCache::Rebuild (0x18dc50)
    // normalises every waveform column against it.
    int maxPeak=0;
    int count()const{return bytes.size()/(2*channels);}
    // Source loops from the first RIFF cue or forward sampler loop to
    // EOF. A flagged stream with no embedded marker repeats in full.
    int loop(bool repeating)const{
        return loopStart>=0 && loopStart<count()?loopStart:(repeating?0:-1);
    }
    double wrap(double pos,int from)const{
        return pos>=count() && from>=0 ? from+std::fmod(pos-count(),double(count()-from)) : pos;
    }
    int peak(double pos,double span,int from)const{
        if(pos+span<0)return 0;
        int level=0;
        auto scan=[&](double first,double last){
            int lo=int(qMax(0.,first)/128.);
            int hi=qMin(peaks.size(),int(qMin(double(count()),last)/128.)+1);
            for(int j=lo;j<hi;++j)level=qMax(level,peaks[j]);
        };
        pos=wrap(pos,from);
        if(pos>=count())return 0;
        scan(pos,pos+span);
        if(from>=0 && pos+span>=count())scan(from,from+(pos+span-count()));
        return level;
    }
    int sample(int frame,int ch)const{
        return ((const qint16*)bytes.constData())[frame*channels+(channels==1?0:ch)];
    }
};
static QMap<QString,Pcm> waves;
static bool supportedSoundPath(const QString &path){
    return path.endsWith(".wav",Qt::CaseInsensitive) || path.endsWith(".mp3",Qt::CaseInsensitive);
}
static QString soundEncoder(){
    auto exe=QString::fromLocal8Bit(qgetenv("SFM_QT_FFMPEG"));
    return exe.isEmpty()?QString::fromLocal8Bit(qgetenv("SystemRoot"))+"/System32/ffmpeg.exe":exe;
}
static bool decodeWave(Pcm &wave,const char *p,int bytes,QString &error);
// Mounted files may live inside VPK archives. Decode the bytes supplied by
// Source using a fixed demuxer and temporary files for gapless MP3 seeking.
static bool decodeCompressed(Pcm &wave,const char *format,const char *src,int bytes,QString &error,int channels=2){
    QTemporaryFile input,output;
    if(!input.open() || input.write(src,bytes)!=bytes || !input.flush()){
        error=QObject::tr("Could not stage the decoder input. %1").arg(input.errorString());return false;
    }
    if(!output.open()){
        error=QObject::tr("Could not open the decoder output. %1").arg(output.errorString());return false;
    }
    input.close();
    QProcess decoder;
    const bool preserveChannels=channels==0;
    if(preserveChannels)output.close();
    else decoder.setStandardOutputFile(output.fileName());
    const int limit=256*1024*1024;
    QStringList args;
    args<<"-nostdin"<<"-hide_banner"<<"-loglevel"<<"error"<<"-xerror"<<"-y"
        <<"-protocol_whitelist"<<"file"<<"-f"<<format<<"-i"<<input.fileName()
        <<"-map"<<"0:a:0"<<"-ar"<<"44100";
    if(!preserveChannels)args<<"-ac"<<QString::number(channels);
    args<<"-fs"<<QString::number(limit+4096);
    if(preserveChannels)args<<"-c:a"<<"pcm_s16le"<<"-f"<<"wav"<<output.fileName();
    else args<<"-f"<<"s16le"<<"pipe:1";
    const auto program=soundEncoder();
    decoder.start(program,args);
    if(!decoder.waitForStarted(5000)){
        error=QObject::tr("Could not start FFmpeg '%1'. %2").arg(program,decoder.errorString());return false;
    }
    if(decoder.state()!=QProcess::NotRunning && !decoder.waitForFinished(45000)){
        decoder.kill();decoder.waitForFinished(2000);
        error=QObject::tr("FFmpeg '%1' timed out after 45 seconds while decoding %2.").arg(program,QString::fromLatin1(format));
        return false;
    }
    if(decoder.exitStatus()!=QProcess::NormalExit || decoder.exitCode()){
        error=QObject::tr("FFmpeg '%1' failed while decoding %2 (exit %3). %4")
            .arg(program,QString::fromLatin1(format)).arg(decoder.exitCode())
            .arg(QString::fromLocal8Bit(decoder.readAllStandardError()).right(800));
        return false;
    }
    if(preserveChannels && !output.open()){
        error=QObject::tr("Could not reopen the decoder output. %1").arg(output.errorString());return false;
    }
    if(output.size()<=0 || output.size()>limit || (!preserveChannels && output.size()%(2*channels)) || !output.seek(0)){
        error=QObject::tr("FFmpeg returned invalid PCM (%1 bytes, maximum 256 MiB).").arg(output.size());
        return false;
    }
    if(preserveChannels){
        QByteArray decoded=output.readAll();
        if(decoded.size()!=output.size() || !decodeWave(wave,decoded.constData(),decoded.size(),error) ||
           wave.channels<1 || wave.channels>2){
            if(error.isEmpty())error=QObject::tr("FFmpeg returned invalid mono or stereo PCM.");
            return false;
        }
        return true;
    }
    wave.channels=channels;wave.rate=44100;wave.bytes=output.readAll();
    if(wave.bytes.size()==output.size())return true;
    error=QObject::tr("Could not read the complete decoded PCM. %1").arg(output.errorString());
    return false;
}
static bool decodeWave(Pcm &wave,const char *p,int bytes,QString &error){
    if(bytes<12 || memcmp(p,"RIFF",4) || memcmp(p+8,"WAVE",4))return false;
    auto word=[&](int i){quint16 n;memcpy(&n,p+i,2);return n;};
    auto dword=[&](int i){quint32 n;memcpy(&n,p+i,4);return n;};
    quint32 marker=0xffffffffu;
    int tag=0,bits=0,align=0,size=0;
    const char *src=nullptr;
    for(int i=12;i<=bytes-8;){
        quint32 len;memcpy(&len,p+i+4,4);
        if(len>quint32(bytes-i-8))return false;
        int b=i+8;
        if(!memcmp(p+i,"fmt ",4)){
            if(len<16)return false;
            tag=word(b);wave.channels=word(b+2);memcpy(&wave.rate,p+b+4,4);
            align=word(b+12);bits=word(b+14);
            if(tag==0xfffe){
                // KSDATAFORMAT_SUBTYPE_* with the standard audio GUID tail.
                static const unsigned char tail[]={0,0,0,0,16,0,128,0,0,170,0,56,155,113};
                if(len<40 || word(b+16)<22 || memcmp(p+b+26,tail,sizeof(tail)))return false;
                tag=word(b+24);
                if((tag==1 || tag==3) && word(b+18)>bits)return false;
            }
        }else if(!memcmp(p+i,"VDAT",4) && len<4*1024*1024)wave.sentence=QByteArray(p+b,int(len));
        else if(!memcmp(p+i,"cue ",4) && len>=28 && dword(b)>0)marker=dword(b+24);
        else if(!memcmp(p+i,"smpl",4) && len>=60 && dword(b+28)>0 && !dword(b+40))marker=dword(b+44);
        else if(!memcmp(p+i,"data",4)){src=p+b;size=int(len);}
        i=b+int(len)+(len&1);
    }
    if(!src || !size || !tag || wave.channels<1 || wave.channels>32 || wave.rate<1000 || wave.rate>384000)return false;
    if(marker<quint32(INT_MAX))wave.loopStart=int(marker);
    auto decode=[&](){
        int originalRate=wave.rate;
        if(!decodeCompressed(wave,"wav",p,bytes,error,wave.channels==1?1:2))return false;
        if(wave.loopStart>=0){
            auto loop=qRound64(double(wave.loopStart)*wave.rate/originalRate);
            wave.loopStart=loop<wave.count()?int(loop):-1;
        }
        return true;
    };
    if(tag==2 || tag==6 || tag==7 || tag==17 || tag==0x50 || tag==0x55)return decode();
    if(!((tag==1 && (bits==8 || bits==16 || bits==24 || bits==32)) ||
         (tag==3 && (bits==32 || bits==64)))){
        error=QObject::tr("Unsupported WAV format %1 (%2 bits, %3 channels, %4 Hz).")
            .arg(tag).arg(bits).arg(wave.channels).arg(wave.rate);
        return false;
    }
    const int stride=bits/8;
    if(align!=stride*wave.channels || size%align)return false;
    if(wave.channels>2)return decode();
    if(tag==1 && bits==16){wave.bytes=QByteArray(src,size);return true;}
    // The mixer, waveform and phoneme analyzer all consume signed 16-bit
    // samples. Valid bits in extensible integer PCM are left aligned.
    wave.bytes.resize((size/stride)*2);
    auto out=reinterpret_cast<qint16*>(wave.bytes.data());
    for(int i=0;i<size/stride;++i,src+=stride){
        if(tag==3){
            double value;
            if(bits==32){float v;memcpy(&v,src,4);value=v;}else memcpy(&value,src,8);
            out[i]=qIsFinite(value)?qint16(qRound(qBound(-32768.,value*32768.,32767.))):0;
        }else if(bits==8)out[i]=qint16((int((unsigned char)*src)-128)*256);
        else memcpy(out+i,src+stride-2,2);
    }
    return true;
}
static QSet<QString> waveWarnings;
static void audioWarning(const QString &path,const QString &reason){
    if(waveWarnings.size()>=256)return;
    const QString key=QDir::fromNativeSeparators(path).toLower()+"\n"+reason;
    if(waveWarnings.contains(key))return;
    waveWarnings.insert(key);
    editorWarning("audio",QObject::tr("'%1': %2").arg(path,reason));
}
void QtAudioReadWarning(const char *path,const char *reason){audioWarning(utf(path),utf(reason));}
bool QtWave(const char *path,const void *data,int bytes){
    if(!path || !data || bytes<1 || bytes>128*1024*1024)return false;
    const char *p=static_cast<const char*>(data);
    Pcm wave;
    QString error;
    bool decoded=false;
    if(bytes>=4 && !memcmp(p,"RIFF",4)){
        decoded=decodeWave(wave,p,bytes,error);
        if(!decoded && error.isEmpty())error=QObject::tr("Malformed or incomplete RIFF/WAVE data.");
    }else if(utf(path).endsWith(".mp3",Qt::CaseInsensitive))decoded=decodeCompressed(wave,"mp3",p,bytes,error,0);
    else error=QObject::tr("Expected a RIFF/WAVE or MP3 sound file.");
    if(!decoded){audioWarning(utf(path),error);return false;}
    for(int i=0;i<wave.count();i+=128){
        int peak=0;
        for(int j=i;j<qMin(i+128,wave.count());++j)
            peak=qMax(peak,qMax(qAbs(wave.sample(j,0)),qAbs(wave.sample(j,1))));
        wave.peaks<<peak;
        wave.maxPeak=qMax(wave.maxPeak,peak);
    }
    waves[utf(path)]=wave;return true;
}
struct PreviewMix {
    enum {Rate=44100,Frames=2205,Blocks=8};
    struct Buffer {WAVEHDR header={};short pcm[2*Frames];};
    Buffer buffers[Blocks];
    HWAVEOUT device=0;
    UINT activeDevice=WAVE_MAPPER;
    static QStringList outputDevices(){
        QStringList list{QObject::tr("System Default")};
        const UINT count=waveOutGetNumDevs();
        for(UINT i=0;i<count;++i){
            WAVEOUTCAPSW info={};
            if(waveOutGetDevCapsW(i,&info,sizeof info)==MMSYSERR_NOERROR && info.szPname[0])
                list<<QString::fromWCharArray(info.szPname);
            else list<<QObject::tr("Output Device %1").arg(i+1);
        }
        return list;
    }
    static UINT resolveOutputDevice(const QString &name){
        if(name.isEmpty() || !name.compare(QObject::tr("System Default"),Qt::CaseInsensitive))
            return WAVE_MAPPER;
        const UINT count=waveOutGetNumDevs();
        for(UINT i=0;i<count;++i){
            WAVEOUTCAPSW info={};
            if(waveOutGetDevCapsW(i,&info,sizeof info)==MMSYSERR_NOERROR && info.szPname[0]){
                if(!QString::fromWCharArray(info.szPname).compare(name,Qt::CaseInsensitive))
                    return i;
            }
        }
        return WAVE_MAPPER;
    }
    static void applyMonitorGain(short *pcm,int frames){
        const float gain=qBound(0.f,gOptions.monitorVolume,1.f);
        if(gain>=0.9999f)return;
        const int count=frames*2;
        if(gain<=0.0001f){std::memset(pcm,0,size_t(count)*sizeof(short));return;}
        for(int i=0;i<count;++i)pcm[i]=short(qRound(float(pcm[i])*gain));
    }
    int revision=-1;
    qint64 cursor=0;
    static qint64 samples(int ticks){return qint64(std::nearbyint(ticks*double(Rate)/10000.));}
    static qint64 frameSample(int f){return qint64(std::nearbyint(f*double(Rate)/s.fps));}
    struct Envelope{
        qint64 begin,end,in,out;
        float volume;
        Envelope(const QtClipRef &r,const ClipState &a):
            begin(samples(r.global(r.film,a.start))),end(samples(r.global(r.film,a.end()))),
            in(samples(r.fadeIn)),out(samples(r.fadeOut)),volume(r.volume){}
        float gain(qint64 sample)const{
            float level=volume;
            if(in>0 && sample-begin<in)level*=float(sample-begin)/in;
            if(out>0 && end-sample<out)level*=float(end-sample)/out;
            return level;
        }
    };
    QSet<QString> auditionIds;
    qint64 auditionEnd=0;
    static void render(short *pcm,qint64 start,int frames,const QSet<QString> *audition=nullptr,float stemGain=-1.f){
        // Split at picture cuts so each listener interpolation stays within
        // one shot and never crosses into a different scene camera.
        for(const auto &clip:s.clips)if(!clip.lane && clip.ref.global && clip.ref.film){
            qint64 cuts[]={samples(clip.ref.global(clip.ref.film,clip.state.start)),
                           samples(clip.ref.global(clip.ref.film,clip.state.end()))};
            for(qint64 cut:cuts)if(cut>start && cut<start+frames){
                int first=int(cut-start);render(pcm,start,first,audition,stemGain);
                render(pcm+first*2,cut,frames-first,audition,stemGain);return;
            }
        }
        bool needListener=false;
        for(const auto &clip:s.clips){
            if(audition && !audition->contains(clip.id))continue;
            if(!clip.lane || !clip.ref.gameSound || clip.ref.soundLevel<=0 || clip.ref.soundLevel>255)continue;
            auto wave=waves.constFind(clip.wave);
            if(wave==waves.constEnd() || wave->channels!=1)continue;
            Envelope bounds(clip.ref,clip.state);
            if(start<bounds.end && start+frames>bounds.begin){needListener=true;break;}
        }
        CameraPose listenerA={},listenerB={};QString shotA,shotB;
        bool spatial=needListener && audioListenerAt(start,listenerA,&shotA) &&
            audioListenerAt(start+frames-1,listenerB,&shotB) && shotA==shotB;
        QVector<float> mix(frames*2,0.f);
        for(const auto &c:s.clips){
            auto a=c.state;
            if(!c.lane || (audition?!audition->contains(c.id):(s.excludedBySolo(c) || a.muted || a.trackMuted)))continue;
            Envelope level(c.ref,a);
            if(audition)level.volume=stemGain>=0.f?stemGain:qBound(0.f,c.mix.gain,1.f);
            if(!(level.volume>0) || !qIsFinite(level.volume))continue;
            qint64 begin=level.begin,end=level.end;
            if(start>=end || start+frames<=begin)continue;
            auto it=waves.constFind(c.wave);if(it==waves.constEnd())continue;
            const Pcm &wave=it.value();
            qint64 first=qMax(start,begin),last=qMin(start+frames,end);
            if(c.ref.ownerShot){
                auto owner=soundOwner(c.ref);
                if(!owner || (!audition && (s.pictureGroupMuted || owner->state.muted || owner->state.trackMuted)))continue;
                // Trim at the picture cut without restarting media or fades.
                first=qMax(first,samples(owner->ref.global(owner->ref.film,owner->state.start)));
                last=qMin(last,samples(owner->ref.global(owner->ref.film,owner->state.end())));
            }
            double rate=double(c.ref.scale)*c.ref.pitch*wave.rate;
            double speed=rate*c.ref.parentScale/Rate;
            if(!qIsFinite(speed) || speed<=0)continue;
            double offset=std::nearbyint(a.offset*rate/10000.);
            int repeat=wave.loop(c.ref.looping);
            bool positional=spatial && c.ref.gameSound && wave.channels==1 &&
                            c.ref.soundLevel>0 && c.ref.soundLevel<=255;
            auto spatialGain=[&](const CameraPose &listener){
                AudioSpatial::Stereo result;
                double dx=c.ref.soundOrigin[0]-listener.x,dy=c.ref.soundOrigin[1]-listener.y,dz=c.ref.soundOrigin[2]-listener.z;
                double horizontal=std::hypot(dx,dy),distance=std::hypot(horizontal,dz);
                if(!std::isfinite(distance))return result;
                constexpr double degrees=57.29577951308232,radians=0.017453292519943295;
                double yaw=listener.yaw*radians,pitch=listener.pitch*radians,roll=listener.roll*radians;
                double rightX=-std::sin(roll)*std::sin(pitch)*std::cos(yaw)+std::cos(roll)*std::sin(yaw);
                double rightY=-std::sin(roll)*std::sin(pitch)*std::sin(yaw)-std::cos(roll)*std::cos(yaw);
                double rightYaw=std::atan2(rightY,rightX)*degrees;
                float sourceYaw=float(std::atan2(dy,dx)*degrees-rightYaw);
                float sourcePitch=float(std::atan2(-dz,horizontal)*degrees);
                result=AudioSpatial::stereo(sourceYaw,sourcePitch,distance<1e-5?1.f:0.f,false);
                float attenuation=AudioSpatial::distanceGain(c.ref.soundLevel,float(distance));
                result.left*=attenuation;result.right*=attenuation;
                return result;
            };
            AudioSpatial::Stereo firstGain,lastGain;
            if(positional){firstGain=spatialGain(listenerA);lastGain=spatialGain(listenerB);}
            for(qint64 i=first;i<last;++i){
                double pos=wave.wrap(offset+(i-begin)*speed,repeat);
                if(!(pos>=0 && pos<wave.count()))continue;
                int lo=int(pos),hi=lo+1;
                if(hi>=wave.count())hi=repeat<0?lo:repeat;
                float f=float(pos-lo),gain=level.gain(i);
                float blend=frames>1?float(i-start)/float(frames-1):0.f;
                float channels[2]={1.f,1.f};
                if(positional){
                    channels[0]=firstGain.left+(lastGain.left-firstGain.left)*blend;
                    channels[1]=firstGain.right+(lastGain.right-firstGain.right)*blend;
                }
                for(int ch=0;ch<2;++ch)
                    mix[int(i-start)*2+ch]+=gain*channels[ch]*((1-f)*wave.sample(lo,ch)+f*wave.sample(hi,ch));
            }
        }
        for(int i=0;i<frames*2;++i)pcm[i]=short(qRound(qBound(-32768.f,mix[i],32767.f)));
    }
    void stop(){
        auditionIds.clear();
        if(!device)return;
        waveOutReset(device);
        for(auto &b:buffers)if(b.header.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(device,&b.header,sizeof(WAVEHDR));
        waveOutClose(device);device=0;
    }
    ~PreviewMix(){stop();}
    int playbackStart=0,playbackEnd=-1;
    bool backwards=false;
    // One warning per run of failed paused-scrub opens, not one per tick.
    bool scrubFailed=false;
    static void deviceWarning(const char *call,MMRESULT code){
        wchar_t message[256]={};
        waveOutGetErrorTextW(code,message,_countof(message));
        editorWarning("audio",QObject::tr("Preview at frame %1, default WinMM device (44.1 kHz stereo PCM): %2 failed (%3) %4")
            .arg(s.frame).arg(QString::fromLatin1(call)).arg(code).arg(QString::fromWCharArray(message)));
    }
    // Render in source time, then convert only the preview buffer to
    // 44.1 kHz. Audition and movie export retain their original sample clock.
    int rate=8;
    QVector<short> scratch;
    static int shuttleSamples(short *dst,const short *src,int n,int rate,bool reverse,bool extra){
        auto sample=[&](int i,int ch){return int(src[2*(reverse?n-1-i+int(extra):i)+ch]);};
        int count=0;
        if(rate>=8){
            const int step=rate/8;
            for(int i=0;i<n;i+=step){
                int width=qMin(step,n-i);
                for(int ch=0;ch<2;++ch){
                    int sum=0;for(int j=0;j<width;++j)sum+=sample(i+j,ch);
                    dst[count*2+ch]=short(sum/width);
                }
                ++count;
            }
        }else{
            const int repeats=8/rate;
            for(int i=0;i<n;++i)for(int j=0;j<repeats;++j){
                for(int ch=0;ch<2;++ch){
                    int a=sample(i,ch),b=sample(qMin(i+1,n-1+int(extra)),ch);
                    dst[count*2+ch]=short(a+(b-a)*j/repeats);
                }
                ++count;
            }
        }
        return count;
    }
    bool play(int endFrame=-1,int firstFrame=0,bool reverse=false,QSet<QString> ids={},qint64 begin=0,qint64 end=0,int speed=8){
        rate=speed;stop();playbackEnd=endFrame;playbackStart=firstFrame;backwards=reverse;
        auditionIds=std::move(ids);auditionEnd=end;
        WAVEFORMATEX fmt={WAVE_FORMAT_PCM,2,Rate,Rate*4,4,16,0};
        activeDevice=resolveOutputDevice(gOptions.outputDevice);
        auto error=waveOutOpen(&device,activeDevice,&fmt,0,0,CALLBACK_NULL);
        if(error!=MMSYSERR_NOERROR){device=0;deviceWarning("waveOutOpen",error);return false;}
        scrubStart=-1;
        revision=s.audioRevision;cursor=auditionIds.isEmpty()?frameSample(s.frame):begin;
        for(auto &b:buffers){
            b.header={};b.header.lpData=(LPSTR)b.pcm;b.header.dwBufferLength=sizeof(b.pcm);
            error=waveOutPrepareHeader(device,&b.header,sizeof(WAVEHDR));
            if(error){deviceWarning("waveOutPrepareHeader",error);stop();return false;}
        }
        scrubFailed=false;
        return pump();
    }
    // CMovieDoc::SoundThink (0x2a05c0) restarts the sounds under the head
    // whenever paused preview time moves (dt != 0 or scrubbing). Nothing
    // pumps a paused mixer, so queue the whole slice through the session
    // mix (mute, solo, gains, spatial) here, with short edge ramps so that
    // back-to-back slices while dragging do not click. A slice still playing
    // is cut by waveOutReset, so a short fade-out from where it stopped is
    // queued ahead of the next slice.
    qint64 scrubStart=-1;
    bool scrub(int frame,qint64 count){
        if(count<=0)return true;
        // Failures in a run of paused scrubs warn once, not once per tick.
        auto fail=[&](const char *call,MMRESULT error){
            if(!scrubFailed)deviceWarning(call,error);
            scrubFailed=true;stop();return false;
        };
        qint64 fadeFrom=-1;
        const UINT targetDevice=resolveOutputDevice(gOptions.outputDevice);
        if(device && activeDevice!=targetDevice)stop();
        if(device){
            bool playing=false;
            for(const auto &b:buffers)if(b.header.dwFlags&WHDR_INQUEUE)playing=true;
            MMTIME position={};position.wType=TIME_SAMPLES;
            if(playing && scrubStart>=0 && waveOutGetPosition(device,&position,sizeof(position))==MMSYSERR_NOERROR &&
               position.wType==TIME_SAMPLES)
                fadeFrom=scrubStart+qint64(position.u.sample);
            waveOutReset(device);
        }else{
            WAVEFORMATEX fmt={WAVE_FORMAT_PCM,2,Rate,Rate*4,4,16,0};
            activeDevice=targetDevice;
            auto error=waveOutOpen(&device,activeDevice,&fmt,0,0,CALLBACK_NULL);
            if(error!=MMSYSERR_NOERROR){device=0;return fail("waveOutOpen",error);}
            for(auto &b:buffers){
                b.header={};b.header.lpData=(LPSTR)b.pcm;b.header.dwBufferLength=sizeof(b.pcm);
                error=waveOutPrepareHeader(device,&b.header,sizeof(WAVEHDR));
                if(error)return fail("waveOutPrepareHeader",error);
            }
        }
        scrubStart=-1;
        auditionIds.clear();auditionEnd=0;rate=8;backwards=false;
        playbackStart=frame;playbackEnd=frame;revision=s.audioRevision;
        int first=0;
        if(fadeFrom>=0){
            auto &b=buffers[0];
            const int n=96;
            render(b.pcm,fadeFrom,n);
            for(int i=0;i<n;++i)for(int ch=0;ch<2;++ch)b.pcm[i*2+ch]=short(b.pcm[i*2+ch]*(n-i)/(n+1));
            applyMonitorGain(b.pcm,n);
            b.header.dwBufferLength=n*4;
            const auto error=waveOutWrite(device,&b.header,sizeof(WAVEHDR));
            if(error)return fail("waveOutWrite",error);
            first=1;
        }
        const qint64 start=frameSample(frame);
        count=qMin<qint64>(count,qint64(Frames)*(Blocks-first));
        const qint64 end=start+count;
        const int ramp=int(qMin<qint64>(96,count/4));
        cursor=start;
        for(int k=first;k<Blocks && cursor<end;++k){
            auto &b=buffers[k];
            const int n=int(qMin<qint64>(Frames,end-cursor));
            render(b.pcm,cursor,n);
            for(int i=0;i<n;++i){
                const qint64 at=cursor+i,head=at-start,tail=end-1-at;
                const qint64 edge=qMin(head,tail);
                if(edge>=ramp)continue;
                for(int ch=0;ch<2;++ch)b.pcm[i*2+ch]=short(b.pcm[i*2+ch]*(edge+1)/(ramp+1));
            }
            applyMonitorGain(b.pcm,n);
            b.header.dwBufferLength=n*4;
            const auto error=waveOutWrite(device,&b.header,sizeof(WAVEHDR));
            if(error)return fail("waveOutWrite",error);
            cursor+=n;
        }
        // waveOutGetPosition counts from this reset; the fade block plays first.
        scrubStart=first?start-96:start;
        scrubFailed=false;
        return true;
    }
    bool pump(){
        if(!device)return true;
        if(activeDevice!=resolveOutputDevice(gOptions.outputDevice))
            return play(playbackEnd,playbackStart,backwards,auditionIds,cursor,auditionEnd,rate);
        const bool isolated=!auditionIds.isEmpty();
        if(isolated && revision!=s.audioRevision){stop();return true;}
        if(revision!=s.audioRevision)return play(playbackEnd,playbackStart,backwards,{},0,0,rate);
        if(isolated && cursor>=auditionEnd){
            for(const auto &b:buffers)if(b.header.dwFlags&WHDR_INQUEUE)return true;
            stop();return true;
        }
        qint64 now=isolated?cursor:frameSample(s.frame);
        const int sourceFrames=Frames*rate/8;
        if(backwards ? cursor-sourceFrames>now : cursor+sourceFrames<now)cursor=now;
        qint64 end=isolated?auditionEnd:frameSample(backwards?playbackStart:(playbackEnd>=0?playbackEnd:s.playEnd));
        for(auto &b:buffers){
            if(backwards ? cursor<=end : cursor>=end)break;
            if(b.header.dwFlags&WHDR_INQUEUE)continue;
            const auto remaining=backwards?cursor-end:end-cursor;
            int n=int(qMin<qint64>(sourceFrames,remaining));
            if(rate==8 && !backwards){
                render(b.pcm,cursor,n,isolated?&auditionIds:nullptr);
                applyMonitorGain(b.pcm,n);
                b.header.dwBufferLength=n*4;
            }else{
                const bool extra=rate<8 && remaining>n;
                scratch.resize(2*(n+int(extra)));
                render(scratch.data(),backwards?cursor-n-int(extra):cursor,n+int(extra));
                const int outFrames=shuttleSamples(b.pcm,scratch.constData(),n,rate,backwards,extra);
                applyMonitorGain(b.pcm,outFrames);
                b.header.dwBufferLength=outFrames*4;
            }
            const auto error=waveOutWrite(device,&b.header,sizeof(WAVEHDR));
            if(error){deviceWarning("waveOutWrite",error);stop();return false;}
            cursor+=backwards?-n:n;
        }
        return true;
    }
};

// [start,end) source intervals, packed in output order. Keep the first
// output index equal to the first source frame for existing checkpoint code.
struct ExportCuts {
    struct Cut { int output,start,end; };
    QVector<Cut> spans;
    int stop()const{
        if(spans.isEmpty())return 0;
        const auto &c=spans.last();return c.output+(c.end-c.start);
    }
    void append(int start,int end){
        if(end<=start)return;
        if(!spans.isEmpty() && start<=spans.last().end){
            spans.last().end=qMax(spans.last().end,end);return;
        }
        spans.append(Cut{spans.isEmpty()?start:stop(),start,end});
    }
    int source(int output)const{
        auto it=std::upper_bound(spans.cbegin(),spans.cend(),output,
            [](int f,const Cut &c){return f<c.output;});
        if(it==spans.cbegin())return output;
        --it;return it->start+(output-it->output);
    }
    bool contains(int frame)const{
        auto it=std::upper_bound(spans.cbegin(),spans.cend(),frame,
            [](int f,const Cut &c){return f<c.start;});
        return it!=spans.cbegin() && frame<(--it)->end;
    }
    // Round boundaries on the packed clock so fractional rates cannot
    // accumulate drift. Restart the source clock at each selected interval.
    void render(short *block,qint64 at,int count)const{
        while(count>0){
            auto it=std::upper_bound(spans.cbegin(),spans.cend(),at,
                [](qint64 t,const Cut &c){return t<PreviewMix::frameSample(c.output);});
            int n=count;
            if(it!=spans.cend())n=int(qMin<qint64>(count,PreviewMix::frameSample(it->output)-at));
            qint64 sample=at;int available=n;
            if(it!=spans.cbegin()){
                --it;sample+=PreviewMix::frameSample(it->start)-PreviewMix::frameSample(it->output);
                // Fractional rates can round the two durations one
                // sample apart. Never pull audio from the excluded shot.
                available=int(qBound(qint64(0),PreviewMix::frameSample(it->end)-sample,qint64(n)));
            }
            if(available)PreviewMix::render(block,sample,available);
            if(available<n)std::fill(block+2*available,block+2*n,short(0));
            at+=n;count-=n;block+=2*n;
        }
    }
};

static void warnOmittedAudio(int first,int stop,const ExportCuts &cuts={}){
    const auto start=PreviewMix::frameSample(first),end=PreviewMix::frameSample(stop);
    QStringList examples;
    int missing=0;
    for(const auto &clip:s.clips){
        const auto &state=clip.state;
        if(!clip.lane || s.excludedBySolo(clip) || state.muted || state.trackMuted || !(clip.ref.volume>0) || waves.contains(clip.wave))continue;
        PreviewMix::Envelope bounds(clip.ref,state);
        if(clip.ref.ownerShot){
            const auto owner=soundOwner(clip.ref);
            if(!owner || s.pictureGroupMuted || owner->state.muted || owner->state.trackMuted)continue;
            bounds.begin=qMax(bounds.begin,PreviewMix::frameSample(owner->begin));
            bounds.end=qMin(bounds.end,PreviewMix::frameSample(owner->end));
        }
        if(cuts.spans.isEmpty()){
            if(qMax(start,bounds.begin)>=qMin(end,bounds.end))continue;
        }else if(std::none_of(cuts.spans.cbegin(),cuts.spans.cend(),[&](const ExportCuts::Cut &c){
            return qMax(PreviewMix::frameSample(c.start),bounds.begin)<qMin(PreviewMix::frameSample(c.end),bounds.end);
        }))continue;
        ++missing;
        if(examples.size()<5)examples<<QObject::tr("%1 (%2)").arg(clip.name,clip.wave);
    }
    if(missing)editorWarning("audio",QObject::tr("Export of frames %1-%2 will omit %3 clips with unavailable audio. %4")
        .arg(first).arg(cuts.source(stop-1)).arg(missing).arg(examples.join(", ")));
}

// Use the movie mixer's absolute sample boundaries so adjacent exports
// concatenate without a missing or duplicated sample at fractional fps.
static QString writeSoundSamples(const QString &path,qint64 begin,qint64 end,QProgressDialog *progress=nullptr,
                             const QSet<QString> *stem=nullptr,float gain=-1.f,const ExportCuts *cuts=nullptr){
    if(end<=begin || end-begin>(0xffffffffLL-36)/4)
        return QObject::tr("Choose a nonempty range that fits a 4 GiB WAV.");
    if(QFile::exists(path))return QObject::tr("Choose a new filename.");
    QTemporaryFile file(path+".XXXXXX");
    if(!file.open())return file.errorString();
    quint32 bytes=quint32((end-begin)*4);
    QDataStream header(&file);
    header.setByteOrder(QDataStream::LittleEndian);
    header.writeRawData("RIFF",4);header<<quint32(36+bytes);
    header.writeRawData("WAVEfmt ",8);header<<quint32(16)<<quint16(1)<<quint16(2);
    header<<quint32(PreviewMix::Rate)<<quint32(PreviewMix::Rate*4)<<quint16(4)<<quint16(16);
    header.writeRawData("data",4);header<<bytes;
    if(header.status()!=QDataStream::Ok)return file.errorString();
    short block[2*PreviewMix::Frames];
    if(progress)progress->setRange(0,int(end-begin));
    for(qint64 at=begin;at<end;at+=PreviewMix::Frames){
        int n=int(qMin<qint64>(PreviewMix::Frames,end-at));
        if(cuts)cuts->render(block,at,n);else PreviewMix::render(block,at,n,stem,gain);
        if(file.write((const char*)block,n*4)!=n*4)return file.errorString();
        if(progress && (at-begin)%(20*PreviewMix::Frames)==0){
            progress->setValue(int(at-begin));
            if(progress->wasCanceled())return QString();
        }
    }
    if(!file.flush())return file.errorString();
    file.close();
    if(!file.rename(path))return file.errorString();
    file.setAutoRemove(false);
    return QString();
}

static QString writeSoundMix(const QString &path,int first,int stop,QProgressDialog *progress=nullptr,
                             const QSet<QString> *stem=nullptr,float gain=-1.f,const ExportCuts *cuts=nullptr){
    return writeSoundSamples(path,PreviewMix::frameSample(first),PreviewMix::frameSample(stop),progress,stem,gain,cuts);
}
