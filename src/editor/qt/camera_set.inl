// writeCameras runs before SceneTree::write. A new camera that Group Selected
// Dags moved into a group stays a scene child in the file so the group op
// finds it where the tree showed it (as lightsGroupedInTree does for lights).
static const bool cameraTreeHookInstalled=(camerasGroupedInTree=[](const QString &id){
    for(const auto &op:SceneTree::edits.ops)if(!op.anchor.isEmpty() && op.members.contains(id))return true;
    return false;
},true);
// Create controls for a scene camera in place. In particular, recording
// can leave just an orientation channel on the camera, in its own time base.
static QString createCameraSetData(QByteArray &data,const QString &shotId,const QString &cameraId){
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        int shot=Transfer::find(src,shotId),cam=Transfer::find(src,cameraId);
        int tr=src[cam].ref("transform"),tf=src[shot].ref("timeFrame");
        if(src[shot].type!="DmeFilmClip" || src[cam].type!="DmeCamera" ||
           tf<0 || tr<0 || src[tr].type!="DmeTransform")
            return QObject::tr("Missing camera, transform or shot time frame.");
        QSet<int> scene;
        QList<int> queue;queue<<src[shot].ref("scene");
        while(!queue.isEmpty()){
            int i=queue.takeLast();
            if(i<0 || scene.contains(i))continue;
            scene.insert(i);
            for(int child:src[i].refs("children"))queue<<child;
        }
        if(!scene.contains(cam) && src[shot].ref("camera")!=cam)
            return QObject::tr("The camera is no longer in this shot.");
        QSet<QString> used;
        for(int i:src[shot].refs("animationSets"))if(i>=0){
            if(src[i].ref("camera")==cam)return QObject::tr("The camera already has an animation set.");
            used.insert(SceneTree::name(src[i]).toLower());
        }
        QString label=SceneTree::name(src[cam]);
        if(label.isEmpty())label="camera1";
        auto name=ClipPaste::distinctName(label,used).toUtf8();
        double scale=src.num(tf,"scale",1),offset=src.num(tf,"offset"),duration=src.num(tf,"duration");
        double lo=(offset-50000)*scale,hi=(offset+duration+50000)*scale;
        if(!(duration>0 && scale>0 && lo>INT_MIN && hi<INT_MAX &&
             qRound64(hi)>qRound64(lo) && qRound64(hi)-qRound64(lo)<INT_MAX))
            return QObject::tr("Unsupported camera shot timing.");

        QMap<int,QMap<QByteArray,QVector<int>>> inputs;
        for(int g:src[shot].refs("trackGroups"))if(g>=0)
            for(int t:src[g].refs("tracks"))if(t>=0)
                for(int clip:src[t].refs("children"))if(clip>=0 && src[clip].type=="DmeChannelsClip")
                    for(int ch:src[clip].refs("channels"))if(ch>=0){
                        auto field=src[ch].str("toAttribute");
                        inputs[src[ch].ref("toElement")][QByteArray(field.data(),int(field.size())).toLower()]<<ch;
                    }
        // A nested or foreign channel targeting the same scene object is
        // not safe to rewire or to shadow with a new constant channel.
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &e=src[i];
            if(e.type=="DmeAnimationSet" && e.ref("camera")==cam)
                return QObject::tr("Another animation set already controls this camera.");
            if(e.type!="DmeChannel")continue;
            int target=e.ref("toElement");
            if(target!=tr && target!=cam)continue;
            auto attribute=e.str("toAttribute");
            auto field=QByteArray(attribute.data(),int(attribute.size())).toLower();
            if(!inputs.value(target).value(field).contains(i))
                return QObject::tr("Cannot edit a camera driven outside this shot's channel tracks.");
        }
        auto input=[&](int target,QByteArray field){
            auto list=inputs.value(target).value(field.toLower());
            if(list.size()>1)throw std::runtime_error("The camera has overlapping channel bindings.");
            return list.value(0,-1);
        };
        DmxWriter doc;doc.import(src,data);
        int set=doc.add("DmeAnimationSet",name);
        doc.set(set,"camera",1,word(cam));
        ChannelWriter writer(doc,name);
        // Play channels take their values from the log. Rebind only the
        // input, keeping all key data, layers, output wiring and timing.
        QSet<int> bound;
        auto bind=[&](int ch,int control,const char *attr,int kind,const char *type,QByteArray value){
            if(bound.contains(ch))throw std::runtime_error("Several camera controls share a driver.");
            bound.insert(ch);
            int log=src[ch].ref("log");
            if(src.num(ch,"mode")!=3 || log<0 || src[log].type!=type)
                throw std::runtime_error("Unsupported camera driver. Existing channels were left intact.");
            int from=src[ch].ref("fromElement");
            if(from>=0){
                auto key=src[ch].str("fromAttribute");
                auto a=src[from].find(key);
                if(a && a->kind==kind)value=data.mid(int(a->data),value.size());
            }
            doc.set(control,attr,kind,value);
            doc.replaceField(src,ch,"fromElement",1,word(control));
            doc.replaceField(src,ch,"fromAttribute",5,doc.text(attr));
            doc.replaceField(src,ch,"fromIndex",2,word(0));
        };
        // CreateAnimationSet(camera) in ifm.dll (table 0x10f2f6c0) adds these
        // eight float controls before the transform. AddFloatControlToAnimationSet
        // widens lo/hi to the current value and drives the camera through a
        // normalized slider, a "<attr>_rescale" lerp operator and a pass-through
        // "scaled_<attr>_channel". Existing drivers keep their raw log units.
        struct LensControl{const char *field;float lo,hi,neutral;bool scaled;};
        static const LensControl lensControls[]={
            {"fieldOfView",10,120,30,true},{"focalDistance",1,200,72,true},
            {"aperture",0,10,.2f,true},{"toneMapScale",.001f,10,.28f,true},
            {"bloomScale",0,10,.28f,true},{"SSAOBias",0,.01f,.0005f,true},
            {"SSAOStrength",0,25,1,true},{"SSAORadius",0,25,15,true}};
        // g_cameraControlParams has exactly these eight entries. The x64
        // bloomWidth/eyeSeparation/zeroParallaxDistance sliders are not made
        // here; existing drivers of those fields stay untouched, as in retail.
        auto lensControl=[&](const LensControl &entry)->QString{
            const char *field=entry.field;
            float neutral=entry.neutral,value=float(src.num(cam,field,neutral));
            auto a=src[cam].find(field);
            if((a && a->kind!=3) || !qIsFinite(value))return QObject::tr("Invalid camera lens attribute.");
            if(!a)doc.set(cam,field,3,real(value));
            int ch=input(cam,field);
            if(ch<0 && entry.scaled){
                const float low=qMin(entry.lo,value),high=qMax(entry.hi,value),span=high-low;
                const QByteArray key(field);
                if(low==0 && high==1){writer.scalar(cam,field,key,neutral,value,"");return {};}
                const float slider=(value-low)/span,initial=qBound(0.f,(neutral-low)/span,1.f);
                int op=doc.add("DmeExpressionOperator",key+"_rescale");writer.operators<<op;
                doc.set(op,"expr",5,doc.text("lerp(value, lo, hi)"));doc.set(op,"result",3,real(value));
                doc.set(op,"value",3,real(slider));doc.set(op,"lo",3,real(low));doc.set(op,"hi",3,real(high));
                writer.scalar(op,"value",key,initial,slider,"");
                int pass=doc.add("DmeChannel","scaled_"+key+"_channel");writer.channels<<pass;
                doc.set(pass,"fromElement",1,word(op));doc.set(pass,"fromAttribute",5,doc.text("result"));
                doc.set(pass,"toElement",1,word(cam));doc.set(pass,"toAttribute",5,doc.text(field));
                doc.set(pass,"fromIndex",2,word(0));doc.set(pass,"toIndex",2,word(0));doc.set(pass,"mode",2,word(1));
                return {};
            }
            if(ch<0){writer.scalar(cam,field,field,neutral,value);return {};}
            if(src.num(ch,"mode")==1){
                // Retail scaled sliders pass an expression result to the
                // camera. Preserve the operator and use its upstream log.
                int op=src[ch].ref("fromElement");
                if(op<0 || src[op].type!="DmeExpressionOperator" || src[ch].str("fromAttribute")!="result" ||
                   (ch=input(op,"value"))<0)
                    return QObject::tr("Unsupported camera lens driver.");
                writer.operators<<op;
                neutral=value=float(src.num(op,"value"));
            }
            int slider=doc.add("DmElement",field);writer.controls<<slider;
            doc.set(slider,"defaultValue",3,real(neutral));
            doc.set(slider,"channel",1,word(ch));
            bind(ch,slider,"value",3,"DmeFloatLog",real(value));
            return {};
        };
        for(const auto &entry:lensControls)if(entry.scaled)
            if(auto error=lensControl(entry);!error.isEmpty())return error;
        int control=doc.add("DmeTransformControl","transform");
        writer.controls<<control;
        for(int i=0;i<2;++i){
            auto field=i?"orientation":"position",attr=i?"valueOrientation":"valuePosition";
            auto type=i?"DmeQuaternionLog":"DmeVector3Log";
            int kind=i?13:10,ch=input(tr,field);
            auto a=src[tr].find(field);
            if(a && a->kind!=kind)return QObject::tr("Invalid camera transform.");
            auto value=a?data.mid(int(a->data),i?16:12):real(0)+real(0)+real(0);
            if(!a){
                if(i)value+=real(1);
                doc.set(tr,field,kind,value);
            }
            if(ch>=0)bind(ch,control,attr,kind,type,value);
            else{
                QByteArray title=i?"quaternion log":"vector3 log";
                ch=doc.add("DmeChannel",name+(i?"_transform_rot_channel":"_transform_pos_channel"));
                int log=doc.add(type,title),layer=doc.add(QByteArray(type)+"Layer",title);
                writer.channels<<ch;
                doc.set(control,attr,kind,value);
                doc.set(ch,"fromElement",1,word(control));doc.set(ch,"fromAttribute",5,doc.text(attr));
                doc.set(ch,"toElement",1,word(tr));doc.set(ch,"toAttribute",5,doc.text(field));
                doc.set(ch,"fromIndex",2,word(0));doc.set(ch,"toIndex",2,word(0));
                doc.set(ch,"mode",2,word(3));doc.set(ch,"log",1,word(log));
                doc.set(log,"layers",15,refs({layer}));doc.set(log,"curveinfo",1,word(-1));
                doc.set(log,"usedefaultvalue",4,flag(false));
                writer.writeSamples(log,layer,field,i?27:24,value);
            }
            doc.set(control,QByteArray(field)+"Channel",1,word(ch));
        }
        int start=int(qRound64(lo));
        int clip=writer.finish(set,start,int(qRound64(hi))-start,start);
        doc.appendRefs(src,shot,"trackGroups",QVector<int>()<<channelTrack(doc,QVector<int>()<<clip));
        doc.appendRefs(src,shot,"animationSets",QVector<int>()<<set);
        auto result=doc.encode();data.swap(result);return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
