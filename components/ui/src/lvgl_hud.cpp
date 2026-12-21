#include "lvgl_hud.h"

#include "board_pins.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "lvgl.h"

#include <string.h>

namespace javit::ui {

namespace {
constexpr const char* kTag = "LvglHud";

BoardHal* sHal = nullptr;
AudioEq15Band* sEq = nullptr;
TuyaSwitchController* sSwitches = nullptr;

void flushCb(lv_display_t* disp, const lv_area_t* area, uint8_t* pxMap) {
    if (sHal && sHal->framebuffer(0)) {
        uint16_t* fb = sHal->framebuffer(0);
        const int32_t w = area->x2 - area->x1 + 1;
        const int32_t h = area->y2 - area->y1 + 1;
        const uint16_t* src = reinterpret_cast<const uint16_t*>(pxMap);
        for (int32_t row = 0; row < h; ++row) {
            const int32_t y = area->y1 + row;
            if (y >= 0 && y < board_cfg::kLcdHeight) {
                memcpy(fb + y * board_cfg::kLcdWidth + area->x1, src + row * w, static_cast<size_t>(w) * sizeof(uint16_t));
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

void eqSliderEventCb(lv_event_t* e) {
    if (!sEq) return;
    lv_obj_t* slider = static_cast<lv_obj_t*>(lv_event_get_target(e));
    const intptr_t band = reinterpret_cast<intptr_t>(lv_event_get_user_data(e));
    const int32_t val = lv_slider_get_value(slider);
    sEq->setBandGain(static_cast<int>(band), static_cast<float>(val));
}

void buildStarkHudWidgets() {
    lv_obj_t* scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x02060E), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    // แถบหัวข้อ Stark HUD ด้านบน
    lv_obj_t* top = lv_obj_create(scr);
    lv_obj_set_size(top, board_cfg::kLcdWidth, 54);
    lv_obj_align(top, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(top, lv_color_hex(0x05101E), 0);
    lv_obj_set_style_border_color(top, lv_color_hex(0x00E5FF), 0);
    lv_obj_set_style_border_width(top, 1, 0);
    lv_obj_set_style_radius(top, 0, 0);

    lv_obj_t* title = lv_label_create(top);
    lv_label_set_text(title, "J.A.V.I.T. MARK-S31 // STARK HUD 1024x600");
    lv_obj_set_style_text_color(title, lv_color_hex(0x00E5FF), 0);
    lv_obj_align(title, LV_ALIGN_LEFT_MID, 10, 0);

    // Tabview สำหรับสลับหน้า: Home / 15-Band EQ / Tuya Switches / CCTV
    lv_obj_t* tv = lv_tabview_create(scr);
    lv_tabview_set_tab_bar_size(tv, 44);
    lv_obj_set_size(tv, board_cfg::kLcdWidth, board_cfg::kLcdHeight - 54);
    lv_obj_align(tv, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(tv, lv_color_hex(0x02060E), 0);

    lv_obj_t* tabHome = lv_tabview_add_tab(tv, "HUD Home");
    lv_obj_t* tabEq   = lv_tabview_add_tab(tv, "Pro EQ 15-Band");
    lv_obj_t* tabSw   = lv_tabview_add_tab(tv, "Tuya Switches");
    lv_obj_t* tabCam  = lv_tabview_add_tab(tv, "CCTV & Timer");

    // 1. หน้า Home
    lv_obj_t* lblHome = lv_label_create(tabHome);
    lv_label_set_text(lblHome, "JAVIT MARK-S31 Ready\nWeb Config: http://192.168.4.1 (SSID: JAVIT-S31-Setup)");
    lv_obj_set_style_text_color(lblHome, lv_color_hex(0xE6FBFF), 0);
    lv_obj_center(lblHome);

    // 2. หน้า Pro EQ 15 แบนด์ (สไลเดอร์แนวตั้งครบ 15 ย่านความถี่ แตะลากได้จริง!)
    static const char* kFreqLabels[15] = {
        "25", "40", "63", "100", "160", "250", "400", "630",
        "1k", "1.6k", "2.5k", "4k", "6.3k", "10k", "16k"
    };
    for (int i = 0; i < 15; ++i) {
        const int x = 18 + i * 64;
        lv_obj_t* sl = lv_slider_create(tabEq);
        lv_slider_set_range(sl, -12, 12);
        lv_slider_set_value(sl, sEq ? static_cast<int32_t>(sEq->bandGain(i)) : 0, LV_ANIM_OFF);
        lv_obj_set_size(sl, 18, 280);
        lv_obj_set_pos(sl, x + 16, 36);
        lv_obj_set_style_bg_color(sl, lv_color_hex(0x081C32), LV_PART_MAIN);
        lv_obj_set_style_bg_color(sl, lv_color_hex(0x00E5FF), LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(sl, lv_color_hex(0xFFB703), LV_PART_KNOB);
        lv_obj_add_event_cb(sl, eqSliderEventCb, LV_EVENT_VALUE_CHANGED, reinterpret_cast<void*>(static_cast<intptr_t>(i)));

        lv_obj_t* lb = lv_label_create(tabEq);
        lv_label_set_text(lb, kFreqLabels[i]);
        lv_obj_set_style_text_color(lb, lv_color_hex(0x79A7BE), 0);
        lv_obj_set_pos(lb, x + 8, 330);
    }

    // 3. หน้า Tuya Switches (4x2 ปุ่มใหญ่)
    for (int i = 0; i < 8; ++i) {
        lv_obj_t* btn = lv_button_create(tabSw);
        lv_obj_set_size(btn, 224, 170);
        lv_obj_set_pos(btn, 20 + (i % 4) * 242, 20 + (i / 4) * 190);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x081C32), 0);
        lv_obj_set_style_border_color(btn, lv_color_hex(0x00E5FF), 0);
        lv_obj_set_style_border_width(btn, 2, 0);
        lv_obj_t* bl = lv_label_create(btn);
        lv_label_set_text_fmt(bl, "Switch #%d", i + 1);
        lv_obj_center(bl);
    }

    // 4. หน้า CCTV & Timer
    lv_obj_t* lblCam = lv_label_create(tabCam);
    lv_label_set_text(lblCam, "CCTV Direct JPEG Feed (HiLook / Hikvision / Reolink)\nConfigure Camera URL via Web Config");
    lv_obj_set_style_text_color(lblCam, lv_color_hex(0xFFB703), 0);
    lv_obj_center(lblCam);
}

}  // namespace

bool LvglStarkHud::init(BoardHal& hal, AudioEq15Band& eq, TuyaSwitchController& switches) {
    _hal = &hal;
    _eq = &eq;
    _switches = &switches;
    sHal = _hal;
    sEq = _eq;
    sSwitches = _switches;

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
    ESP_LOGI(kTag, "LVGL v9 Stark HUD ready (%dx%d)", board_cfg::kLcdWidth, board_cfg::kLcdHeight);
    return true;
}

void LvglStarkHud::tickAndRender(uint32_t elapsedMs) {
    if (!_ready) return;
    lv_tick_inc(elapsedMs);
    lv_timer_handler();
}

}  // namespace javit::ui
