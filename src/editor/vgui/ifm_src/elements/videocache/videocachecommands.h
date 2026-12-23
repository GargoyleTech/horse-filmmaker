// SFM-era copy of SDKs/portal2/common/videocache/videocachecommands.h for the elements lane.
//===== Copyright © 1996-2009, Valve Corporation, All rights reserved. ======//
//
// Purpose: Video Caching Command Messages
//			Enums, structs, objects
//
// Used by //utils/videocache.exe and any app the talks to it.
//
// $Header: $
// $NoKeywords: $
//===========================================================================//


#ifndef VIDEO_CACHE_COMMANDS_H
#define VIDEO_CACHE_COMMANDS_H

#include "videocache/videomaterialdefs.h"

// SFM: global message sequence counter, uint16 at 0xf32d2c (.data), pre-incremented into
// CVidCmd+6 by the command ctors (0x2efa00..0x2efb40) and checked against the reply (0x2f0000).
// DECOMP: soft
extern uint16 Unk_f32d2c;
// DECOMP: endsoft

// -----------------------------------------------------------------------
// Command type enumeration,   parameters specified in comments
// Required CVidCmd Parameters noted as follows:
// 
//  f0 - f2:   32-bit float parameters
//  i0 - I2:   32-bit int parameters
//  u0 - u2:   unsigned 32-bit int parameters
//  np = no additional parameters
//
//  Additional parameters that follow the CVidCmd struct are noted in "[]"
// -----------------------------------------------------------------------
enum eVidCacheCommand_t
{
	cVCC_Unknown			= 0,			// Used to indicate uninitialized command
	cVCC_Ping				= 1,			// request ack from video cache app:  np
	cVCC_Quit				= 2,			// request video cache app shutdown:  np
	cVCC_Ack				= 3,			// general purpose response :    np
	
	cVCC_BeginCacheSession	= 0x09,			// Request to begin a video caching session.	i0 = local Id  [CVideoCacheSessionInfo]
	cVCC_BeginCacheSessionResult = 0x0A,	// Begin Session Result:						i0 = local Id, b = Success bool, e = reason
	
	cVCC_EndCacheSession	= 0x0E,			// SFM: 0x0E (0x2f13b0 +0x61); was 0x0C
	// Response is Ack
	
	cVCC_CacheFile			= 0x11,			// Request to cache a file:						i0 = Local Id, i1 = FileNameLen,  [filename string]
	cVCC_CacheFileResult	= 0x12,			// Cache file Result Status:					i0 = Local Id, b = Success bool, e = reason, u1 = Server Handle, [CVideoFrameInfo]
	
	cVCC_UncacheFile		= 0x17,			// Request to stop caching a file (no longer needed):  u0 = Server Handle		
	// Response is Ack
	cVCC_UncacheAllFiles	= 0x18,			// Request to unload all cached files (no longer needed):  np
	// Response is Ack
	
	cVCC_RequestFrame		= 0x21,			// Request a frame from a file:	u0 = Server Handle, f1 = Frame Time
	cVCC_RequestFrameResult = 0x22,			// Frame Request Result:		u0 = Server Handle, f1 = Frame time, b = Success bool, e = reason  [CVideoFrameInfo], [Bitmap Pixels]
	
	cVCC_BeginEncodingSession = 0x31,		// Begin a session to encode a movie:  i0 = Local Id, i1 = FileNameLen, [CVideoEncodeSessionParams] [filename string] 
	cVCC_BeginEncodingResult = 0x32,		// Results of encoding session begin:  i0 = Local ID, b = Success bool, e = reason, u1 = Server Handle
	
	cVCC_EncodeFrame		= 0x37,			// Receive Frame of Video to encode:  u0 = Server Handle, i1 = Frame Number  [ Video Frame Data ]
	cVCC_EncodeFrameResult  = 0x38,			// Encode Frame Result                u0 = Server Handle, i1 = Frame Number, bi2 = Success bool

	cVCC_EndEncodingSession	= 0x3A,			// End an encoding sessions:		u0 = Server Handle
	cVCC_EndEncodingResult  = 0x3B,			// Result of encoding session end:	u0 = Server Handle, i1 = Success bool

	cVCC_Unk3C				= 0x3C,			// SFM: new command, sent by 0x2f03a0 with a server handle
	cVCC_Unk3D				= 0x3D,			// SFM: its reply (0x2f03a0 +0xc8)
	cVCC_Unk40				= 0x40,			// SFM: new command (ctor 0x2efaf0 +0x1d)
	cVCC_Unk41				= 0x41,			// SFM: its reply (0x2f05c0 +0xd4)
	cVCC_Unk44				= 0x44,			// SFM: new command (ctor 0x2efb40 +0x1d)
	cVCC_Unk45				= 0x45,			// SFM: its reply (0x2f06c0 +0xac)

	cVCC_ForceUint8			= UINT8_MAX
};


// enum eVidCacheError_t
// {
// 	cVCE_NoErr				= 0,			// success!
// 	
// 	cVCE_NoChacheSession,					// not in a current cache session
// 	cVCE_CacheSessionOpen,					// already opened a cache session
// 	cVCE_FileNotFound,						// the file doesn't exist
// 	cVCE_FileNotMovie,						// unable to open file as a movie
// 	
// 	cVCE_ForceUint8			= UINT8_MAX
// };



struct CVideoCacheSessionInfo
{
	public:
		int32				m_nFrameWidth;
		int32				m_nFrameHeight;
		eVideoFrameFormat_t	m_FrameFormat;
		
		CVideoCacheSessionInfo()
		{
			V_memset( this, 0, sizeof( *this ) );
		}		
		
		CVideoCacheSessionInfo( int width, int height, eVideoFrameFormat_t format ) :
			m_nFrameWidth( width ),
			m_nFrameHeight( height ),
			m_FrameFormat( format )
		{
		}
		
};



// -----------------------------------------------------------------------
// CVideoFrameInfo - Info about the uncompressed bitmaps that
//      are served up.   32 bpp RBGA is assumed
// -----------------------------------------------------------------------
struct CVideoFrameInfo
{
	public:
		int32		m_nBitMapWidth;
		int32		m_nBitmapHeight;
		int32		m_nBitmapImageBytes;
	
		eVideoFrameFormat_t	m_BitmapFormat;
		
		float		m_nImageTime;
		
		// constructors		
		CVideoFrameInfo() :
			m_nBitMapWidth( 0 ),
			m_nBitmapHeight( 0 ),
			m_nBitmapImageBytes( 0 ),
			m_BitmapFormat( cVFF_Undefined ),
			m_nImageTime( VIDEO_TIME_UNINITALIZED )
		{
		}
			
		CVideoFrameInfo( float timeVal, int width, int height ) :
			m_nBitMapWidth( width ),
			m_nBitmapHeight( height ),
			m_nBitmapImageBytes( width * height * 4 ),
			m_nImageTime( timeVal )
		{
		}
};





// -----------------------------------------------------------------------
// CVideoEncodeSessionParams - Info about the movie we would like to
//     create from still frames (and later, Audio data)
// -----------------------------------------------------------------------
struct CVideoEncodeSessionParams
{
	public:
		int32				m_VideoFPSRate;				// Number of frames per second the video will be recorded at
		int32				m_VideoDurationInFrames;	// Number of frames total in the movie
		int32				m_VideoFrameImageWidth;		// Horizontal resolution of the video source images
		int32				m_VideoFrameImageHeight;	// Vertical resolution of the video source images
		eVideoFrameFormat_t	m_VideoFrameFormat;			// Format of the frames to be received
		int32				m_VideoCodecToUse;			// Codec to use for encoding
		int32				m_VideoQuality;				// Quality of the video encoding
		int32				m_VideoFrameImageSize;		// Size of the images buffer for one frame
		int32				m_nCurrentFrameNo;			// current frame number

		// accessors
		inline eVideoFrameFormat_t  GetFormat()					{ return m_VideoFrameFormat; }
		inline void SetFormat( eVideoFrameFormat_t theFormat )	{ m_VideoFrameFormat = theFormat; }					
		inline eVideoCodec_t	GetCodec()							{ return (eVideoCodec_t) m_VideoCodecToUse; }
		inline void SetCodec( eVideoCodec_t theCodec )			{ m_VideoCodecToUse = (int32) theCodec; }
		inline eVideoQuality_t GetQuality()						{ return (eVideoQuality_t) m_VideoQuality; }
		inline void SetQualty( eVideoQuality_t theQuality )		{ m_VideoQuality = (int32) theQuality; }

		// Constructors
		CVideoEncodeSessionParams() 
		{
			V_memset( this, 0, sizeof( *this ) );
		}

		// copy operators	
		CVideoEncodeSessionParams& operator = ( CVideoEncodeSessionParams& rhs )
		{
			V_memcpy( this, &rhs, sizeof( *this ) );
			return *this; 
		}

};


// -----------------------------------------------------------------------
// CVidCmd - command packet structure for remote video cache
//   The parameters which are Dependant upon the actual command value
//   are mapped in a union for direct access by type
// -----------------------------------------------------------------------
struct CVidCmd
{
	public:
		uint8					m_Command;			// command converted from eVidCacheCommand_t
		uint8					m_Success;			// success bool
		uint8					m_LastError;		// info on last error (if success == false)
		uint8					m_SessionID;		// session ID
		uint16					m_ServerHandle;		// SFM: +4 (0x2efaa0 +0x20; checked by 0x2f0000 +0x40)
		uint16					m_nMessageId;		// SFM: +6 = ++Unk_f32d2c (0x2efa00 +0x2b; matched by 0x2f0000 +0x1f)
		
		union										// SFM: 8 bytes, the packet is 0x10 (V_memset size in 0x2efa00)
		{
			char	m_data1[8];
			float	m_fData[2];
			int32	m_iData[2];
			uint32	m_uData[2];
		};
		
		
		// constructors - must include the command
		inline CVidCmd( eVidCacheCommand_t theCommand )
		{
			V_memset( this, 0, sizeof( *this ) );
			m_Command = theCommand;
		}	
		
		inline CVidCmd( eVidCacheCommand_t theCommand, RemoteVideoSessionId_t theSession )
		{
			V_memset( this, 0, sizeof( *this ) );
			m_Command = theCommand;
			m_SessionID = theSession;
			m_nMessageId = ++Unk_f32d2c;	// SFM: 0x2efa00 +0x1c
		}	

		// SFM: (command, session, server handle) form used by 0x2efaa0/0x2efaf0/0x2efb40
		inline CVidCmd( eVidCacheCommand_t theCommand, RemoteVideoSessionId_t theSession, ServerVideoHandle_t serverHandle )
		{
			V_memset( this, 0, sizeof( *this ) );
			m_Command = theCommand;
			m_SessionID = theSession;
			m_ServerHandle = serverHandle;
			m_nMessageId = ++Unk_f32d2c;
		}	

		inline CVidCmd( eVidCacheCommand_t theCommand, bool success )
		{
			V_memset( this, 0, sizeof( *this ) );
			m_Command = theCommand;
			m_Success = success;
		}	
		
		inline CVidCmd( eVidCacheCommand_t theCommand, eVidCacheError_t theErrorCode )
		{
			V_memset( this, 0, sizeof( *this ) );
			m_Command = theCommand;
			m_LastError = theErrorCode;
		}	
		
		inline CVidCmd( eVidCacheCommand_t theCommand, bool success, eVidCacheError_t theErrorCode )
		{
			V_memset( this, 0, sizeof( *this ) );
			m_Command = theCommand;
			m_Success = success;
			m_LastError = theErrorCode;
		}	
		
		inline CVidCmd( eVidCacheCommand_t theCommand, RemoteVideoSessionId_t theSession, bool success )
		{
			V_memset( this, 0, sizeof( *this ) );
			m_Command = theCommand;
			m_Success = success;
			m_SessionID = theSession;
		}	
		
		inline CVidCmd( eVidCacheCommand_t theCommand, RemoteVideoSessionId_t theSession, bool success, eVidCacheError_t theErrorCode )
		{
			V_memset( this, 0, sizeof( *this ) );
			m_Command = theCommand;
			m_Success = success;
			m_LastError = theErrorCode;
			m_SessionID = theSession;
		}	
		
		// accessors		
		inline eVidCacheCommand_t		GetCommand()		{ return (eVidCacheCommand_t) m_Command; }
		
		inline bool						GetSuccess()		{ return ( m_Success != 0 ); }
		inline eVidCacheError_t			GetError()			{ return (eVidCacheError_t) m_LastError; }	
		inline RemoteVideoSessionId_t	GetSessionID()		{ return m_SessionID; }
		
		inline void SetSuccess( bool success )				{ m_Success = success; }
		inline void SetError( eVidCacheError_t theErr )		{ m_LastError = theErr; }
		inline void	SetSession( RemoteVideoSessionId_t id ) { m_SessionID = id; }
		
	private:
		inline CVidCmd()			{ V_memset( this, 0, sizeof( *this ) ); }		// disable
		

};

// -----------------------------------------------------------------------
// Quick Constructors for putting together specific commands
// -----------------------------------------------------------------------
struct CVidCacheCmdPing : public CVidCmd
{
	CVidCacheCmdPing( ) : CVidCmd( cVCC_Ping )  {}
};

struct CVidCacheCmdQuit : public CVidCmd
{
	CVidCacheCmdQuit( ) : CVidCmd( cVCC_Quit )  {}
};

struct CVidCacheCmdAck : public CVidCmd
{
	CVidCacheCmdAck( bool success = true ) : CVidCmd( cVCC_Ack, success ) {}
	CVidCacheCmdAck( eVidCacheError_t err ) : CVidCmd( cVCC_Ack, ( err == cVCE_NoErr ), err ) {}
};

// Open / Close a video caching session
struct CVidCacheCmdBeginCacheSession : public CVidCmd
{
	// SFM: no local id any more; only the message id is set (inlined in 0x2f1200)
	CVidCacheCmdBeginCacheSession() : CVidCmd( cVCC_BeginCacheSession )
	{
		m_nMessageId = ++Unk_f32d2c;
	}
};

struct CVidCacheCmdBeginCacheSessionResult : public CVidCmd
{
	CVidCacheCmdBeginCacheSessionResult( int localId, RemoteVideoSessionId_t id, bool success, eVidCacheError_t err ) : CVidCmd( cVCC_BeginCacheSessionResult, id, success, err )
	{
		m_iData[0] = localId;
	}
	inline int GetLocalId()		   { return m_iData[0]; }
};

struct CVidCacheCmdEndCacheSession : public CVidCmd
{
	CVidCacheCmdEndCacheSession( RemoteVideoSessionId_t id ) : CVidCmd( cVCC_EndCacheSession, id ) {}
};

// cache / uncache individual video file
struct CVidCacheCmdCacheFile : public CVidCmd
{
	// SFM: out of line at 0x2efa00 (ret 8); the localId argument is gone
	CVidCacheCmdCacheFile( RemoteVideoSessionId_t id, const char* fileName );
	inline int GetFileNameBufferLen() { return m_iData[0]; }	// SFM: +8
};

struct CVidCacheCmdCacheFileResult : public CVidCmd
{
	CVidCacheCmdCacheFileResult( int localId, bool success, eVidCacheError_t err, ServerVideoHandle_t serverHandle ) : CVidCmd( cVCC_CacheFileResult, success, err ) 
	{
		m_iData[0] = localId;
		m_uData[1] = serverHandle;
	}
	int GetLocalId()		   { return m_iData[0]; }
	ServerVideoHandle_t GetServerHandle()  { return (ServerVideoHandle_t) m_uData[1]; }
};

struct CVidCacheCmdUncacheFile : public CVidCmd
{
	// SFM: (session, handle); the handle lives in the header at +4 (inlined in 0x2f0080)
	CVidCacheCmdUncacheFile( RemoteVideoSessionId_t id, ServerVideoHandle_t serverHandle ) : CVidCmd( cVCC_UncacheFile, id, serverHandle ) 
	{
	}
	ServerVideoHandle_t GetServerHandle()  { return m_ServerHandle; }
};

struct CVidCacheCmdUncacheAllFiles : public CVidCmd
{
	CVidCacheCmdUncacheAllFiles( RemoteVideoSessionId_t id ) : CVidCmd( cVCC_UncacheAllFiles, id )  {}
};

// Requesting specific frames
struct CVidCacheCmdRequestFrame : public CVidCmd
{
	// SFM: (session, handle, time); handle at +4, time at +8 (inlined in 0x2f0c80)
	FORCEINLINE CVidCacheCmdRequestFrame( RemoteVideoSessionId_t id, ServerVideoHandle_t serverHandle, float frameTime ) : CVidCmd( cVCC_RequestFrame, id, serverHandle ) 
	{
		m_fData[0] = frameTime;
	}
	ServerVideoHandle_t GetServerHandle()  { return m_ServerHandle; }
	float GetFrameTime() { return m_fData[0]; }
};

struct CVidCacheCmdRequestFrameResult : public CVidCmd
{
	CVidCacheCmdRequestFrameResult( ServerVideoHandle_t serverHandle, float frameTime, bool success) : CVidCmd( cVCC_RequestFrameResult, success ) 
	{
		m_uData[0] = serverHandle;
		m_fData[1] = frameTime;
	}
	ServerVideoHandle_t GetServerHandle()  { return (ServerVideoHandle_t) m_uData[0]; }
	float GetFrameTime() { return m_fData[1]; }
};

// begin / end video encoding
struct  CVidCacheCmdBeginEncodingSession : public CVidCmd
{
	// SFM: out of line at 0x2efa50 (ret 8): (session, fileName)
	CVidCacheCmdBeginEncodingSession( RemoteVideoSessionId_t id, const char* fileName );
	int GetFileNameBufferLen() { return m_iData[0]; }	// SFM: +8
};

struct CVidCacheCmdBeginEncodingResult : public CVidCmd
{
	CVidCacheCmdBeginEncodingResult( int localId, bool success, ServerVideoHandle_t serverHandle ) : CVidCmd( cVCC_BeginEncodingResult, success ) 
	{
		m_iData[0] = localId;
		m_uData[1] = serverHandle;
	}
	int GetLocalId()		   { return m_iData[0]; }
	ServerVideoHandle_t GetServerHandle()  { return (ServerVideoHandle_t) m_uData[1]; }
};

struct CVidCacheCmdEncodeFrame : public CVidCmd
{
	// SFM: out of line at 0x2efaa0 (ret 0xc): (session, serverHandle, frameNum)
	CVidCacheCmdEncodeFrame( RemoteVideoSessionId_t id, ServerVideoHandle_t serverHandle, int frameNum );
	ServerVideoHandle_t GetServerHandle()  { return m_ServerHandle; }
	int GetFrameNumber() { return m_iData[0]; }
};

struct CVidCacheCmdEncodeFrameResult : public CVidCmd
{
	ServerVideoHandle_t GetServerHandle()  { return m_ServerHandle; }
	int GetFrameNumber() { return m_iData[0]; }	// SFM: +8 (0x2f02d0 +0x9d)
};


struct  CVidCacheCmdEndEncodingSession : public CVidCmd
{
	// SFM: (session, handle), handle at +4 (inlined in 0x2f04b0)
	CVidCacheCmdEndEncodingSession( RemoteVideoSessionId_t id, ServerVideoHandle_t serverHandle ) : CVidCmd( cVCC_EndEncodingSession, id, serverHandle ) 
	{
	}
	ServerVideoHandle_t GetServerHandle()  { return m_ServerHandle; }
};

struct CVidCacheCmdEndEncodingResult : public CVidCmd
{
	CVidCacheCmdEndEncodingResult( ServerVideoHandle_t serverHandle, bool success ) : CVidCmd( cVCC_EndEncodingResult ) 
	{
		m_uData[0] = serverHandle;
		m_iData[1] = (int32) success;
	}
	bool GetSuccess()		   { return ( m_iData[1] != 0 ); }
	ServerVideoHandle_t GetServerHandle()  { return (ServerVideoHandle_t) m_uData[0]; }
};


// SFM: new command 0x3C (session, handle), inlined in 0x2f03a0
// DECOMP: soft
struct SoftVidCacheCmd3C_2f03a0 : public CVidCmd
{
	SoftVidCacheCmd3C_2f03a0( RemoteVideoSessionId_t id, ServerVideoHandle_t serverHandle ) : CVidCmd( cVCC_Unk3C, id, serverHandle ) {}
};
// DECOMP: endsoft

// SFM: two new commands; names unknown
// DECOMP: soft
struct SoftVidCacheCmd_2efaf0 : public CVidCmd
{
	SoftVidCacheCmd_2efaf0( RemoteVideoSessionId_t id, ServerVideoHandle_t serverHandle, int a, int b );
};
struct SoftVidCacheCmd_2efb40 : public CVidCmd
{
	SoftVidCacheCmd_2efb40( RemoteVideoSessionId_t id, ServerVideoHandle_t serverHandle, int a );
};
// DECOMP: endsoft

// SFM: the ctor bodies. They are inline (as in the donor); stock emits them out of line at
// 0x2efa00..0x2efb40 where cl declined to inline them. videocachecmds_sfm.cpp defines
// SFM_VIDCMD_INLINE as empty to emit them for the harness.
#ifndef SFM_VIDCMD_INLINE
#define SFM_VIDCMD_INLINE inline
#endif

SFM_VIDCMD_INLINE CVidCacheCmdCacheFile::CVidCacheCmdCacheFile( RemoteVideoSessionId_t id, const char* fileName ) : CVidCmd( cVCC_CacheFile, id )
{
	m_iData[0] = V_strlen( fileName ) + 1;		// SFM: file name length at +8
}

SFM_VIDCMD_INLINE CVidCacheCmdBeginEncodingSession::CVidCacheCmdBeginEncodingSession( RemoteVideoSessionId_t id, const char* fileName ) : CVidCmd( cVCC_BeginEncodingSession, id )
{
	m_iData[0] = V_strlen( fileName ) + 1;		// SFM: file name length at +8
}

SFM_VIDCMD_INLINE CVidCacheCmdEncodeFrame::CVidCacheCmdEncodeFrame( RemoteVideoSessionId_t id, ServerVideoHandle_t serverHandle, int frameNum ) : CVidCmd( cVCC_EncodeFrame, id, serverHandle )
{
	m_iData[0] = frameNum;
}

SFM_VIDCMD_INLINE SoftVidCacheCmd_2efaf0::SoftVidCacheCmd_2efaf0( RemoteVideoSessionId_t id, ServerVideoHandle_t serverHandle, int a, int b ) : CVidCmd( cVCC_Unk40, id, serverHandle )
{
	m_iData[0] = a;
	m_iData[1] = b;
}

SFM_VIDCMD_INLINE SoftVidCacheCmd_2efb40::SoftVidCacheCmd_2efb40( RemoteVideoSessionId_t id, ServerVideoHandle_t serverHandle, int a ) : CVidCmd( cVCC_Unk44, id, serverHandle )
{
	m_iData[0] = a;
}

// -----------------------------------------------------------------------
// misc definitions
// -----------------------------------------------------------------------
const uint16 cSFMVidCachePort = 26832;

#define VIDEO_CACHE_APP_MUTEX_NAME			TEXT( "sfm_vid_cache_app" )
#define VIDEO_CACHE_APP_SIGNAL_EVENT_NAME	TEXT( "sfm_vid_cache_event1" )



#endif			// VIDEO_CACHE_COMMANDS_H
