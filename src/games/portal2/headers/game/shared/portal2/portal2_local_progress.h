//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Local Portal 2 progression storage (completed coop maps, owned/used
//          taunts, lifetime coop stats).
//
// Retail Portal 2 kept these values in the match framework's per-user
// title data and moved them between server and client with "read_stats" /
// "write_stats" command KeyValues. SFM has no match framework: both DLLs run in one
// process against a local server, so the values live in one KeyValues file
// under the MOD path. Every call reads the file again, so the client and server
// DLLs never see each other's stale copy. Calls happen on map load, map
// completion and taunt unlocks only, so the file I/O is negligible.
//
// Keys keep the retail title-data names ("MP.complete.<map>",
// "MP.taunt.own.<taunt>", "MP.taunt.use.<taunt>", "GAME.stat_<name>").
//
//=============================================================================//

#ifndef PORTAL2_LOCAL_PROGRESS_H
#define PORTAL2_LOCAL_PROGRESS_H
#ifdef _WIN32
#pragma once
#endif

#include "filesystem.h"
#include "tier1/keyvalues.h"

#define PORTAL2_LOCAL_PROGRESS_FILE "save/portal2_progress.txt"

// Returns the stored values (an empty set when the file does not exist yet).
// The caller owns the result: deleteThis() it or wrap it in KeyValues::AutoDelete.
inline KeyValues *Portal2LocalProgress_Load()
{
	KeyValues *pProgress = new KeyValues( "Portal2Progress" );
	if ( g_pFullFileSystem && !pProgress->LoadFromFile( g_pFullFileSystem, PORTAL2_LOCAL_PROGRESS_FILE, "MOD" ) )
	{
		pProgress->Clear();
	}
	return pProgress;
}

// Merges every integer value of pValues into the file ("MP.complete.mp_coop_doors" 1, ...).
// pValues stays owned by the caller.
inline void Portal2LocalProgress_Write( KeyValues *pValues )
{
	if ( !pValues || !g_pFullFileSystem )
		return;

	KeyValues *pProgress = Portal2LocalProgress_Load();
	KeyValues::AutoDelete autodelete_pProgress( pProgress );
	for ( KeyValues *pValue = pValues->GetFirstValue(); pValue; pValue = pValue->GetNextValue() )
	{
		pProgress->SetInt( pValue->GetName(), pValue->GetInt() );
	}

	g_pFullFileSystem->CreateDirHierarchy( "save", "MOD" );
	pProgress->SaveToFile( g_pFullFileSystem, PORTAL2_LOCAL_PROGRESS_FILE, "MOD" );
}

#endif // PORTAL2_LOCAL_PROGRESS_H
