// Binary DMX indices and symbol tables are local to each session.
// Allocate destinations before linking so cycles and shared controls survive.
namespace SessionFile {
static QMap<int,int> copyElements(DmxWriter &out,const dmx::Document &src,const QByteArray &data,
    const QSet<int> &owned,const QMap<int,QByteArray> &names={},
    const QMap<int,QVector<int>> &channelLists={},const QMap<int,int> &borrowed={}){
    auto text=[](dmx::View v){return QByteArray(v.data(),int(v.size()));};
    QMap<int,int> copies;
    for(int i=0;i<int(src.nodes.size());++i)if(owned.contains(i))
        copies[i]=out.add(text(src[i].type),names.value(i,text(src[i].name)));
    if(copies.size()!=owned.size())throw std::runtime_error("Invalid element in the selection.");
    auto ref=[&](int r){
        if(r==-1)return word(-1);
        if(!copies.contains(r) && borrowed.contains(r))return word(borrowed.value(r));
        if(!copies.contains(r))throw std::runtime_error("The selection has a link outside its copied elements.");
        return word(copies.value(r));
    };
    for(auto it=copies.constBegin();it!=copies.constEnd();++it){
        int i=it.key();const auto &node=src[i];
        for(const auto &a:node.attrs){
            QByteArray value;
            if(a.name=="channels" && channelLists.contains(i)){
                if(a.kind!=15)throw std::runtime_error("Unexpected channel list type.");
                const auto list=channelLists.value(i);
                value=word(list.size());
                for(int r:list)value+=ref(r);
            }else if(a.base()==1){
                if(a.kind==15)value=word(int(a.refs.size()));
                for(int r:a.refs)value+=ref(r);
            }else if(a.kind==5){
                value=out.text(text(a.strings.at(0)));
            }else{
                // String arrays use inline strings. Numeric arrays and
                // binary blobs contain no element or symbol indices.
                auto next=&a+1;
                int end=next==node.attrs.data()+node.attrs.size()?int(node.end):
                        int(next->data)-5-(next->kind>14?4:0);
                int start=int(a.data)-(a.kind>14?4:0);
                value=data.mid(start,end-start);
            }
            out.set(it.value(),text(a.name),a.kind,value);
        }
    }
    return copies;
}
}

// The clipboard must outlive the editor window and loaded native handles.
// Keep only the latest source snapshot. No object points into the movie host.
namespace Transfer {
struct AuxSource {
    QString track,parent;
    int kind=0,root=-1,begin=0,end=0;
    int start=0,duration=0,offset=0;
    float scale=1,parentScale=1;
    QSet<int> owned,borrowed;
};
struct Bookmark { Mark mark;int movieTick; };
struct Source {
    QVector<Bookmark> bookmarks;
    QVector<AuxSource> auxiliary;
    QByteArray data;
    QMap<QString,float> settings;
    QString clip,label;
    QStringList objects;
    // Ordered IDs and relative media ticks for a multi-clip snapshot.
    QStringList sequence;
    QVector<int> offsets;
    int extent=0;
    int tick=0;
    bool sound=false;
    bool sets()const{return !objects.isEmpty();}
};
static Source buffer;
static int find(const dmx::Document &doc,QString id){
    for(int i=0;i<int(doc.nodes.size());++i)
        if(clipGuid(doc[i].guid.data())==id)return i;
    throw std::runtime_error("The selected element is missing from the session.");
}
static QString guid(const dmx::Document &doc,int i){
    return clipGuid(doc[i].guid.data());
}
}
static bool canPasteClip(int lane){
    auto &b=Transfer::buffer;
    return !b.data.isEmpty() && b.auxiliary.isEmpty() && !b.sets() && b.sound==(lane>0);
}
