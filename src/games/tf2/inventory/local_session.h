#pragma once

#include "inetchannelinfo.h"

namespace SfmTf
{
    inline bool LocalChannel(const INetChannelInfo *channel)
    {
        if (!channel) return false;
        if (channel->IsLoopback()) return true;
        const char *address = channel->GetAddress();
        return address && !Q_strncmp(address, "127.0.0.1:", 10);
    }
}
