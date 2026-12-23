//========= Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=====================================================================================//

#include "audio_pch.h"

#if defined( USE_SDL )
#include "snd_dev_sdl.h"
#endif

#if defined(OSX)
#include "snd_dev_openal.h"
#include "snd_dev_mac_audioqueue.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

bool snd_firsttime = true;

//-----------------------------------------------------------------------------
// -sfm_silent_audio: a device that mixes like a real one and never opens an audio
// endpoint. Channels start, run their operator stacks, spatialize and end on the
// device clock, but every mixed buffer is discarded, so nothing can be heard.
// The live hook checks (tests/game_mode_hooks.py) use it to exercise game sound
// code that -nosound skips (it never starts a channel).
//-----------------------------------------------------------------------------
class CAudioDeviceSilent : public CAudioDeviceBase
{
public:
	enum { SAMPLE_COUNT = 0x10000 };	// 16-bit samples in the virtual ring buffer (power of two)

	bool		Init( void )
	{
		m_bSurround = m_bSurroundCenter = m_bHeadphone = false;
		m_flStart = Plat_FloatTime();
		if ( snd_firsttime )
			DevMsg( "Silent sound device initialized\n" );
		return true;
	}
	// Always active: a window losing focus (S_BlockSound) must not stop channels from starting.
	bool		IsActive( void ) { return true; }
	void		Shutdown( void ) {}
	void		Pause( void ) {}
	void		UnPause( void ) {}
	float		MixDryVolume( void ) { return 0; }
	bool		Should3DMix( void ) { return false; }
	void		StopAllSounds( void ) {}

	int			PaintBegin( float mixAheadTime, int soundtime, int paintedtime )
	{
		int endtime = soundtime + mixAheadTime * DeviceDmaSpeed();
		const int samps = DeviceSampleCount() >> ( DeviceChannels() - 1 );
		if ( endtime - soundtime > samps )
			endtime = soundtime + samps;
		if ( ( endtime - paintedtime ) & 0x3 )
			endtime -= ( endtime - paintedtime ) & 0x3;
		return endtime;
	}
	void		PaintEnd( void ) {}
	// Full samples "played" since Init, at the device rate, within the ring buffer.
	int			GetOutputPosition( void )
	{
		const double played = ( Plat_FloatTime() - m_flStart ) * DeviceDmaSpeed();
		const int full = DeviceSampleCount() / DeviceChannels();
		return int( fmod( played, double( full ) ) );
	}
	void		ClearBuffer( void ) {}
	void		TransferSamples( int end ) {}	// the mixed samples go nowhere

	const char *DeviceName( void )			{ return "Silent (-sfm_silent_audio)"; }
	int			DeviceChannels( void )		{ return 2; }
	int			DeviceSampleBits( void )	{ return 16; }
	int			DeviceSampleBytes( void )	{ return 2; }
	int			DeviceDmaSpeed( void )		{ return SOUND_DMA_SPEED; }
	int			DeviceSampleCount( void )	{ return SAMPLE_COUNT; }

private:
	double		m_flStart;
};

static CAudioDeviceSilent s_SilentDevice;

static IAudioDevice *Audio_CreateSilentDevice( void )
{
	s_SilentDevice.Init();
	return &s_SilentDevice;
}

/* 
 * Global variables. Must be visible to window-procedure function 
 *  so it can unlock and free the data block after it has been played. 
 */ 
IAudioDevice *g_AudioDevice = NULL;

/*
==================
S_BlockSound
==================
*/
void S_BlockSound( void )
{
	if ( !g_AudioDevice )
		return;

	g_AudioDevice->Pause();
}

/*
==================
S_UnblockSound
==================
*/
void S_UnblockSound( void )
{
	if ( !g_AudioDevice )
		return;

	g_AudioDevice->UnPause();
}

/*
==================
AutoDetectInit

Try to find a sound device to mix for.
Returns a CAudioNULLDevice if nothing is found.
==================
*/
IAudioDevice *IAudioDevice::AutoDetectInit( bool waveOnly )
{
	IAudioDevice *pDevice = NULL;

	if ( CommandLine()->CheckParm( "-sfm_silent_audio" ) )
	{
		snd_firsttime = false;
		return Audio_CreateSilentDevice();
	}

	if ( IsPC() )
	{
#if defined( WIN32 ) && !defined( USE_SDL )
		if ( waveOnly )
		{
			pDevice = Audio_CreateWaveDevice();
			if ( !pDevice )
				goto NULLDEVICE;
		}

		if ( !pDevice )
		{
			if ( snd_firsttime )
			{
				pDevice = Audio_CreateDirectSoundDevice();
			}
		}

		// if DirectSound didn't succeed in initializing, try to initialize
		// waveOut sound, unless DirectSound failed because the hardware is
		// already allocated (in which case the user has already chosen not
		// to have sound)
		// UNDONE: JAY: This doesn't test for the hardware being in use anymore, REVISIT
		if ( !pDevice )
		{
			pDevice = Audio_CreateWaveDevice();
		}
#elif defined(OSX)
		if ( !CommandLine()->CheckParm( "-snd_openal" ) )
		{
			DevMsg( "Using AudioQueue Interface\n" );
			pDevice = Audio_CreateMacAudioQueueDevice();
		}
		if ( !pDevice )
		{
			DevMsg( "Using OpenAL Interface\n" );
			pDevice = Audio_CreateOpenALDevice(); // fall back to openAL if the audio queue fails
		}
#elif defined( USE_SDL )
		DevMsg( "Trying SDL Audio Interface\n" );
		pDevice = Audio_CreateSDLAudioDevice();

#ifdef NEVER
		// Jul 2012. mikesart. E-mail exchange with Ryan Gordon after figuring out that
		// Audio_CreatePulseAudioDevice() wasn't working on Ubuntu 12.04 (lots of stuttering).
		//
		// > I installed libpulse-dev, rebuilt SDL, and now SDL is using pulse
		// > audio and everything is working great. However I'm wondering if we
		// > need to fall back to PulseAudio in our codebase if SDL is doing that
		// > for us. I mean, is it worth me going through and debugging our Pulse
		// > Audio path or should I just remove it?
		// 
		// Remove it...it never worked well, and only remained in case there were
		// concerns about relying on SDL. The SDL codepath is way easier to read,
		// simpler to maintain, and handles all sorts of strange audio backends,
		// including Pulse.
		if ( !pDevice )
		{
			DevMsg( "Trying PulseAudio Interface\n" );
			pDevice = Audio_CreatePulseAudioDevice(); // fall back to PulseAudio if SDL fails
		}
#endif // NEVER

#else
#error
#endif
	}

NULLDEVICE:
	snd_firsttime = false;

	if ( !pDevice )
	{
		if ( snd_firsttime )
			DevMsg( "No sound device initialized\n" );

		return Audio_GetNullDevice();
	}

	return pDevice;
}

/*
==============
SNDDMA_Shutdown

Reset the sound device for exiting
===============
*/
void SNDDMA_Shutdown( void )
{
	if ( g_AudioDevice != Audio_GetNullDevice() )
	{
		if ( g_AudioDevice )
		{
			g_AudioDevice->Shutdown();
			// The silent device is a static object (Audio_CreateSilentDevice).
			if ( g_AudioDevice != &s_SilentDevice )
				delete g_AudioDevice;
		}

		// the NULL device is always valid
		g_AudioDevice = Audio_GetNullDevice();
	}
}

