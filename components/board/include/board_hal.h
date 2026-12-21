/**
 * @file board_hal.h
 * @brief ชั้นเชื่อมต่อฮาร์ดแวร์ (HAL) สำหรับ ESP32-S31 1024x600
 */

#pragma once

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
    BoardStatus status() const;

    // เฟรมบัฟเฟอร์คู่ใน 16MB Octal PSRAM (สำหรับ PPA + esp_lcd)
    uint16_t* framebuffer(int index) const;
    void presentFramebuffer(int index);

private:
    BoardStatus _st{};
    uint16_t* _fb[2] = {nullptr, nullptr};
};

}  // namespace javit
