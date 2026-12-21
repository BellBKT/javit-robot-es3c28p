/**
 * @file ui_manager.h
 * @brief ตัวจัดการหน้าจอ Stark HUD 1024x600 แนวนอน (รองรับ Full Face <-> Split Dashboard,
 *        8 ท่า Motion Capture <-> Classic LineArt, Pro EQ 15 แบนด์, Tuya Switches และ CCTV)
 */

#pragma once

#include "agent_tools.h"
#include "audio_eq.h"
#include "board_hal.h"
#include "cctv_viewer.h"
#include "settings.h"
#include "smart_routines.h"
#include "tuya_switch.h"
#include "ui_types.h"

#include <string>

namespace javit {

class UiManager {
public:
    UiManager(BoardHal& hal, Settings& settings, AgentTools& tools,
              AudioEq15Band& eq, TuyaSwitchController& switches,
              SmartRoutines& routines, CctvViewer& cctv);

    bool begin();
    void renderFrame();
    void handleTouch(int x, int y);

    void setScreen(ui::ActiveScreen screen);
    void setMood(ui::RobotMood mood);
    void setSubtitle(const std::string& text);
    void setWeather(const std::string& location, float tempC, int pm25);

    ui::ActiveScreen currentScreen() const { return _screen; }
    ui::RobotMood currentMood() const { return _mood; }

private:
    void releaseInactiveFaceAssets();
    void renderTopBar(uint16_t* fb);
    void renderHomeFullFace(uint16_t* fb);
    void renderHomeSplitDashboard(uint16_t* fb);
    void renderMusicEqScreen(uint16_t* fb);
    void renderSwitchesScreen(uint16_t* fb);
    void renderCameraTimerScreen(uint16_t* fb);

    BoardHal& _hal;
    Settings& _settings;
    AgentTools& _tools;
    AudioEq15Band& _eq;
    TuyaSwitchController& _switches;
    SmartRoutines& _routines;
    CctvViewer& _cctv;

    ui::ActiveScreen _screen = ui::ActiveScreen::Home;
    ui::RobotMood _mood = ui::RobotMood::Idle;
    FaceTheme _loadedTheme = FaceTheme::Robot;
    int _fbIndex = 0;
    float _ringAngle = 0.0f;

    std::string _subtitle = "ระบบ J.A.V.I.T. MARK-S31 พร้อมปฏิบัติงานครับ";
    std::string _location = "กำลังดึงตำแหน่ง...";
    float _tempC = 0.0f;
    int _pm25 = 0;
};

}  // namespace javit
