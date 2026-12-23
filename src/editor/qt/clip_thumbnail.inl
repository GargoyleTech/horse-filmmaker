// CMovieDoc 0x276490 and 0x2b1b20. Clip::id is a hex dump of the
// Windows GUID, while the filename uses the printed UUID.
namespace ClipThumbnail {
static QString path(const QString &mod,const QString &id){
    if(mod.isEmpty() || id.size()!=32)return {};
    const auto bytes=QByteArray::fromHex(id.toLatin1());
    if(bytes.size()!=16)return {};
    GUID guid;
    memcpy(&guid,bytes.constData(),16);
    const QUuid uuid(guid);
    if(uuid.isNull())return {};
    return QDir(mod).filePath("dmeclips/"+uuid.toString(QUuid::WithoutBraces)+".tga");
}
// The staged Qt image plugins do not include TGA. Read true-color
// screenshots in either scan direction, including RLE packet streams.
static QImage read(const QString &file){
    QFile input(file);
    if(file.isEmpty() || !input.open(QIODevice::ReadOnly) || input.size()>8*1024*1024)return {};
    const auto data=input.readAll();
    if(data.size()<18)return {};
    auto h=reinterpret_cast<const uchar*>(data.constData());
    const int w=h[12]+256*h[13],height=h[14]+256*h[15],stride=h[16]/8;
    if(h[1] || (h[2]!=2 && h[2]!=10) || (h[16]!=24 && h[16]!=32) || (h[17]&0xc0) ||
       !w || !height || w>2048 || height>2048 || w*height>2048*1024)return {};
    QImage image(w,height,QImage::Format_RGB32);
    if(image.isNull())return {};
    int offset=18+h[0],n=0;
    while(n<w*height){
        int count=w*height-n;
        bool run=false;
        if(h[2]==10){
            if(offset>=data.size())return {};
            int packet=h[offset++];
            count=(packet&127)+1;run=(packet&128)!=0;
        }
        int bytes=(run?1:count)*stride;
        if(count>w*height-n || offset+bytes>data.size())return {};
        for(int i=0;i<count;++i,++n){
            const auto src=h+offset+(run?0:i*stride);
            int x=n%w,y=n/w;
            auto row=reinterpret_cast<QRgb*>(image.scanLine((h[17]&32)?y:height-1-y));
            row[(h[17]&16)?w-1-x:x]=qRgb(src[2],src[1],src[0]);
        }
        offset+=bytes;
    }
    return image.scaled(180,100,Qt::KeepAspectRatio,Qt::SmoothTransformation);
}
static QByteArray header(int w,int h){
    QByteArray bytes(18,0);
    bytes[2]=2;bytes[12]=char(w);bytes[13]=char(w>>8);
    bytes[14]=char(h);bytes[15]=char(h>>8);bytes[16]=24;bytes[17]=32;
    return bytes;
}
static QString save(const QString &file,const QImage &frame,QImage &result){
    if(file.isEmpty() || frame.isNull())return QObject::tr("No current shot image or mod folder.");
    if(!QDir().mkpath(QFileInfo(file).absolutePath()))return QObject::tr("Cannot create the dmeclips folder.");
    auto image=frame.scaled(180,100,Qt::IgnoreAspectRatio,Qt::SmoothTransformation).convertToFormat(QImage::Format_BGR888);
    if(image.isNull())return QObject::tr("Cannot resize the shot image.");
    QSaveFile out(file);
    if(!out.open(QIODevice::WriteOnly) || out.write(header(180,100))!=18)return out.errorString();
    for(int y=0;y<100;++y)
        if(out.write(reinterpret_cast<const char*>(image.constScanLine(y)),540)!=540)return out.errorString();
    if(!out.commit())return out.errorString();
    result=image;
    return {};
}
}
