/**
 * @file audio_i2s.h
 * @brief ไดรเวอร์ระบบเสียง I2S0 + ES8389 Codec สำหรับ GUITION JC1060F570C (ESP32-S31)
 *        ขาจริง: BCLK=54, WS=47, DOUT=16, DIN=56, MCLK=-1, AMP_EN=42, I2C0=SDA2/SCL3
 */

#pragma once

#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include <stddef.h>
#include <stdint.h>

namespace javit {

class AudioI2sEs8389 {
public:
    bool init(i2c_master_bus_handle_t i2cBus, uint32_t sampleRate = 16000);
    size_t writeSpeaker(const int16_t* stereoPcm, size_t frameCount, uint32_t timeoutMs = 100);
    size_t readMic(int16_t* monoOrStereoPcm, size_t sampleCount, uint32_t timeoutMs = 50);
    bool isReady() const { return _ready; }

private:
    bool initEs8389Codec(i2c_master_bus_handle_t i2cBus);
    bool writeCodecReg(uint8_t reg, uint8_t val);

    i2c_master_dev_handle_t _codecDev = nullptr;
    i2s_chan_handle_t _txChan = nullptr;
    i2s_chan_handle_t _rxChan = nullptr;
    bool _ready = false;
};

}  // namespace javit
