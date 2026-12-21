/**
 * @file lvgl_hud.h
 * @brief หน้าจอ Stark HUD 1024x600 (LVGL v9 + ฟอนต์ภาษาไทย + Iron Man + EQ 15 แบนด์ + Tuya + CCTV)
 */

#pragma once

#include "audio_eq.h"
#include "board_hal.h"
#include "bt_audio.h"
#include "cctv_viewer.h"
#include "music_player.h"
#include "tuya_switch.h"

#include <string>

namespace javit::ui {

class LvglStarkHud {
public:
    bool init(BoardHal& hal,
              AudioEq15Band& eq,
              TuyaSwitchController& switches,
              CctvViewer& cctv,
              MusicPlayer& music,
              BtAudioManager& bt);

    void tickAndRender(uint32_t elapsedMs);
    void setSubtitle(const std::string& text);
    void setRobotPose(const char* poseName);
    bool isReady() const { return _ready; }

private:
    bool _ready = false;
    BoardHal* _hal = nullptr;
    AudioEq15Band* _eq = nullptr;
    TuyaSwitchController* _switches = nullptr;
    CctvViewer* _cctv = nullptr;
    MusicPlayer* _music = nullptr;
    BtAudioManager* _bt = nullptr;
};

}  // namespace javit::ui
