/**
 * @file board_hal.h
 * @brief ชั้นเชื่อมต่อฮาร์ดแวร์ (HAL) สำหรับ GUITION JC1060F570C (ESP32-S31 1024x600)
 */

#pragma once

#include "audio_i2s.h"
#include "touch_gt911.h"

#include <stddef.h>
#include <stdint.h>

namespace javit {

struct BoardStatus {
    bool displayReady = false;
    bool touchReady = false;
    bool audioReady = false;
    bool sdReady = false;
    bool netReady = false;
    bool ethLinkUp = false;
    bool wifiConnected = false;
    uint32_t freeInternalKb = 0;
    uint32_t freePsramKb = 0;
};

class BoardHal {
public:
    bool init();
    bool initDisplay();
    bool initTouch();
    bool initAudio();
    bool initStorage();
    bool initNetwork();

    void setBacklight(uint8_t percent);
    void setAmplifier(bool enable);
    bool pollTouch(TouchPoint& out);
    AudioI2sEs8389& audio() { return _audio; }
    i2c_master_bus_handle_t i2cBus() const { return _i2cBus; }
    BoardStatus status() const;

    // เฟรมบัฟเฟอร์คู่ใน 16MB Octal PSRAM (จาก esp_lcd_rgb_panel)
    uint16_t* framebuffer(int index) const;
    void presentFramebuffer(int index);

private:
    BoardStatus _st{};
    void* _panelHandle = nullptr;
    i2c_master_bus_handle_t _i2cBus = nullptr;
    TouchGt911 _touch;
    AudioI2sEs8389 _audio;
    uint16_t* _fb[2] = {nullptr, nullptr};
};

}  // namespace javit
