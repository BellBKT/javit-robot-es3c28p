#include "audio_i2s.h"

#include "board_pins.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

namespace javit {

namespace {
constexpr const char* kTag = "AudioES8389";
constexpr uint8_t kEs8389Addr = 0x10;
}  // namespace

bool AudioI2sEs8389::writeCodecReg(uint8_t reg, uint8_t val) {
    if (!_codecDev) return false;
    uint8_t tx[2] = {reg, val};
    return i2c_master_transmit(_codecDev, tx, 2, 50) == ESP_OK;
}

bool AudioI2sEs8389::initEs8389Codec(i2c_master_bus_handle_t i2cBus) {
    if (!i2cBus) return false;
    i2c_device_config_t devCfg = {};
    devCfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    devCfg.device_address = kEs8389Addr;
    devCfg.scl_speed_hz = board_cfg::kI2cFreqHz;

    if (i2c_master_bus_add_device(i2cBus, &devCfg, &_codecDev) != ESP_OK || !_codecDev) {
        ESP_LOGW(kTag, "ES8389 I2C device attach failed");
        return false;
    }

    // ปลุก ES8389 (ใช้สัญญาณ BCLK แทน MCLK ตามวงจร GUITION JC1060F570C)
    if (writeCodecReg(0x00, 0x80)) {  // Soft reset
        writeCodecReg(0x00, 0x00);
        writeCodecReg(0x01, 0x3F);    // Enable internal clocks
        writeCodecReg(0x02, 0x00);    // Slave mode from BCLK
        ESP_LOGI(kTag, "ES8389 codec responded at I2C 0x%02X", kEs8389Addr);
        return true;
    }
    ESP_LOGW(kTag, "ES8389 did not ACK at 0x%02X (I2S still initialized)", kEs8389Addr);
    return false;
}

bool AudioI2sEs8389::init(i2c_master_bus_handle_t i2cBus, uint32_t sampleRate) {
    initEs8389Codec(i2cBus);

    i2s_chan_config_t chanCfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chanCfg.auto_clear = true;
    esp_err_t err = i2s_new_channel(&chanCfg, &_txChan, &_rxChan);
    if (err != ESP_OK) {
        ESP_LOGE(kTag, "i2s_new_channel failed: %d", (int)err);
        return false;
    }

    i2s_std_config_t stdCfg = {};
    stdCfg.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(sampleRate);
    stdCfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
    stdCfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    stdCfg.gpio_cfg.bclk = static_cast<gpio_num_t>(board_cfg::kPinI2sBclk);
    stdCfg.gpio_cfg.ws   = static_cast<gpio_num_t>(board_cfg::kPinI2sWs);
    stdCfg.gpio_cfg.dout = static_cast<gpio_num_t>(board_cfg::kPinI2sDout);
    stdCfg.gpio_cfg.din  = static_cast<gpio_num_t>(board_cfg::kPinI2sDin);

    if (i2s_channel_init_std_mode(_txChan, &stdCfg) != ESP_OK ||
        i2s_channel_init_std_mode(_rxChan, &stdCfg) != ESP_OK) {
        ESP_LOGE(kTag, "i2s_channel_init_std_mode failed");
        return false;
    }

    i2s_channel_enable(_txChan);
    i2s_channel_enable(_rxChan);
    _ready = true;
    ESP_LOGI(kTag, "I2S0 duplex ready (%lu Hz, BCLK=%d, WS=%d, DOUT=%d, DIN=%d)",
             (unsigned long)sampleRate, board_cfg::kPinI2sBclk, board_cfg::kPinI2sWs,
             board_cfg::kPinI2sDout, board_cfg::kPinI2sDin);
    return true;
}

size_t AudioI2sEs8389::writeSpeaker(const int16_t* stereoPcm, size_t frameCount, uint32_t timeoutMs) {
    if (!_ready || !_txChan || !stereoPcm || frameCount == 0) return 0;
    size_t written = 0;
    i2s_channel_write(_txChan, stereoPcm, frameCount * 2 * sizeof(int16_t), &written, pdMS_TO_TICKS(timeoutMs));
    return written / (2 * sizeof(int16_t));
}

size_t AudioI2sEs8389::readMic(int16_t* pcm, size_t sampleCount, uint32_t timeoutMs) {
    if (!_ready || !_rxChan || !pcm || sampleCount == 0) return 0;
    size_t bytesRead = 0;
    i2s_channel_read(_rxChan, pcm, sampleCount * sizeof(int16_t), &bytesRead, pdMS_TO_TICKS(timeoutMs));
    return bytesRead / sizeof(int16_t);
}

}  // namespace javit
