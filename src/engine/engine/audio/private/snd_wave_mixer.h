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

#ifndef SND_WAVE_MIXER_H
#define SND_WAVE_MIXER_H
#pragma once

class IWaveData;
class CAudioMixer;

// SFM: hl2_src signature (5 arguments). Stock CAudioSourceMemWave::CreateMixer 0x43a40 and CAudioSourceVoice::CreateMixer
// 0x4f320 push five arguments to CreateWaveMixer 0x42ca0 and clean 0x14 bytes.
CAudioMixer *CreateWaveMixer( IWaveData *data, int format, int channels, int bits, int initialStreamPosition );


#endif // SND_WAVE_MIXER_H
