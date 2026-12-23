// Reconcile facial operators by controller name. Existing channels and their
// logs remain in place when the controller survives the model change.
namespace SessionFile { namespace Reattach {
static void reconcileFace(ChannelWriter &writer,const dmx::Document &src,int model,int set,const AddedModel &spec,
                          QSet<int> &dropChannels,QSet<int> &dropControls,QStringList &report){
    if(model<0 || set<0 || src[model].type!="DmeGameModel" || src[set].type!="DmeAnimationSet")
        throw std::runtime_error("The model or animation set is missing.");
    QSet<int> controls;
    for(int control:src[set].refs("controls"))if(control>=0)controls.insert(control);
    QMap<QByteArray,int> old;
    for(int op:src[model].refs("globalFlexControllers"))if(op>=0){
        if(src[op].type!="DmeGlobalFlexControllerOperator" || src[op].ref("gameModel")!=model)
            throw std::runtime_error("The model has an unsupported facial controller.");
        const auto key=SceneTree::name(src[op]).toUtf8().toLower();
        if(key.isEmpty() || old.contains(key))throw std::runtime_error("The model has duplicate facial controllers.");
        old.insert(key,op);
    }
    QSet<int> operatorIds;
    for(int op:old)operatorIds.insert(op);
    QMap<int,QVector<int>> drivers;
    for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeChannel"){
        int target=src[i].ref("toElement");
        auto attr=src[i].str("toAttribute");
        QByteArray field(attr.data(),int(attr.size()));
        if(target==model && !field.compare("flexWeights",Qt::CaseInsensitive))
            throw std::runtime_error("The model has a whole-array flex animation driver.");
        if(operatorIds.contains(target) && !field.compare("flexWeight",Qt::CaseInsensitive))drivers[target]<<i;
    }
    QVector<int> retained;
    QSet<QByteArray> wanted;
    for(int i=0;i<spec.flex.size();++i){
        const auto &flex=spec.flex[i];
        QByteArray name(flex.name),key=name.toLower();
        if(key.isEmpty() || wanted.contains(key))throw std::runtime_error("The replacement model has duplicate facial controllers.");
        wanted.insert(key);
        int op=old.value(key,-1);
        if(op>=0)old.remove(key);
        const int side=QtFlexSide(spec.flex.constData(),spec.flex.size(),i);
        if(op<0){
            retained<<writer.flex(model,name,flex.neutral,flex.neutral,side);
            report<<QObject::tr("Added facial control %1.").arg(QString::fromUtf8(name));
            continue;
        }
        retained<<op;
        auto channels=drivers.value(op);
        if(channels.size()>1)throw std::runtime_error("A facial controller has multiple animation drivers.");
        if(channels.isEmpty()){
            float weight=float(src.num(op,"flexWeight",flex.neutral));
            writer.scalar(op,"flexWeight",name,flex.neutral,weight,"_flex_channel",side);
            report<<QObject::tr("Added missing facial channel %1.").arg(QString::fromUtf8(name));
        }else{
            int channel=channels.first(),control=src[channel].ref("fromElement");
            if(!controls.contains(control))throw std::runtime_error("A facial controller is driven outside this animation set.");
        }
    }
    QSet<int> candidates;
    for(auto it=old.constBegin();it!=old.constEnd();++it){
        int op=it.value();
        for(int channel:drivers.value(op)){
            int control=src[channel].ref("fromElement");
            if(!controls.contains(control))throw std::runtime_error("An obsolete facial controller is driven outside this animation set.");
            dropChannels.insert(channel);candidates.insert(control);
        }
        report<<QObject::tr("Removed facial controller %1.").arg(QString::fromUtf8(it.key()));
    }
    // A stereo control remains if either side still drives a retained channel.
    for(int control:candidates){
        bool other=false;
        for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeChannel" && src[i].ref("fromElement")==control && !dropChannels.contains(i)){
            other=true;break;
        }
        if(!other)dropControls.insert(control);
        else for(const char *field:{"channel","leftvaluechannel","rightvaluechannel"}){
            auto a=src[control].find(field);
            if(a && a->kind==1 && !a->refs.empty() && dropChannels.contains(a->refs[0]))
                writer.d.replaceField(src,control,field,1,word(-1));
        }
    }
    writer.d.replaceField(src,model,"globalFlexControllers",15,indexList(retained));
}
} }
