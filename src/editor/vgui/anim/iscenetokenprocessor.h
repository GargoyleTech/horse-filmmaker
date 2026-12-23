#pragma once
class ISceneTokenProcessor {
public:
    virtual const char *CurrentToken()=0;
    virtual bool GetToken(bool)=0;
    virtual bool TokenAvailable()=0;
    virtual void Error(const char *,...)=0;
};
