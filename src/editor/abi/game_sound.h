#pragma once
#include <string>

// Seconds are relative to the first recorded film sample. Convert to the
// destination shot's ticks only after the take has been placed.
struct GameSoundEvent {
    std::string name;
    double time=0,stop=0;
    float duration=0,delay=0,volume=1,origin[3]={},direction[3]={};
    int pitch=100,channel=0,flags=0,level=0;
    bool isStatic=false,looping=false,stopped=false,narration=false;
};
