#pragma once
#include "inetchannel.h"
class INetworkSystem;

// Returned channel is owned by the offline network system. Dispatch queued
// packets through ProcessPacket on the peer, never synchronously inside SendPacket.
INetChannel *NewLocalChannel(INetworkSystem *system, int socket, netadr_t *adr,
                             const char *name, INetChannelHandler *handler);
