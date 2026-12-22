// ขาของบอร์ดลูก JAVIT (ESP32-S3 Super Mini) - ดู README.md
#pragma once

// INMP441 (I2S0 รับเสียง)
constexpr int PIN_MIC_SCK = 4;
constexpr int PIN_MIC_WS  = 5;
constexpr int PIN_MIC_SD  = 6;

// MAX98357A (I2S1 ส่งเสียง)
constexpr int PIN_SPK_BCLK = 7;
constexpr int PIN_SPK_LRC  = 8;
constexpr int PIN_SPK_DIN  = 9;
constexpr int PIN_SPK_SD   = 10;   // HIGH = เปิดแอมป์, LOW = ปิด

// ปุ่มกดพูด (ต่อลง GND) และ RGB LED บนบอร์ด
constexpr int PIN_BUTTON = 1;
constexpr int PIN_LED    = 48;     // WS2812
