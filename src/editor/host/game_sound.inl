#include "soundchars.h"
#include <mutex>
#include <atomic>

// The mixer may free a channel during rendering or on a sound worker.
// Take a copy before the engine deletes its message. Only the main thread
// transfers these values to the editor, once the take has stopped.
class GameSounds {
    std::mutex lock;
    bool active=false;
    std::map<int,size_t> playing;
    std::vector<GameSoundEvent> events;
public:
    void begin(bool enable){
        std::lock_guard<std::mutex> guard(lock);
        active=enable;playing.clear();events.clear();
    }
    void receive(IEngineTool *engine,KeyValues *msg,bool start){
        const int guid=msg->GetInt("guid");
        const double time=msg->GetFloat("time");
        if(!std::isfinite(time))return;
        if(!start){
            std::lock_guard<std::mutex> guard(lock);
            auto it=playing.find(guid);
            if(it==playing.end())return; // Includes stops for tool sounds.
            auto &e=events[it->second];e.stopped=true;e.stop=time;
            playing.erase(it);return;
        }
        {
            std::lock_guard<std::mutex> guard(lock);
            if(!active)return;
        }
        GameSoundEvent e;
        e.pitch=msg->GetInt("pitch");e.time=time;
        auto path=msg->GetString("soundname","");
        // Voice chat and sentences have no single replayable wave source.
        if(e.pitch<=0 || !path || !*PSkipSoundChars(path) || TestSoundChar(path,CHAR_USERVOX) ||
           TestSoundChar(path,CHAR_SENTENCE))return;
        // IFM countdown cues are for the operator, never part of the take.
        auto sample=PSkipSoundChars(path);
        if(!_stricmp(sample,"tools/ifm/preroll.wav") || !_stricmp(sample,"tools/ifm/postroll.wav"))return;
        e.name=path;e.channel=msg->GetInt("entchannel");
        e.isStatic=msg->GetBool("staticsound");e.flags=msg->GetInt("flags");
        e.level=msg->GetInt("soundlevel");e.volume=msg->GetFloat("fvol");
        e.delay=msg->GetFloat("delay");
        if(!std::isfinite(e.delay) || !std::isfinite(e.volume))return;
        for(int i=0;i<3;++i){
            const char *pos[]={"originx","originy","originz"};
            const char *dir[]={"directionx","directiony","directionz"};
            float x=msg->GetFloat(pos[i]),v=msg->GetFloat(dir[i]);
            e.origin[i]=std::isfinite(x)?x:0;e.direction[i]=std::isfinite(v)?v:0;
        }
        // Query while the source is still attached. Never hold our own
        // mutex across engine calls which acquire the sound lock.
        e.duration=engine->GetSoundDuration(guid);
        e.looping=engine->IsLoopingSound(guid);
        if(!std::isfinite(e.duration) || e.duration<0)e.duration=0;
        std::lock_guard<std::mutex> guard(lock);
        if(!active)return;
        playing[guid]=events.size();events.push_back(std::move(e));
    }
    void finish(double origin,bool keep){
        std::vector<GameSoundEvent> take;
        {
            std::lock_guard<std::mutex> guard(lock);
            active=false;playing.clear();events.swap(take);
        }
        if(keep)for(auto &event:take){
            event.time-=origin;
            if(event.stopped)event.stop-=origin;
            QtRecordSound(event);
        }
    }
};
