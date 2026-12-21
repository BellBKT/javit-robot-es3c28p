/**
 * @file cctv_viewer.h
 * @brief ตัวดึงภาพกล้องวงจรปิด (MJPEG / JPEG Snapshot) ถอดภาพด้วย Hardware JPEG Codec ของ ESP32-S31
 *        โหลดรายการกล้องจาก /sdcard/agent/cameras.json (ไม่ฝังรหัสผ่านกล้องในโค้ด)
 */

#pragma once

#include <string>
#include <vector>

namespace javit {

struct CameraFeed {
    std::string id;
    std::string name;
    std::string snapshotUrl;
    bool online = false;
};

class CctvViewer {
public:
    bool loadConfig(const std::string& path = "/sdcard/agent/cameras.json");
    const std::vector<CameraFeed>& cameras() const { return _cameras; }
    bool fetchFrameToPsram(const std::string& cameraId, uint16_t* dstRgb565, int dstW, int dstH);

private:
    std::vector<CameraFeed> _cameras;
};

}  // namespace javit
