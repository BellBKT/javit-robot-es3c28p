/**
 * @file lvgl_hud.h
 * @brief ตัวเชื่อม LVGL v9 กับจอ 1024x600 RGB565 + ทัช GT911 สำหรับ Stark HUD
 */

#pragma once

#include "audio_eq.h"
#include "board_hal.h"
#include "tuya_switch.h"

namespace javit::ui {

class LvglStarkHud {
public:
    bool init(BoardHal& hal, AudioEq15Band& eq, TuyaSwitchController& switches);
    void tickAndRender(uint32_t elapsedMs);
    bool isReady() const { return _ready; }

private:
    bool _ready = false;
    BoardHal* _hal = nullptr;
    AudioEq15Band* _eq = nullptr;
    TuyaSwitchController* _switches = nullptr;
};

}  // namespace javit::ui
