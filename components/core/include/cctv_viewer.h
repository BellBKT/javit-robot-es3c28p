/**
 * @file cctv_viewer.h
 * @brief ตัวดึงภาพกล้องวงจรปิด (JPEG Snapshot) จากกล้อง IP (HiLook / Hikvision / Reolink / Tapo)
 *        โหลดรายการกล้องจาก /sdcard/agent/cameras.json หรือหน้าเว็บตั้งค่า NVS
 */

#pragma once

#include <stdint.h>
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
    void setFallbackUrl(const std::string& url, const std::string& name = "กล้องหลัก");
    const std::vector<CameraFeed>& cameras() const { return _cameras; }

    // ดาวน์โหลดไบต์ภาพ JPEG จริงจากกล้อง IP (สูงสุด 256 KB) เพื่อส่งให้ LVGL TJPGD แสดงผลบนจอ
    bool fetchJpegBytes(const std::string& cameraId, std::vector<uint8_t>& outJpeg);
    bool fetchFrameToPsram(const std::string& cameraId, uint16_t* dstRgb565, int dstW, int dstH);

private:
    std::vector<CameraFeed> _cameras;
};

}  // namespace javit
