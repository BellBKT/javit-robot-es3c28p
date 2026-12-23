/**
 * @file CompanionLink.h
 * @brief โมดูลเชื่อมต่อแอปมือถือ JAVIT Mobile Companion (Phase 1)
 *
 *   - TCP Server พอร์ต 47820 (JSON-Lines, 1 client, non-blocking poll ใน AgentController)
 *   - UDP Discovery พอร์ต 47820 (ตอบ "JAVIT_DISCOVER" เพื่อให้ Android ค้นหาอัตโนมัติ)
 *   - mDNS: javit.local (_javit._tcp พอร์ต 47820)
 *   - ไม่สร้าง FreeRTOS Task ใหม่บน Internal RAM (ประหยัด RAM สำหรับ Gemini TLS)
 */
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiServer.h>
#include <WiFiUdp.h>

#include "../ui/Emotion.h"
#include "../ui/UiTypes.h"

class CompanionLink {
public:
    static constexpr uint16_t kPort = 47820;

    enum class CmdKind : uint8_t {
        None,
        Ask,
        Wake,
        Sleep,
        Mute,
        Unmute,
        ToggleMic,
        Volume,
        Interrupt,
        GetHistory,
    };

    struct IncomingCmd {
        CmdKind kind = CmdKind::None;
        int id = 0;
        int val = 0;
        char text[256] = "";
    };

    /** โหลดรหัสลับจาก NVS ("comp") */
    void begin();

    /** เรียกในลูปของ AgentController (non-blocking) */
    void poll(bool wifiUp, const char* agentName, const char* fwVersion);

    /** อ่านคำสั่งถัดไปที่มือถือส่งมา */
    bool takeCommand(IncomingCmd& out);

    /** ส่งสถานะ & อารมณ์ปัจจุบันไปที่มือถือ (ส่งเฉพาะเมื่อเปลี่ยนหรือเมื่อถูกขอ) */
    void publishState(AvatarState avatar, Emotion emotion, int volume, bool muted,
                      int rssi, bool satConnected, const char* audioOwner, bool force = false);

    /** ส่งข้อความแชท (user หรือ assistant) แบบเรียลไทม์ไปที่มือถือ */
    void sendChat(char role, const char* text, bool isFinal, uint32_t ts);

    /** ส่งประวัติแชท 1 รายการ (จากการร้องขอ get_history) */
    void sendHistoryItem(char role, const char* text, uint32_t ts);

    /** ส่งผลตอบรับคำสั่ง (ACK) */
    void sendAck(int id, bool ok, const char* note = nullptr);

    bool connected() const;
    void setKey(const char* key);
    void clearKey();
    bool hasKey() const { return _key[0] != '\0'; }

    void describe(JsonObject out) const;

private:
    bool sendLine(const String& jsonLine);
    void handleLine(const char* line);
    void pollDiscovery(const char* agentName, const char* fwVersion);
    void pushCmd(const IncomingCmd& c);
    static const char* avatarName(AvatarState s);

    WiFiServer _server{kPort};
    WiFiClient _client;
    WiFiUDP _discUdp;
    bool _started = false;
    bool _mdnsStarted = false;
    bool _authed = false;

    char _key[48] = "";
    char _rxBuf[512] = "";
    size_t _rxLen = 0;
    uint32_t _lastRxMs = 0;
    uint32_t _lastStateMs = 0;

    // เก็บค่าล่าสุดเพื่อส่งเฉพาะเมื่อเปลี่ยน
    AvatarState _lastAvatar = AVATAR_BOOT;
    Emotion _lastEmotion = Emotion::Neutral;
    int _lastVol = -1;
    bool _lastMuted = false;
    bool _lastSat = false;
    char _lastOwner[16] = "";
    bool _stateDirty = false;

    // คิวคำสั่งจากมือถือ (4 ช่อง)
    IncomingCmd _cmdQ[4];
    uint8_t _cmdHead = 0, _cmdTail = 0;

    uint32_t _txCount = 0;
    uint32_t _rxCount = 0;
};

extern CompanionLink gCompanion;
