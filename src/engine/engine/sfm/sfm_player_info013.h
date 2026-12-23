#pragma once

#include <stddef.h>
#include <stdint.h>

// The Win32 VEngineClient013 player-info output has the Alien Swarm layout.
struct SfmPlayerInfo013
{
	uint64_t xuid;
	char name[32];
	int32_t userID;
	char guid[33];
	uint32_t friendsID;
	char friendsName[32];
	bool fakeplayer;
	bool ishltv;
	bool isreplay;
	uint32_t customFiles[4];
	uint8_t filesDownloaded;
};

static_assert( sizeof( SfmPlayerInfo013 ) == 0x90 &&
	offsetof( SfmPlayerInfo013, name ) == 0x08 &&
	offsetof( SfmPlayerInfo013, userID ) == 0x28 &&
	offsetof( SfmPlayerInfo013, guid ) == 0x2c &&
	offsetof( SfmPlayerInfo013, friendsID ) == 0x50 &&
	offsetof( SfmPlayerInfo013, friendsName ) == 0x54 &&
	offsetof( SfmPlayerInfo013, fakeplayer ) == 0x74 &&
	offsetof( SfmPlayerInfo013, customFiles ) == 0x78 &&
	offsetof( SfmPlayerInfo013, filesDownloaded ) == 0x88,
	"Unexpected Win32 VEngineClient013 player-info layout" );
