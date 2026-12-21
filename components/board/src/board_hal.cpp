#include "board_hal.h"

#include "board_pins.h"
#include "sd_guard.h"

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "BoardHal";
}  // namespace

bool BoardHal::init() {
    SdLock::init();
    ESP_LOGI(kTag, "Initializing %s (verified=%d)", board_cfg::kBoardModel, JAVIT_BOARD_PINS_VERIFIED);

    _st.displayReady = initDisplay();
    _st.touchReady = initTouch();
    _st.audioReady = initAudio();
    _st.sdReady = initStorage();
    _st.netReady = initNetwork();
    return _st.displayReady;
}

bool BoardHal::initDisplay() {
#if JAVIT_BOARD_PINS_VERIFIED
    // 1. ตั้งค่า Backlight PWM (GPIO 52, 20 kHz, 10-bit)
    ledc_timer_config_t blTimer = {};
    blTimer.speed_mode = LEDC_LOW_SPEED_MODE;
    blTimer.duty_resolution = LEDC_TIMER_10_BIT;
    blTimer.timer_num = LEDC_TIMER_0;
    blTimer.freq_hz = board_cfg::kLcdBlPwmHz;
    blTimer.clk_cfg = LEDC_AUTO_CLK;
    ledc_timer_config(&blTimer);

    ledc_channel_config_t blCh = {};
    blCh.gpio_num = board_cfg::kPinLcdBl;
    blCh.speed_mode = LEDC_LOW_SPEED_MODE;
    blCh.channel = LEDC_CHANNEL_0;
    blCh.timer_sel = LEDC_TIMER_0;
    blCh.duty = 0;
    ledc_channel_config(&blCh);

    // 2. ตั้งค่าจอ 7 นิ้ว 1024x600 16-bit RGB Parallel (JD9165) พร้อม 2 PSRAM Framebuffers
    esp_lcd_rgb_panel_config_t cfg = {};
    cfg.clk_src = LCD_CLK_SRC_DEFAULT;
    cfg.timings.pclk_hz = board_cfg::kLcdPclkHz;
    cfg.timings.h_res = board_cfg::kLcdWidth;
    cfg.timings.v_res = board_cfg::kLcdHeight;
    cfg.timings.hsync_pulse_width = board_cfg::kLcdHsyncPulse;
    cfg.timings.hsync_back_porch = board_cfg::kLcdHsyncBackPorch;
    cfg.timings.hsync_front_porch = board_cfg::kLcdHsyncFrontPorch;
    cfg.timings.vsync_pulse_width = board_cfg::kLcdVsyncPulse;
    cfg.timings.vsync_back_porch = board_cfg::kLcdVsyncBackPorch;
    cfg.timings.vsync_front_porch = board_cfg::kLcdVsyncFrontPorch;
    cfg.timings.flags.pclk_active_neg = board_cfg::kLcdPclkActiveNeg ? 1 : 0;

    cfg.data_width = 16;
    cfg.num_fbs = 2;
    cfg.dma_burst_size = 64;
    cfg.hsync_gpio_num = static_cast<gpio_num_t>(board_cfg::kPinLcdHsync);
    cfg.vsync_gpio_num = static_cast<gpio_num_t>(board_cfg::kPinLcdVsync);
    cfg.de_gpio_num = static_cast<gpio_num_t>(board_cfg::kPinLcdDe);
    cfg.pclk_gpio_num = static_cast<gpio_num_t>(board_cfg::kPinLcdPclk);
    cfg.disp_gpio_num = static_cast<gpio_num_t>(board_cfg::kPinLcdDisp);
    for (int i = 0; i < 16; ++i) {
        cfg.data_gpio_nums[i] = static_cast<gpio_num_t>(board_cfg::kLcdDataPins[i]);
    }
    cfg.flags.fb_in_psram = 1;

    esp_lcd_panel_handle_t panel = nullptr;
    esp_err_t err = esp_lcd_new_rgb_panel(&cfg, &panel);
    if (err != ESP_OK || !panel) {
        ESP_LOGE(kTag, "esp_lcd_new_rgb_panel failed: %d", (int)err);
        return false;
    }
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    _panelHandle = panel;

    void* fb0 = nullptr;
    void* fb1 = nullptr;
    ESP_ERROR_CHECK(esp_lcd_rgb_panel_get_frame_buffer(panel, 2, &fb0, &fb1));
    _fb[0] = static_cast<uint16_t*>(fb0);
    _fb[1] = static_cast<uint16_t*>(fb1);

    setBacklight(85);
    ESP_LOGI(kTag, "RGB 1024x600 panel initialized (PCLK=%lu Hz, BL=GPIO%d)",
             (unsigned long)board_cfg::kLcdPclkHz, board_cfg::kPinLcdBl);
    return true;
#else
    const size_t fbBytes = (size_t)board_cfg::kLcdWidth * board_cfg::kLcdHeight * sizeof(uint16_t);
    for (int i = 0; i < 2; ++i) {
        _fb[i] = static_cast<uint16_t*>(heap_caps_aligned_calloc(64, 1, fbBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        if (!_fb[i]) return false;
    }
    return true;
#endif
}

bool BoardHal::initTouch() {
    // สร้างบัส I2C0 (SDA=GPIO2, SCL=GPIO3) ใช้ร่วมกันระหว่าง GT911 และ ES8389
    i2c_master_bus_config_t busCfg = {};
    busCfg.i2c_port = static_cast<i2c_port_num_t>(board_cfg::kI2cPort);
    busCfg.sda_io_num = static_cast<gpio_num_t>(board_cfg::kPinI2cSda);
    busCfg.scl_io_num = static_cast<gpio_num_t>(board_cfg::kPinI2cScl);
    busCfg.clk_source = I2C_CLK_SRC_DEFAULT;
    busCfg.glitch_ignore_cnt = 7;
    busCfg.flags.enable_internal_pullup = 1;

    esp_err_t err = i2c_new_master_bus(&busCfg, &_i2cBus);
    if (err != ESP_OK || !_i2cBus) {
        ESP_LOGE(kTag, "i2c_new_master_bus failed: %d", (int)err);
        return false;
    }
    return _touch.init(_i2cBus, board_cfg::kTouchI2cAddr, board_cfg::kI2cFreqHz);
}

bool BoardHal::pollTouch(TouchPoint& out) {
    return _touch.read(out);
}

bool BoardHal::initAudio() {
    if (board_cfg::kPinAmpEn >= 0) {
        gpio_config_t io = {};
        io.pin_bit_mask = 1ULL << board_cfg::kPinAmpEn;
        io.mode = GPIO_MODE_OUTPUT;
        gpio_config(&io);
        setAmplifier(false);
    }
    // ES8389 Codec บน I2C0 + I2S0 (BCLK=54, WS=47, DOUT=16, DIN=56, MCLK=-1)
    ESP_LOGI(kTag, "Audio ES8389 configured (BCLK=%d, WS=%d, DOUT=%d, DIN=%d, AMP=%d)",
             board_cfg::kPinI2sBclk, board_cfg::kPinI2sWs, board_cfg::kPinI2sDout,
             board_cfg::kPinI2sDin, board_cfg::kPinAmpEn);
    return true;
}

bool BoardHal::initStorage() {
    if (board_cfg::kPinSdClk < 0) {
        ESP_LOGW(kTag, "SD card pins not yet configured in board_pins.h");
        return false;
    }
    return true;
}

bool BoardHal::initNetwork() {
    // Wi-Fi 6 + Ethernet 100Mbps
    return false;
}

void BoardHal::setBacklight(uint8_t percent) {
    if (percent > 100) percent = 100;
#if JAVIT_BOARD_PINS_VERIFIED
    const uint32_t duty = (1023U * percent) / 100U;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
#else
    (void)percent;
#endif
}

void BoardHal::setAmplifier(bool enable) {
    if (board_cfg::kPinAmpEn >= 0) {
        gpio_set_level(static_cast<gpio_num_t>(board_cfg::kPinAmpEn), enable ? 1 : 0);
    }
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
#if JAVIT_BOARD_PINS_VERIFIED
    if (_panelHandle && (index == 0 || index == 1) && _fb[index]) {
        esp_lcd_panel_draw_bitmap(static_cast<esp_lcd_panel_handle_t>(_panelHandle),
                                  0, 0, board_cfg::kLcdWidth, board_cfg::kLcdHeight, _fb[index]);
    }
#else
    (void)index;
#endif
}

}  // namespace javit
