//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $Workfile:     $
// $Date:         $
//
//-----------------------------------------------------------------------------
// $Log: $
//
// $NoKeywords: $
//=============================================================================//
#if !defined( SV_FILTER_H )
#define SV_FILTER_H
#ifdef _WIN32
#pragma once
#endif

#include "utlvector.h"
#include "userid.h"
#include "ipuserfilter.h"

class CUtlBuffer;

//-----------------------------------------------------------------------------
// SFM: the ban filter is an object (stock RTTI .?AVCFilter@@ : IFilter, INetworkPacketFilter, vtables
// 0x34642c / 0x346424; Host_Init 0x1831c4 "filter->Init()", Host_Shutdown 0x183ae4 "filter->Shutdown()").
//-----------------------------------------------------------------------------
abstract_class IFilter
{
public:
	virtual void	Init( void ) = 0;
	virtual void	Shutdown( void ) = 0;
	virtual bool	ShouldDiscard( const netadr_t& adr ) = 0;
	virtual void	SendBan( const netadr_t& adr ) = 0;
	virtual bool	IsUserBanned( const USERID_t& userid ) = 0;
	virtual void	GetUserBanList( CUtlBuffer &value ) = 0;
};

extern IFilter *filter;

const char *GetUserIDString( const USERID_t& id );

// Portal 2 free-function interface: not defined in SFM (see IFilter). Declarations kept only so that
// sources not yet converted to filter-> (host.cpp, sv_steamauth.cpp, sv_remoteaccess.cpp) still compile.
void Filter_Init( void );
void Filter_Shutdown( void );
bool Filter_ShouldDiscardID( unsigned int userid );
bool Filter_ShouldDiscard( const netadr_t& adr );
void Filter_SendBan( const netadr_t& adr );
bool Filter_IsUserBanned( const USERID_t& userid );
extern CUtlVector< ipfilter_t > g_IPFilters;
extern CUtlVector< userfilter_t > g_UserFilters;

#endif // SV_FILTER_H
