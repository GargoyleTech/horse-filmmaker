    // TempEntity messages carry one-shot effects, often between film samples.
    // No borrowed KeyValues or client pointers survive the synchronous call.
    struct GameTemps {
        struct Queued {
            GameTempEvent event;
            int entindex=0;
        };
        std::multimap<double,Queued> pending;
        double first=0,previous=0;

        void clear(){pending.clear();first=previous=0;}

        void receive(KeyValues *msg,double clientTime){
            if(!msg || _stricmp(msg->GetName(),"TempEntity"))return;
            // TERecordingType_t, client/game/client/c_te.cpp. Every game client
            // replays all 20 cases (TE_CONCUSSIVE_EXPLOSION is in common).
            int type=msg->GetInt("te",-1);
            if(type<0 || type>=20)return;
            double due=double(msg->GetFloat("time",float(clientTime)))+msg->GetFloat("delay");
            if(!std::isfinite(due))return;
            Queued queue;
            auto &event=queue.event;
            event.name=msg->GetString("name","TempEntity");
            for(auto value=msg->GetFirstValue();value;value=value->GetNextValue()){
                std::string key=value->GetName();
                for(char &ch:key)if(ch>='A' && ch<='Z')ch+=('a'-'A');
                if(key.empty() || key=="time" || key=="name" || key=="delay" || key=="active" ||
                   key=="visible" || key=="transform" || key=="shape" || key=="children")continue;
                if(key=="entindex"){
                    // DispatchEffect uses this slot to hold an entity index.
                    // Preserve the client's world fallback if it has no model.
                    if(type==2 && value->GetDataType()==KeyValues::TYPE_PTR){
                        auto id=reinterpret_cast<std::uintptr_t>(value->GetPtr());
                        if(id>0 && id<MAX_EDICTS)queue.entindex=int(id);
                    }
                    continue;
                }
                GameTempValue field;
                switch(value->GetDataType()){
                case KeyValues::TYPE_INT:
                    field.integer=value->GetInt();break;
                case KeyValues::TYPE_FLOAT:
                    field.kind=GameTempValue::Number;field.number=value->GetFloat();
                    if(!std::isfinite(field.number))return;
                    break;
                case KeyValues::TYPE_STRING:
                    field.kind=GameTempValue::Text;field.text=value->GetString();break;
                case KeyValues::TYPE_COLOR:{
                    auto c=value->GetColor();field.kind=GameTempValue::Rgba;
                    field.color[0]=char(c.r());field.color[1]=char(c.g());
                    field.color[2]=char(c.b());field.color[3]=char(c.a());
                    break;
                }
                default:continue;
                }
                event.fields[key]=std::move(field);
            }
            if(!event.fields.count("te"))return;
            pending.emplace(due,std::move(queue));
        }

        // The inverse of ReplayTemp. The Effects group and the event itself
        // use identity transforms, so only the shot scene transform applies.
        static void localize(GameTempEvent &event,const matrix3x4_t &world){
            const char *prefix[]={"origin","start","forcepos","normal","direction","size","vel","force","angles"};
            for(int i=0;i<9;++i){
                Vector v(0,0,0),local;bool found=false;
                std::string key=prefix[i];
                for(int k=0;k<3;++k){
                    auto field=event.fields.find(key+char('x'+k));
                    if(field!=event.fields.end() && field->second.kind==GameTempValue::Number){
                        v[k]=field->second.number;found=true;
                    }
                }
                if(!found)continue;
                if(i<3)VectorITransform(v,world,local);
                else if(i<8)VectorIRotate(v,world,local);
                else{
                    QAngle angles=TransformAnglesToLocalSpace(QAngle(v.x,v.y,v.z),world);
                    local.Init(angles.x,angles.y,angles.z);
                }
                for(int k=0;k<3;++k){
                    auto &field=event.fields[key+char('x'+k)];
                    field.kind=GameTempValue::Number;field.number=local[k];
                }
            }
        }

        template<class Lookup>
        void output(int index,double sampleTime,CDmeFilmClip *shot,Lookup modelId){
            if(!index)first=previous=sampleTime;
            // ClientTime is a float. Allow half a tick of rounding at the
            // boundary without moving events across a full DMX tick.
            const double epsilon=.00005;
            auto it=pending.begin();
            while(it!=pending.end() && it->first<=sampleTime+epsilon){
                auto current=it++;
                double due=current->first;
                if(due>=first-epsilon){
                    auto &queue=current->second;
                    auto &event=queue.event;
                    event.frame=index;
                    if(index && due>previous && due<sampleTime)
                        event.fraction=(due-previous)/(sampleTime-previous);
                    if(queue.entindex)event.modelId=modelId(queue.entindex);
                    if(shot)if(auto scene=shot->GetScene(false)){
                        matrix3x4_t world;scene->GetAbsTransform(world);
                        localize(event,world);
                    }
                    QtRecordTemp(event);
                }
                pending.erase(current);
            }
            previous=sampleTime;
        }
    } tempCapture;
