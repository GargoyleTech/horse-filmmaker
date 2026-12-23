// CQSoundPickerDialog (0x125dc0) wraps the Game Sounds and WAVs pages.
// Keep the concrete variant alongside its script name for repeatable edits.
namespace SoundPicker {
struct Entry {
    QString file,alias,source;
    float gain=1;int pitch=100,level=0;
};
class Catalog:public QAbstractTableModel {
public:
    QVector<Entry> rows;
    QStringList roots;
    bool game=false;
    int rowCount(const QModelIndex &p={})const override{return p.isValid()?0:int(rows.size());}
    int columnCount(const QModelIndex &p={})const override{return p.isValid()?0:game?3:2;}
    // CBaseAssetPicker::UpdateAssetColumnHeader and CSoundPicker::
    // UpdateGameSoundColumnHeader title the asset column with match counts.
    QString title;
    int assetColumn()const{return game?0:1;}
    void setTitle(const QString &text){
        if(text==title)return;
        title=text;emit headerDataChanged(Qt::Horizontal,assetColumn(),assetColumn());
    }
    QVariant headerData(int col,Qt::Orientation orientation,int role)const override{
        if(orientation!=Qt::Horizontal || role!=Qt::DisplayRole)return {};
        if(col==assetColumn() && !title.isEmpty())return title;
        if(game)return col==0?tr("Game Sound"):col==1?tr("Wave file"):tr("Script");
        // Retail CBaseAssetPicker lists Mod before the asset column.
        return col==0?tr("Mod"):tr("Sound Files");
    }
    QVariant data(const QModelIndex &i,int role)const override{
        if(!i.isValid() || i.row()>=rows.size())return {};
        auto &r=rows[i.row()];
        if(role==Qt::ToolTipRole)return (game?r.alias+"\n":QString())+r.file+"\n"+r.source;
        if(role!=Qt::DisplayRole)return {};
        if(game)return !i.column()?r.alias:i.column()==1?r.file:r.source;
        return i.column()?r.file:r.source;
    }
    static void collect(void *ctx,const char *name,const char *wave,const char *source,float gain,int pitch,int level){
        auto self=static_cast<Catalog*>(ctx);
        if(!name){
            for(auto path:QString::fromLocal8Bit(wave).split(';',Qt::SkipEmptyParts)){
                QDir dir(path);if(!dir.cd("sound"))continue;
                if(!self->roots.contains(dir.absolutePath(),Qt::CaseInsensitive))self->roots<<dir.absolutePath();
            }
            return;
        }
        QString file=QDir::fromNativeSeparators(utf(wave));
        if(!supportedSoundPath(file))return;
        self->rows.append(Entry{file,utf(name),utf(source),qIsFinite(gain)?qBound(0.f,gain,16.f):1.f,
            pitch>0 && pitch<=255?pitch:100,qBound(0,level,255)});
    }
    void append(QVector<Entry> &batch){
        if(batch.isEmpty())return;
        beginInsertRows({},int(rows.size()),int(rows.size()+batch.size()-1));
        rows+=batch;endInsertRows();batch.clear();
    }
    // CBaseAssetPicker::RescanAssets empties the list before rescanning.
    void clear(){beginResetModel();rows.clear();endResetModel();}
};
class Filter:public QSortFilterProxyModel {
public:
    QStringList terms;
    QString source,folder;
    // CBaseAssetPicker::SetInitialSelection keeps this WAV visible through
    // every filter, as the retail Change Sound picker does.
    QString pinned;
    bool recursive=true;
    void change(QString text,QString mod,QString prefix,bool descendants){
        folder=prefix;recursive=descendants;
        terms=text.simplified().split(' ',Qt::SkipEmptyParts);source=mod;invalidateFilter();
    }
    bool filterAcceptsRow(int row,const QModelIndex &)const override{
        const auto *catalog=static_cast<const Catalog*>(sourceModel());
        const auto &r=catalog->rows[row];
        if(!catalog->game && !pinned.isEmpty() && !r.file.compare(pinned,Qt::CaseInsensitive))return true;
        if(!r.file.startsWith(folder,Qt::CaseInsensitive))return false;
        if(!recursive && r.file.indexOf('/',folder.size())>=0)return false;
        if(!source.isEmpty() && source!=r.source)return false;
        for(const auto &t:terms)if(!r.file.contains(t,Qt::CaseInsensitive) && !r.alias.contains(t,Qt::CaseInsensitive)
            && !r.source.contains(t,Qt::CaseInsensitive))return false;
        return true;
    }
};
class Waveform:public QWidget {
public:
    Pcm pcm;
    Waveform(){setMinimumHeight(56);setMaximumHeight(88);}
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);p.fillRect(rect(),QColor(27,28,31));int mid=height()/2;
        p.setPen(QColor(66,69,72));p.drawLine(0,mid,width(),mid);
        if(pcm.bytes.isEmpty() || width()<1)return;
        double stride=double(pcm.count())/width();
        p.setPen(QColor(154,197,218));
        for(int x=0;x<width();++x){
            int h=qBound(0,int(pcm.peak(x*stride,stride,-1)*(mid-2)/32768.),mid-2);
            if(h)p.drawLine(x,mid-h,x,mid+h);
        }
    }
};
}
