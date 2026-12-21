/**
 * @file board_pins.h
 * @brief แผนผังขา GPIO จริงสำหรับบอร์ด GUITION JC1060F570C (JC1060F570C-I-W / I-W-Y)
 *        ESP32-S31-WROOM-3-N16R16V + จอ 7 นิ้ว IPS 1024x600 16-bit RGB Parallel (JD9165)
 *        + ทัช GT911 (I2C0 0x5D) + เสียง ES8389 (I2S0 TDM) + แอมป์ลำโพง (GPIO 42)
 *
 * อ้างอิงจากบอร์ดจริงที่ทดสอบแล้ว: tangeai/xiaotai-esp32 (boards/guition/jc1060f570c/board.cc)
 */

#pragma once

#include <stdint.h>

// ยืนยันขาพินจริงของบอร์ด GUITION JC1060F570C แล้ว
#define JAVIT_BOARD_PINS_VERIFIED 1

namespace board_cfg {

constexpr const char* kBoardModel = "GUITION JC1060F570C (ESP32-S31)";

// ---- หน้าจอ 7 นิ้ว IPS 1024x600 (16-bit RGB565 Parallel, JD9165 ไม่ต้องส่งคำสั่ง init) ----
constexpr int kLcdWidth = 1024;
constexpr int kLcdHeight = 600;
constexpr int kLcdBpp = 16;
constexpr int kLcdBusType = 0;  // 0 = 16-bit Parallel RGB

constexpr uint32_t kLcdPclkHz = 34000000;
constexpr bool kLcdPclkActiveNeg = true;
constexpr int kLcdHsyncPulse = 24;
constexpr int kLcdHsyncBackPorch = 160;
constexpr int kLcdHsyncFrontPorch = 136;
constexpr int kLcdVsyncPulse = 1;
constexpr int kLcdVsyncBackPorch = 23;
constexpr int kLcdVsyncFrontPorch = 11;

constexpr int kPinLcdPclk = 40;
constexpr int kPinLcdDe = 43;
constexpr int kPinLcdHsync = 44;
constexpr int kPinLcdVsync = 45;
constexpr int kPinLcdDisp = -1;
constexpr int kPinLcdRst = -1;

// สายข้อมูลสี RGB565 16 เส้น (D0..D15)
constexpr int kLcdDataPins[16] = {
    36, 37, 38, 39, 46, 7, 35, 48,
    49, 50, 51, 4,  5,  0, 1,  6
};

// ไฟ Backlight (LEDC PWM 20 kHz, 10-bit)
constexpr int kPinLcdBl = 52;
constexpr uint32_t kLcdBlPwmHz = 20000;

// ---- บัส I2C0 ใช้ร่วมกันระหว่าง ทัช GT911 และ ชิปเสียง ES8389 (400 kHz) ----
constexpr int kI2cPort = 0;
constexpr int kPinI2cSda = 2;
constexpr int kPinI2cScl = 3;
constexpr uint32_t kI2cFreqHz = 400000;

// ทัชสกรีน Capacitive GT911 (INT และ RST ไม่ได้ต่อขา ใช้ primary address 0x5D)
constexpr uint8_t kTouchI2cAddr = 0x5D;
constexpr int kPinTouchInt = -1;
constexpr int kPinTouchRst = -1;

// ---- ระบบเสียง ES8389 Codec (I2S0, ใช้ BCLK โดยไม่ใช้ MCLK, รองรับ TDM 4-slot Echo Ref) ----
constexpr int kI2sPort = 0;
constexpr int kPinI2sMclk = -1;
constexpr int kPinI2sBclk = 54;
constexpr int kPinI2sWs = 47;
constexpr int kPinI2sDout = 16;
constexpr int kPinI2sDin = 56;
constexpr int kPinAmpEn = 42;
constexpr uint32_t kAudioSampleRate = 16000;

// ---- การ์ด SD / Ethernet (เติมเพิ่มเติมเมื่อตรวจ Schematic ฉบับเต็มของบอร์ด) ----
constexpr int kPinSdClk = -1;
constexpr int kPinSdCmd = -1;
constexpr int kPinSdD0 = -1;
constexpr int kPinSdD1 = -1;
constexpr int kPinSdD2 = -1;
constexpr int kPinSdD3 = -1;

constexpr int kPinEthMdc = -1;
constexpr int kPinEthMdio = -1;
constexpr int kPinEthPhyRst = -1;

}  // namespace board_cfg
