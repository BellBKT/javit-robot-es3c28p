/**
 * @file touch_gt911.h
 * @brief ไดรเวอร์ทัชสกรีน Capacitive GT911 (I2C0 0x5D, 1024x600) สำหรับ GUITION JC1060F570C
 */

#pragma once

#include "driver/i2c_master.h"
#include <stdint.h>

namespace javit {

struct TouchPoint {
    bool pressed = false;
    int16_t x = 0;
    int16_t y = 0;
};

class TouchGt911 {
public:
    bool init(i2c_master_bus_handle_t bus, uint8_t addr = 0x5D, uint32_t hz = 400000);
    bool read(TouchPoint& out);

private:
    bool readReg(uint16_t reg, uint8_t* buf, size_t len);
    bool writeReg8(uint16_t reg, uint8_t val);

    i2c_master_dev_handle_t _dev = nullptr;
};

}  // namespace javit
