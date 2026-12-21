#include "touch_gt911.h"

#include "board_pins.h"
#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "GT911";
constexpr uint16_t kRegProductId = 0x8140;
constexpr uint16_t kRegStatus    = 0x814E;
constexpr uint16_t kRegPoint1    = 0x8150;
}  // namespace

bool TouchGt911::init(i2c_master_bus_handle_t bus, uint8_t addr, uint32_t hz) {
    if (!bus) return false;
    i2c_device_config_t devCfg = {};
    devCfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    devCfg.device_address = addr;
    devCfg.scl_speed_hz = hz;

    esp_err_t err = i2c_master_bus_add_device(bus, &devCfg, &_dev);
    if (err != ESP_OK || !_dev) {
        ESP_LOGE(kTag, "Failed to add GT911 I2C device (addr=0x%02X): %d", addr, (int)err);
        return false;
    }

    uint8_t pid[4] = {0};
    if (readReg(kRegProductId, pid, sizeof(pid))) {
        ESP_LOGI(kTag, "GT911 detected (PID=%c%c%c%c, addr=0x%02X)", pid[0], pid[1], pid[2], pid[3], addr);
        writeReg8(kRegStatus, 0);
        return true;
    }
    ESP_LOGW(kTag, "GT911 did not respond at 0x%02X (will retry on poll)", addr);
    return true;
}

bool TouchGt911::readReg(uint16_t reg, uint8_t* buf, size_t len) {
    if (!_dev) return false;
    uint8_t addrBuf[2] = {static_cast<uint8_t>(reg >> 8), static_cast<uint8_t>(reg & 0xFF)};
    return i2c_master_transmit_receive(_dev, addrBuf, 2, buf, len, 50) == ESP_OK;
}

bool TouchGt911::writeReg8(uint16_t reg, uint8_t val) {
    if (!_dev) return false;
    uint8_t tx[3] = {static_cast<uint8_t>(reg >> 8), static_cast<uint8_t>(reg & 0xFF), val};
    return i2c_master_transmit(_dev, tx, 3, 50) == ESP_OK;
}

bool TouchGt911::read(TouchPoint& out) {
    out.pressed = false;
    if (!_dev) return false;

    uint8_t status = 0;
    if (!readReg(kRegStatus, &status, 1)) return false;

    const bool ready = (status & 0x80) != 0;
    const uint8_t count = status & 0x0F;
    if (!ready) return false;

    if (count > 0 && count <= 5) {
        uint8_t raw[6] = {0};
        if (readReg(kRegPoint1, raw, sizeof(raw))) {
            int16_t x = static_cast<int16_t>(raw[0] | (raw[1] << 8));
            int16_t y = static_cast<int16_t>(raw[2] | (raw[3] << 8));
            if (x < 0) x = 0;
            if (x >= board_cfg::kLcdWidth) x = board_cfg::kLcdWidth - 1;
            if (y < 0) y = 0;
            if (y >= board_cfg::kLcdHeight) y = board_cfg::kLcdHeight - 1;
            out.pressed = true;
            out.x = x;
            out.y = y;
        }
    }
    writeReg8(kRegStatus, 0);
    return true;
}

}  // namespace javit
