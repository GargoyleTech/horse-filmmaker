// The renderer level and the video transfer are independent. SDR still
// uses the normal BGR display resolve even in a floating-point editor.
struct MovieCodec {
    const char *id,*label,*suffix,*encoder;
    // CRF (or MPEG-4 qscale) default and maximum; -1 has no quality knob.
    int initial,maximum;
    // Retail MovieCodec id (moviesettings3.cpp UpdateAfterMovieTypeChanged):
    // MPEG4 1, H.264 4, Cinepak 8, Uncompressed 9. HEVC and VP9 are x64 and
    // store 4; x64MovieCodec keeps the exact profile.
    int retail=4;
    // Output pixel format of an RGB-only profile; nullptr for YUV codecs.
    const char *pixel=nullptr;
    // Frame dimensions must be multiples of align. rawvideo takes any size,
    // the YUV 4:2:0 codecs need even sizes and Cinepak needs multiples of 4.
    int align=2;
    // Largest frame side the encoder accepts (MPEG-4 Part 2 VOL is 13 bits).
    int limit=16384;
    // MPEG-4 Part 2 takes -q:v (1-31) instead of -crf.
    bool qscale=false;
    bool rgb()const{return pixel!=nullptr;}
    bool raw()const{return QString(encoder)=="rawvideo";}
    QString defaultChroma()const{return rgb()?"rgb":"420";}
    bool x264()const{return QString(encoder)=="libx264";}
    bool x264rgb()const{return QString(encoder)=="libx264rgb";}
    bool x265()const{return QString(encoder)=="libx265";}
    // CMovieDoc videoTarget for the container: AVI 1, MP4 6, MOV 7
    // (moviesettings3.cpp UpdateAfterExportTypeChanged). WebM is x64 and
    // keeps 6.
    int videoTarget()const{return QString(suffix)=="avi"?1:QString(suffix)=="mov"?7:6;}
    int retailCodec()const{return retail;}
};
// Retail Format order is MP4, MOV, AVI, and the Codec order within each is
// MPEG4, H.264, Uncompressed (MP4/MOV) and Uncompressed, Cinepak (AVI).
// HEVC and VP9 are x64 additions after the retail entries.
// The MP4 muxer cannot hold rawvideo, so retail "Uncompressed" for MP4 maps
// to the nearest lossless encoder FFmpeg can put in MP4: H.264 RGB at QP 0.
static const MovieCodec movieCodecs[]={
    {"mpeg4","MPEG4 (MP4)","mp4","mpeg4",3,31,1,nullptr,2,8190,true},
    {"h264","H.264 / AVC (MP4)","mp4","libx264",16,51,4},
    {"rawmp4","Uncompressed (MP4, lossless H.264 RGB)","mp4","libx264rgb",-1,-1,9,"bgr24",2},
    {"hevc","H.265 / HEVC (MP4)","mp4","libx265",20,51,4},
    {"mpeg4mov","MPEG4 (MOV)","mov","mpeg4",3,31,1,nullptr,2,8190,true},
    {"h264mov","H.264 / AVC (MOV)","mov","libx264",16,51,4},
    {"rawmov","Uncompressed (MOV)","mov","rawvideo",-1,-1,9,"bgr24",1},
    {"hevcmov","H.265 / HEVC (MOV)","mov","libx265",20,51,4},
    {"avi","Uncompressed RGB (AVI)","avi","rawvideo",-1,-1,9,"bgr24",1},
    {"cinepak","Cinepak (AVI)","avi","cinepak",-1,-1,8,"rgb24",4,65532},
    {"vp9","VP9 (WebM)","webm","libvpx-vp9",30,63,4}
};
static const MovieCodec *movieCodecById(const char *id){
    for(const auto &c:movieCodecs)if(!qstrcmp(c.id,id))return &c;
    return &movieCodecs[0];
}
struct MovieEncoding {
    const MovieCodec *codec=movieCodecById("h264");
    int crf=16;
    bool keepTga=false;
    int bits=8;
    QString chroma="420";
    unsigned exrPasses=0;
    int pngCompression=1;
    bool exrHalf=false,exrZip=false;
    bool hdr()const{return bits>8;}
    QString pixelFormat()const{
        if(chroma=="rgb")return codec && codec->rgb()?QString::fromLatin1(codec->pixel):QString("bgr24");
        return "yuv"+chroma+"p"+(hdr()?QString::number(bits)+"le":QString());
    }
    // Probe the same executable the writer will launch. Different builds
    // of x264, x265 and libvpx ship with different high-bit-depth support.
    static QByteArray probe(const QStringList &args){
        QProcess p;
        p.setProcessChannelMode(QProcess::MergedChannels);
        p.start(soundEncoder(),QStringList{"-nostdin","-hide_banner"}+args);
        if(!p.waitForStarted(3000) || !p.waitForFinished(5000)){
            p.kill();p.waitForFinished();return {};
        }
        return p.exitCode()==0?p.readAll():QByteArray();
    }
    bool supported()const{
        if(!codec || (bits!=8 && bits!=10 && bits!=12))return false;
        if(codec->rgb()){
            if(bits!=8 || chroma!="rgb")return false;
            // rawvideo lists no pixel formats and is always built in.
            if(codec->raw())return true;
        }else{
            if(chroma!="420" && chroma!="422" && chroma!="444")return false;
            if(bits==12 && codec->x264())return false;
        }
        // A missing encoder (Cinepak, libx264rgb) prints no format list.
        static QMap<QString,QList<QByteArray>> formats;
        if(!formats.contains(codec->id)){
            const auto result=probe({"-h",QString("encoder=")+codec->encoder});
            auto &list=formats[codec->id];
            for(const auto &line:result.split('\n'))
                if(line.contains("Supported pixel formats:"))
                    list=line.simplified().split(' ');
        }
        if(!formats[codec->id].contains(pixelFormat().toLatin1()))return false;
        if(!hdr())return true;
        static const bool zscale=probe({"-filters"}).contains(" zscale ");
        return zscale;
    }
    static MovieEncoding unattended(){
        auto name=qgetenv("SFM_QT_CODEC");
        auto quality=qgetenv("SFM_QT_CRF");
        if(name.isEmpty())name="h264";
        for(const auto &c:movieCodecs)if(name==c.id){
            MovieEncoding result{&c,c.initial};
            result.chroma=qEnvironmentVariable("SFM_QT_CHROMA",c.defaultChroma());
            result.bits=qEnvironmentVariable("SFM_QT_VIDEO_BITS","8").toInt();
            result.exrPasses=qEnvironmentVariableIntValue("SFM_QT_EXR_PASSES") & Exr::all;
            result.pngCompression=qBound(0,qEnvironmentVariable("SFM_QT_PNG_COMPRESSION","1").toInt(),9);
            result.exrHalf=qgetenv("SFM_QT_EXR_PRECISION")=="half";
            result.exrZip=qgetenv("SFM_QT_EXR_COMPRESSION")=="zip";
            if(quality.isEmpty())return result;
            bool ok=false;int value=quality.toInt(&ok);
            if(ok && value>=(c.qscale?1:0) && value<=c.maximum){result.crf=value;return result;}
        }
        return {nullptr,-1};
    }
    QStringList videoArgs()const{
        const QString fragments="+frag_every_frame+empty_moov+default_base_moof";
        const bool isoMedia=QString(codec->suffix)=="mp4" || QString(codec->suffix)=="mov";
        if(codec->rgb()){
            QStringList args{"-pix_fmt",QString::fromLatin1(codec->pixel)};
            // Lossless RGB H.264, the MP4 stand-in for retail Uncompressed.
            if(codec->x264rgb())args<<"-qp"<<"0"<<"-preset"<<"fast"<<"-bf"<<"0"<<"-g"<<QString::number(qMax(1,qRound(s.fps)));
            if(isoMedia)args<<"-movflags"<<fragments;
            return args;
        }
        const auto format=pixelFormat();
        const bool vp9=QString(codec->id)=="vp9";
        QStringList args;
        // Keep the source linear through the gamut conversion. Linear
        // Rec.709 white (1.0) maps to 203 cd/m² on the absolute PQ curve.
        const QString filter=hdr()?
            "zscale=pin=bt709:tin=linear:min=gbr:rin=full:p=bt2020:t=smpte2084:m=bt2020nc:r=limited:npl=203:dither=ordered":
            "scale=out_color_matrix=bt709:out_range=tv";
        args<<"-vf"<<filter+",format="+format+",setsar=1"<<"-pix_fmt"<<format
            <<"-colorspace"<<(hdr()?"bt2020nc":"bt709")<<"-color_primaries"<<(hdr()?"bt2020":"bt709")
            <<"-color_trc"<<(hdr()?"smpte2084":"bt709")<<"-color_range"<<"tv"
            <<(codec->qscale?"-q:v":"-crf")<<QString::number(crf)<<"-g"<<QString::number(qMax(1,qRound(s.fps)))<<"-flush_packets"<<"1";
        if(vp9){
            const int profile=(hdr()?2:0)+(chroma=="420"?0:1);
            args<<"-profile:v"<<QString::number(profile)<<"-cluster_time_limit"<<"1000"<<"-b:v"<<"0"<<"-row-mt"<<"1"<<"-cpu-used"<<"3";
        }else{
            // -preset is private to x264 and x265; the mpeg4 encoder has none.
            if(!codec->qscale)args<<"-preset"<<"fast";
            args<<"-bf"<<"0"<<"-movflags"<<fragments;
            if(codec->x265()){
                QString params="log-level=error";
                if(hdr())params+=":colorprim=bt2020:transfer=smpte2084:colormatrix=bt2020nc";
                if(bits==10)params+=":hdr10=1";
                args<<"-tag:v"<<"hvc1"<<"-x265-params"<<params;
            }
        }
        return args;
    }
};

// SFM's float combine and tiled bloom store extended sRGB, including
// values above 1. Undo that transfer before zscale, which otherwise limits
// bright sRGB inputs. Interpolate the table to retain detail near black.
static void movieLinearPlanes(const float *rgb,size_t pixels,float *out){
    static const auto linear=[]{
        std::vector<float> values(65537);
        for(size_t i=0;i<values.size();++i){
            const float x=float(i)/8192.f;
            values[i]=x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);
        }
        return values;
    }();
    auto decode=[](float x){
        // The end of the table exceeds the 10,000 cd/m² PQ ceiling.
        float a=qBound(0.f,x*8192.f,65535.f);
        int i=int(a);
        return linear[i]+(a-i)*(linear[i+1]-linear[i]);
    };
    for(size_t i=0;i<pixels;++i,rgb+=3){
        out[i]=decode(rgb[1]);
        out[i+pixels]=decode(rgb[2]);
        out[i+2*pixels]=decode(rgb[0]);
    }
}
