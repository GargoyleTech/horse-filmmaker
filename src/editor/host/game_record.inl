    GameRecordSettings record;
    GameEntities entityCapture;
    GameParticles particleCapture;
#include "game_temp.inl"
    GameCameraClock recordClock;
    CameraPose recordSource={};
    GameSounds soundCapture;
    std::atomic<bool> recording{false};
    bool drawRecording=false;
    const char *recordError=nullptr;

    bool CaptureGameFrame(int index,const CameraPose &world,float blend){
        auto base=recordSource;
        GameCameraSample frame={};
        if(!record.append){
            auto expected=sample.shot;
            if(!expected || !SfmMovieEvaluate(record.first+index,&sample) || sample.shot!=expected || !sample.camera){
                recordError="Recording stopped because the shot or camera changed.";
                return false;
            }
            matrix3x4_t transform;Vector pos;QAngle angles;
            sample.camera->GetAbsTransform(transform);MatrixAngles(transform,angles,pos);
            base={pos.x,pos.y,pos.z,angles.x,angles.y,angles.z,sample.camera->GetFOVx(),sample.camera->GetFocalDistance()};
            const float defaults[]={base.fov,base.focus,1.f,.28f,.2f,9.f,.0005f,1.f,15.f,
                LiveCamera::EyeSeparation,LiveCamera::ZeroParallaxDistance};
            static_assert(sizeof(defaults)==sizeof(frame.lens));
            for(int i=1;i<int(sizeof(lensFields)/sizeof(*lensFields));++i)
                frame.lens[i]=sample.camera->GetValue<float>(lensFields[i],defaults[i]);
        }
        auto &p=frame.pose;p=base;
        if(record.parts&GameRecordSettings::Position){p.x=world.x;p.y=world.y;p.z=world.z;}
        if(record.parts&GameRecordSettings::Rotation){p.pitch=world.pitch;p.yaw=world.yaw;p.roll=world.roll;}
        if(record.parts&GameRecordSettings::Fov)p.fov=world.fov;
        frame.lens[0]=p.fov;
        if(!record.append && !ShotLocalCamera(sample.shot,p)){
            recordError="Cannot place a camera without a shot scene.";return false;
        }
        frame.tick=record.append?0:sample.shotTicks;
        if(!index && entityCapture.client)frame.thirdPerson=entityCapture.client->IsRenderingThirdPerson();
        auto shot=record.append?nullptr:sample.shot;
        entityCapture.output(index,blend,shot);
        particleCapture.output(index,blend,shot,entityCapture);
        if(record.entities&GameRecordSettings::Effects)
            tempCapture.output(index,recordClock.sampleTime(index),shot,[this](int i){return entityCapture.modelId(i);});
        QtRecordSample(frame);return true;
    }
    // CMovieDoc::PlayRecordingStatusSounds. Use the recording clock for
    // both boundaries so an interrupted take has no queued post-roll.
    int preCue=-1,postCue=-1;
    bool prePlayed=false,postPlayed=false;
    void StopGameCues(){
        for(auto guid:{preCue,postCue})if(guid>0)engine->StopSoundByGuid(guid);
        preCue=postCue=-1;
    }
    void GameCues(){
        if(!record.statusSounds)return;
        auto play=[&](const char *path){
            int guid=engine->StartSound(0,true,-1,CHAN_STATIC,path,1.f,SNDLVL_NONE,
                vec3_origin,vec3_origin,0,PITCH_NORM,false,0.f);
            Log("Recording cue %s guid=%d elapsed=%.3f",path,guid,recordClock.elapsed);
            return guid;
        };
        double t=recordClock.elapsed;
        if(!prePlayed && t<0 && t>=-5.0){
            prePlayed=true;preCue=play("tools/ifm/preroll.wav");
        }
        if(preCue>0 && t>=0){engine->StopSoundByGuid(preCue);preCue=-1;}
        if(!postPlayed && record.count && record.tail && t>=record.count/record.fps && !recordClock.done){
            postPlayed=true;postCue=play("tools/ifm/postroll.wav");
        }
    }
    bool AdvanceGameTake(){
        CViewSetup view;
        // Request the native horizontal FOV. The engine scales it for other aspect ratios.
        if(!engine->GetPlayerView(view,0,0,640,480)){
            recordError="Player camera unavailable. Join the local game first.";return false;
        }
        CameraPose world={view.origin.x,view.origin.y,view.origin.z,view.angles.x,view.angles.y,view.angles.z,view.fov,0};
        int before=recordClock.next;
        if(!recordClock.done && (!record.count || before<record.count))particleCapture.snapshot();
        if(!recordClock.feed(engine->ClientTime(),world,
            [this](int index,const CameraPose &p,float blend){return CaptureGameFrame(index,p,blend);},
            [this](int index,float blend){
                particleCapture.output(index,blend,record.append?nullptr:sample.shot,entityCapture);
            })){
            if(!recordError)recordError="Game time or player camera data was interrupted. No take was added.";
            return false;
        }
        entityCapture.advance();
        particleCapture.advance(recordClock.elapsed>=0);
        if(drawRecording && !record.append && before!=recordClock.next){
            if(before==0)effects.clear();
            if(!ApplyScene()){ClearScene();drawRecording=false;Log("Hiding tool objects for the rest of this take");}
        }
        GameCues();
        QtRecordProgress(recordClock.elapsed,recordClock.next);
        return !recordClock.done;
    }
