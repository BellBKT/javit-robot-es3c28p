/**
 * @file settings.h
 * @brief ค่าตั้งค่าระบบ JAVIT ESP32-S31 (เก็บถาวรใน NVS)
 */

#pragma once

#include <stdint.h>

namespace javit {

enum class HomeLayout : uint8_t {
    SplitDashboard = 0,  // แดชบอร์ด 2 ฝั่ง (ซ้าย: หุ่นยนต์ JAVIT, ขวา: เวลา/อากาศ/สถานะ/ซับไตเติล)
    FullFace = 1,        // เต็มจอ 1024x600 (หุ่นยนต์เต็มจอ + ซับไตเติลด้านล่าง)
};

enum class FaceTheme : uint8_t {
    Robot = 0,    // ภาพเคลื่อนไหวหุ่นยนต์ (GIF / MJPEG จาก SD Card)
    Classic = 1,  // หน้าหุ่นยนต์ลายเส้น Classic (LineArt)
};

struct Settings {
    HomeLayout homeLayout = HomeLayout::SplitDashboard;
    FaceTheme faceTheme = FaceTheme::Robot;

    // ระบบเสียงและคำปลุก
    uint8_t wakeMode = 1;       // 0 = คำปลุก+เสียงดัง, 1 = คำปลุกอย่างเดียว (กัน TV), 2 = คำปลุก+เสียงดัง (หน้านาฬิกา=คำปลุก)
    uint8_t wakeThreshold = 50; // 0.50
    uint8_t aiVolume = 80;
    uint8_t brightness = 85;

    // ความจำระยะยาว: ปิดการสรุป/จำอัตโนมัติ (จำเฉพาะตอนผู้ใช้สั่งตรงๆ เท่านั้น)
    bool consolidate = false;
};

class SettingsStore {
public:
    bool load(Settings& out);
    bool save(const Settings& in);
};

}  // namespace javit
