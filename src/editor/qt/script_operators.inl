struct ScriptPort { QString id; QByteArray field; };
struct ScriptOperator {
    QString id,kind,rig,shot,set,control,group,dag,channel;
    QByteArray name,text;
    float value=0,axis[3]={};
    QMap<QByteArray,float> inputs;
    ScriptPort input;
    QVector<ScriptPort> outputs;
};
static QVector<ScriptOperator> scriptOperators;
static QMap<QString,QVector<ScriptPort>> pendingRoutes;

// Build all endpoints before resolving the connections. The references
// include constraint targets created earlier in this same structural edit.
static QString writeScriptOperators(QByteArray &after,const QString &shotId){
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(after.begin(),after.end()));
        DmxWriter doc;doc.import(src,after);
        QMap<QString,int> ids;
        for(int i=0;i<int(src.nodes.size());++i)ids[clipGuid(src[i].guid.data())]=i;
        int shot=ids.value(shotId,-1);
        if(shot<0 || src[shot].type!="DmeFilmClip")return QObject::tr("Operator shot missing.");
        QSet<int> sets,rigs,rotated;
        for(int i:src[shot].refs("animationSets"))if(i>=0)sets<<i;
        for(int i:src[shot].refs("rigs"))if(i>=0)rigs<<i;
        QMap<int,QVector<int>> members,controls,ops;
        QMap<QString,const ScriptOperator*> created;
        QVector<int> clips;
        // A shared slider drives one log. Fan its value out to all consumers
        // instead of adding several competing animation controls of the same name.
        QVector<ScriptOperator> ordered;
        auto routes=pendingRoutes;
        for(const auto &o:scriptOperators)if(o.kind!="slider")ordered<<o;
        for(const auto &o:scriptOperators)if(o.kind=="slider"){
            ordered<<o;
            if(routes.value(o.channel).size()>1){
                ScriptOperator link;
                link.id=QUuid::createUuid().toRfc4122().toHex();
                link.kind="connection";link.set=o.set;link.shot=o.shot;link.rig=o.rig;
                link.name=o.name+"_outputs";link.input={o.id,o.text};
                link.outputs=routes.take(o.channel);
                ordered<<link;
            }
        }
        QSet<QPair<QString,QByteArray>> driven;
        auto route=[&](const ScriptPort &p){
            auto key=qMakePair(p.id,p.field);
            if(driven.contains(key))throw std::runtime_error("Multiple channels target one expression input.");
            driven<<key;
            return ids.value(p.id,-1);
        };
        for(const auto &o:ordered){
            int set=ids.value(o.set,-1);
            if(o.shot!=shotId || !sets.contains(set))return QObject::tr("Operator belongs to another shot.");
            int list=-1;
            if(!o.rig.isEmpty()){
                int rig=ids.value(o.rig,-1);
                if(rigs.contains(rig))for(int link:src[rig].refs("animSetList"))
                    if(link>=0 && src[link].ref("animationSet")==set)list=link;
                if(list<0)return QObject::tr("Operator has no matching rig entry.");
            }
            auto add=[&](const char *type,const QByteArray &name){
                int id=doc.add(type,name,QByteArray::fromHex(o.id.toLatin1()));
                ids[o.id]=id;created[o.id]=&o;
                if(list>=0)members[list]<<id;
                if(o.kind!="slider")ops[set]<<id;
                return id;
            };
            if(o.kind=="slider"){
                int group=src[set].ref("rootControlGroup");
                if(!o.group.isEmpty())group=ids.value(o.group,-1);
                if(group<0 || src[group].type!="DmeControlGroup")return QObject::tr("Control group missing.");
                auto destinations=routes.take(o.channel);
                int target=-1;
                auto field=o.text;
                if(destinations.isEmpty()){
                    target=add("DmElement",o.name+"_value");
                    doc.set(target,o.text,3,real(o.value));
                    doc.set(target,"gameModel",1,word(src[set].ref("gameModel")));
                }else{
                    target=route(destinations.first());field=destinations.first().field;
                    if(target<0)return QObject::tr("Missing slider destination.");
                }
                ChannelWriter writer(doc,o.name);
                writer.scalar(target,field,o.name,o.value,o.value,"_channel",0,QByteArray::fromHex(o.control.toLatin1()));
                doc.assignGuid(writer.channels.last(),QByteArray::fromHex(o.channel.toLatin1()));
                controls[set]+=writer.controls;controls[group]+=writer.controls;
                if(list>=0){members[list]+=writer.controls;members[list]+=writer.channels;}
                int tf=src[shot].ref("timeFrame");
                if(tf<0)return QObject::tr("Missing rig timing.");
                double scale=src.num(tf,"scale",1),offset=src.num(tf,"offset"),duration=src.num(tf,"duration");
                double lo=(offset-50000)*scale,hi=(offset+duration+50000)*scale;
                if(!(duration>0 && scale>0 && lo>INT_MIN && hi<INT_MAX && hi-lo>1 && hi-lo<INT_MAX-1))
                    return QObject::tr("Unsupported slider timing.");
                clips<<channelTrack(doc,QVector<int>()<<writer.channelClip(qRound(lo),qRound(hi)-qRound(lo),qRound(lo)));
            }else if(o.kind=="expression"){
                int expr=add("DmeExpressionOperator",o.name);
                doc.set(expr,"expr",5,doc.text(o.text));doc.set(expr,"result",3,real(0));
                for(auto it=o.inputs.constBegin();it!=o.inputs.constEnd();++it)doc.set(expr,it.key(),3,real(it.value()));
            }else if(o.kind=="rotation"){
                int dag=ids.value(o.dag,-1);
                if(dag<0 || src[dag].ref("transform")<0 || rotated.contains(dag))return QObject::tr("Missing or repeated rotation target.");
                rotated<<dag;
                int transform=src[dag].ref("transform");
                int turn=add("DmeRigRotationConstraintOperator",o.name),slave=doc.add("DmeConstraintSlave","slave");
                doc.set(turn,"slave",1,word(slave));doc.set(slave,"target",1,word(dag));
                for(auto key:{"orientation","position"}){
                    auto a=src[transform].find(key);
                    if(!a || (a->kind!=10 && a->kind!=13))return QObject::tr("Missing base pose for rotation target.");
                    doc.set(slave,key,a->kind,after.mid(int(a->data),a->kind==13?16:12));
                }
                doc.set(turn,"axies",24,word(1)+real(o.axis[0])+real(o.axis[1])+real(o.axis[2]));
                doc.set(turn,"rotations",17,word(1)+real(0));
                for(int ctrl:src[set].refs("controls"))if(ctrl>=0){
                    int ch=src[ctrl].ref("orientationChannel");
                    if(ch>=0 && src[ch].ref("toElement")==transform)doc.replaceField(src,ch,"toElement",1,word(slave));
                }
            }else add("DmeConnectionOperator",o.name);
        }
        QMap<QString,QStringList> inputs;
        for(auto it=routes.constBegin();it!=routes.constEnd();++it){
            int channel=ids.value(it.key(),-1);
            if(channel<0 || channel>=int(src.nodes.size()) || src[channel].type!="DmeChannel" || it.value().size()!=1)
                return QObject::tr("Invalid light channel.");
            int pack=src[channel].ref("toElement"),target=route(it.value().first());
            if(pack<0 || src[pack].type!="DmePackColorOperator" || target<0)return QObject::tr("Missing light color endpoint.");
            doc.replaceField(src,channel,"toElement",1,word(target));
            doc.replaceField(src,channel,"toAttribute",5,doc.text(it.value().first().field));
        }
        for(const auto &o:ordered)if(o.kind=="connection"){
            auto reference=[&](const ScriptPort &p,bool output){
                int id=ids.value(p.id,-1);
                if(id<0)return -1;
                auto obj=created.value(p.id,nullptr);
                if(obj){
                    if(o.set!=obj->set)return -1;
                    bool valid=output?((obj->kind=="expression" && obj->inputs.contains(p.field)) ||
                                       (obj->kind=="rotation" && p.field=="rotations")):
                                      ((obj->kind=="slider" && p.field==obj->text) ||
                                       (obj->kind=="expression" && p.field=="result"));
                    if(!valid)return -1;
                }else if(!output || !((src[id].type=="DmeConstraintTarget" && p.field=="targetWeight") ||
                    (src[id].type=="DmePackColorOperator" && (p.field=="red" || p.field=="green" || p.field=="blue"))))return -1;
                int ref=doc.add("DmeAttributeReference",o.name+"_"+p.field);
                doc.set(ref,"element",1,word(id));doc.set(ref,"attribute",5,doc.text(p.field));doc.set(ref,"index",2,word(0));
                return ref;
            };
            int ch=ids[o.id],input=reference(o.input,false);
            if(input<0)return QObject::tr("Unsupported connection input on %1.").arg(QString::fromUtf8(o.name));
            QVector<int> outputs;
            for(auto &p:o.outputs){
                int dest=reference(p,true);auto key=qMakePair(p.id,p.field);
                if(dest<0 || driven.contains(key))return QObject::tr("Invalid or repeated connection output on %1.").arg(QString::fromUtf8(o.name));
                QStringList todo;todo<<o.input.id;QSet<QString> seen;
                while(!todo.isEmpty()){
                    auto n=todo.takeLast();
                    if(n==p.id)return QObject::tr("Cyclic expression connection.");
                    if(!seen.contains(n)){seen<<n;todo+=inputs.value(n);}
                }
                inputs[p.id]<<o.input.id;driven<<key;outputs<<dest;
            }
            doc.set(ch,"input",1,word(input));doc.set(ch,"outputs",15,indexList(outputs));
        }
        for(int i:members.keys())doc.appendRefs(src,i,"elementList",members[i]);
        for(int i:controls.keys())doc.appendRefs(src,i,"controls",controls[i]);
        for(int i:ops.keys())doc.appendRefs(src,i,"operators",ops[i]);
        if(!clips.isEmpty())doc.appendRefs(src,shot,"trackGroups",clips);
        after=doc.encode();return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
