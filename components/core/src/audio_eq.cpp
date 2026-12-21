#include "audio_eq.h"

#include <math.h>

namespace javit {

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr float kPro23OctQ = 2.15f;  // ค่า Q เหมาะสมสำหรับ 15 แบนด์ (ระยะห่าง 2/3-Octave)

float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
}  // namespace

AudioEq15Band::AudioEq15Band(float sampleRate) : _sampleRate(sampleRate) {
    applyPreset(EqPreset::Flat);
}

void AudioEq15Band::setSampleRate(float sampleRate) {
    if (sampleRate < 8000.f) return;
    _sampleRate = sampleRate;
    for (int i = 0; i < kEqBands; ++i) recalcBand(i);
    resetState();
}

void AudioEq15Band::setBandGain(int band, float gainDb) {
    if (band < 0 || band >= kEqBands) return;
    _gains[band] = clampf(gainDb, -12.0f, 12.0f);
    _preset = EqPreset::Custom;
    recalcBand(band);
}

float AudioEq15Band::bandGain(int band) const {
    return (band >= 0 && band < kEqBands) ? _gains[band] : 0.f;
}

void AudioEq15Band::applyPreset(EqPreset preset) {
    // 15 แบนด์: 25, 40, 63, 100, 160, 250, 400, 630, 1k, 1.6k, 2.5k, 4k, 6.3k, 10k, 16k Hz
    static const float kTable[][kEqBands] = {
        { 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0},  // Flat
        { 6,  7,  7,  6,  4,  2,  1,  0,  0,  0,  1,  1,  2,  2,  2},  // BassBoost
        {-3, -2, -2, -1,  0,  1,  2,  4,  5,  5,  4,  2,  1,  0, -1},  // Vocal
        { 2,  3,  3,  2,  1,  1,  2,  1, -1, -1,  0,  1,  3,  4,  4},  // Jazz
        { 5,  5,  4,  3,  1,  0, -1, -1,  0,  1,  3,  4,  5,  5,  5},  // Rock
        { 3,  4,  4,  3,  2,  1,  1,  0, -1, -2, -3, -4, -6, -7, -8},  // LoFi
    };
    const int idx = static_cast<int>(preset);
    if (idx >= 0 && idx < 6) {
        for (int i = 0; i < kEqBands; ++i) {
            _gains[i] = kTable[idx][i];
            recalcBand(i);
        }
    }
    _preset = preset;
}

void AudioEq15Band::resetState() {
    for (int i = 0; i < kEqBands; ++i) {
        _filters[i].z1L = _filters[i].z2L = 0.f;
        _filters[i].z1R = _filters[i].z2R = 0.f;
    }
}

void AudioEq15Band::recalcBand(int band) {
    const float freq = kEqFreqs[band];
    const float gainDb = _gains[band];
    BiquadState& f = _filters[band];

    if (fabsf(gainDb) < 0.05f || freq >= _sampleRate * 0.45f) {
        f.b0 = 1.f; f.b1 = 0.f; f.b2 = 0.f; f.a1 = 0.f; f.a2 = 0.f;
        return;
    }

    const float A = powf(10.f, gainDb / 40.f);
    const float w0 = 2.f * kPi * freq / _sampleRate;
    const float cosW = cosf(w0);
    const float alpha = sinf(w0) / (2.f * kPro23OctQ);

    const float b0 = 1.f + alpha * A;
    const float b1 = -2.f * cosW;
    const float b2 = 1.f - alpha * A;
    const float a0 = 1.f + alpha / A;
    const float a1 = -2.f * cosW;
    const float a2 = 1.f - alpha / A;

    f.b0 = b0 / a0;
    f.b1 = b1 / a0;
    f.b2 = b2 / a0;
    f.a1 = a1 / a0;
    f.a2 = a2 / a0;
}

void AudioEq15Band::processStereoInt16(int16_t* samples, size_t frameCount) {
    for (size_t n = 0; n < frameCount; ++n) {
        float l = samples[n * 2] / 32768.f;
        float r = samples[n * 2 + 1] / 32768.f;

        for (int b = 0; b < kEqBands; ++b) {
            BiquadState& f = _filters[b];
            const float outL = f.b0 * l + f.z1L;
            f.z1L = f.b1 * l - f.a1 * outL + f.z2L;
            f.z2L = f.b2 * l - f.a2 * outL;
            l = outL;

            const float outR = f.b0 * r + f.z1R;
            f.z1R = f.b1 * r - f.a1 * outR + f.z2R;
            f.z2R = f.b2 * r - f.a2 * outR;
            r = outR;
        }

        samples[n * 2] = static_cast<int16_t>(clampf(l, -1.f, 0.9999f) * 32767.f);
        samples[n * 2 + 1] = static_cast<int16_t>(clampf(r, -1.f, 0.9999f) * 32767.f);
    }
}

}  // namespace javit
