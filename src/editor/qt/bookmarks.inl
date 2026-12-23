#include "adjustment_counts.h"
struct Mark {
    QByteArray id;
    int tick=0,length=0;
    QString note,name=QStringLiteral("bookmark");
    bool operator==(const Mark &m)const{return id==m.id && tick==m.tick && length==m.length && note==m.note && name==m.name;}
};
struct MarkSet {
    QByteArray id;
    QString name;
    QVector<Mark> marks;
    bool operator==(const MarkSet &o)const{return id==o.id && name==o.name && marks==o.marks;}
};
struct MarkList {
    int active=-1;
    QVector<MarkSet> sets;
    bool operator==(const MarkList &o)const{return active==o.active && sets==o.sets;}
    QVector<Mark> &ensure(){
        if(sets.isEmpty())sets.append({QUuid::createUuid().toRfc4122(),"default set",{}});
        if(active<0 || active>=sets.size())active=0;
        return sets[active].marks;
    }
};
struct MarkTrack {
    QtMarkHost host;
    MarkList base,list;
    int tick(double frame)const{return host.convert(host,qRound(frame*10000./s.fps),false);}
    double exactFrame(int tick)const{return host.convert(host,tick,true)*s.fps/10000.;}
    static QString formatFrame(double value){
        QString text=QString::number(value,'f',6);
        while(text.endsWith('0'))text.chop(1);
        if(text.endsWith('.'))text.chop(1);
        return text;
    }
    QString frameText(int tick)const{return formatFrame(exactFrame(tick));}
    int frame(int tick)const{return qRound(host.convert(host,tick,true)*s.fps/10000.);}
    const QVector<Mark> &marks()const{
        static const QVector<Mark> empty;
        return list.active<0 || list.active>=list.sets.size()?empty:list.sets[list.active].marks;
    }
    void apply(const MarkList &next){
        if(next==list)return;
        list=next;
        QVector<QtMarkSet> sets(list.sets.size());
        QVector<QVector<QtMark> > storage(sets.size());
        QList<QByteArray> labels;
        for(int i=0;i<sets.size();++i){
            const auto &set=next.sets[i];auto &r=sets[i];auto &data=storage[i];
            memcpy(r.guid,set.id.constData(),16);labels.append(set.name.toUtf8());r.name=labels.last().constData();
            for(const auto &m:set.marks){
                QtMark b;memcpy(b.guid,m.id.constData(),16);
                b.time=m.tick;b.duration=m.length;labels.append(m.note.toUtf8());b.note=labels.last().constData();
                labels.append(m.name.toUtf8());b.name=labels.last().constData();data.append(b);
            }
            r.count=data.size();r.marks=data.constData();
        }
        host.write(host.clip,list.active,sets.size(),sets.constData());++s.revision;
    }
};
static QMap<QString,MarkTrack> markTracks;
static QString movieMarks;
void QtBookmarks(const QtMarkHost &host,const void *id,int active,int count,const QtMarkSet *refs){
    MarkTrack track;track.host=host;track.list.active=active;
    for(int i=0;i<count;++i){
        auto &r=refs[i];MarkSet set;
        set.id=QByteArray((const char*)r.guid,16);set.name=utf(r.name);
        for(int n=0;n<r.count;++n){
            auto &v=r.marks[n];set.marks.append({QByteArray((const char*)v.guid,16),v.time,v.duration,utf(v.note),utf(v.name)});
        }
        track.list.sets.append(set);
    }
    QString key=clipGuid(id);if(host.film==host.clip)movieMarks=key;
    track.base=track.list;markTracks.insert(key,track);
}
class MarkEdit:public QUndoCommand {
    MarkTrack *track;
    MarkList before,after;
public:
    MarkEdit(MarkTrack *t,const MarkList &next,const QString &title):track(t),before(t->list),after(next){setText(title);}
    void undo(){track->apply(before);}
    void redo(){track->apply(after);}
};
static bool bookmarksChanged(){
    for(const auto &t:markTracks)if(!(t.base==t.list))return true;
    return false;
}
static void storeBookmarks(QSettings &out){
    out.beginGroup("BookmarkTracks");
    for(auto it=markTracks.constBegin();it!=markTracks.constEnd();++it){
        auto &t=it.value();if(t.base==t.list)continue;
        QByteArray raw;QDataStream stream(&raw,QIODevice::WriteOnly);
        // Negative version sentinel outside the valid active-set range (-1 or higher).
        stream<<qint32(-2)<<t.list.active<<qint32(t.list.sets.size());
        for(auto &set:t.list.sets){
            stream<<set.id<<set.name<<qint32(set.marks.size());
            for(auto &m:set.marks)stream<<m.id<<m.tick<<m.length<<m.note<<m.name;
        }
        out.setValue(it.key(),raw);
    }
    out.endGroup();
}
static bool loadBookmarks(QSettings &in,QMap<QString,MarkList> &pending){
    in.beginGroup("BookmarkTracks");
    QSet<QByteArray> seen;
    for(auto id:in.childKeys()){
        if(!markTracks.contains(id))return false;
        auto &list=pending[id];QByteArray raw=in.value(id).toByteArray();QDataStream stream(raw);
        AdjustmentCounts counts;
        qint32 count=0;stream>>list.active;
        const bool named=list.active==-2;
        if(named)stream>>list.active;
        stream>>count;
        QHash<QByteArray,QString> originalNames;
        if(!named){
            const auto &base=markTracks.constFind(id)->base;
            for(const auto &set:base.sets)for(const auto &m:set.marks)originalNames.insert(m.id,m.name);
        }
        if(!counts.outer(stream,count,4096) || list.active< -1 || list.active>=count)return false;
        for(int i=0;i<count;++i){
            MarkSet set;qint32 n=0;stream>>set.id>>set.name>>n;
            if(!counts.read(stream,n,100000) || set.id.size()!=16 || seen.contains(set.id) || set.name.contains(QChar(0)))return false;
            seen.insert(set.id);
            for(int j=0;j<n;++j){
                Mark m;stream>>m.id>>m.tick>>m.length>>m.note;
                if(named)stream>>m.name;
                else m.name=originalNames.value(m.id,m.name);
                if(m.name.contains(QChar(0)))return false;
                if(m.id.size()!=16 || seen.contains(m.id) || m.length<0 || qint64(m.tick)+m.length>INT_MAX || m.note.contains(QChar(0)))return false;
                seen.insert(m.id);set.marks.append(m);
            }
            list.sets.append(set);
        }
        if(stream.status()!=QDataStream::Ok || !stream.atEnd())return false;
    }
    in.endGroup();return true;
}
static void writeBookmarks(SessionFile::DmxWriter &doc,const dmx::Document &src,const QMap<QString,int> &shots){
    using namespace SessionFile;
    QMap<QByteArray,int> ids;
    for(int i=0;i<int(src.nodes.size());++i){
        auto &e=src[i];
        if(e.type=="DmeBookmarkSet" || e.type=="DmeBookmark")ids.insert(QByteArray(e.guid.data(),16),i);
    }
    for(auto it=markTracks.constBegin();it!=markTracks.constEnd();++it){
        if(it->list==it->base)continue;
        int owner=shots.value(it.key(),-1);
        if(owner<0)throw std::runtime_error("Bookmark owner missing.");
        QVector<int> sets;
        for(auto &set:it->list.sets){
            int index=ids.value(set.id,-1);
            bool fresh=index<0;
            if(fresh)index=doc.add("DmeBookmarkSet",set.name.toUtf8(),set.id);
            else if(src[index].type!="DmeBookmarkSet")throw std::runtime_error("Invalid bookmark set.");
            else if(src[index].name!=set.name.toUtf8().constData())doc.rename(index,set.name.toUtf8());
            sets.append(index);
            QVector<int> marks;
            for(auto &b:set.marks){
                int item=ids.value(b.id,-1);
                if(item<0){
                    item=doc.add("DmeBookmark",b.name.toUtf8(),b.id);
                    doc.set(item,"time",7,word(b.tick));doc.set(item,"duration",7,word(b.length));doc.set(item,"note",5,doc.text(b.note.toUtf8()));
                }else{
                    if(src[item].type!="DmeBookmark")throw std::runtime_error("Invalid bookmark.");
                    if(src[item].name!=b.name.toUtf8().constData())doc.rename(item,b.name.toUtf8());
                    doc.replaceField(src,item,"time",7,word(b.tick));doc.replaceField(src,item,"duration",7,word(b.length));
                    if(src[item].str("note")!=b.note.toUtf8().constData())doc.replaceField(src,item,"note",5,doc.text(b.note.toUtf8()));
                }
                marks.append(item);
            }
            if(fresh)doc.set(index,"bookmarks",15,indexList(marks));
            else doc.replaceField(src,index,"bookmarks",15,indexList(marks));
        }
        doc.replaceField(src,owner,"activeBookmarkSet",2,word(it->list.active));
        doc.replaceField(src,owner,"bookmarkSets",15,indexList(sets));
    }
}

class PlaybackEdit:public QUndoCommand {
    int a,b,oldA,oldB;
    void apply(int start,int end){
        s.playIn=start;s.playEnd=end;++s.audioRevision;++s.revision;
    }
public:
    PlaybackEdit(int first,int stop):a(first),b(stop),oldA(s.playIn),oldB(s.playEnd){setText(QObject::tr("Playback range"));}
    void undo(){apply(oldA,oldB);}
    void redo(){apply(a,b);}
};
