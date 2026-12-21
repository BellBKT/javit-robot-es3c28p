/**
 * @file stark_hud.h
 * @brief ตัววาดกราฟิก Stark HUD (RGB565) สำหรับเฟรมบัฟเฟอร์ 1024x600 ใน PSRAM
 *        ออกแบบให้พร้อมเปลี่ยนไปใช้ PPA Hardware Accelerator ของ ESP32-S31 ได้ทันที
 */

#pragma once

#include "ui_types.h"

#include <stdint.h>

namespace javit::ui {

class StarkHudDraw {
public:
    static void clearGrid(uint16_t* fb, uint16_t bgCol = kColBg, uint16_t gridCol = 0x00A4);
    static void fillRect(uint16_t* fb, int x, int y, int w, int h, uint16_t col);
    static void drawHLine(uint16_t* fb, int x, int y, int w, uint16_t col);
    static void drawVLine(uint16_t* fb, int x, int y, int h, uint16_t col);
    static void drawHudCard(uint16_t* fb, int x, int y, int w, int h, uint16_t borderCol = kColCyan);
    static void drawArcRings(uint16_t* fb, int cx, int cy, int radius, float angleRad, uint16_t accentCol);
    static void drawEq15Bars(uint16_t* fb, int x, int y, int w, int h, const float gainsDb[15]);
};

}  // namespace javit::ui
