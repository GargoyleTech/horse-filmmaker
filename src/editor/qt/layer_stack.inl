// Keep the normal graph bound to the top layer throughout this edit.
// Stage only the changed lower arrays in the structural undo document.
namespace LayerStack {
struct Track {
    int width=0,owner=-1;
    bool curved=false;
    int sharedChannels=0;
    QStringList destinations;
    QByteArray logId;
    QVector<int> layers;
    QVector<qint64> packedBytes;
    QVector<Samples> original,keys;
    QVector<QString> ids;
    bool changed()const{return keys!=original;}
    QString read(const dmx::Document &src,void *film,const QString &topId,int expected,int linked=0){
        sharedChannels=linked;
        int top=Transfer::find(src,topId);
        for(int i=0;i<int(src.nodes.size());++i)for(int ref:src[i].refs("layers"))if(ref==top){
            if(owner!=-1)return QObject::tr("Multiple logs reference this layer.");
            owner=i;
        }
        if(owner<0)return QObject::tr("Missing animation log.");
        const auto &log=src[owner];
        width=log.type=="DmeFloatLog"?1:log.type=="DmeVector3Log"?3:log.type=="DmeQuaternionLog"?4:0;
        if(!width || width!=expected)return QObject::tr("The track type has changed.");
        curved=log.ref("curveinfo")>=0;
        for(int ref:log.refs("layers"))layers<<ref;
        if(layers.size()<(linked?1:2) || layers.last()!=top)return QObject::tr("The layer stack has changed.");
        QSet<int> children;
        for(int ref:layers){
            if(ref<0 || children.contains(ref) || src[ref].type!=std::string(log.type)+"Layer")
                return QObject::tr("Missing, duplicate or incompatible layer.");
            children.insert(ref);
            auto packed=src[ref].find("compressed");
            packedBytes<<((packed && packed->kind==6)?qint64(src.binary(*packed).size()):0);
            auto segments=src[ref].find("segmentInterpolation");
            if(segments && segments->count)return QObject::tr("Unsupported segment interpolation.");
        }
        int channels=0;
        for(int i=0;i<int(src.nodes.size());++i){
            if(src[i].type=="DmeChannel" && src[i].ref("log")==owner){
                ++channels;
                auto field=src[i].str("toAttribute");
                destinations<<QString::fromUtf8(field.data(),qsizetype(field.size())).toLower();
            }
            for(const auto &a:src[i].attrs)for(int ref:a.refs)
                if(children.contains(ref) && (i!=owner || a.name!="layers"))
                    return QObject::tr("Another element also references a layer on this track.");
        }
        if(linked && (linked<2 || channels!=linked))return QObject::tr("The linked channels changed.");
        if(!linked && channels!=1)return QObject::tr("Editing requires an independent channel.");
        original.resize(layers.size());ids.resize(layers.size());
        if(!QtReadLayerStack(film,log.guid.data(),width,int(layers.size()),this,
            [](void *ctx,int i,const void *guid,const PoseKey *key){
                auto &track=*static_cast<Track*>(ctx);
                if(key)track.original[i]<<*key;else track.ids[i]=clipGuid(guid);
            },linked))return QObject::tr("Cannot read this stack. Check for infinite layers, inconsistent references or unsupported key data.");
        for(int i=0;i<layers.size();++i)if(ids[i]!=Transfer::guid(src,layers[i]))
            return QObject::tr("The saved and live layer orders differ.");
        logId=QByteArray(reinterpret_cast<const char*>(log.guid.data()),16);
        keys=original;
        return {};
    }
    QString write(const dmx::Document &src,QByteArray &data)const{
        using namespace SessionFile;
        DmxWriter out;out.import(src,data);
        for(int i=0;i<layers.size();++i){
            if(keys[i]==original[i])continue;
            if((!sharedChannels && i==layers.size()-1) || (!i && keys[i].isEmpty()))return QObject::tr("Invalid layer change.");
            int n=int(keys[i].size()),previous=INT_MIN;
            QByteArray times=word(n),values=word(n),words=word(curved?n:0);
            // The native loader normalizes quaternions, sometimes shifting the
            // last bit. Preserve unedited authored samples on explicit tracks.
            const auto saved=src[layers[i]].find("values");
            const auto stamps=src[layers[i]].find("times");
            bool explicitRotations=width==4 && saved && saved->kind==27 && stamps && stamps->kind==21 &&
                saved->count==stamps->count && saved->count==size_t(original[i].size());
            int old=0;
            for(const auto &key:keys[i]){
                if(key.tick<=previous || key.tick==INT_MAX)return QObject::tr("Each key must have a distinct time.");
                previous=key.tick;
                for(int j=0;j<width;++j)if(!qIsFinite(key.v[j]))return QObject::tr("Invalid key value.");
                if(width==4 && qAbs(TransformGraph::rotation(key).lengthSquared()-1.f)>.02f)return QObject::tr("Invalid orientation.");
                if((key.curve & ~0x0f0f) || (width>1 && !QtValidTransformWord(key.curve)))return QObject::tr("Invalid curve type.");
                times+=word(key.tick);
                const char *sample=reinterpret_cast<const char*>(key.v);
                if(explicitRotations){
                    while(old<original[i].size() && original[i][old].tick<key.tick)++old;
                    if(old<original[i].size() && original[i][old].tick==key.tick &&
                       !memcmp(key.v,original[i][old].v,16) && src.number(*stamps,old)==key.tick){
                        bool close=true;
                        for(int j=0;j<4;++j)
                            close=close && qAbs(src.number(*saved,old,j)-key.v[j])<=1.e-6;
                        if(close)sample=data.constData()+saved->data+size_t(old)*16;
                    }
                }
                values.append(sample,width*4);
                if(curved)words+=word(key.curve);
            }
            int layer=layers[i];
            out.replaceField(src,layer,"times",21,times);
            out.replaceField(src,layer,"values",width==1?17:width==3?24:27,values);
            out.replaceField(src,layer,"curvetypes",16,words);
            out.replaceField(src,layer,"compressed",6,word(0));
        }
        data=out.encode();return {};
    }
};
}
