/**
 * @file SatelliteLink.h
 * @brief รับ-ส่งเสียงกับบอร์ดลูก (ESP32-S3 Super Mini) ผ่าน Wi-Fi UDP
 *
 *   - ฟังพอร์ต UDP 47810 (รับ HELLO / PING / CTRL / MIC 16kHz PCM)
 *   - ส่งกลับพอร์ต UDP 47811 (ส่ง HELLO_ACK / PONG / CTRL / SPK 24kHz PCM)
 *   - ตั้งค่ารหัสลับและโหมดลำโพงใน NVS ("sat") ผ่านคำสั่ง Serial `sat`
 */
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#include "SatelliteProtocol.h"

class SatelliteLink {
public:
    enum class Event : uint8_t { None, Start, Stop, Interrupt };

    /** โหลดค่าจาก NVS (เรียกครั้งเดียวใน setup) */
    void begin();

    /** เรียกในลูปของ AgentController (non-blocking) */
    void poll(bool wifiUp);

    /** อ่านคำสั่ง CTRL ถัดไปจากบอร์ดลูก */
    Event takeEvent();

    /** อ่านเสียงไมค์ 16kHz จากบอร์ดลูก (คืนจำนวน sample ที่ได้) */
    size_t readMic(int16_t* dst, size_t maxSamples);
    size_t micAvailable() const;
    void clearMic();

    /** ส่งเสียงตอบ 24kHz จาก Gemini ไปให้บอร์ดลูกเล่น */
    void sendSpeaker(const int16_t* pcm, size_t samples);

    /** ส่งคำสั่ง CTRL ไปให้บอร์ดลูก */
    void sendCtrl(satproto::CtrlCode code);

    bool connected() const;
    bool mirrorLocal() const { return _mirrorLocal; }
    void setMirrorLocal(bool on);

    void setKey(const char* key);
    void clearKey();
    bool hasKey() const { return _key[0] != '\0'; }

    void describe(JsonObject out) const;

private:
    bool sendRaw(const IPAddress& dst, satproto::MsgType type, const void* payload, uint16_t len);
    void pushEvent(Event e);

    WiFiUDP _udp;
    bool _started = false;
    char _key[48] = "";
    bool _mirrorLocal = false;  // false = เสียงตอบดังที่บอร์ดลูกอย่างเดียว, true = ดังทั้งสองบอร์ด

    IPAddress _satIp;
    bool _linked = false;
    uint32_t _lastRxMs = 0;
    uint16_t _txSeq = 0;

    // คิว Event เล็ก ๆ (8 ช่อง)
    Event _evQ[8] = {};
    uint8_t _evHead = 0, _evTail = 0;

    // Ring buffer สำหรับเสียงไมค์ 16kHz จากบอร์ดลูก (64 KB = ~2 วินาที ใน PSRAM)
    int16_t* _micBuf = nullptr;
    size_t _micCap = 0;
    size_t _micHead = 0;
    size_t _micTail = 0;
    size_t _micCount = 0;

    uint32_t _micRxPkts = 0;
    uint32_t _spkTxPkts = 0;
};

extern SatelliteLink gSatellite;
