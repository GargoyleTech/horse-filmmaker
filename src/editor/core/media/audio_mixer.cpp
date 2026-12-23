#include "audio_mixer.h"
#include "base/core_util.h"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstring>

#pragma comment(lib, "winmm.lib")

namespace sfm_core {

static uint16_t rdU16(const uint8_t *p) {
    return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
}

static uint32_t rdU32(const uint8_t *p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

bool decodeWavBytes(const uint8_t *data, size_t size, WaveData &out) {
    out.samples.clear();
    if (!data || size < 44) return false;
    if (std::memcmp(data, "RIFF", 4) != 0 || std::memcmp(data + 8, "WAVE", 4) != 0) return false;

    uint16_t audioFmt = 0, channels = 0, bits = 0;
    uint32_t sampleRate = 0;
    const uint8_t *pcm = nullptr;
    uint32_t pcmBytes = 0;

    size_t pos = 12;
    while (pos + 8 <= size) {
        const uint32_t chunkSize = rdU32(data + pos + 4);
        const uint8_t *body = data + pos + 8;
        if (pos + 8 + chunkSize > size) break;
        if (std::memcmp(data + pos, "fmt ", 4) == 0 && chunkSize >= 16) {
            audioFmt = rdU16(body);
            channels = rdU16(body + 2);
            sampleRate = rdU32(body + 4);
            bits = rdU16(body + 14);
        } else if (std::memcmp(data + pos, "data", 4) == 0) {
            pcm = body;
            pcmBytes = chunkSize;
        }
        pos += 8 + chunkSize + (chunkSize & 1u);
    }

    if (!pcm || !channels || !sampleRate || (audioFmt != 1 && audioFmt != 3)) return false;
    const size_t bytesPerSample = bits / 8;
    if (!bytesPerSample) return false;
    const size_t totalSamples = pcmBytes / bytesPerSample;
    out.sampleRate = int(sampleRate);
    out.channels = int(channels);
    out.samples.resize(totalSamples);

    if (audioFmt == 1 && bits == 8) {
        for (size_t i = 0; i < totalSamples; ++i) {
            out.samples[i] = (float(pcm[i]) - 128.f) / 128.f;
        }
    } else if (audioFmt == 1 && bits == 16) {
        const auto *s = reinterpret_cast<const int16_t *>(pcm);
        for (size_t i = 0; i < totalSamples; ++i) {
            out.samples[i] = float(s[i]) / 32768.f;
        }
    } else if (audioFmt == 1 && bits == 24) {
        for (size_t i = 0; i < totalSamples; ++i) {
            const uint8_t *p = pcm + i * 3;
            int32_t v = int32_t(p[0]) | (int32_t(p[1]) << 8) | (int32_t(p[2]) << 16);
            if (v & 0x800000) v |= 0xFF000000;
            out.samples[i] = float(v) / 8388608.f;
        }
    } else if (audioFmt == 3 && bits == 32) {
        const auto *f = reinterpret_cast<const float *>(pcm);
        std::copy(f, f + totalSamples, out.samples.begin());
    } else {
        out.samples.clear();
        return false;
    }
    return true;
}

bool writeWavFile(const std::wstring &path, const int16_t *interleavedPcm, size_t frames,
                  int sampleRate, int channels) {
    const uint32_t dataBytes = uint32_t(frames * size_t(channels) * sizeof(int16_t));
    const uint32_t riffSize = 36 + dataBytes;
    const uint32_t byteRate = uint32_t(sampleRate * channels * 2);
    const uint16_t blockAlign = uint16_t(channels * 2);
    const uint16_t bits = 16, fmt = 1, ch = uint16_t(channels);
    const uint32_t sr = uint32_t(sampleRate), fmtSize = 16;

    std::vector<uint8_t> out;
    out.reserve(44 + dataBytes);
    auto push = [&](const void *p, size_t n) {
        const auto *b = static_cast<const uint8_t *>(p);
        out.insert(out.end(), b, b + n);
    };
    push("RIFF", 4); push(&riffSize, 4); push("WAVE", 4);
    push("fmt ", 4); push(&fmtSize, 4); push(&fmt, 2); push(&ch, 2);
    push(&sr, 4); push(&byteRate, 4); push(&blockAlign, 2); push(&bits, 2);
    push("data", 4); push(&dataBytes, 4);
    if (dataBytes) push(interleavedPcm, dataBytes);
    return writeAllBytesAtomic(path, out.data(), out.size(), true);
}

void computeWavePeaks(const WaveData &wave, int buckets,
                      std::vector<float> &outMin, std::vector<float> &outMax) {
    outMin.assign(size_t(std::max(0, buckets)), 0.f);
    outMax.assign(size_t(std::max(0, buckets)), 0.f);
    if (buckets <= 0 || wave.samples.empty() || wave.channels <= 0) return;
    const size_t frames = wave.samples.size() / size_t(wave.channels);
    if (!frames) return;
    for (int b = 0; b < buckets; ++b) {
        const size_t f0 = (size_t(b) * frames) / size_t(buckets);
        const size_t f1 = std::max(f0 + 1, (size_t(b + 1) * frames) / size_t(buckets));
        float lo = 0.f, hi = 0.f;
        for (size_t f = f0; f < std::min(f1, frames); ++f) {
            float v = 0.f;
            for (int c = 0; c < wave.channels; ++c) v += wave.samples[f * wave.channels + c];
            v /= float(wave.channels);
            lo = std::min(lo, v);
            hi = std::max(hi, v);
        }
        outMin[size_t(b)] = lo;
        outMax[size_t(b)] = hi;
    }
}

AudioMixer::AudioMixer() = default;

AudioMixer::~AudioMixer() {
    stopPlayback();
}

void AudioMixer::setMonitorVolume(float volume) {
    m_monitorVolume = std::clamp(volume, 0.f, 1.f);
}

void AudioMixer::mixRange(const EditorSession &s,
                          double startSec, double durationSec, int sampleRate,
                          std::vector<int16_t> &interleavedStereo) const {
    const size_t outFrames = size_t(std::max(0.0, std::ceil(durationSec * double(sampleRate))));
    std::vector<float> accum(outFrames * 2, 0.f);
    interleavedStereo.resize(outFrames * 2);

    const double endSec = startSec + durationSec;
    for (const auto &clip : s.clips) {
        if (!clip.lane) continue;
        if (clip.state.muted || clip.state.trackMuted || s.inheritedMute(clip) || s.excludedBySolo(clip)) continue;
        auto wit = s.waves.find(clip.wave);
        if (wit == s.waves.end() || wit->second.samples.empty()) continue;
        const WaveData &w = wit->second;
        const size_t srcFrames = w.samples.size() / size_t(w.channels);
        if (!srcFrames) continue;

        const double cStart = double(clip.begin) / 10000.0;
        const double cEnd = double(clip.end) / 10000.0;
        if (cEnd <= startSec || cStart >= endSec) continue;

        float gain = clip.mix.gain * clip.ref.sourceGain * m_monitorVolume;
        auto tit = s.tracks.find(clip.lane);
        if (tit != s.tracks.end()) {
            gain *= tit->second.binding.trackGain * tit->second.binding.groupGain;
        }
        const double fadeIn = double(clip.mix.fadeIn) / 10000.0;
        const double fadeOut = double(clip.mix.fadeOut) / 10000.0;
        const double pitch = clip.ref.pitch > 0.01f ? double(clip.ref.pitch) : 1.0;
        const double offsetSec = double(clip.state.offset) / 10000.0;

        const size_t fBegin = size_t(std::max(0.0, (cStart - startSec) * sampleRate));
        const size_t fEnd = std::min(outFrames, size_t(std::max(0.0, (cEnd - startSec) * sampleRate)));
        for (size_t f = fBegin; f < fEnd; ++f) {
            const double t = startSec + double(f) / double(sampleRate);
            const double rel = t - cStart;
            float env = 1.f;
            if (fadeIn > 0.0 && rel < fadeIn) env *= float(rel / fadeIn);
            if (fadeOut > 0.0 && (cEnd - t) < fadeOut) env *= float((cEnd - t) / fadeOut);
            double srcPos = (rel + offsetSec) * pitch * double(w.sampleRate);
            if (srcPos < 0.0) continue;
            size_t sf = size_t(srcPos);
            if (clip.ref.looping) sf %= srcFrames;
            else if (sf >= srcFrames) break;
            const float l = w.samples[sf * w.channels];
            const float r = w.channels > 1 ? w.samples[sf * w.channels + 1] : l;
            accum[f * 2] += l * gain * env;
            accum[f * 2 + 1] += r * gain * env;
        }
    }

    for (size_t i = 0; i < accum.size(); ++i) {
        const float clamped = std::clamp(accum[i], -1.f, 1.f);
        interleavedStereo[i] = int16_t(std::llround(clamped * 32767.f));
    }
}

bool AudioMixer::startPlayback(const EditorSession &s, double startSec, double durationSec) {
    stopPlayback();
    constexpr int kRate = 44100;
    mixRange(s, startSec, durationSec, kRate, m_playBuffer);
    if (m_playBuffer.empty()) return false;

    WAVEFORMATEX wfx{};
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 2;
    wfx.nSamplesPerSec = kRate;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = wfx.nChannels * (wfx.wBitsPerSample / 8);
    wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

    HWAVEOUT hwo = nullptr;
    if (waveOutOpen(&hwo, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
        return false;
    }
    m_waveOut = hwo;
    m_headerStorage.assign(sizeof(WAVEHDR), 0);
    auto *hdr = reinterpret_cast<WAVEHDR *>(m_headerStorage.data());
    hdr->lpData = reinterpret_cast<LPSTR>(m_playBuffer.data());
    hdr->dwBufferLength = DWORD(m_playBuffer.size() * sizeof(int16_t));
    if (waveOutPrepareHeader(hwo, hdr, sizeof(WAVEHDR)) != MMSYSERR_NOERROR ||
        waveOutWrite(hwo, hdr, sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
        stopPlayback();
        return false;
    }
    return true;
}

void AudioMixer::stopPlayback() {
    if (!m_waveOut) return;
    auto hwo = static_cast<HWAVEOUT>(m_waveOut);
    waveOutReset(hwo);
    if (m_headerStorage.size() == sizeof(WAVEHDR)) {
        auto *hdr = reinterpret_cast<WAVEHDR *>(m_headerStorage.data());
        waveOutUnprepareHeader(hwo, hdr, sizeof(WAVEHDR));
    }
    waveOutClose(hwo);
    m_waveOut = nullptr;
    m_headerStorage.clear();
}

bool AudioMixer::isPlaying() const {
    if (!m_waveOut || m_headerStorage.size() != sizeof(WAVEHDR)) return false;
    const auto *hdr = reinterpret_cast<const WAVEHDR *>(m_headerStorage.data());
    return (hdr->dwFlags & WHDR_DONE) == 0;
}

} // namespace sfm_core
