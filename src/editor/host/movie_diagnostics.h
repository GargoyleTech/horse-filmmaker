#pragma once

#include "tier0/dbg.h"
#include <cstdio>
#include <set>
#include <string>
#include <tuple>

// These tools run on the client thread. Keep repeated shutter samples and
// retries from displacing the original warning in the console.
class MovieWarnings {
    std::set<std::tuple<int,int,std::string,std::string>> reported;
public:
    bool first(int shot,int object,const char *reason,const char *asset=""){
        if(reported.size()>=512)return false;
        return reported.emplace(shot,object,reason,asset).second;
    }
    void clear(){reported.clear();}
};

inline MovieWarnings &MovieAssetWarnings(){
    static MovieWarnings warnings;
    return warnings;
}

template<class... Args>
void MovieWarning(const char *format,Args... args){
    char message[2048];
    _snprintf_s(message,sizeof message,_TRUNCATE,format,args...);
    Warning("%s\n",message);
    if(auto log=fopen("sfm-movie.log","a")){
        fprintf(log,"%s\n",message);
        fclose(log);
    }
}
