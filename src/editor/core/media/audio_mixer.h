#pragma once
#include "doc/session_state.h"
#include <cstdint>
#include <string>
#include <vector>

namespace sfm_core {

bool decodeWavBytes(const uint8_t *data, size_t size, WaveData &out);
bool writeWavFile(const std::wstring &path, const int16_t *interleavedPcm, size_t frames,
                  int sampleRate = 44100, int channels = 2);

void computeWavePeaks(const WaveData &wave, int buckets,
                      std::vector<float> &outMin, std::vector<float> &outMax);

class AudioMixer {
public:
    AudioMixer();
    ~AudioMixer();

    void setMonitorVolume(float volume);
    float monitorVolume() const { return m_monitorVolume; }

    void mixRange(const EditorSession &s,
                  double startSec, double durationSec, int sampleRate,
                  std::vector<int16_t> &interleavedStereo) const;

    bool startPlayback(const EditorSession &s, double startSec, double durationSec);
    void stopPlayback();
    bool isPlaying() const;

private:
    float m_monitorVolume = 1.f;
    void *m_waveOut = nullptr;
    std::vector<uint8_t> m_headerStorage;
    std::vector<int16_t> m_playBuffer;
};

} // namespace sfm_core
