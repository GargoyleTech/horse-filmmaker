#include <QtCore/QXmlStreamWriter>
#include <QtCore/QUrl>

// Final Cut Pro 7 XML Interchange audio. Callers resolve timeline placement,
// file paths and audio metadata before entering this independent writer.
namespace SoundXML {
struct Entry {
    QString trackId,trackName,name,path;
    int start=0,end=0,in=0,out=0,duration=0;
    bool enabled=true;
    int sampleRate=0,channels=0;
};
static QByteArray encode(const QVector<Entry> &entries,QString sequence,int frames,double fps){
    QByteArray data;
    QXmlStreamWriter xml(&data);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeDTD("<!DOCTYPE xmeml>");
    xml.writeStartElement("xmeml");xml.writeAttribute("version","2");
    xml.writeStartElement("sequence");xml.writeAttribute("id","sequence-1");
    auto value=[&](const char *key,const QString &text){xml.writeTextElement(QString::fromLatin1(key),text);};
    auto number=[&](const char *key,int n){value(key,QString::number(n));};
    int timebase=qMax(1,qRound(fps));
    bool ntsc=qIsFinite(fps) && qAbs(fps-double(timebase)*1000./1001.)<0.002;
    auto rate=[&]{
        xml.writeStartElement("rate");
        number("timebase",timebase);value("ntsc",ntsc?"TRUE":"FALSE");
        xml.writeEndElement();
    };
    value("name",sequence.isEmpty()?QStringLiteral("Sequence"):sequence);
    number("duration",qMax(0,frames));
    rate();
    xml.writeStartElement("media");xml.writeStartElement("audio");
    int sequenceRate=44100;
    for(const auto &item:entries)if(item.sampleRate>0){sequenceRate=item.sampleRate;break;}
    xml.writeStartElement("format");xml.writeStartElement("samplecharacteristics");
    number("depth",16);number("samplerate",sequenceRate);
    xml.writeEndElement();xml.writeEndElement();

    // Preserve source track order and place non-adjacent entries from the
    // same track together. File IDs identify one source across clip items.
    QVector<QString> trackOrder;
    QMap<QString,QVector<int>> tracks;
    for(int i=0;i<entries.size();++i){
        auto key=entries[i].trackId;
        if(!tracks.contains(key))trackOrder.append(key);
        tracks[key].append(i);
    }
    QMap<QString,QString> fileIds;
    int nextFile=1,nextClip=1;
    for(const auto &key:trackOrder){
        xml.writeStartElement("track");
        for(int index:tracks.value(key)){
            const auto &item=entries[index];
            xml.writeStartElement("clipitem");
            xml.writeAttribute("id",QString("clipitem-%1").arg(nextClip++));
            value("name",item.name);
            number("duration",qMax(0,item.duration));
            rate();
            number("in",item.in);number("out",item.out);
            number("start",item.start);number("end",item.end);
            value("enabled",item.enabled?"TRUE":"FALSE");

            // Empty paths are intentionally unique. They describe unresolved
            // sources and should not be mistaken for the same media.
            auto path=QDir::fromNativeSeparators(item.path);
            auto fileKey=path.toCaseFolded();
            const bool reused=!path.isEmpty() && fileIds.contains(fileKey);
            QString fileId=reused?fileIds.value(fileKey):QString("file-%1").arg(nextFile++);
            if(!reused && !path.isEmpty())fileIds.insert(fileKey,fileId);
            xml.writeStartElement("file");xml.writeAttribute("id",fileId);
            if(!reused){
                value("name",item.name);
                if(!path.isEmpty())value("pathurl",QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded));
                rate();number("duration",qMax(0,item.duration));
                xml.writeStartElement("media");xml.writeStartElement("audio");
                if(item.channels>0)number("channelcount",item.channels);
                if(item.sampleRate>0){
                    xml.writeStartElement("samplecharacteristics");
                    number("samplerate",item.sampleRate);
                    xml.writeEndElement();
                }
                xml.writeEndElement();xml.writeEndElement();
            }
            xml.writeEndElement(); // file
            xml.writeEndElement(); // clipitem
        }
        xml.writeEndElement(); // track
    }
    xml.writeEndElement();xml.writeEndElement(); // audio, media
    xml.writeEndElement();xml.writeEndElement(); // sequence, xmeml
    xml.writeEndDocument();
    return data;
}
}
