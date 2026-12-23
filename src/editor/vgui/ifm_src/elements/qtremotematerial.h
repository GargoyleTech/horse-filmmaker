//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
//  QtRemoteMaterial.h
// 
//  Purpose: 
//
//=============================================================================

#pragma once

#ifndef QTREMOTEMATERIAL_H
#define QTREMOTEMATERIAL_H

#include "materialsystem/materialsystemutil.h"
#include "videocache/iremotevideomaterial.h"

#include "videocache/videocachecommands.h"
#include "videocachectrl.h"	// SFM: the tree layout differs; same header


//-----------------------------------------------------------------------------
// Class used to access a remotely served video
//   Individual frames are served up in either a ready to render material
//   or a raw pixel buffer
//-----------------------------------------------------------------------------
class CRemoteVideoMaterial : public IRemoteVideoMaterial 
{
	public:
		CRemoteVideoMaterial( CIFMVideoCacheController *videoController );
		~CRemoteVideoMaterial();

		// inherited from IRemoteVideoMaterial
		
		virtual void				Release();
		
		virtual bool				IsInitialized()						{ return ( m_pVideoCacheController != NULL ); }
		virtual	bool				IsRemoteVideoAvailable();
// DECOMP: soft
		virtual bool				Slot3_002db830( const char *pFileName );	// SFM: vftable 0x10aecc1c slot 3
		virtual void				Slot4_002db8c0();							// SFM: vftable 0x10aecc1c slot 4
// DECOMP: endsoft
		virtual bool				IsConnectedToRemoteVideo()			{ return m_bCachedVideoConnected; }	

		virtual bool				ConnectToRemoteVideo( const char* videoFileName );
		virtual bool				GetRemoteVideoFrame( float theTime );
		virtual bool				DisconnectFromRemoteVideo();

		// SFM: slots 9..18 (see IRemoteVideoMaterial)
// DECOMP: soft
		virtual bool				Slot9_00aecc40()					{ return true; }
		virtual bool				Slot10_00aecc44( int nUnused )		{ return true; }
		virtual bool				SoftSetParamString_2dba70( int nParam, const char *pValue );
		virtual bool				SoftSetParam3_2dba30( int nParam, unsigned int nValue );
		virtual bool				SoftSetParam2_2db9f0( int nParam, float flValue );
		virtual bool				SoftSetParam1_2db9b0( int nParam, int nValue );
		virtual bool				SoftGetParamString_2dbbc0( int nParam, char *pBuffer, int nBufferLen );
		virtual bool				SoftGetParam3_2dbb70( int nParam, unsigned int *pValue );
		virtual bool				SoftGetParam2_2dbb20( int nParam, float *pValue );
		virtual bool				SoftGetParam1_2dbad0( int nParam, int *pValue );
// DECOMP: endsoft

		virtual const char		   *GetRemoteVideoFileName()			{ return m_VideoFileName; }
		virtual float				GetRemoteVideoDuration()			{ return m_VideoDuration; }
		virtual float				GetRemoteVideoFPS()					{ return m_VideoFPS; }
		virtual float				GetLastFrameTime()					{ return m_CurrentVideoFrameTime; }

		virtual IMaterial		   *GetRemoteVideoFrameMaterial();
		virtual bool				GetRemoteVideoFrameSize( int &width, int &height );
		virtual bool				GetRemoteVideoFrameTextureCoordRange( float &maxU, float &maxV );

		virtual void			   *GetRemoteVideoFrameBuffer();
		virtual int					GetRemoteVideoFrameBufferSize();
		virtual eVideoFrameFormat_t	GetRemoteVideoFrameBufferFormat();

	private:
		// SFM: the shared checks of the set/get parameter slots (0x2db9b0..0x2dbb70); inlined, their false
		// return is laid out right after the handle test (0x2db9b0+0x23)
		inline bool SFM_CanAccessParam( int nParam ) const;

		void						Reset();
		void						SetFileName( const char *theFileName );

		CIFMVideoCacheController   *m_pVideoCacheController;		// the interface to the remote video cache/server

		char					   *m_VideoFileName;					// video file to access/connect to
		
		ServerVideoHandle_t			m_bVideoCacheHandle;				// handle on the remote cache of the selected video file 
		
		char					   *m_SFMAvailabilityFileName;		// SFM: +0x10, file name cached by vftable slot 3 (0x2db830), freed in the dtor 0x2dbf00
		bool						m_bSFMAvailable;				// SFM: +0x14, result cached by slot 3 (0x2db830)
		bool						m_bCachedVideoConnected;			// indicates we have a working video connection at the moment, and m_pVideoCacheController is not NULL
		
		float						m_VideoDuration;					// duration of the video file in seconds
		float						m_VideoFPS;							// FPS the remote video is encoded at
		float						m_CurrentVideoFrameTime;			// playback time value for the current video frame
		int							m_nSFMUnk24;					// SFM: +0x24, Reset 0x2dbcf0 stores -1
		DmeTime_t					m_nSFMUnk28;					// SFM: +0x28, DmeTime_t: the ctor 0x2dbe60 default-constructs it (INT_MIN) before the inlined Reset, which keeps the +8 reload
		DmeTime_t					m_nSFMUnk2c;					// SFM: +0x2c, DmeTime_t (see +0x28)
	
};


#endif	// QTREMOTEMATERIAL_H
