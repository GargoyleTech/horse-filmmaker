// Recordings begin as self-driven channels. Create Animation Set for Existing
// Elements can subsequently bind these same logs without baking the motion.
namespace GameEntityFile {
using namespace SessionFile;

// Save the endpoints of a run of identical values. The last one is needed
// before a change or the log would interpolate through a stationary period.
struct Series {
    QByteArray times,values;
    int written=0,last=0;
    void add(int tick,const void *data,int size,bool step=false){
        const char *p=static_cast<const char*>(data);
        if(!times.isEmpty()){
            const char *old=values.constData()+values.size()-size;
            if(!memcmp(p,old,size)){last=tick;return;}
            int hold=step?tick-1:last;
            if(hold>written){
                times+=word(hold);values+=QByteArray(old,size);
            }
        }
        times+=word(tick);values.append(p,size);written=last=tick;
    }
    void number(int tick,int n){add(tick,&n,sizeof(n),true);}
    void visibility(int tick,bool b){char value=char(b);add(tick,&value,1,true);}
    bool animated()const{return times.size()>4;}

    void write(ChannelWriter &writer,int node,const QByteArray &field,int type,const QByteArray &label,bool force=false)const{
        if(times.isEmpty())throw std::runtime_error("Missing recorded channel.");
        auto &doc=writer.d;
        int count=times.size()/4;
        doc.set(node,field,type,values.left(values.size()/count));
        if(!animated() && !force)return;
        QByteArray kind=type==4?"DmeBoolLog":type==2?"DmeIntLog":type==3?"DmeFloatLog":
                        type==8?"DmeColorLog":type==10?"DmeVector3Log":"DmeQuaternionLog";
        int ch=doc.add("DmeChannel",label),log=doc.add(kind,label),layer=doc.add(kind+"Layer",label);
        writer.channels<<ch;
        doc.set(ch,"fromElement",1,word(node));doc.set(ch,"toElement",1,word(node));
        doc.set(ch,"fromAttribute",5,doc.text(field));doc.set(ch,"toAttribute",5,doc.text(field));
        doc.set(ch,"fromIndex",2,word(0));doc.set(ch,"toIndex",2,word(0));
        doc.set(ch,"mode",2,word(3));doc.set(ch,"log",1,word(log));
        doc.set(log,"layers",15,refs({layer}));doc.set(log,"curveinfo",1,word(-1));
        doc.set(log,"usedefaultvalue",4,flag(false));
        auto &data=writer.samples[label];
        data.times=word(count)+times;data.values=word(count)+values;
        writer.writeSamples(log,layer,label,type+14,{});
    }
};
struct Transform {
    Series pos,rot;
    void sample(int tick,const GameEntityPose &p){
        for(float v:p.p)if(!qIsFinite(v))throw std::runtime_error("Invalid recorded position.");
        float q[4],previous[4]={},norm=0,dot=0;
        if(!rot.values.isEmpty())memcpy(previous,rot.values.constData()+rot.values.size()-16,16);
        for(int i=0;i<4;++i){norm+=p.q[i]*p.q[i];dot+=previous[i]*p.q[i];}
        if(!qIsFinite(norm) || norm<1.e-8f)throw std::runtime_error("Invalid recorded rotation.");
        float scale=(dot<0?-1.f:1.f)/std::sqrt(norm);
        for(int i=0;i<4;++i)q[i]=p.q[i]*scale;
        pos.add(tick,p.p,12);rot.add(tick,q,16);
    }
    int write(ChannelWriter &writer,int parent,const QByteArray &name,const QByteArray &stem,bool root=false)const{
        int t=writer.d.add("DmeTransform",name);
        writer.d.set(parent,"transform",1,word(t));
        pos.write(writer,t,"position",10,stem+(root?"_pos":"_p"));
        rot.write(writer,t,"orientation",13,stem+(root?"_rot":"_o"));
        return t;
    }
};
struct Samples {
    int start=0,duration=0;
    Series visibility,skin,body,sequence,flags,gaze;
    Series spriteFrame,mode,fx,scale,radius,color;
    // DmeGamePortal attributes, as CMovieDoc::RecordPortal names them.
    Series portalId,linkedPortalId,staticAmount,secondaryStaticAmount,openAmount,halfWidth,halfHeight,isPortal2;
    bool hasPortal=false,propPortal=true;
    QVector<Transform> transforms;
    QVector<Series> flex;
    bool read(const GameEntityTrack &track,const QVector<int> &ticks,bool skipStationary){
        int prev=-1,first=-1,last=-1;
        const GameEntityKey *previous=nullptr;
        for(const auto &k:track.keys){
            if(k.frame<=prev || k.frame>=ticks.size())throw std::runtime_error("Invalid recorded entity frame.");
            prev=k.frame;
            if(!k.visible)continue;
            if(first<0){
                first=k.frame;
                if(k.poses.isEmpty())throw std::runtime_error("Missing recorded model transform.");
                transforms.resize(k.poses.size());flex.resize(track.flexNames.size());
            }
            if(k.poses.size()!=transforms.size() || k.flex.size()!=flex.size())
                throw std::runtime_error("Recorded model changed skeleton or flex controllers during a take.");
            int tick=ticks[k.frame];
            // Missing or explicitly hidden samples split the visible intervals.
            bool gap=last>=0 && k.frame>last+1;
            if(gap)visibility.visibility(ticks[last+1],false);
            visibility.visibility(tick,true);
            flags.number(tick,k.flags);skin.number(tick,k.skin);
            body.number(tick,k.body);sequence.number(tick,k.sequence);
            // Shared sample vectors indicate an identical pose. Keep the
            // endpoint of its hold before moving to another pose, even if
            // there is a gap between the two visible intervals.
            bool same=previous && previous->poses.constData()==k.poses.constData();
            bool discontinuity=gap || (previous && (k.flags&8)); // EF_NOINTERP
            if(track.isSprite){
                auto &s=k.sprite;
                if(!qIsFinite(s.frame) || !qIsFinite(s.scale) || !qIsFinite(s.radius))
                    throw std::runtime_error("Invalid sprite animation.");
                // A looping sprite switches directly from the last cell of
                // its sheet to the first, even for shutter samples in between.
                bool wrap=previous && previous->sprite.frame>s.frame;
                spriteFrame.add(tick,&s.frame,4,discontinuity || wrap);
                mode.number(tick,s.mode);fx.number(tick,s.fx);
                scale.add(tick,&s.scale,4,discontinuity);
                radius.add(tick,&s.radius,4,discontinuity);
                color.add(tick,s.color,4,discontinuity);
            }
            if(track.isPortal && !track.isSprite && k.hasPortal){
                auto &p=k.portal;
                for(float v:{p.staticAmount,p.secondaryStatic,p.open,p.halfWidth,p.halfHeight})
                    if(!qIsFinite(v))throw std::runtime_error("Invalid portal state.");
                if(!hasPortal){hasPortal=true;propPortal=p.propPortal;}
                portalId.number(tick,p.id);linkedPortalId.number(tick,p.linked);
                isPortal2.visibility(tick,p.isPortal2);
                staticAmount.add(tick,&p.staticAmount,4,discontinuity);
                secondaryStaticAmount.add(tick,&p.secondaryStatic,4,discontinuity);
                openAmount.add(tick,&p.open,4,discontinuity);
                halfWidth.add(tick,&p.halfWidth,4,discontinuity);
                halfHeight.add(tick,&p.halfHeight,4,discontinuity);
            }
            if(same || discontinuity){
                int until=discontinuity?tick-1:tick;
                for(auto &t:transforms)t.pos.last=t.rot.last=until;
            }
            if(!same)for(int i=0;i<transforms.size();++i)transforms[i].sample(tick,k.poses[i]);
            for(int i=0;i<flex.size();++i){
                if(!qIsFinite(k.flex[i]))throw std::runtime_error("Invalid recorded flex value.");
                if(discontinuity)flex[i].last=tick-1;
                flex[i].add(tick,&k.flex[i],4);
            }
            if(k.gaze){
                if(discontinuity)gaze.last=tick-1;
                gaze.add(tick,k.target,12);
            }
            last=k.frame;previous=&k;
        }
        if(first<0)return false;
        start=ticks[first];
        qint64 span=qint64(ticks[last])-start+1;
        if(span>INT_MAX)throw std::runtime_error("Recorded entity duration exceeds the DMX limit.");
        duration=int(span);
        // A portal exists only in the recording (players fire them), so a
        // stationary one is kept: playback must show it in every game.
        if(hasPortal)return true;
        if(!skipStationary || first || last+1<ticks.size() || visibility.animated() ||
            gaze.animated() || flags.animated() || skin.animated() || body.animated() || sequence.animated())return true;
        if(track.isSprite && (spriteFrame.animated() || mode.animated() || fx.animated() ||
                              scale.animated() || radius.animated() || color.animated()))return true;
        for(auto &t:transforms)if(t.pos.animated() || t.rot.animated())return true;
        for(auto &f:flex)if(f.animated())return true;
        return false;
    }
    int write(ChannelWriter &writer,const GameEntityTrack &track,const QByteArray &name)const{
        auto &doc=writer.d;
        int model=track.isSprite?doc.add("DmeGameSprite",name+"_GameSprite"):doc.add("DmeGameModel",name+"_GameModel");
        doc.set(model,"modelName",5,doc.text(track.path.toUtf8()));
        doc.set(model,"shape",1,word(-1));
        // The captured local matrices already contain the procedural pose.
        if(!track.isSprite)doc.set(model,"evaluateProceduralBones",4,flag(false));
        if(track.viewModel)doc.set(model,"isViewModel",4,flag(true));
        else if(track.player || track.localAttachment)doc.set(model,"isWorldModel",4,flag(true));
        // Both kinds of paint become ordinary editable material attributes.
        // A material shared by the two needs only one DmeMaterial.
        QVector<int> materials;
        auto addMaterial=[&](const QByteArray &path){
            int material=doc.add("DmeMaterial",path.mid(path.lastIndexOf('/')+1));
            doc.set(material,"mtlName",5,doc.text(path));
            materials<<material;
            return material;
        };
        int weaponMaterial=-1;
        if(track.paintRgb && !track.paintedMaterials.isEmpty()){
            QByteArray rgba(4,char(255));
            for(int i=0;i<3;++i)rgba[i]=char((track.paintRgb>>(16-8*i))&255);
            for(auto &path:track.paintedMaterials){
                int material=addMaterial(path);
                doc.set(material,"$colortint_base",8,rgba);
                if(!path.compare(track.weaponMaterial,Qt::CaseInsensitive))weaponMaterial=material;
            }
        }
        if(!track.weaponPaint.isEmpty() && !track.weaponMaterial.isEmpty()){
            if(weaponMaterial<0)weaponMaterial=addMaterial(track.weaponMaterial);
            doc.set(weaponMaterial,"$basetexture",5,doc.text(track.weaponPaint));
            if(track.weaponOverride)doc.set(model,"materialOverride",5,doc.text(track.weaponMaterial));
        }
        if(!materials.isEmpty())doc.set(model,"materials",15,indexList(materials));
        // Movie playback gates visibility on the clip interval. A model born
        // midway through a take must stay absent when seeking before it.
        visibility.write(writer,model,"visible",4,"visible",true);
        transforms[0].write(writer,model,"unnamed","root",true);
        if(track.isSprite){
            doc.set(model,"children",15,word(0));
            spriteFrame.write(writer,model,"frame",3,"frame");
            mode.write(writer,model,"rendermode",2,"rendermode");
            fx.write(writer,model,"renderfx",2,"renderfx");
            scale.write(writer,model,"renderscale",3,"renderscale");
            radius.write(writer,model,"proxyRadius",3,"proxyRadius");
            color.write(writer,model,"color",8,"color");
            return model;
        }
        flags.write(writer,model,"flags",2,"flags");
        skin.write(writer,model,"skin",2,"skin");
        body.write(writer,model,"body",2,"body");
        sequence.write(writer,model,"sequence",2,"sequence");
        QVector<int> dags,bones,controllers;
        QMap<int,QVector<int>> children;
        for(int i=0;i<transforms.size()-1;++i){
            int parent=track.parents.value(i,-1);
            if(parent< -1 || parent>=i)throw std::runtime_error("Invalid recorded bone parent.");
            auto stem=track.boneNames.value(i).toUtf8();
            auto label="bone "+QByteArray::number(i);
            if(stem.isEmpty())stem=label;else label+=" ("+stem+")";
            int dag=doc.add("DmeDag",label);
            doc.set(dag,"visible",4,flag(true));doc.set(dag,"shape",1,word(-1));
            children[parent<0?model:dags[parent]]<<dag;dags<<dag;
            bones<<transforms[i+1].write(writer,dag,label,stem);
        }
        doc.set(model,"bones",15,indexList(bones));
        if(!gaze.times.isEmpty()){
            int dag=doc.add("DmeDag","viewTarget"),t=doc.add("DmeTransform","viewTarget");
            doc.set(dag,"transform",1,word(t));doc.set(dag,"visible",4,flag(true));doc.set(dag,"shape",1,word(-1));
            doc.set(t,"orientation",13,real(0)+real(0)+real(0)+real(1));
            gaze.write(writer,t,"position",10,"viewTarget");
            doc.set(model,"viewTargetDag",1,word(dag));children[model]<<dag;dags<<dag;
        }
        if(hasPortal){
            // CMovieDoc::AddEntityLoggingElements layout: a DmeGamePortal child
            // at the entity origin. Playback sends it to the client's shared
            // portal renderer ("portals" tool message).
            int dag=doc.add("DmeGamePortal",name+"_portal"),t=doc.add("DmeTransform",name+"_portal");
            doc.set(t,"position",10,real(0)+real(0)+real(0));
            doc.set(t,"orientation",13,real(0)+real(0)+real(0)+real(1));
            doc.set(dag,"transform",1,word(t));doc.set(dag,"visible",4,flag(true));doc.set(dag,"shape",1,word(-1));
            portalId.write(writer,dag,"portalId",2,"portalId");
            linkedPortalId.write(writer,dag,"linkedPortalId",2,"linkedPortalId");
            isPortal2.write(writer,dag,"isPortal2",4,"isPortal2");
            staticAmount.write(writer,dag,"staticAmount",3,"staticAmount");
            secondaryStaticAmount.write(writer,dag,"secondaryStaticAmount",3,"secondaryStaticAmount");
            openAmount.write(writer,dag,"openAmount",3,"openAmount");
            halfWidth.write(writer,dag,"halfWidth",3,"halfWidth");
            halfHeight.write(writer,dag,"halfHeight",3,"halfHeight");
            doc.set(dag,"portalType",5,doc.text(QByteArray(propPortal?"Prop_Portal":"Flat Basic")));
            children[model]<<dag;dags<<dag;
        }
        dags<<model;
        for(int id:dags)doc.set(id,"children",15,indexList(children.value(id)));
        for(int i=0;i<flex.size();++i){
            auto control=track.flexNames[i].toUtf8();
            if(control.isEmpty())throw std::runtime_error("A recorded flex controller has no name.");
            int op=doc.add("DmeGlobalFlexControllerOperator",control);
            doc.set(op,"gameModel",1,word(model));
            flex[i].write(writer,op,"flexWeight",3,"flex "+QByteArray::number(i)+" ["+control+"]");
            controllers<<op;
        }
        doc.set(model,"globalFlexControllers",15,indexList(controllers));
        return model;
    }
};

static int groupDag(DmxWriter &doc,const QByteArray &name,const QVector<int> &children){
    int dag=doc.add("DmeDag",name),t=doc.add("DmeTransform","unnamed");
    doc.set(t,"position",10,real(0)+real(0)+real(0));
    doc.set(t,"orientation",13,real(0)+real(0)+real(0)+real(1));
    doc.set(dag,"transform",1,word(t));doc.set(dag,"shape",1,word(-1));
    doc.set(dag,"children",15,indexList(children));doc.set(dag,"visible",4,flag(true));
    return dag;
}
#include "game_particle_writer.inl"
#include "game_temp_writer.inl"
#include "game_sound_writer.inl"
} // namespace GameEntityFile

static QString writeGameTracks(QByteArray &data,const QString &shotId,const QString &takeName,
                                 const GameTakeTracks &capture,const QVector<int> &ticks,int firstFrame,
                                 bool skipStationary,GameTakeCounts &written,const QString &firstPersonCamera){
    using namespace SessionFile;
    written={};
    if(capture.empty())return {};
    const auto &entities=capture.entities;
    if(ticks.isEmpty() || ticks.last()==INT_MAX)return QObject::tr("Missing or invalid recording times.");
    for(int i=1;i<ticks.size();++i)if(ticks[i]<=ticks[i-1])
        return QObject::tr("This shot's time scale cannot represent all the recorded samples.");
    QString current;
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        int shot=-1,camera=-1;
        for(int i=0;i<int(src.nodes.size());++i){
            auto &node=src[i];
            if(node.type=="DmeFilmClip" && clipGuid(node.guid.data())==shotId)shot=i;
            if(!firstPersonCamera.isEmpty() && node.type=="DmeCamera" && clipGuid(node.guid.data())==firstPersonCamera)camera=i;
        }
        if(shot<0 || src[shot].ref("scene")<0)return QObject::tr("The recorded shot is missing its scene.");
        if(!firstPersonCamera.isEmpty() && camera<0)return QObject::tr("Missing first-person camera for recorded models.");
        DmxWriter doc;doc.import(src,data);
        QByteArray player="player_local";
        for(auto &e:entities)if(e.localPlayer && !e.name.isEmpty()){player="player_"+e.name.toUtf8();break;}
        auto world=player+"_World Models",view=player+"_View Models";
        QMap<QByteArray,QVector<int>> models,clips;
        QMap<int,int> modelNodes;
        for(auto &entity:entities){
            if(entity.viewModel && camera<0){
                if(!written.missingCamera++)written.firstMissingCamera=entity.path;
                continue;
            }
            current=entity.name.isEmpty()?entity.path:entity.name;
            GameEntityFile::Samples samples;
            if(!samples.read(entity,ticks,skipStationary)){
                if(samples.duration>0)++written.stationary;
                continue;
            }
            if(entity.path.isEmpty() || entity.path.contains(QChar(0)) || current.contains(QChar(0)))
                return QObject::tr("Invalid model name or path in the recording.");
            QByteArray category=entity.isSprite?"Sprites":entity.brush?"Brush Models":"Game Models";
            if(camera>=0 && (entity.localPlayer || entity.localAttachment || entity.viewModel))
                category=entity.viewModel?view:world;
            auto name=current.toUtf8();
            ChannelWriter writer(doc,name+"_ChannelsClip");
            int node=samples.write(writer,entity,name);
            if(!entity.isSprite)modelNodes[entity.id]=node;
            models[category]<<node;
            clips[category]<<writer.channelClip(samples.start,samples.duration,samples.start);
            if(entity.isSprite)++written.sprites;else ++written.models;
        }
        current="particle systems";
        double scale=1.; // A newly appended take has a unit time scale.
        for(const auto &c:s.clips)if(c.id==shotId){scale=double(c.ref.scale)*c.ref.parentScale;break;}
        written.particles=GameEntityFile::writeParticlesForTake(doc,capture.particles,ticks,firstFrame,scale,models,clips,modelNodes);
        current="temporary effects";
        written.events=GameEntityFile::writeTempsForTake(doc,capture.events,ticks,models,clips,modelNodes);
        QVector<int> tracks,children,playerGroups;
        current="game sounds";
        written.sounds=GameEntityFile::writeSoundsForTake(doc,capture.sounds,ticks,scale,tracks);
        if(!written.total())return {};
        for(const auto &label:models.keys()){
            // DmeTrackGroup::AddClip reuses a named track. Channel clips
            // may overlap because each targets a distinct set of elements.
            int track=doc.add("DmeTrack",label);
            doc.set(track,"children",15,indexList(clips[label]));
            doc.set(track,"clipType",2,word(0));doc.set(track,"collapsed",4,flag(true));
            doc.set(track,"synched",4,flag(true));doc.set(track,"mute",4,flag(false));
            doc.set(track,"volume",3,real(1));doc.set(track,"displayScale",3,real(1));
            tracks<<track;
            int group=GameEntityFile::groupDag(doc,label,models[label]);
            if(label==world || label==view){
                doc.set(group,"renderWithFirstPersonCamera",4,flag(label==view));
                playerGroups<<group;
            }else children<<group;
        }
        if(!playerGroups.isEmpty()){
            int holder=GameEntityFile::groupDag(doc,player,playerGroups);
            doc.set(holder,"firstPersonCamera",1,word(camera));children<<holder;
        }
        auto take=takeName.toUtf8();
        if(!children.isEmpty()){
            int dag=GameEntityFile::groupDag(doc,take,children);
            doc.appendRefs(src,src[shot].ref("scene"),"children",QVector<int>()<<dag);
        }
        int group=doc.add("DmeTrackGroup",take);
        doc.set(group,"tracks",15,indexList(tracks));doc.set(group,"visible",4,flag(true));
        doc.set(group,"mute",4,flag(false));doc.set(group,"volume",3,real(1));
        doc.set(group,"displayScale",3,real(1));
        doc.appendRefs(src,shot,"trackGroups",QVector<int>()<<group);
        auto result=doc.encode();data.swap(result);
        return {};
    }catch(const std::exception &error){
        return QObject::tr("Could not write %1. %2").arg(current,QString::fromLocal8Bit(error.what()));
    }
}
