// Retail CDmxAnimToV1DmxAnim (3fef00, 3ffb60). Times are raw
// DmeTime_t ticks, indexed from the first exported frame.
struct TauntExport {
    QString file,model,mod,qc,game,compiler,shot,note,map,session;
    double fps=24;
    int first=0,end=0,blendIn=5,blendOut=5,hideStart=0,hideEnd=0;
    bool zUp=false,qci=true,compile=false,hide=true;
};
struct TauntSound {QString file;double start;};
#include "taunt_qci.inl"

namespace TauntWriter {
static QByteArray quote(QString s){
    return '"'+s.replace("\\","\\\\").replace("\"","\\\"").replace("\n","\\n").replace("\r","\\r").replace("\t","\\t").toUtf8()+'"';
}
static QString uid(){return QUuid::createUuid().toString(QUuid::WithoutBraces);}
static QString vectorText(const PoseKey &k,int width){
    QStringList a;for(int i=0;i<width;++i)a<<QString::number(k.v[i],'g',9);
    return a.join(' ');
}
static QString write(QByteArray &out,const TauntExport &t,const AnimationFile::Rig &rig,const QVector<TauntSound> &sounds){
    const int count=t.end-t.first;
    double interval=10000./t.fps;
    if(count<=0 || interval<1 || count*interval>INT_MAX || qAbs(t.first*interval)>INT_MAX || qAbs(t.end*interval)>INT_MAX)
        return QObject::tr("Frame range exceeds DMX time limits.");
    int first=qRound(t.first*interval),duration=qRound(count*interval);
    out="<!-- dmx encoding keyvalues2 1 format model 1 -->\n";
    auto field=[&](QString key,QString value,QString type="string"){out+=quote(key)+' '+quote(type)+' '+quote(value)+'\n';};
    auto open=[&](QString key,QString type,QString name,QString id=uid()){
        if(!key.isEmpty())out+=quote(key)+' ';
        out+=quote(type)+"\n{\n";field("id",id,"elementid");field("name",name);
    };
    auto array=[&](QString key){out+=quote(key)+" \"element_array\"\n[\n";};
    auto timeline=[&](QString key){
        open(key,"DmeTimeFrame",key);
        field("startTime","0","int");field("durationTime",QString::number(duration),"int");
        field("offsetTime","0","int");field("scale","1","float");out+="}\n";
    };
    const auto &bones=rig.model.bones;
    QVector<QString> ids(bones.size()+1);for(auto &id:ids)id=uid();
    open({},"DmElement","root");
    std::function<void(int)> joint=[&](int i){
        bool root=i<0;
        BonePose pose={};pose.qw=1;
        if(!root)pose=bones[i];
        QString name=root?QStringLiteral("rootTransform"):QString::fromUtf8(pose.name);
        if(root){
            open("skeleton","DmeModel",rig.name);
            field("upAxis",t.zUp?"Z":"Y");field("modelname",t.model);
        }else open({},"DmeJoint",name);
        open("transform","DmeTransform",name,ids[i+1]);
        for(int width:{3,4}){
            AnimationFile::Binding b;b.bone=i;b.width=width;
            AnimationFile::Channel c;
            c.data.append(width==3?PoseKey{0,{pose.x,pose.y,pose.z,0}}:PoseKey{0,{pose.qx,pose.qy,pose.qz,pose.qw}});
            rig.convert(c,b,false);
            field(width==3?"position":"orientation",vectorText(c.data.first(),width),width==3?"vector3":"quaternion");
        }
        out+="}\n";array("children");bool comma=false;
        for(int j=0;j<bones.size();++j)if(bones[j].parent==i){if(comma)out+=",\n";joint(j);comma=true;}
        out+="]\n}\n";
    };
    joint(-1);
    open("animationList","DmeAnimationList","animationList");timeline("shotTimeFrame");
    array("animations");open({},"DmeChannelsClip",t.shot);timeline("timeFrame");field("frameRate",QString::number(qRound(t.fps)),"int");
    array("channels");int remaining=5000000;bool comma=false;
    for(const auto &b:rig.bindings){
        bool flex=b.width==1;
        if((flex?b.attr!="flexWeight":b.bone< -1) || b.clock().movieLevel)continue;
        if(count>remaining)return QObject::tr("Too many animation samples. Shorten the frame range.");
        auto c=rig.extract(b,5000000,true);
        if(!c.valid() || c.data.isEmpty())return QObject::tr("Cannot sample %1").arg(b.title());
        remaining-=count;
        if(comma)out+=",\n";comma=true;
        QString type=flex?"Float":b.width==3?"Vector3":"Quaternion",log="Dme"+type+"Log",name=b.name+"_"+b.attr;
        open({},"DmeChannel",name);
        if(flex){open("toElement","DmElement",b.name);field("flexWeight","0","float");out+="}\n";}
        else field("toElement",ids[b.bone+1],"element");
        field("toAttribute",b.attr);field("mode","3","int");
        open("log",log,name);array("layers");open({},log+"Layer",name);
        out+="\"times\" \"int_array\" [";
        for(int f=0;f<count;++f){if(f)out+=',';out+=quote(QString::number(qRound(f*interval)));}
        out+="]\n\"values\" "+quote(type.toLower()+"_array")+" [";
        auto it=c.data.cbegin();
        for(int f=0;f<count;++f){
            qint64 tick=qint64(first)+qRound(f*interval);
            while(it!=c.data.cend() && it->tick<tick)++it;
            PoseKey k=it==c.data.cend()?c.data.last():*it;
            if(it!=c.data.cbegin() && it!=c.data.cend() && it->tick!=tick){
                auto &a=*(it-1);double u=(tick-a.tick)/(double(it->tick)-a.tick);
                if(b.width==4)TransformGraph::store(k,QQuaternion::slerp(TransformGraph::rotation(a),TransformGraph::rotation(k),float(u)).normalized());
                else for(int j=0;j<b.width;++j)k.v[j]=float(a.v[j]+u*(double(k.v[j])-a.v[j]));
            }
            if(f)out+=',';out+=quote(vectorText(k,b.width));
        }
        out+="]\n}\n]\n}\n}\n";
    }
    if(!comma)return QObject::tr("No supported animation channels.");
    out+="]\n}\n]\n}\n";
    open("sounds","DmElement","exportedSounds");array("sounds");comma=false;
    for(auto &sound:sounds){
        if(comma)out+=",\n";comma=true;
        open({},"DmElement",QFileInfo(sound.file).completeBaseName());
        field("startTime",QString::number(sound.start,'g',9),"float");field("fileName",sound.file);out+="}\n";
    }
    out+="]\n}\n";
    open("exportTags","DmElement","exportTags");field("app","sfm");field("appVersion","x64 Qt6");field("editor","CDmxAnimToV1DmxAnim");
    field("session",t.session);field("dstScene",t.file);field("map",t.map);field("clip",t.shot);field("clipText",t.note);
    field("mdl",t.model);field("type","animation");field("frameCount",QString::number(count),"int");
    field("frameRate",QString::number(t.fps)+"fps");field("frameRange",QString("0-%1x1").arg(count-1));
    field("timeRange",QString("0-%1").arg((count-1)/t.fps));field("upaxis",t.zUp?"Z":"Y");field("vproject",t.game);
    out+="}\n}\n";return {};
}
}
