// CDmePresetGroup::ExportToTXT / ExportToVFE. The Qt preset book stores
// normalized channels independently, including asymmetric stereo controls.
namespace FaceposerExport {
struct Column {QString name;float neutral;};
struct Row {QString name,description;int code;QVector<float> weights;QVector<bool> present;};
struct Table {QVector<Column> columns;QVector<Row> rows;};
#include "faceposer_vfe.inl"

static QString collect(const UserPresets::Group &group,const FaceLibrary &lib,bool binary,Table &table,int &skipped){
    QSet<QString> columns,names;
    auto add=[&](const QString &key){
        if(columns.contains(key))return;
        auto c=curveFor(lib.channels.value(key));
        if(!c || !qIsFinite(c->neutral))return;
        columns.insert(key);table.columns.append(Column{c->name,c->neutral});
    };
    for(const auto &pose:group.poses){
        if(pose.animated())continue;
        const auto resolved=lib.resolvedWeights(pose);
        for(auto it=resolved.constBegin();it!=resolved.constEnd();++it){
            auto key=it.key().toLower();
            auto peer=stereoPeer(lib.channels.value(key));
            if(!peer.isEmpty() && (key.startsWith("left_") || key.startsWith("right_"))){
                auto suffix=key.mid(key.indexOf('_')+1);
                add("right_"+suffix);add("left_"+suffix);
            }else add(key);
        }
    }
    if(table.columns.isEmpty())return QObject::tr("No static facial controls match this character.");
    if(table.columns.size()>1024 || group.poses.size()>4096)return QObject::tr("Too many controls or expressions for a Faceposer group.");
    for(const auto &col:table.columns){
        if(!UserPresets::validName(col.name) || col.name.contains('"') || col.name.contains(QRegularExpression("\\s")) ||
           col.name.startsWith('#') || col.name.startsWith(';') || col.name.startsWith("//"))
            return QObject::tr("Unsupported Faceposer controller name %1.").arg(col.name);
    }
    for(const auto &pose:group.poses){
        if(pose.animated()){++skipped;continue;}
        QMap<QString,float> weights;
        const auto resolved=lib.resolvedWeights(pose);
        for(auto it=resolved.constBegin();it!=resolved.constEnd();++it){
            auto key=it.key().toLower();
            if(!columns.contains(key))continue;
            if(weights.contains(key) || !qIsFinite(it.value()))return QObject::tr("Ambiguous or invalid weight in %1.").arg(pose.name);
            weights.insert(key,it.value());
        }
        if(weights.isEmpty() && !pose.empty()){++skipped;continue;}
        Row row;row.name=pose.name;
        if(!row.name.compare("p_silence",Qt::CaseInsensitive))row.name="<sil>";
        else if(row.name.startsWith("p_"))row.name.remove(0,2);
        if(binary && !row.name.compare("silence",Qt::CaseInsensitive))row.name="<sil>";
        if(!UserPresets::validName(row.name) || row.name.contains('"') || row.name.startsWith('$') || names.contains(row.name.toLower()))
            return QObject::tr("Invalid or duplicate expression name after removing phoneme prefixes from %1.").arg(pose.name);
        names.insert(row.name.toLower());
        row.description=utf(QtPhonemeDescription(row.name.toUtf8(),row.code));
        if(row.description.isEmpty())row.description=row.name;
        for(const auto &col:table.columns){
            auto found=weights.constFind(col.name.toLower());
            row.present.append(found!=weights.cend());
            row.weights.append(found==weights.cend()?col.neutral:found.value());
        }
        table.rows.append(row);
    }
    return table.rows.isEmpty()?QObject::tr("No exportable facial presets."):QString();
}
static QByteArray txt(const Table &table){
    QByteArray bytes="$keys ";
    for(auto &c:table.columns)bytes+=c.name.toUtf8()+' ';
    bytes+="\n$hasweighting\n$normalized\n";
    for(auto &row:table.rows){
        bytes+='"'+row.name.toUtf8()+"\" \t\"";
        if(row.code>=128)bytes+="0x"+QByteArray::number(row.code,16)+"\"\t";
        else bytes+=QByteArray(1,char(row.code))+"\" \t";
        for(float weight:row.weights)bytes+=QByteArray::number(weight,'f',5)+"\t1.000\t";
        bytes+='"'+row.description.toUtf8()+"\"\n";
    }
    return bytes;
}
}
