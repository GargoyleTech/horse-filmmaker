//========= SFM engine reconstruction ============//
//
// Purpose: interface of SFM's networksystem.dll as the engine uses it.
// Stock engine.dll calls the network layer through one global interface pointer
// (string "CBaseServer::ConnectClient:  g_pNetworkSystem->CreateNetChannel");
// the slot numbers below are those of CNetworkSystem's vtable in
// SFM/bin/networksystem.dll (63 entries). Names of entries marked "name unknown"
// are placeholders; names marked "name invented" have no Valve source and were
// chosen from the engine global or NET_* function the slot replaces; the other
// names follow the engine NET_* functions they replace (SDKs/portal2/engine/net.h).
// Slot 63 of the stock vtable is the scalar deleting destructor of CNetworkSystem.
//
//=============================================================================//

#ifndef INETWORKSYSTEM_H
#define INETWORKSYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "appframework/iappsystem.h"
#include "tier1/netadr.h"

class INetworkFileDownloadFilter;
class INetChannel;
class INetChannelHandler;
class IConnectionlessPacketHandler;
class bf_write;
struct netpacket_s;

//-----------------------------------------------------------------------------
// Callback the network system calls when it reconfigures its sockets (class name
// from the stock RTTI ".?AVINetworkConfigChanged@@", one pure virtual, vtable 0x10349e7c;
// implemented by CRConServer, which registers itself through slots 53/54).
// Method name invented.
//-----------------------------------------------------------------------------
class INetworkConfigChanged
{
public:
	virtual void	OnNetworkConfigChanged( bool bIsMultiplayer ) = 0;
};

//-----------------------------------------------------------------------------
// SFM: packet filter called by ProcessSocket (networksystem.dll 0x1000dc70) for every received packet;
// a true return drops it. The engine's CFilter (sv_filter.cpp) implements it. Name invented.
//-----------------------------------------------------------------------------
abstract_class INetworkPacketFilter
{
public:
	virtual bool	ShouldDiscardPacket( struct netpacket_s *packet ) = 0;
};

abstract_class INetworkSystem : public IAppSystem
{
public:
	virtual void	SetDedicated( bool bDedicated ) = 0;	// slot 8
	virtual void	SetMultiplayer( bool bMultiplayer ) = 0;	// slot 9
	virtual void	SetNetMsgTypeBits( int nBits ) = 0;	// slot 10, name invented (pairs with slot 30; engine passes Q_log2(SVC_LASTMSG)+1)
	virtual int CreateStartupSocket(int,int,bool,bool,bool,bool,const char*) = 0;	// slot 11, name unknown
	virtual void	Unknown12( void ) = 0;	// slot 12, name unknown
	virtual void	RemoveAllExtraSockets( void ) = 0;	// slot 13, name from NET_RemoveAllExtraSockets: networksystem 0x1000f370 closes/removes socket records; CHLTVTestSystem::StopsTest 0x17d6e4
	virtual void SetMainSockets(int,int) = 0;	// slot 14, name unknown
	virtual void SetDefaultServerPort(int) = 0;	// slot 15, name unknown
	virtual void	ProcessFrame( double realtime ) = 0;	// slot 16, host transport update before polling server/client services
	virtual void	SendQueuedPackets( void ) = 0;	// slot 17, once per host_framecount
	virtual void	SleepUntilMessages( int sock, int nMilliseconds ) = 0;	// slot 18 (name invented): SV_Think 0x11d2b9 calls +0x48 with ( [NS_SERVER], sv_hibernate_ms ) where Portal 2 has NET_SleepUntilMessages
	virtual void	Unknown19( void ) = 0;	// slot 19, name unknown
	virtual void	SetForkedChild( bool bForkedChild ) = 0;	// slot 20, name invented: networksystem.dll CNetworkSystem slot 20 (0x10009a50) stores the bool in bit 7 of +0x130; engine CDedicatedServerAPI::SetSubProcessID 0x1ccbc0 passes ( nId > 0 )
	virtual int	SendPacket( INetChannel *chan, int sock, const netadr_t &to, const unsigned char *data, int length, bf_write *pVoicePayload = NULL, bool bUseCompression = false, uint32 unMillisecondsDelay = 0u ) = 0;	// slot 21
	virtual void	ProcessSocket( int sock, IConnectionlessPacketHandler *handler ) = 0;	// slot 22
	virtual INetChannel *	CreateNetChannel( int socketnumber, netadr_t *adr, const char *name, INetChannelHandler *handler, bool bForceNew = false ) = 0;	// slot 23
	virtual void	RemoveNetChannel( INetChannel *netchan, bool bDeleteNetChan ) = 0;	// slot 24
	virtual void	ListenSocket( int sock, bool listen ) = 0;	// slot 25
	virtual void	Unknown26( void ) = 0;	// slot 26, name unknown
	virtual void	Unknown27( void ) = 0;	// slot 27, name unknown
	virtual void	OutOfBandPrintf( int sock, const netadr_t &adr, const char *format, ... ) = 0;	// slot 28
	virtual void	OutOfBandDelayedPrintf( int sock, const netadr_t &adr, uint32 unMillisecondsDelay, const char *format, ... ) = 0;	// slot 29
	virtual int	GetNetMsgTypeBits( void ) = 0;	// slot 30, name invented (value of NETMSG_TYPE_BITS, stored by slot 10)
	virtual void	RunFrame( double flRealTime ) = 0;	// slot 31, name from NET_RunFrame: networksystem 0x10009970 advances net_time by the clamped real-time delta times host_timescale (ret 8); CHLTVServer::RunFrame 0x17d300 passes Plat_FloatTime()
	virtual void	Unknown32( void ) = 0;	// slot 32, name unknown
	virtual double	GetNetTime( void ) = 0;	// slot 33
	virtual bool	IsMultiplayer( void ) = 0;	// slot 34
	virtual bool	IsDedicated( void ) = 0;	// slot 35
	virtual bool	IsDedicatedForXbox( void ) = 0;	// slot 36
	virtual void	Unknown37( void ) = 0;	// slot 37, name unknown
	virtual void	Unknown38( void ) = 0;	// slot 38, name unknown
	virtual bool	BufferToBufferCompress( char *dest, unsigned int *destLen, char *source, unsigned int sourceLen ) = 0;	// slot 39
	virtual bool	BufferToBufferDecompress( char *dest, unsigned int *destLen, char *source, unsigned int sourceLen ) = 0;	// slot 40
	virtual const netadr_t	&GetPublicAddress( void ) = 0;	// slot 41, name invented after NET_GetPublicAdr
	virtual const netadr_t	&GetLocalAddress( void ) = 0;	// slot 42, name invented after net_local_adr
	virtual float	GetFakeLag( void ) = 0;	// slot 43, name invented after NET_GetFakeLag (networksystem.dll 0x100096b0 returns a float member; engine CClockDriftMgr::IsClockCorrectionEnabled 0x143999 compares it with 0)
	virtual unsigned short GetUDPPort( int socket ) = 0;	// slot 44
	virtual void	Unknown45( void ) = 0;	// slot 45, name unknown
	virtual bool	IsValidFileForTransfer( const char *pFilename ) = 0;	// slot 46, name INVENTED: true unless a registered file filter (method 1) rejects it; engine DownloadManager::Queue 0x15de4d (was CNetChan::IsValidFileTransferExtension)
	virtual bool	ShouldRedownloadFile( const char *pFilename ) = 0;	// slot 47, name INVENTED: asks the registered file filters (method 2); engine DownloadManager::Queue 0x15dd84 / StartNewDownload 0x15e40b (was CL_ShouldRedownloadFile)
	virtual netadr_t	InitiateSteamConnection( int nClientSock, int nServerSock, uint64 uSteamID, const char *format, ... ) = 0;	// slot 48, name invented after NET_InitiateSteamConnection: networksystem 0x10009e50 forwards (&ret, both sockets, steamid, format, va_list) to its steam socket manager slot 2 and returns netadr_t through the hidden pointer; engine CheckForResend 0x5a56c passes NS_CLIENT, NS_SERVER and `add esp,0x3c` (variadic)
	virtual void	TerminateSteamConnection( uint64 uSteamID ) = 0;	// slot 49
	virtual void	Unknown50( void ) = 0;	// slot 50, name unknown
	virtual int	GetSteamCnxType( void ) = 0;	// slot 51, name invented after ISteamSocketMgr::GetCnxType: networksystem 0x10009ed0 tail-calls its steam socket manager slot 5; engine CheckForResend 0x5a3e8 compares the result with 2 (ESCT_ALWAYS)
	virtual void	Unknown52( void ) = 0;	// slot 52, name unknown
	virtual void	AddNetworkConfigChangedCallback( INetworkConfigChanged *pCallback ) = 0;	// slot 53, name invented: networksystem 0x1000c980 adds a unique pointer to the list at +0xcc; CRConServer::Init 0x123af0 passes this+4
	virtual void	RemoveNetworkConfigChangedCallback( INetworkConfigChanged *pCallback ) = 0;	// slot 54, name invented: 0x1000b810 removes it; CRConServer::Shutdown 0x123b10
	virtual void	AddPacketFilter( INetworkPacketFilter *pFilter ) = 0;	// slot 55 (0x1000ca10: adds to the filter vector at +0xe0 unless present), name invented
	virtual void	RemovePacketFilter( INetworkPacketFilter *pFilter ) = 0;	// slot 56 (0x1000b830: FindAndRemove in the vector at +0xe0), name invented
	virtual void	AddFileDownloadFilter( INetworkFileDownloadFilter *filter ) = 0;	// slot 57, host registers g_FileDownloadFilter
	virtual void	RemoveFileDownloadFilter( INetworkFileDownloadFilter *filter ) = 0;	// slot 58, host unregisters it
	virtual void	Unknown59( void ) = 0;	// slot 59, name unknown
	virtual void	Unknown60( void ) = 0;	// slot 60, name unknown
	virtual void	Unknown61( void ) = 0;	// slot 61, name unknown
	virtual void	Unknown62( void ) = 0;	// slot 62, name unknown
};

extern INetworkSystem *g_pNetworkSystem;

#endif // INETWORKSYSTEM_H
