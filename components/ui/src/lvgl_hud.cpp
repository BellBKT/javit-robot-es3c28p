#include "lvgl_hud.h"

#include "board_pins.h"
#include "font_thai_20.h"
#include "robot_fallback_img.h"
#include "sd_guard.h"

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "lvgl.h"

#include <stdio.h>
#include <string.h>
#include <vector>

namespace javit::ui {

namespace {
constexpr const char* kTag = "LvglHud";
constexpr int kSdRobotW = 360;
constexpr int kSdRobotH = 420;
constexpr size_t kSdRobotBytes = static_cast<size_t>(kSdRobotW) * kSdRobotH * 2;

BoardHal* sHal = nullptr;
AudioEq15Band* sEq = nullptr;
TuyaSwitchController* sSwitches = nullptr;
CctvViewer* sCctv = nullptr;
MusicPlayer* sMusic = nullptr;
BtAudioManager* sBt = nullptr;

// Widgets ที่ต้องอัปเดตแบบไดนามิก
lv_obj_t* sImgRobot = nullptr;
lv_obj_t* sLblSubtitle = nullptr;
lv_obj_t* sLblPoseBadge = nullptr;
lv_obj_t* sEqSliders[15] = {nullptr};
lv_obj_t* sLblTrack = nullptr;
lv_obj_t* sLblRoute = nullptr;
lv_obj_t* sSwBtns[8] = {nullptr};
lv_obj_t* sSwLabels[8] = {nullptr};
bool sSwLocalState[8] = {false};

// กล้อง CCTV + นับถอยหลัง
lv_obj_t* sImgCctv = nullptr;
lv_obj_t* sLblCctvStatus = nullptr;
lv_obj_t* sLblTimer = nullptr;
std::vector<uint8_t> sCamJpegBuf;
lv_image_dsc_t sCamJpegDsc = {};

// บัฟเฟอร์ภาพหุ่นยนต์จาก SD Card (PSRAM)
uint8_t* sSdRobotBuf = nullptr;
lv_image_dsc_t sSdRobotDsc = {};
bool sUsingSdRobot = false;
uint32_t sAnimAccumMs = 0;
int sIdleFrame = 0;
std::string sCurrentPose = "idle";

// นับถอยหลัง (วินาที)
int32_t sTimerSec = 0;
bool sTimerRunning = false;
uint32_t sTimerAccumMs = 0;

void flushCb(lv_display_t* disp, const lv_area_t* area, uint8_t* pxMap) {
    if (sHal && sHal->framebuffer(0)) {
        uint16_t* fb = sHal->framebuffer(0);
        const int32_t w = area->x2 - area->x1 + 1;
        const int32_t h = area->y2 - area->y1 + 1;
        const uint16_t* src = reinterpret_cast<const uint16_t*>(pxMap);
        for (int32_t row = 0; row < h; ++row) {
            const int32_t y = area->y1 + row;
            if (y >= 0 && y < board_cfg::kLcdHeight) {
                memcpy(fb + y * board_cfg::kLcdWidth + area->x1,
                       src + row * w,
                       static_cast<size_t>(w) * sizeof(uint16_t));
            }
        }
        sHal->presentFramebuffer(0);
    }
    lv_display_flush_ready(disp);
}

void touchReadCb(lv_indev_t* indev, lv_indev_data_t* data) {
    (void)indev;
    TouchPoint tp{};
    if (sHal && sHal->pollTouch(tp) && tp.pressed) {
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = tp.x;
        data->point.y = tp.y;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

bool loadRobotFrameFromSd(const char* filename) {
    if (!sSdRobotBuf || !sImgRobot) return false;
    SdGuard guard;
    if (!guard.locked()) return false;

    char path[96];
    snprintf(path, sizeof(path), "/sdcard/javit_s31/%s", filename);
    FILE* f = fopen(path, "rb");
    if (!f) return false;

    const size_t got = fread(sSdRobotBuf, 1, kSdRobotBytes, f);
    fclose(f);
    if (got != kSdRobotBytes) return false;

    memset(&sSdRobotDsc, 0, sizeof(sSdRobotDsc));
    sSdRobotDsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    sSdRobotDsc.header.cf = LV_COLOR_FORMAT_RGB565;
    sSdRobotDsc.header.w = kSdRobotW;
    sSdRobotDsc.header.h = kSdRobotH;
    sSdRobotDsc.header.stride = kSdRobotW * 2;
    sSdRobotDsc.data_size = kSdRobotBytes;
    sSdRobotDsc.data = sSdRobotBuf;

    lv_image_set_scale(sImgRobot, 256);
    lv_image_set_src(sImgRobot, &sSdRobotDsc);
    sUsingSdRobot = true;
    return true;
}

void applyPoseVisual(const char* poseName) {
    sCurrentPose = poseName ? poseName : "idle";
    char fname[48];
    if (sCurrentPose == "idle") {
        snprintf(fname, sizeof(fname), "idle_%d.565", sIdleFrame % 4);
    } else {
        snprintf(fname, sizeof(fname), "%s.565", sCurrentPose.c_str());
    }
    if (!loadRobotFrameFromSd(fname) && sImgRobot) {
        lv_image_set_src(sImgRobot, &javit_robot_fallback_img);
        lv_image_set_scale(sImgRobot, 440);  // ขยายภาพฝังใน Flash ให้เต็มกรอบ HUD
        sUsingSdRobot = false;
    }
    if (sLblPoseBadge) {
        lv_label_set_text_fmt(sLblPoseBadge, "สถานะหุ่นยนต์: %s", sCurrentPose.c_str());
    }
}

void poseBtnCb(lv_event_t* e) {
    const char* pose = static_cast<const char*>(lv_event_get_user_data(e));
    applyPoseVisual(pose);
}

void eqSliderEventCb(lv_event_t* e) {
    if (!sEq) return;
    lv_obj_t* slider = static_cast<lv_obj_t*>(lv_event_get_target(e));
    const intptr_t band = reinterpret_cast<intptr_t>(lv_event_get_user_data(e));
    sEq->setBandGain(static_cast<int>(band), static_cast<float>(lv_slider_get_value(slider)));
}

void eqPresetBtnCb(lv_event_t* e) {
    if (!sEq) return;
    const auto preset = static_cast<EqPreset>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    sEq->applyPreset(preset);
    for (int i = 0; i < 15; ++i) {
        if (sEqSliders[i]) {
            lv_slider_set_value(sEqSliders[i], static_cast<int32_t>(sEq->bandGain(i)), LV_ANIM_OFF);
        }
    }
}

void musicPlayPauseCb(lv_event_t* e) {
    (void)e;
    if (!sMusic) return;
    sMusic->togglePause();
    if (sLblTrack) {
        lv_label_set_text_fmt(sLblTrack, "%s %s",
                              sMusic->isPlaying() ? "[กำลังเล่น]" : "[หยุดพัก]",
                              sMusic->currentTrackName().c_str());
    }
}

void musicNextCb(lv_event_t* e) {
    (void)e;
    if (!sMusic) return;
    sMusic->playNext();
    if (sLblTrack) {
        lv_label_set_text_fmt(sLblTrack, "[กำลังเล่น] %s", sMusic->currentTrackName().c_str());
    }
}

void audioRouteCb(lv_event_t* e) {
    (void)e;
    if (!sBt) return;
    const auto next = (sBt->outputRoute() == AudioOutputRoute::InternalSpeaker)
                          ? AudioOutputRoute::BluetoothSpeaker
                          : AudioOutputRoute::InternalSpeaker;
    sBt->setOutputRoute(next);
    if (sLblRoute) {
        lv_label_set_text(sLblRoute,
                          next == AudioOutputRoute::BluetoothSpeaker ? "เสียงออก: บลูทูธ A2DP" : "เสียงออก: ลำโพงในตัว");
    }
}

void switchBtnCb(lv_event_t* e) {
    const int idx = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    if (idx < 0 || idx >= 8) return;

    bool newState = !sSwLocalState[idx];
    if (sSwitches && static_cast<size_t>(idx) < sSwitches->switches().size()) {
        const auto& sw = sSwitches->switches()[static_cast<size_t>(idx)];
        sSwitches->toggle(sw.id);
        newState = sSwitches->switches()[static_cast<size_t>(idx)].isOn;
    }
    sSwLocalState[idx] = newState;

    if (sSwBtns[idx]) {
        lv_obj_set_style_bg_color(sSwBtns[idx], lv_color_hex(newState ? 0x0B3B4F : 0x081C32), 0);
        lv_obj_set_style_border_color(sSwBtns[idx], lv_color_hex(newState ? 0xFFB703 : 0x00E5FF), 0);
    }
    if (sSwLabels[idx]) {
        const char* baseName = "สวิตช์ไฟ";
        if (sSwitches && static_cast<size_t>(idx) < sSwitches->switches().size()) {
            baseName = sSwitches->switches()[static_cast<size_t>(idx)].name.c_str();
        }
        lv_label_set_text_fmt(sSwLabels[idx], "%s\n[%s]", baseName, newState ? "เปิดอยู่" : "ปิดอยู่");
    }
}

void cctvRefreshCb(lv_event_t* e) {
    (void)e;
    if (!sCctv || !sLblCctvStatus) return;
    if (sCctv->cameras().empty()) {
        lv_label_set_text(sLblCctvStatus, "ยังไม่ได้ตั้งค่า URL กล้อง (ตั้งค่าที่ http://192.168.4.1)");
        return;
    }
    lv_label_set_text(sLblCctvStatus, "กำลังดึงภาพจากกล้อง...");
    const std::string camId = sCctv->cameras()[0].id;
    if (sCctv->fetchJpegBytes(camId, sCamJpegBuf) && !sCamJpegBuf.empty() && sImgCctv) {
        memset(&sCamJpegDsc, 0, sizeof(sCamJpegDsc));
        sCamJpegDsc.header.magic = LV_IMAGE_HEADER_MAGIC;
        sCamJpegDsc.header.cf = LV_COLOR_FORMAT_RAW;
        sCamJpegDsc.data = sCamJpegBuf.data();
        sCamJpegDsc.data_size = static_cast<uint32_t>(sCamJpegBuf.size());
        lv_image_set_src(sImgCctv, &sCamJpegDsc);
        lv_label_set_text_fmt(sLblCctvStatus, "เชื่อมต่อกล้องสำเร็จ (%u KB)",
                              (unsigned)(sCamJpegBuf.size() / 1024));
    } else {
        lv_label_set_text(sLblCctvStatus, "ดึงภาพกล้องไม่สำเร็จ — ตรวจสอบ Wi-Fi หรือ URL กล้อง");
    }
}

void updateTimerLabel() {
    if (!sLblTimer) return;
    const int32_t m = sTimerSec / 60;
    const int32_t s = sTimerSec % 60;
    lv_label_set_text_fmt(sLblTimer, "%02ld:%02ld", (long)m, (long)s);
}

void timerBtnCb(lv_event_t* e) {
    const intptr_t action = reinterpret_cast<intptr_t>(lv_event_get_user_data(e));
    if (action == 1) sTimerSec += 60;
    else if (action == 5) sTimerSec += 300;
    else if (action == 10) sTimerRunning = !sTimerRunning;
    else if (action == 0) {
        sTimerRunning = false;
        sTimerSec = 0;
    }
    updateTimerLabel();
}

lv_obj_t* makeSmallBtn(lv_obj_t* parent, const char* label, int x, int y, int w, int h,
                       lv_event_cb_t cb, const void* userData, uint32_t borderHex = 0x00E5FF) {
    lv_obj_t* b = lv_button_create(parent);
    lv_obj_set_size(b, w, h);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_style_bg_color(b, lv_color_hex(0x0A223B), 0);
    lv_obj_set_style_border_color(b, lv_color_hex(borderHex), 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, const_cast<void*>(userData));
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, label);
    lv_obj_set_style_text_color(l, lv_color_hex(0xE6FBFF), 0);
    lv_obj_center(l);
    return b;
}

void buildStarkHudWidgets() {
    lv_obj_t* scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x02060E), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(scr, &javit_font_thai_20, 0);

    // แถบหัวข้อ Stark HUD ด้านบน
    lv_obj_t* top = lv_obj_create(scr);
    lv_obj_set_size(top, board_cfg::kLcdWidth, 50);
    lv_obj_align(top, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(top, lv_color_hex(0x05101E), 0);
    lv_obj_set_style_border_color(top, lv_color_hex(0x00E5FF), 0);
    lv_obj_set_style_border_width(top, 1, 0);
    lv_obj_set_style_radius(top, 0, 0);
    lv_obj_set_style_pad_all(top, 4, 0);

    lv_obj_t* title = lv_label_create(top);
    lv_label_set_text(title, "J.A.V.I.T. MARK-S31 // จอ 7 นิ้ว 1024x600 ภาษาไทย");
    lv_obj_set_style_text_color(title, lv_color_hex(0x00E5FF), 0);
    lv_obj_align(title, LV_ALIGN_LEFT_MID, 10, 0);

    // Tabview หลัก 4 หน้า
    lv_obj_t* tv = lv_tabview_create(scr);
    lv_tabview_set_tab_bar_size(tv, 46);
    lv_obj_set_size(tv, board_cfg::kLcdWidth, board_cfg::kLcdHeight - 50);
    lv_obj_align(tv, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(tv, lv_color_hex(0x02060E), 0);

    lv_obj_t* tabHome = lv_tabview_add_tab(tv, "หน้าหลัก HUD");
    lv_obj_t* tabEq   = lv_tabview_add_tab(tv, "EQ 15 แบนด์ & เพลง");
    lv_obj_t* tabSw   = lv_tabview_add_tab(tv, "สวิตช์ไฟ Tuya");
    lv_obj_t* tabCam  = lv_tabview_add_tab(tv, "กล้อง CCTV & เวลา");

    // ================= 1. หน้าหลัก HUD (ซ้ายหุ่น Iron Man / ขวาแดชบอร์ดไทย) =================
    lv_obj_t* robotBox = lv_obj_create(tabHome);
    lv_obj_set_size(robotBox, 390, 455);
    lv_obj_set_pos(robotBox, 10, 8);
    lv_obj_set_style_bg_color(robotBox, lv_color_hex(0x02060E), 0);
    lv_obj_set_style_border_color(robotBox, lv_color_hex(0x00E5FF), 0);
    lv_obj_set_style_border_width(robotBox, 2, 0);
    lv_obj_set_style_pad_all(robotBox, 0, 0);

    sImgRobot = lv_image_create(robotBox);
    lv_obj_center(sImgRobot);
    applyPoseVisual("idle");

    lv_obj_t* infoBox = lv_obj_create(tabHome);
    lv_obj_set_size(infoBox, 575, 455);
    lv_obj_set_pos(infoBox, 415, 8);
    lv_obj_set_style_bg_color(infoBox, lv_color_hex(0x061424), 0);
    lv_obj_set_style_border_color(infoBox, lv_color_hex(0x00E5FF), 0);
    lv_obj_set_style_border_width(infoBox, 1, 0);

    sLblPoseBadge = lv_label_create(infoBox);
    lv_label_set_text(sLblPoseBadge, "สถานะหุ่นยนต์: idle");
    lv_obj_set_style_text_color(sLblPoseBadge, lv_color_hex(0xFFB703), 0);
    lv_obj_set_pos(sLblPoseBadge, 8, 6);

    sLblSubtitle = lv_label_create(infoBox);
    lv_label_set_text(sLblSubtitle,
                      "สวัสดีครับ! จาวิทพร้อมทำงานแล้ว\n"
                      "ตั้งค่า Wi-Fi / Gemini / Tuya / กล้อง:\n"
                      "เชื่อม Wi-Fi ชื่อ JAVIT-S31-Setup แล้วเปิด http://192.168.4.1");
    lv_label_set_long_mode(sLblSubtitle, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(sLblSubtitle, 535);
    lv_obj_set_style_text_color(sLblSubtitle, lv_color_hex(0xE6FBFF), 0);
    lv_obj_set_pos(sLblSubtitle, 8, 48);

    // ปุ่มทดสอบเปลี่ยนท่าหุ่นยนต์บนหน้าจอจริง
    makeSmallBtn(infoBox, "ปกติ",  8,   370, 98, 46, poseBtnCb, (void*)"idle");
    makeSmallBtn(infoBox, "ฟัง",   114, 370, 98, 46, poseBtnCb, (void*)"listening");
    makeSmallBtn(infoBox, "คิด",   220, 370, 98, 46, poseBtnCb, (void*)"thinking");
    makeSmallBtn(infoBox, "พูด",   326, 370, 98, 46, poseBtnCb, (void*)"talking");
    makeSmallBtn(infoBox, "โกรธ",  432, 370, 98, 46, poseBtnCb, (void*)"angry", 0xFF3B30);

    // ================= 2. หน้า EQ 15 แบนด์ + เครื่องเล่นเพลง =================
    sLblTrack = lv_label_create(tabEq);
    lv_label_set_text_fmt(sLblTrack, "เพลง: %s", sMusic ? sMusic->currentTrackName().c_str() : "-");
    lv_obj_set_style_text_color(sLblTrack, lv_color_hex(0xE6FBFF), 0);
    lv_obj_set_pos(sLblTrack, 12, 4);

    sLblRoute = lv_label_create(tabEq);
    lv_label_set_text(sLblRoute, "เสียงออก: ลำโพงในตัว");
    lv_obj_set_style_text_color(sLblRoute, lv_color_hex(0xFFB703), 0);
    lv_obj_set_pos(sLblRoute, 740, 4);

    makeSmallBtn(tabEq, "เล่น/หยุด", 12,  38, 115, 38, musicPlayPauseCb, nullptr, 0x00FFCC);
    makeSmallBtn(tabEq, "ถัดไป",     135, 38, 86,  38, musicNextCb, nullptr, 0x00FFCC);
    makeSmallBtn(tabEq, "ลำโพง/BT",  229, 38, 118, 38, audioRouteCb, nullptr, 0xFFB703);

    makeSmallBtn(tabEq, "Flat",     420, 38, 92,  38, eqPresetBtnCb, (void*)(intptr_t)EqPreset::Flat);
    makeSmallBtn(tabEq, "เบสแน่น",  520, 38, 112, 38, eqPresetBtnCb, (void*)(intptr_t)EqPreset::BassBoost);
    makeSmallBtn(tabEq, "เสียงร้อง", 640, 38, 112, 38, eqPresetBtnCb, (void*)(intptr_t)EqPreset::Vocal);
    makeSmallBtn(tabEq, "ร็อก",     760, 38, 95,  38, eqPresetBtnCb, (void*)(intptr_t)EqPreset::Rock);
    makeSmallBtn(tabEq, "แจ๊ส",     863, 38, 95,  38, eqPresetBtnCb, (void*)(intptr_t)EqPreset::Jazz);

    static const char* kFreqLabels[15] = {
        "25", "40", "63", "100", "160", "250", "400", "630",
        "1k", "1.6k", "2.5k", "4k", "6.3k", "10k", "16k"
    };
    for (int i = 0; i < 15; ++i) {
        const int x = 16 + i * 64;
        lv_obj_t* sl = lv_slider_create(tabEq);
        lv_slider_set_range(sl, -12, 12);
        lv_slider_set_value(sl, sEq ? static_cast<int32_t>(sEq->bandGain(i)) : 0, LV_ANIM_OFF);
        lv_obj_set_size(sl, 18, 290);
        lv_obj_set_pos(sl, x + 16, 98);
        lv_obj_set_style_bg_color(sl, lv_color_hex(0x081C32), LV_PART_MAIN);
        lv_obj_set_style_bg_color(sl, lv_color_hex(0x00E5FF), LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(sl, lv_color_hex(0xFFB703), LV_PART_KNOB);
        lv_obj_add_event_cb(sl, eqSliderEventCb, LV_EVENT_VALUE_CHANGED,
                            reinterpret_cast<void*>(static_cast<intptr_t>(i)));
        sEqSliders[i] = sl;

        lv_obj_t* lb = lv_label_create(tabEq);
        lv_label_set_text(lb, kFreqLabels[i]);
        lv_obj_set_style_text_color(lb, lv_color_hex(0x79A7BE), 0);
        lv_obj_set_pos(lb, x + 4, 405);
    }

    // ================= 3. หน้าสวิตช์ไฟ Tuya (4x2 ปุ่มใหญ่ภาษาไทย) =================
    static const char* kDefaultSwitchNames[8] = {
        "ไฟห้องนั่งเล่น", "ไฟห้องนอน", "ไฟห้องครัว", "แอร์ห้องนั่งเล่น",
        "พัดลม", "ไฟหน้าบ้าน", "ไฟโรงรถ", "ปลั๊กโต๊ะทำงาน"
    };
    for (int i = 0; i < 8; ++i) {
        lv_obj_t* btn = lv_button_create(tabSw);
        lv_obj_set_size(btn, 224, 195);
        lv_obj_set_pos(btn, 18 + (i % 4) * 242, 18 + (i / 4) * 215);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x081C32), 0);
        lv_obj_set_style_border_color(btn, lv_color_hex(0x00E5FF), 0);
        lv_obj_set_style_border_width(btn, 2, 0);
        lv_obj_add_event_cb(btn, switchBtnCb, LV_EVENT_CLICKED,
                            reinterpret_cast<void*>(static_cast<intptr_t>(i)));
        sSwBtns[i] = btn;

        const char* name = kDefaultSwitchNames[i];
        if (sSwitches && static_cast<size_t>(i) < sSwitches->switches().size()) {
            name = sSwitches->switches()[static_cast<size_t>(i)].name.c_str();
            sSwLocalState[i] = sSwitches->switches()[static_cast<size_t>(i)].isOn;
        }
        lv_obj_t* bl = lv_label_create(btn);
        lv_label_set_text_fmt(bl, "%s\n[%s]", name, sSwLocalState[i] ? "เปิดอยู่" : "ปิดอยู่");
        lv_obj_set_style_text_color(bl, lv_color_hex(0xE6FBFF), 0);
        lv_obj_center(bl);
        sSwLabels[i] = bl;
    }

    // ================= 4. หน้ากล้อง CCTV (JPEG สด) & ตัวนับถอยหลัง =================
    lv_obj_t* camBox = lv_obj_create(tabCam);
    lv_obj_set_size(camBox, 580, 380);
    lv_obj_set_pos(camBox, 12, 10);
    lv_obj_set_style_bg_color(camBox, lv_color_hex(0x040D18), 0);
    lv_obj_set_style_border_color(camBox, lv_color_hex(0x00E5FF), 0);
    lv_obj_set_style_border_width(camBox, 2, 0);
    lv_obj_set_style_pad_all(camBox, 0, 0);

    sImgCctv = lv_image_create(camBox);
    lv_obj_center(sImgCctv);

    sLblCctvStatus = lv_label_create(tabCam);
    lv_label_set_text(sLblCctvStatus, "กด 'รีเฟรชภาพกล้อง' เพื่อดึงภาพสดจากกล้อง IP");
    lv_obj_set_style_text_color(sLblCctvStatus, lv_color_hex(0xFFB703), 0);
    lv_obj_set_pos(sLblCctvStatus, 180, 412);

    makeSmallBtn(tabCam, "รีเฟรชภาพกล้อง", 12, 404, 156, 46, cctvRefreshCb, nullptr, 0xFFB703);

    // กรอบนับถอยหลังด้านขวา
    lv_obj_t* timerBox = lv_obj_create(tabCam);
    lv_obj_set_size(timerBox, 378, 440);
    lv_obj_set_pos(timerBox, 610, 10);
    lv_obj_set_style_bg_color(timerBox, lv_color_hex(0x061424), 0);
    lv_obj_set_style_border_color(timerBox, lv_color_hex(0x00E5FF), 0);
    lv_obj_set_style_border_width(timerBox, 1, 0);

    lv_obj_t* tTitle = lv_label_create(timerBox);
    lv_label_set_text(tTitle, "ตัวจับเวลานับถอยหลัง");
    lv_obj_set_style_text_color(tTitle, lv_color_hex(0x00E5FF), 0);
    lv_obj_align(tTitle, LV_ALIGN_TOP_MID, 0, 12);

    sLblTimer = lv_label_create(timerBox);
    lv_label_set_text(sLblTimer, "00:00");
    lv_obj_set_style_text_color(sLblTimer, lv_color_hex(0xFFB703), 0);
    lv_obj_align(sLblTimer, LV_ALIGN_CENTER, 0, -40);

    makeSmallBtn(timerBox, "+1 นาที",   20,  260, 150, 52, timerBtnCb, (void*)1);
    makeSmallBtn(timerBox, "+5 นาที",   186, 260, 150, 52, timerBtnCb, (void*)5);
    makeSmallBtn(timerBox, "เริ่ม/หยุด", 20,  330, 150, 52, timerBtnCb, (void*)10, 0x00FFCC);
    makeSmallBtn(timerBox, "รีเซ็ต",    186, 330, 150, 52, timerBtnCb, (void*)0,  0xFF3B30);
}

}  // namespace

bool LvglStarkHud::init(BoardHal& hal,
                        AudioEq15Band& eq,
                        TuyaSwitchController& switches,
                        CctvViewer& cctv,
                        MusicPlayer& music,
                        BtAudioManager& bt) {
    _hal = &hal;
    _eq = &eq;
    _switches = &switches;
    _cctv = &cctv;
    _music = &music;
    _bt = &bt;

    sHal = _hal;
    sEq = _eq;
    sSwitches = _switches;
    sCctv = _cctv;
    sMusic = _music;
    sBt = _bt;

    // จองบัฟเฟอร์ PSRAM สำหรับเฟรมหุ่นยนต์ 360x420 RGB565 จาก SD Card
    sSdRobotBuf = static_cast<uint8_t*>(heap_caps_malloc(kSdRobotBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));

    lv_init();
    lv_display_t* disp = lv_display_create(board_cfg::kLcdWidth, board_cfg::kLcdHeight);
    if (!disp) return false;

    const size_t drawBufBytes = static_cast<size_t>(board_cfg::kLcdWidth) * 60 * sizeof(uint16_t);
    void* buf1 = heap_caps_malloc(drawBufBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!buf1) {
        ESP_LOGE(kTag, "Failed to allocate LVGL draw buffer in PSRAM");
        return false;
    }

    lv_display_set_buffers(disp, buf1, nullptr, drawBufBytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, flushCb);

    lv_indev_t* indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touchReadCb);

    buildStarkHudWidgets();
    _ready = true;
    ESP_LOGI(kTag, "LVGL v9 Thai Stark HUD ready (%dx%d, sdRobot=%d)",
             board_cfg::kLcdWidth, board_cfg::kLcdHeight, sUsingSdRobot ? 1 : 0);
    return true;
}

void LvglStarkHud::setSubtitle(const std::string& text) {
    if (sLblSubtitle) {
        lv_label_set_text(sLblSubtitle, text.c_str());
    }
}

void LvglStarkHud::setRobotPose(const char* poseName) {
    applyPoseVisual(poseName);
}

void LvglStarkHud::tickAndRender(uint32_t elapsedMs) {
    if (!_ready) return;

    // สลับเฟรมหายใจอัตโนมัติ (idle_0..idle_3) ทุก 450 ms เมื่อมีไฟล์บน SD Card
    sAnimAccumMs += elapsedMs;
    if (sAnimAccumMs >= 450) {
        sAnimAccumMs = 0;
        if (sUsingSdRobot && sCurrentPose == "idle") {
            sIdleFrame = (sIdleFrame + 1) % 4;
            char fname[32];
            snprintf(fname, sizeof(fname), "idle_%d.565", sIdleFrame);
            loadRobotFrameFromSd(fname);
        }
    }

    // เดินเวลานับถอยหลังทุก 1 วินาที
    if (sTimerRunning && sTimerSec > 0) {
        sTimerAccumMs += elapsedMs;
        if (sTimerAccumMs >= 1000) {
            sTimerAccumMs -= 1000;
            --sTimerSec;
            updateTimerLabel();
            if (sTimerSec == 0) {
                sTimerRunning = false;
                setSubtitle("หมดเวลานับถอยหลังแล้วครับ!");
            }
        }
    }

    lv_tick_inc(elapsedMs);
    lv_timer_handler();
}

}  // namespace javit::ui
