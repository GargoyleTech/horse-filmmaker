// Read the on-disk Source layout, never cast 32-bit studio records to
// native objects. Bind pose offsets are parent-local, in studio order.
static void setBoneRotation(BonePose &b,QQuaternion q){
    q.normalize();b.qx=q.x();b.qy=q.y();b.qz=q.z();b.qw=q.scalar();
}
static QQuaternion boneRotation(const BonePose &b){return QQuaternion(b.qw,b.qx,b.qy,b.qz);}
static void poseBone(AddedModel &m,int i,const ModelPose &d){
    auto b=m.base[i];b.x+=d.x;b.y+=d.y;b.z+=d.z;
    setBoneRotation(b,boneRotation(b)*QQuaternion::fromAxisAndAngle(0,0,1,d.yaw)
        *QQuaternion::fromAxisAndAngle(0,1,0,d.pitch)*QQuaternion::fromAxisAndAngle(1,0,0,d.roll));
    m.bones[i]=b;
    if(d.x || d.y || d.z || d.yaw || d.pitch || d.roll)m.offsets[i]=d;
    else m.offsets.remove(i);
}
// The context menu mirrors every studio body part. The inspector and
// preview retain their compact list of editable groups only.
struct StudioMenuPart {
    QString name;
    int base,count;
    QStringList names;
};
static bool readSkeleton(AddedModel &m,const QByteArray &data,QVector<StudioMenuPart> *menuParts=nullptr){
    if(data.size()<408 || !data.startsWith("IDST"))return false;
    auto integer=[&](int offset){int n;memcpy(&n,data.constData()+offset,4);return n;};
    auto label=[&](int offset){
        int delta=integer(offset);
        if(delta<=0 || delta>=data.size()-offset)return QByteArray();
        int end=data.indexOf('\0',offset+delta);
        if(end<0 || end-offset-delta>=128)return QByteArray();
        return data.mid(offset+delta,end-offset-delta);
    };
    int n=integer(156),start=integer(160),groups=integer(232),parts=integer(236);
    if(integer(4)<44 || integer(4)>49 || n<1 || n>256 || start<0 || start>data.size()-216*n ||
       groups<1 || groups>256 || parts<0 || parts>data.size()-groups*16)return false;
    m.skins=qMax(1,integer(224));if(m.skins>65536)return false;
    m.bodyNames.clear();m.bases.clear();m.counts.clear();
    if(menuParts)menuParts->clear();
    int combinations=1;
    for(int i=0;i<groups;++i){
        int p=parts+i*16,num=integer(p+4),base=integer(p+8);
        if(num<=0 || num>4096 || base!=combinations || base>INT_MAX/num)return false;
        combinations*=num;
        if(menuParts)menuParts->append(StudioMenuPart{QString::fromUtf8(label(p)),base,num,{}});
        if(num==1)continue;
        m.bodyNames<<QString::fromUtf8(label(p));m.bases<<base;m.counts<<num;
    }
    if(m.pose.body>=combinations)return false;
    m.base.clear();m.offsets.clear();m.procedural.clear();
    bool yUp=false;
    for(int i=0;i<n;++i){
        int p=start+i*216;
        // mstudiobone_t::flags follows qAlignment in the disk layout.
        if(integer(p+160)&0x04)m.procedural.insert(i); // BONE_ALWAYS_PROCEDURAL
        QByteArray name=label(p);if(name.isEmpty())return false;
        BonePose bone={};bone.parent=integer(p+4);if(bone.parent>=i || bone.parent< -1)return false;
        memcpy(bone.name,name.constData(),name.size());
        float v[7];memcpy(v,data.constData()+p+32,sizeof v);
        for(float f:v)if(!qIsFinite(f) || fabs(f)>1000000)return false;
        bone.x=v[0];bone.y=v[1];bone.z=v[2];
        QQuaternion q(v[6],v[3],v[4],v[5]);if(q.lengthSquared()<.001f)return false;
        // TF2's bip_pelvis rigs store (+right,+up,+forward) in model
        // coordinates. Reorient only the roots to Source's +X forward, +Z up.
        if(!i && name=="bip_pelvis" && bone.y>10 && fabs(bone.z)<bone.y*.5f)yUp=true;
        if(yUp && bone.parent<0){
            bone.x=v[2];bone.y=v[0];bone.z=v[1];
            q=QQuaternion(.5f,.5f,.5f,.5f)*q;
        }
        setBoneRotation(bone,q);m.base.append(bone);
    }
    m.heels.clear();
    int attachments=integer(240),at=integer(244);
    if(attachments>0 && attachments<=4096 && at>=408 && at<=data.size()-92*attachments){
        for(int i=0;i<attachments;++i){
            int p=at+92*i;
            auto name=label(p).toLower();
            if(name!="pvt_heel_l" && name!="pvt_heel_r")continue;
            AddedModel::Heel heel={integer(p+8)};
            bool valid=heel.bone>=0 && heel.bone<n;
            for(int j=0;j<3;++j){
                memcpy(&heel.pos[j],data.constData()+p+24+j*16,4);
                if(!qIsFinite(heel.pos[j]) || fabs(heel.pos[j])>1000000)valid=false;
            }
            if(valid)m.heels[name]=heel;
        }
    }
    m.flex.clear();
    int count=integer(268),table=integer(272);
    if(count<0 || count>1024 || table<0 || table>data.size()-20*count)return false;
    QSet<QByteArray> names;
    for(int i=0;i<count;++i){
        int record=table+20*i,delta=integer(record+4);
        if(delta<=0 || delta>=data.size()-record)return false;
        int p=record+delta,end=data.indexOf('\0',p);
        if(end<=p || end-p>=128)return false;
        auto name=data.mid(p,end-p);
        if(names.contains(name.toLower()))continue;
        names.insert(name.toLower());
        float range[2];memcpy(range,data.constData()+record+12,8);
        FlexPose item={};memcpy(item.name,name.constData(),name.size());
        if(!qIsFinite(range[0]) || !qIsFinite(range[1]))return false;
        // Neutral means zero in model units. Eyelids and eye direction
        // commonly use bipolar ranges and therefore start at 0.5.
        if(range[1]!=range[0])item.neutral=qBound(0.f,-range[0]/(range[1]-range[0]),1.f);
        m.flex.append(item);
    }
    m.bones=m.base;return true;
}
// Studio records on disk use the original 32-bit layout. Keep numeric
// choices usable when an older MDL has no submodel names or skin table.
static void describeAppearance(AddedModel &m,const QByteArray &data,QVector<StudioMenuPart> *menuParts){
    auto get=[&](int off){int n;memcpy(&n,data.constData()+off,4);return n;};
    auto fits=[&](int off,qint64 bytes){return off>=0 && bytes>=0 && bytes<=data.size()-off;};
    auto stem=[](QByteArray raw){
        return QFileInfo(QDir::fromNativeSeparators(QString::fromUtf8(raw))).completeBaseName();
    };
    m.skinLabels.clear();m.partLabels.clear();
    int parts=get(236);
    for(int i=0;i<get(232);++i){
        int p=parts+16*i,n=get(p+4),delta=get(p+12);
        if(n<=1 && !menuParts)continue;
        QStringList labels;
        if(delta>0 && delta<=data.size()-p && fits(p+delta,148LL*n)){
            for(int j=0;j<n;++j){
                int base=p+delta+j*148;
                auto raw=data.mid(base,64);int end=raw.indexOf('\0');if(end>=0)raw.truncate(end);
                if(menuParts)(*menuParts)[i].names<<QString::fromUtf8(raw);
                QString name=get(base+80)==0?QObject::tr("Blank"):stem(raw);
                labels<<name;
            }
        }
        if(n>1)m.partLabels<<labels;
    }
    int n=get(204),table=get(208),refs=get(220),skins=get(228);
    if(n<=0 || n>65536 || refs<=0 || refs>4096 || m.skins>4096 ||
       !fits(table,n*64LL) || !fits(skins,2LL*refs*m.skins))return;
    auto slot=[&](int i,int j){
        unsigned short k;memcpy(&k,data.constData()+skins+2*(i*refs+j),2);return int(k);
    };
    QVector<int> changed;
    for(int j=0;j<refs;++j)for(int i=1;i<m.skins;++i)if(slot(0,j)!=slot(i,j)){changed<<j;break;}
    for(int i=0;i<m.skins;++i){
        QStringList list;
        for(int j:changed){
            int k=slot(i,j);if(k>=n)continue;
            int base=table+64*k,delta=get(base);
            if(delta<=0 || delta>=data.size()-base)continue;
            auto raw=data.mid(base+delta,256);int end=raw.indexOf('\0');if(end<=0)continue;
            auto name=stem(raw.left(end));
            if(!name.isEmpty() && !list.contains(name))list<<name;
            if(list.size()>=3)break;
        }
        m.skinLabels<<list.join(" / ");
    }
}
static void writeSkeleton(SessionFile::DmxWriter &doc,int model,const AddedModel &m,SessionFile::ChannelWriter &writer){
    using namespace SessionFile;
    QVector<int> dags;
    QMap<int,QVector<int> > children;
    QByteArray transforms=word(m.bones.size());
    for(int i=0;i<m.bones.size();++i){
        auto &b=m.bones[i];
        auto label=m.boneLabel(i);
        int dag=doc.add("DmeDag",label),t=doc.add("DmeTransform",label);
        children[b.parent<0?model:dags[b.parent]].append(dag);
        dags.append(dag);transforms+=word(t);
        doc.set(dag,"transform",1,word(t));doc.set(dag,"visible",4,flag(true));doc.set(dag,"shape",1,word(-1));
        writer.modelTransform(t,label,real(b.x)+real(b.y)+real(b.z),real(b.qx)+real(b.qy)+real(b.qz)+real(b.qw));
    }
    if(m.eyes)children[model].append(writer.eyes(model));
    doc.set(model,"bones",15,transforms);dags.append(model);
    for(int id:dags){
        QByteArray refs=word(children[id].size());
        for(int child:children[id])refs+=word(child);
        doc.set(id,"children",15,refs);
    }
}
