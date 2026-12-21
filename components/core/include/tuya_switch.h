/**
 * @file tuya_switch.h
 * @brief ระบบควบคุมสวิตช์ไฟ Tuya (รองรับ Tuya Cloud API / Local LAN / Home Assistant / Zigbee)
 *
 * ความปลอดภัย: ห้ามฝัง Access ID / Access Secret / Token ลงใน Source Code
 *              ให้โหลดจากไฟล์ /sdcard/agent/tuya.json หรือ NVS เท่านั้น
 */

#pragma once

#include <stdint.h>
#include <string>
#include <vector>

namespace javit {

enum class SwitchTransport : uint8_t {
    TuyaCloud = 0,
    TuyaLocalLan,
    HomeAssistant,
    ZigbeeDirect,  // ผ่านวิทยุ IEEE 802.15.4 ในตัว ESP32-S31
};

struct SmartSwitch {
    std::string id;         // Device ID หรือ Entity ID
    std::string name;       // ชื่อแสดงบนจอ เช่น "ไฟห้องนั่งเล่น"
    std::string room;       // ห้อง เช่น "ห้องนั่งเล่น"
    std::string dpCode;     // เช่น "switch_1" หรือ "switch_led"
    SwitchTransport via = SwitchTransport::TuyaCloud;
    bool isOn = false;
    bool online = true;
};

class TuyaSwitchController {
public:
    bool loadConfig(const std::string& path = "/sdcard/agent/tuya.json");
    bool toggle(const std::string& id);
    bool setPower(const std::string& id, bool on);
    bool setAll(bool on);
    bool setByVoiceName(const std::string& roomOrName, bool on);

    const std::vector<SmartSwitch>& switches() const { return _switches; }

private:
    bool dispatchCommand(const SmartSwitch& sw, bool targetOn);

    std::vector<SmartSwitch> _switches;
};

}  // namespace javit
