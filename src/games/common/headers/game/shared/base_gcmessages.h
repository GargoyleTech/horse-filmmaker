//====== Copyright (C), Valve Corporation, All rights reserved. =======
//
// Purpose: This file defines all of our over-the-wire net protocols for the
//			Game Coordinator for all games.  Message structs themselves are
//			defined in base_gcmessages.proto.
//
//=============================================================================

#ifndef BASE_GCMESSAGES_H
#define BASE_GCMESSAGES_H
#ifdef _WIN32
#pragma once
#endif

// Protobuf headers interfere with the valve min/max/malloc overrides. so we need to do all
// this funky wrapping to make the include happy.
#include <tier0/valve_minmax_off.h>
#include "base_gcmessages.pb.h"
#include <tier0/valve_minmax_on.h>

#pragma pack( push, 1 )

enum EGCBaseMsg
{
	k_EMsgGCGameBase =							4000,

	k_EMsgGCSystemMessage =						k_EMsgGCGameBase + 1, // broadcast announcements from the GC
	k_EMsgGCReplicateConVars =					k_EMsgGCGameBase + 2, // GC => client
	k_EMsgGCConVarUpdated =						k_EMsgGCGameBase + 3, // GC => client

	// 4501-4509 were the GC match/party messages (not used: no lobbies).
	k_EMsgGCReplay_UploadedToYouTube =			4510, // client => GC
};

// If you must define a message struct for one of these types it should go here. A better
// option would be to add your new message to base_gcmessages.proto.

enum EGCBaseProtoObjectTypes
{
	k_EProtoObjectTypesBase =					1000,
	// 1001/1002 were the GC party/lobby invite objects (not used: no lobbies).

	// game specific type IDs start from this
	k_EProtoObjectTypesGameBase =				2000,
};

#pragma pack( pop )

#endif
