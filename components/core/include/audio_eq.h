/**
 * @file audio_eq.h
 * @brief ระบบปรับแต่งเสียง Equalizer 15 แบนด์ (2/3-Octave Biquad Peaking Filter) สำหรับ ESP32-S31
 *        ย่านความถี่: 25, 40, 63, 100, 160, 250, 400, 630, 1k, 1.6k, 2.5k, 4k, 6.3k, 10k, 16k Hz (-12 ถึง +12 dB)
 */

#pragma once

#include <stddef.h>
#include <stdint.h>

namespace javit {

constexpr int kEqBands = 15;
constexpr float kEqFreqs[kEqBands] = {
    25.f, 40.f, 63.f, 100.f, 160.f,
    250.f, 400.f, 630.f, 1000.f, 1600.f,
    2500.f, 4000.f, 6300.f, 10000.f, 16000.f
};

enum class EqPreset : uint8_t {
    Flat = 0,
    BassBoost,
    Vocal,
    Jazz,
    Rock,
    LoFi,
    Custom,
};

struct BiquadState {
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
    float z1L = 0.f, z2L = 0.f;
    float z1R = 0.f, z2R = 0.f;
};

class AudioEq15Band {
public:
    explicit AudioEq15Band(float sampleRate = 48000.f);

    void setSampleRate(float sampleRate);
    void setBandGain(int band, float gainDb);  // -12.0f .. +12.0f
    float bandGain(int band) const;
    void applyPreset(EqPreset preset);
    EqPreset preset() const { return _preset; }

    // ประมวลผลเสียง Stereo PCM 16-bit แบบ In-place (ก่อนส่งออก I2S หรือ Bluetooth A2DP)
    void processStereoInt16(int16_t* samples, size_t frameCount);
    void resetState();

private:
    void recalcBand(int band);

    float _sampleRate = 48000.f;
    float _gains[kEqBands] = {0};
    BiquadState _filters[kEqBands]{};
    EqPreset _preset = EqPreset::Flat;
};

using AudioEq = AudioEq15Band;

}  // namespace javit
