// Native channel clips for a new camera or model. Keep each pair of
// channels attached to its own transform control, in the shot's media time.
static QByteArray indexList(const QVector<int> &items){
    QByteArray value=word(items.size());for(int i:items)value+=word(i);return value;
}
struct ChannelWriter {
    DmxWriter &d;
    QVector<int> channels,controls;
    bool character=false;
    QMap<int,ControlFolder> folders;
    QMap<QByteArray,int> stereo;
    QByteArray label;
    // Anchor arrays are in DMX component order (X,Y,Z), or slot 0 for scalars.
    struct Layer {QString target;QByteArray times,values,anchors[3];};
    QMap<QByteArray,Layer> samples;
    void writeAnchors(int log,const Layer &data,bool scalar){
        const char *fields[]={scalar?"bookmarks":"bookmarksX","bookmarksY","bookmarksZ"};
        for(int c=0;c<(scalar?1:3);++c)
            if(!data.anchors[c].isEmpty())d.set(log,fields[c],21,data.anchors[c]);
    }
    void writeSamples(int log,int layer,QByteArray channel,int type,const QByteArray &value){
        auto data=samples.take(channel);
        if(data.times.isEmpty()){data.times=word(1)+word(0);data.values=word(1)+value;}
        writeAnchors(log,data,type==17);
        // Absent anchor data means implicit keys. Explicit count-zero
        // arrays on every component mean all bookmarks were removed.
        bool cleared=data.times.size()>4 && (type==17 || type==24 || type==27);
        for(int axis=0;axis<(type==17?1:3);++axis)cleared&=data.anchors[axis]==word(0);
        if(cleared)d.set(layer,"sfmGraphKeysRemoved",4,flag(true));
        d.set(layer,"times",21,data.times);d.set(layer,"curvetypes",16,word(0));
        d.set(layer,"values",type,data.values);d.set(layer,"compressed",6,word(0));
    }
    ChannelWriter(DmxWriter &doc,QByteArray name):d(doc),label(name){}
    void transform(int target,QByteArray name,QByteArray pos,QByteArray quat){
        d.transformIds[target]=samples.value(name+"/position").target;
        int control=d.add("DmeTransformControl",name);
        controls.append(control);
        if(character)folders[control]=resolveFolder(QString::fromUtf8(name),true);
        for(int i=0;i<2;++i){
            QByteArray field=i?"orientation":"position",attr=i?"valueOrientation":"valuePosition";
            QByteArray value=i?quat:pos,type=i?"DmeQuaternionLog":"DmeVector3Log",title=i?"quaternion log":"vector3 log";
            int channel=d.add("DmeChannel",label+"_"+name+(i?"_rot_channel":"_pos_channel"));
            int log=d.add(type,title),layer=d.add(type+"Layer",title);
            channels.append(channel);
            d.set(control,attr,i?13:10,value);d.set(control,field+"Channel",1,word(channel));
            d.set(channel,"fromElement",1,word(control));d.set(channel,"fromAttribute",5,d.text(attr));
            d.set(channel,"toElement",1,word(target));d.set(channel,"toAttribute",5,d.text(field));
            d.set(channel,"fromIndex",2,word(0));d.set(channel,"toIndex",2,word(0));
            d.set(channel,"mode",2,word(3));d.set(channel,"log",1,word(log));
            d.set(log,"layers",15,refs({layer}));d.set(log,"curveinfo",1,word(-1));
            d.set(log,"usedefaultvalue",4,flag(false));
            writeSamples(log,layer,name+"/"+field,i?27:24,value);
        }
    }
    void modelTransform(int target,QByteArray name,QByteArray pos,QByteArray quat){
        // A newly attached item can start at identity in override-parent
        // space even though its MDL stores a nonzero bind pose.
        auto p=samples.value(name+"/position").values,q=samples.value(name+"/orientation").values;
        if(p.size()>=16)pos=p.mid(4,12);
        if(q.size()>=20)quat=q.mid(4,16);
        d.set(target,"position",10,pos);d.set(target,"orientation",13,quat);
        transform(target,name,pos,quat);
    }
    int flex(int model,QByteArray name,float neutral,float weight,int side){
        int op=d.add("DmeGlobalFlexControllerOperator",name);
        d.set(op,"flexWeight",3,real(weight));d.set(op,"gameModel",1,word(model));
        scalar(op,"flexWeight",name,neutral,weight,"_flex_channel",side);
        return op;
    }
    void lens(int camera,const CameraPose &p,const CameraOptics &optics=CameraOptics{}){
        scalar(camera,"fieldOfView","fieldOfView",p.fov,p.fov);
        scalar(camera,"focalDistance","focalDistance",p.focus,p.focus);
        scalar(camera,"toneMapScale","toneMapScale",optics.extra[0],optics.extra[0]);
        scalar(camera,"aperture","aperture",optics.extra[2],optics.extra[2]);
        scalar(camera,"SSAOBias","SSAOBias",optics.extra[4],optics.extra[4]);
        scalar(camera,"SSAOStrength","SSAOStrength",optics.extra[5],optics.extra[5]);
        scalar(camera,"SSAORadius","SSAORadius",optics.extra[6],optics.extra[6]);
        scalar(camera,"bloomWidth","bloomWidth",optics.extra[3],optics.extra[3]);
        scalar(camera,"bloomScale","bloomScale",optics.extra[1],optics.extra[1]);
        scalar(camera,"eyeSeparation","eyeSeparation",optics.extra[7],optics.extra[7]);
        scalar(camera,"zeroParallaxDistance","zeroParallaxDistance",optics.extra[8],optics.extra[8]);
    }
    void scalar(int target,QByteArray attribute,QByteArray name,float neutral,float weight,QByteArray suffix="_channel",int side=0,QByteArray guid=QUuid::createUuid().toRfc4122()){
        auto label=side?name.mid(side==1?5:6):name;
        int control=side?stereo.value(label,-1):-1;
        if(control<0){
            control=d.add("DmElement",label,guid);controls.append(control);
            if(character)folders[control]=resolveFolder(QString::fromUtf8(label));
            if(side)stereo[label]=control;
            d.set(control,"defaultValue",3,real(neutral));
        }
        auto field=side==1?"leftValue":side==2?"rightValue":"value";
        d.set(control,field,3,real(weight));
        int channel=floatChannel(control,field,target,attribute,name,suffix,weight);
        d.set(control,side==1?"leftvaluechannel":side==2?"rightvaluechannel":"channel",1,word(channel));
    }
    int floatChannel(int control,QByteArray field,int target,QByteArray attribute,QByteArray name,QByteArray suffix,float weight){
        int channel=d.add("DmeChannel",name+suffix);
        int log=d.add("DmeFloatLog","float log"),layer=d.add("DmeFloatLogLayer","float log");
        channels.append(channel);
        d.set(channel,"fromElement",1,word(control));d.set(channel,"fromAttribute",5,d.text(field));
        d.set(channel,"toElement",1,word(target));d.set(channel,"toAttribute",5,d.text(attribute));
        d.set(channel,"fromIndex",2,word(0));d.set(channel,"toIndex",2,word(0));
        d.set(channel,"mode",2,word(3));d.set(channel,"log",1,word(log));
        d.set(log,"layers",15,refs({layer}));d.set(log,"curveinfo",1,word(-1));d.set(log,"usedefaultvalue",4,flag(false));
        writeSamples(log,layer,name,17,real(weight));
        return channel;
    }
    QVector<int> operators,eyeControls;
    int eyes(int model){
        int dag=d.add("DmeDag","viewTarget"),t=d.add("DmeTransform","viewTarget");
        auto p=real(32)+real(0)+real(64),q=real(0)+real(0)+real(0)+real(1);
        d.set(dag,"transform",1,word(t));d.set(dag,"visible",4,flag(true));
        d.set(dag,"shape",1,word(-1));d.set(dag,"children",15,word(0));
        d.set(t,"position",10,p);d.set(t,"orientation",13,q);
        d.set(model,"viewTargetDag",1,word(dag));
        d.set(model,"localViewTargetFactor",3,real(0));d.set(model,"eyes_convergence",3,real(0));
        transform(t,"viewTarget",p,q);eyeControls<<controls.last();
        scalar(model,"localViewTargetFactor","localViewTargetFactor",0,0);eyeControls<<controls.last();
        int op=d.add("DmeExpressionOperator","eye_convergence_rescale");operators<<op;
        d.set(op,"expr",5,d.text("lerp(value, lo, hi)"));d.set(op,"result",3,real(0));
        d.set(op,"value",3,real(.5f));d.set(op,"lo",3,real(-45));d.set(op,"hi",3,real(45));
        scalar(op,"value","eyes_convergence",.5f,.5f);eyeControls<<controls.last();
        int ch=d.add("DmeChannel","scaled_eye_convergence_channel");channels<<ch;
        d.set(ch,"fromElement",1,word(op));d.set(ch,"fromAttribute",5,d.text("result"));
        d.set(ch,"toElement",1,word(model));d.set(ch,"toAttribute",5,d.text("eyes_convergence"));
        d.set(ch,"fromIndex",2,word(0));d.set(ch,"toIndex",2,word(0));d.set(ch,"mode",2,word(1));
        return dag;
    }
    int eyeGroup(){
        int group=d.add("DmeControlGroup","Eyes");
        d.set(group,"controls",15,indexList(eyeControls));d.set(group,"children",15,word(0));
        for(auto key:{"visible","selectable","snappable"})d.set(group,key,4,flag(true));
        return group;
    }
    int rootId=-1;
    int finish(int set,int start,int duration,int offset=0){
        if(!samples.isEmpty())throw std::runtime_error("Unbound animation channel.");
        int root=rootId=d.add("DmeControlGroup","rootGroup");
        QVector<int> sub,other=controls;
        if(character){
            QMap<QString,int> nodes;nodes[""]=root;
            QMap<int,QVector<int>> members,children;
            QMultiMap<int,int> order;
            for(int id:controls)order.insert(folders.value(id).order,id);
            for(int id:order){
                auto folder=folders.value(id);
                int parent=root;QString path;
                for(auto part:folder.path.split(QChar(31),Qt::SkipEmptyParts)){
                    if(!path.isEmpty())path+=QChar(31);path+=part;
                    if(!nodes.contains(path)){
                        int group=d.add("DmeControlGroup",part.toUtf8());nodes[path]=group;
                        unsigned color=folderColors.value(path,folder.color);
                        QByteArray rgb;rgb+=char(color>>16);rgb+=char(color>>8);rgb+=char(color);rgb+=char(255);
                        d.set(group,"groupColor",8,rgb);
                        children[parent]<<group;
                    }
                    parent=nodes.value(path);
                }
                members[parent]<<id;
            }
            for(auto node:nodes)if(node!=root){
                d.set(node,"controls",15,indexList(members.value(node)));
                d.set(node,"children",15,indexList(children.value(node)));
                for(auto key:{"visible","selectable","snappable"})d.set(node,key,4,flag(true));
            }
            sub=children.value(root);other=members.value(root);
        }else if(!eyeControls.isEmpty()){
            sub<<eyeGroup();
            for(int id:eyeControls)other.remove(other.indexOf(id));
        }
        d.set(root,"children",15,indexList(sub));d.set(root,"controls",15,indexList(other));
        for(auto key:{"visible","selectable","snappable"})d.set(root,key,4,flag(true));
        d.set(set,"rootControlGroup",1,word(root));d.set(set,"controls",15,indexList(controls));
        d.set(set,"operators",15,indexList(operators));
        for(auto key:{"presetGroups","phonememap"})d.set(set,key,15,refs({}));
        return channelClip(start,duration,offset);
    }
    int channelClip(int start,int duration,int offset){
        if(!samples.isEmpty())throw std::runtime_error("Unbound animation channel.");
        int clip=d.add("DmeChannelsClip",label),tf=d.add("DmeTimeFrame","unnamed");
        d.set(tf,"start",7,word(start));d.set(tf,"duration",7,word(duration));
        d.set(tf,"offset",7,word(offset));d.set(tf,"scale",3,real(1));
        d.set(clip,"timeFrame",1,word(tf));d.set(clip,"mute",4,flag(false));
        d.set(clip,"trackGroups",15,refs({}));d.set(clip,"channels",15,indexList(channels));
        d.set(clip,"displayScale",3,real(1));return clip;
    }
};
static int channelTrack(DmxWriter &d,const QVector<int> &clips){
    int group=d.add("DmeTrackGroup","channelTrackGroup"),track=d.add("DmeTrack","animSetEditorChannels");
    d.set(group,"tracks",15,refs({track}));d.set(group,"visible",4,flag(true));
    d.set(track,"children",15,indexList(clips));d.set(track,"clipType",2,word(0));d.set(track,"synched",4,flag(true));
    for(int node:{group,track}){
        d.set(node,"mute",4,flag(false));d.set(node,"volume",3,real(1));d.set(node,"displayScale",3,real(1));
    }
    return group;
}
