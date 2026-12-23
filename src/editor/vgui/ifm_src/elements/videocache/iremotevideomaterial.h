// SFM-era copy of SDKs/portal2/common/videocache/iremotevideomaterial.h for the elements lane.
//====== Copyright © 1996-2005, Valve Corporation, All rights reserved. =======
//
//  iremotevideomaterial.h
// 
//  Purpose: provides an abstract interface to extract singleframes from
//           a video file
//
//=============================================================================

#pragma once

#ifndef IREMOTEVIDEOMATERIAL_H
#define IREMOTEVIDEOMATERIAL_H

#include "videocache/videomaterialdefs.h"

// needed for definitions of ITextureRegenerator & IMaterial
class IMaterial;


//-----------------------------------------------------------------------------
// Interface class for connecting to a remote video and retrieving specific
//   frames from the video.
// 
//
//
//-----------------------------------------------------------------------------

class IRemoteVideoMaterial
{
	public:
 		virtual void				Release() = 0;
 
 		virtual bool				IsInitialized() = 0;
		virtual	bool				IsRemoteVideoAvailable() = 0;
		// SFM: two new slots (stock CRemoteVideoMaterial vftable 0x10aecc1c slots 3/4)
// DECOMP: soft
		virtual bool				Slot3_002db830( const char *pFileName ) = 0;	// SFM: caches the name at +0x10 and the result at +0x14
		virtual void				Slot4_002db8c0() = 0;						// SFM: frees +0x10, clears +0x14
// DECOMP: endsoft
		virtual bool				IsConnectedToRemoteVideo() = 0;

		// commands that involve communication with the remote video server
		virtual bool				ConnectToRemoteVideo( const char* videoFileName ) = 0;
		virtual bool				GetRemoteVideoFrame( float theTime ) = 0;
		virtual bool				DisconnectFromRemoteVideo() = 0;

		// SFM: ten new slots 9..18 (stock vftable 0x10aecc1c). 9 and 10 return true; 11..14 send a
		// typed parameter (type 4 string, 3, 2, 1) and 15..18 read one back, through the
		// controller's new commands 0x40/0x44 (0x2f05c0, 0x2f06c0). The getters below moved to 19..22.
// DECOMP: soft
		virtual bool				Slot9_00aecc40() = 0;
		virtual bool				Slot10_00aecc44( int nUnused ) = 0;
		virtual bool				SoftSetParamString_2dba70( int nParam, const char *pValue ) = 0;
		virtual bool				SoftSetParam3_2dba30( int nParam, unsigned int nValue ) = 0;
		virtual bool				SoftSetParam2_2db9f0( int nParam, float flValue ) = 0;
		virtual bool				SoftSetParam1_2db9b0( int nParam, int nValue ) = 0;
		virtual bool				SoftGetParamString_2dbbc0( int nParam, char *pBuffer, int nBufferLen ) = 0;
		virtual bool				SoftGetParam3_2dbb70( int nParam, unsigned int *pValue ) = 0;
		virtual bool				SoftGetParam2_2dbb20( int nParam, float *pValue ) = 0;
		virtual bool				SoftGetParam1_2dbad0( int nParam, int *pValue ) = 0;
// DECOMP: endsoft

		// Get information about the remote video
		virtual const char		   *GetRemoteVideoFileName() = 0;
		virtual float				GetRemoteVideoDuration() = 0;
		virtual float				GetRemoteVideoFPS() = 0;
		virtual float				GetLastFrameTime() = 0;
		
		// Get a Texture/Material with the video frame in it
		virtual IMaterial		   *GetRemoteVideoFrameMaterial() = 0;
		virtual bool				GetRemoteVideoFrameSize( int &width, int &height ) = 0;
		virtual bool				GetRemoteVideoFrameTextureCoordRange( float &maxU, float &maxV ) = 0;
		
		// Get the raw video frame buffer
		virtual void			   *GetRemoteVideoFrameBuffer() = 0;
		virtual int					GetRemoteVideoFrameBufferSize() = 0;
		virtual eVideoFrameFormat_t	GetRemoteVideoFrameBufferFormat() = 0;
};



#endif	// IREMOTEVIDEOMATERIAL_H