#pragma once

// Stock MDLCache004 receiver: two leading slots, no virtual destructor.
// The owner must keep it alive until the stock setter is cleared. Callback
// implementations and their downstream dependencies need independent audit.
struct ISfmMDLCacheNotify
{
    virtual void OnDataLoaded(int type, unsigned short handle) = 0;
    virtual void OnDataUnloaded(int type, unsigned short handle) = 0;
};
