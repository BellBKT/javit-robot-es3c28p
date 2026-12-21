/**
 * @file board_pins.h
 * @brief แผนผังขา GPIO สำหรับบอร์ด ESP32-S31 7 นิ้ว (1024x600 IPS Capacitive Touch)
 *
 * คำเตือนความปลอดภัย:
 *   ห้ามเดาหมายเลขขา GPIO เองเด็ดขาด! เมื่อได้รับ Schematic / Demo Code จากผู้ขายแล้ว
 *   ให้กรอกหมายเลขขาจริงลงในไฟล์นี้ แล้วเปลี่ยน JAVIT_BOARD_PINS_VERIFIED เป็น 1
 */

#pragma once

#include <stdint.h>

// เปลี่ยนเป็น 1 เมื่อกรอกขา GPIO ครบตาม Schematic จริงของบอร์ดแล้ว
#define JAVIT_BOARD_PINS_VERIFIED 0

// ความละเอียดหน้าจอแนวนอน (Landscape)
namespace board_cfg {

constexpr int kLcdWidth = 1024;
constexpr int kLcdHeight = 600;
constexpr int kLcdBpp = 16;  // RGB565 (1 เฟรม = 1,228,800 ไบต์ ~ 1.17 MB ใน 16MB Octal PSRAM)

// ประเภทบัสจอ (0 = RGB Parallel 16-bit, 1 = MIPI-DSI)
constexpr int kLcdBusType = 0;

// ---- จอแสดงผล RGB Parallel / Backlight (กรอกตาม Schematic จริง) ----
constexpr int kPinLcdBl = -1;
constexpr int kPinLcdRst = -1;
constexpr int kPinLcdPclk = -1;
constexpr int kPinLcdHsync = -1;
constexpr int kPinLcdVsync = -1;
constexpr int kPinLcdDe = -1;

// ---- ทัชสกรีนแบบ Capacitive (มักใช้ GT911 / CST ผ่าน I2C) ----
constexpr int kPinI2cSda = -1;
constexpr int kPinI2cScl = -1;
constexpr int kPinTouchInt = -1;
constexpr int kPinTouchRst = -1;
constexpr uint8_t kTouchI2cAddr = 0x5D;

// ---- ระบบเสียง I2S + ไมโครโฟนคู่ + ASRC ----
constexpr int kPinI2sMclk = -1;
constexpr int kPinI2sBclk = -1;
constexpr int kPinI2sWs = -1;
constexpr int kPinI2sDout = -1;
constexpr int kPinI2sDin = -1;
constexpr int kPinAmpEn = -1;

// ---- การ์ด SD (SD/MMC 4-bit หรือ 1-bit) ----
constexpr int kPinSdClk = -1;
constexpr int kPinSdCmd = -1;
constexpr int kPinSdD0 = -1;
constexpr int kPinSdD1 = -1;
constexpr int kPinSdD2 = -1;
constexpr int kPinSdD3 = -1;

// ---- Ethernet 100Mbps (RMII) ----
constexpr int kPinEthMdc = -1;
constexpr int kPinEthMdio = -1;
constexpr int kPinEthPhyRst = -1;

}  // namespace board_cfg
