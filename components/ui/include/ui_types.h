/**
 * @file ui_types.h
 * @brief ค่ามาตรฐานเลย์เอาต์ Stark HUD จอแนวนอน 1024x600 สำหรับ JAVIT ESP32-S31
 */

#pragma once

#include <stdint.h>

namespace javit::ui {

constexpr int kScreenW = 1024;
constexpr int kScreenH = 600;

// แถบ HUD ด้านบน
constexpr int kTopBarH = 54;

// โหมดแดชบอร์ด 2 ฝั่ง (Split HUD: ซ้ายหุ่นยนต์ 560 px, ขวาแดชบอร์ด 464 px)
constexpr int kSplitLeftW = 560;
constexpr int kSplitRightX = 560;
constexpr int kSplitRightW = kScreenW - kSplitLeftW;  // 464 px

// โหมดเต็มจอ (Full Hologram: หุ่นยนต์เต็มจอ + แถบซับไตเติลด้านล่าง)
constexpr int kFullSubtitleH = 96;
constexpr int kFullSubtitleY = kScreenH - kFullSubtitleH - 14;

// โทนสี Iron Man / Stark HUD (RGB565)
constexpr uint16_t kColBg       = 0x0022;  // #02060E พื้นหลังดำ-น้ำเงินลึก
constexpr uint16_t kColPanel    = 0x0883;  // #05101E การ์ด HUD
constexpr uint16_t kColPanelHi  = 0x08E6;  // #081C32 การ์ดไฮไลต์
constexpr uint16_t kColCyan     = 0x073F;  // #00E5FF ฟ้าไซเบอร์ Stark HUD
constexpr uint16_t kColGold     = 0xFDB0;  // #FFB703 ทองอำพัน Arc Reactor
constexpr uint16_t kColGreen    = 0x07F4;  // #00FFA3 เขียวมรกต (กำลังฟัง)
constexpr uint16_t kColRed      = 0xF9EB;  // #FF3B5C แดงแจ้งเตือน (โกรธ/หยุด)
constexpr uint16_t kColText     = 0xE7DF;  // #E6FBFF ขาวอมฟ้า
constexpr uint16_t kColDim      = 0x7D37;  // #79A7BE เทาอมฟ้า

// 8 ท่า Motion Capture จริง (ตัด Goalkeeper_Directing ออกแล้ว)
enum class RobotMood : uint8_t {
    Idle = 0,       // Idle.fbx -> /sdcard/javit_s31/idle.mjpeg
    Listening,      // Listening_To_Music.fbx -> listening.mjpeg
    Thinking,       // Thinking.fbx -> thinking.mjpeg
    Speaking,       // Talking.fbx -> speaking.mjpeg
    Wave,           // Waving.fbx -> wave.mjpeg
    Angry,          // Angry_Gesture.fbx -> angry.mjpeg
    Sleepy,         // Fishing_Idle.fbx -> sleepy.mjpeg
    Combat,         // Pistol_Idle.fbx -> combat.mjpeg
};

inline const char* moodAssetName(RobotMood m) {
    switch (m) {
        case RobotMood::Idle:      return "idle";
        case RobotMood::Listening: return "listening";
        case RobotMood::Thinking:  return "thinking";
        case RobotMood::Speaking:  return "speaking";
        case RobotMood::Wave:      return "wave";
        case RobotMood::Angry:     return "angry";
        case RobotMood::Sleepy:    return "sleepy";
        case RobotMood::Combat:    return "combat";
    }
    return "idle";
}

inline uint16_t moodAccentColor(RobotMood m) {
    switch (m) {
        case RobotMood::Listening: return kColGreen;
        case RobotMood::Thinking:  return kColGold;
        case RobotMood::Angry:
        case RobotMood::Combat:    return kColRed;
        default:                   return kColCyan;
    }
}

enum class ActiveScreen : uint8_t {
    Home = 0,
    MusicEq,
    Switches,
    CameraTimer,
    Language,
    Memory,
    Settings,
    PhotoFrame,
};

}  // namespace javit::ui
