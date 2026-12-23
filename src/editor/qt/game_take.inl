// Undo recreates the native camera and channels, so keep keys by stable ID.
class GameTakeEdit final:public QUndoCommand {
    QString shot,before;
    ShotCamera camera;
    SetKeys keys;
    bool installed=false;
public:
    GameTakeEdit(const QString &target,const QString &name):shot(target),before(cameraGroups[shot].selected){
        camera.name=name;camera.added=true;
        camera.id=QUuid::createUuid().toRfc4122().toHex();
        setText(QObject::tr("Record camera %1").arg(name));
    }
    bool install(int first,const QVector<GameCameraSample> &frames){
        auto &g=cameraGroups[shot];
        if(frames.isEmpty() || installed)return false;
        camera.pose=frames.first().pose;
        // CreateRecordingSceneAndTracks copies the shot camera, so clipping
        // planes and shutter carry over. Recorded lens keys replace the rest.
        CameraOptics optics=camera.optics;
        if(g.host.shot && g.host.sampleOptics && g.host.sampleOptics(g.host.shot,optics) && validOptics(optics))camera.optics=optics;
        if(!g.add(camera))return false;
        auto clock=g.cameras[camera.id].live.channels.clock;
        auto &pos=keys.poses[layerKey(camera.id,"transform/position")];
        auto &rot=keys.poses[layerKey(camera.id,"transform/orientation")];
        pos.reserve(frames.size());rot.reserve(frames.size());
        for(int i=0;i<frames.size();++i){
            int tick=clock.tick(clock,first+i);
            auto &p=frames[i].pose;
            if(!validCamera(p) || (i && tick<=pos.last().tick)){g.remove(camera.id);return false;}
            pos.append(PoseKey{tick,{p.x,p.y,p.z,0}});
            PoseKey r={tick,{}};
            memcpy(r.v,SessionFile::orientation(p).constData(),sizeof(r.v));
            if(i){
                float dot=0;for(int k=0;k<4;++k)dot+=rot.last().v[k]*r.v[k];
                if(dot<0)for(auto &v:r.v)v=-v;
            }
            rot.append(r);
        }
        // Copy other lens settings from the evaluated shot. Avoid creating
        // thousands of redundant keys on a camera with static lens controls.
        for(int j=0;j<int(sizeof(lensFields)/sizeof(*lensFields));++j){
            auto &curve=keys.scalars[layerKey(camera.id,lensFields[j])];
            for(int i=0;i<frames.size();++i){
                float v=frames[i].lens[j];
                if(!qIsFinite(v)){g.remove(camera.id);return false;}
                if(i && j && v==frames[i-1].lens[j] && (i+1==frames.size() || v==frames[i+1].lens[j]))continue;
                curve.insert(pos[i].tick,v);
            }
        }
        if(!g.select(camera.id)){g.remove(camera.id);return false;}
        keys.restore();installed=true;return true;
    }
    QString cameraId()const{return camera.id;}
    void undo()override{
        auto &g=cameraGroups[shot];
        if(installed && g.select(before)){g.remove(camera.id);installed=false;}
    }
    void redo()override{
        if(installed)return;
        auto &g=cameraGroups[shot];
        if(!g.add(camera))return;
        if(!g.select(camera.id)){g.remove(camera.id);return;}
        keys.restore();installed=true;
    }
};
