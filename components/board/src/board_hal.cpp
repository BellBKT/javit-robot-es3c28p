#include "board_hal.h"

#include "board_pins.h"
#include "sd_guard.h"

#include "esp_heap_caps.h"
#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "BoardHal";
}  // namespace

bool BoardHal::init() {
    SdLock::init();

#if !JAVIT_BOARD_PINS_VERIFIED
    ESP_LOGW(kTag, "board_pins.h is not yet verified against vendor schematic — hardware init running in safe stub mode");
#endif

    _st.displayReady = initDisplay();
    _st.touchReady = initTouch();
    _st.audioReady = initAudio();
    _st.sdReady = initStorage();
    _st.netReady = initNetwork();
    return _st.displayReady;
}

bool BoardHal::initDisplay() {
    const size_t fbBytes = (size_t)board_cfg::kLcdWidth * board_cfg::kLcdHeight * sizeof(uint16_t);
    for (int i = 0; i < 2; ++i) {
        _fb[i] = static_cast<uint16_t*>(heap_caps_aligned_calloc(64, 1, fbBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        if (!_fb[i]) {
            ESP_LOGE(kTag, "Failed to allocate PSRAM framebuffer %d (%u bytes)", i, (unsigned)fbBytes);
            return false;
        }
    }
#if JAVIT_BOARD_PINS_VERIFIED
    // TODO: ผูก esp_lcd_new_rgb_panel / esp_lcd_new_panel_dpi + PPA accelerator ตามบอร์ดจริง
    return true;
#else
    ESP_LOGI(kTag, "Allocated dual 1024x600 PSRAM framebuffers (%u KB each); awaiting verified LCD pins",
             (unsigned)(fbBytes / 1024));
    return true;
#endif
}

bool BoardHal::initTouch() {
#if JAVIT_BOARD_PINS_VERIFIED
    // TODO: เริ่มต้น I2C + GT911 (0x5D) ตามขาใน board_pins.h
    return true;
#else
    return false;
#endif
}

bool BoardHal::initAudio() {
#if JAVIT_BOARD_PINS_VERIFIED
    // TODO: เริ่มต้น I2S + ไมโครโฟนคู่ + ASRC ตามขาใน board_pins.h
    return true;
#else
    return false;
#endif
}

bool BoardHal::initStorage() {
#if JAVIT_BOARD_PINS_VERIFIED
    // TODO: mount SD/MMC ที่ /sdcard ภายใต้ SdGuard
    return true;
#else
    return false;
#endif
}

bool BoardHal::initNetwork() {
    // TODO: เริ่มต้น Wi-Fi 6 (802.11ax) และ Ethernet 100Mbps (fallback อัตโนมัติ)
    return false;
}

void BoardHal::setBacklight(uint8_t percent) {
    (void)percent;
#if JAVIT_BOARD_PINS_VERIFIED
    // TODO: ควบคุม LEDC PWM ที่ board_cfg::kPinLcdBl
#endif
}

BoardStatus BoardHal::status() const {
    BoardStatus out = _st;
    out.freeInternalKb = (uint32_t)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024);
    out.freePsramKb = (uint32_t)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024);
    return out;
}

uint16_t* BoardHal::framebuffer(int index) const {
    return (index == 0 || index == 1) ? _fb[index] : nullptr;
}

void BoardHal::presentFramebuffer(int index) {
    (void)index;
#if JAVIT_BOARD_PINS_VERIFIED
    // TODO: esp_lcd_panel_draw_bitmap / DMA swap
#endif
}

}  // namespace javit
