/**
 * @file CompanionLink.cpp
 * @brief โมดูลเชื่อมต่อแอปมือถือ JAVIT Mobile Companion (TCP 47820 + UDP Discovery + mDNS)
 */
#include "CompanionLink.h"

#include <ESPmDNS.h>
#include <Preferences.h>
#include <mbedtls/md.h>

#include "../util/JsonAlloc.h"

CompanionLink gCompanion;

namespace {
constexpr uint32_t kClientTimeoutMs = 25000;  // เงียบเกิน 25 วิ ตัดการเชื่อมต่อ
constexpr uint32_t kStateRefreshMs  = 5000;   // ส่งซ้ำทุก 5 วิ เพื่ออัปเดต RSSI

bool verifyKey(const char* expectedKey, const char* gotKey) {
    if (!expectedKey || !expectedKey[0]) return true;
    if (!gotKey) return false;
    return strcmp(expectedKey, gotKey) == 0;
}
}  // namespace

const char* CompanionLink::avatarName(AvatarState s) {
    switch (s) {
        case AVATAR_BOOT:       return "boot";
        case AVATAR_CONNECTING: return "connecting";
        case AVATAR_IDLE:       return "idle";
        case AVATAR_LISTENING:  return "listening";
        case AVATAR_THINKING:   return "thinking";
        case AVATAR_SPEAKING:   return "speaking";
        case AVATAR_ERROR:      return "error";
        case AVATAR_SLEEP:      return "sleep";
        case AVATAR_SETUP:      return "setup";
        default:                return "idle";
    }
}

void CompanionLink::begin() {
    Preferences p;
    if (p.begin("comp", true)) {
        p.getString("key", _key, sizeof(_key));
        p.end();
    }
}

void CompanionLink::setKey(const char* key) {
    if (!key) key = "";
    strncpy(_key, key, sizeof(_key) - 1);
    _key[sizeof(_key) - 1] = '\0';
    Preferences p;
    if (p.begin("comp", false)) {
        p.putString("key", _key);
        p.end();
    }
    if (_client && _client.connected()) _client.stop();
    _authed = false;
}

void CompanionLink::clearKey() {
    setKey("");
}

bool CompanionLink::connected() const {
    return _started && const_cast<WiFiClient&>(_client).connected() && _authed;
}

void CompanionLink::pushCmd(const IncomingCmd& c) {
    const uint8_t next = (uint8_t)((_cmdHead + 1) & 3);
    if (next == _cmdTail) return;
    _cmdQ[_cmdHead] = c;
    _cmdHead = next;
}

bool CompanionLink::takeCommand(IncomingCmd& out) {
    if (_cmdHead == _cmdTail) return false;
    out = _cmdQ[_cmdTail];
    _cmdTail = (uint8_t)((_cmdTail + 1) & 3);
    return true;
}

bool CompanionLink::sendLine(const String& jsonLine) {
    if (!_client || !_client.connected()) return false;
    _client.print(jsonLine);
    _client.print('\n');
    _txCount++;
    return true;
}

void CompanionLink::sendAck(int id, bool ok, const char* note) {
    if (!connected()) return;
    JsonDocument d(JsonPsramAllocator::instance());
    d["t"] = "ack";
    d["id"] = id;
    d["ok"] = ok;
    if (note && note[0]) d["msg"] = note;
    String s;
    serializeJson(d, s);
    sendLine(s);
}

void CompanionLink::sendChat(char role, const char* text, bool isFinal, uint32_t ts) {
    if (!connected() || !text || !text[0]) return;
    JsonDocument d(JsonPsramAllocator::instance());
    d["t"] = "chat";
    char r[2] = {role, '\0'};
    d["role"] = r;
    d["text"] = text;
    d["final"] = isFinal;
    d["ts"] = ts;
    String s;
    serializeJson(d, s);
    sendLine(s);
}

void CompanionLink::sendHistoryItem(char role, const char* text, uint32_t ts) {
    if (!connected() || !text || !text[0]) return;
    JsonDocument d(JsonPsramAllocator::instance());
    d["t"] = "history";
    char r[2] = {role, '\0'};
    d["role"] = r;
    d["text"] = text;
    d["ts"] = ts;
    String s;
    serializeJson(d, s);
    sendLine(s);
}

void CompanionLink::publishState(AvatarState avatar, Emotion emotion, int volume, bool muted,
                                 int rssi, bool satConnected, const char* audioOwner, bool force) {
    if (!connected()) return;
    if (!audioOwner) audioOwner = "robot";
    const uint32_t now = millis();
    const bool changed = force || _stateDirty ||
                         avatar != _lastAvatar || emotion != _lastEmotion ||
                         volume != _lastVol || muted != _lastMuted ||
                         satConnected != _lastSat || strcmp(audioOwner, _lastOwner) != 0;
    if (!changed && (now - _lastStateMs) < kStateRefreshMs) return;

    _lastAvatar = avatar;
    _lastEmotion = emotion;
    _lastVol = volume;
    _lastMuted = muted;
    _lastSat = satConnected;
    strncpy(_lastOwner, audioOwner, sizeof(_lastOwner) - 1);
    _lastOwner[sizeof(_lastOwner) - 1] = '\0';
    _stateDirty = false;
    _lastStateMs = now;

    JsonDocument d(JsonPsramAllocator::instance());
    d["t"] = "state";
    d["avatar"] = avatarName(avatar);
    d["emotion"] = emotionName(emotion);
    d["vol"] = volume;
    d["muted"] = muted;
    d["rssi"] = rssi;
    d["sat"] = satConnected;
    d["owner"] = _lastOwner;
    String s;
    serializeJson(d, s);
    sendLine(s);
}

void CompanionLink::handleLine(const char* line) {
    if (!line || !line[0]) return;
    JsonDocument d(JsonPsramAllocator::instance());
    if (deserializeJson(d, line)) return;

    const char* type = d["t"] | "";
    _lastRxMs = millis();
    _rxCount++;

    if (!strcmp(type, "hello")) {
        const char* k = d["key"] | "";
        if (verifyKey(_key, k)) {
            _authed = true;
            _stateDirty = true;
            JsonDocument r(JsonPsramAllocator::instance());
            r["t"] = "hello_ack";
            r["ok"] = true;
            r["udp_port"] = 47810;
            String s;
            serializeJson(r, s);
            sendLine(s);
            Serial.printf("[Comp] แอปมือถือยืนยันตัวตนสำเร็จ (%s)\n", _client.remoteIP().toString().c_str());
        } else {
            JsonDocument r(JsonPsramAllocator::instance());
            r["t"] = "hello_ack";
            r["ok"] = false;
            r["msg"] = "bad key";
            String s;
            serializeJson(r, s);
            sendLine(s);
            _client.stop();
        }
        return;
    }

    if (!_authed) return;

    if (!strcmp(type, "ping")) {
        JsonDocument r(JsonPsramAllocator::instance());
        r["t"] = "pong";
        r["ms"] = millis();
        String s;
        serializeJson(r, s);
        sendLine(s);
        return;
    }

    if (!strcmp(type, "get_status")) {
        _stateDirty = true;
        return;
    }

    if (!strcmp(type, "get_history")) {
        IncomingCmd c;
        c.kind = CmdKind::GetHistory;
        c.id = d["id"] | 0;
        c.val = d["n"] | 20;
        if (c.val < 1) c.val = 1;
        if (c.val > 30) c.val = 30;
        pushCmd(c);
        return;
    }

    if (!strcmp(type, "ask")) {
        const char* text = d["text"] | "";
        if (!text[0]) return;
        IncomingCmd c;
        c.kind = CmdKind::Ask;
        c.id = d["id"] | 0;
        strncpy(c.text, text, sizeof(c.text) - 1);
        c.text[sizeof(c.text) - 1] = '\0';
        pushCmd(c);
        return;
    }

    if (!strcmp(type, "cmd")) {
        const char* act = d["do"] | "";
        IncomingCmd c;
        c.id = d["id"] | 0;
        c.val = d["val"] | 0;
        if (!strcmp(act, "wake"))           c.kind = CmdKind::Wake;
        else if (!strcmp(act, "sleep"))     c.kind = CmdKind::Sleep;
        else if (!strcmp(act, "mute"))      c.kind = CmdKind::Mute;
        else if (!strcmp(act, "unmute"))    c.kind = CmdKind::Unmute;
        else if (!strcmp(act, "toggle_mic")) c.kind = CmdKind::ToggleMic;
        else if (!strcmp(act, "volume"))    c.kind = CmdKind::Volume;
        else if (!strcmp(act, "interrupt")) c.kind = CmdKind::Interrupt;
        else {
            sendAck(c.id, false, "unknown cmd");
            return;
        }
        pushCmd(c);
    }
}

void CompanionLink::pollDiscovery(const char* agentName, const char* fwVersion) {
    int pktLen = _discUdp.parsePacket();
    if (pktLen <= 0) return;
    char buf[64];
    int n = _discUdp.read(buf, sizeof(buf) - 1);
    if (n <= 0) return;
    buf[n] = '\0';
    if (!strstr(buf, "JAVIT_DISCOVER")) return;

    JsonDocument d(JsonPsramAllocator::instance());
    d["t"] = "discover_ack";
    d["name"] = (agentName && agentName[0]) ? agentName : "JAVIT";
    d["fw"] = fwVersion ? fwVersion : "";
    d["ip"] = WiFi.localIP().toString();
    d["port"] = kPort;
    d["udp_port"] = 47810;
    d["key_set"] = hasKey();
    String out;
    serializeJson(d, out);
    _discUdp.beginPacket(_discUdp.remoteIP(), _discUdp.remotePort());
    _discUdp.print(out);
    _discUdp.endPacket();
}

void CompanionLink::poll(bool wifiUp, const char* agentName, const char* fwVersion) {
    if (!wifiUp) {
        if (_client && _client.connected()) _client.stop();
        if (_started) {
            _server.stop();
            _discUdp.stop();
            _started = false;
        }
        _authed = false;
        return;
    }

    if (!_started) {
        _server.begin();
        _server.setNoDelay(true);
        _discUdp.begin(kPort);
        _started = true;
        if (!_mdnsStarted && MDNS.begin("javit")) {
            _mdnsStarted = true;
            MDNS.addService("javit", "tcp", kPort);
        }
        Serial.printf("[Comp] พร้อมรับแอปมือถือ: TCP/UDP พอร์ต %u (javit.local / %s)\n",
                      (unsigned)kPort, WiFi.localIP().toString().c_str());
    }

    pollDiscovery(agentName, fwVersion);

    // รับการเชื่อมต่อใหม่ (แทนที่การเชื่อมต่อเดิมถ้าหลุด)
    if (_server.hasClient()) {
        WiFiClient incoming = _server.accept();
        if (incoming) {
            if (_client && _client.connected()) _client.stop();
            _client = incoming;
            _client.setNoDelay(true);
            _rxLen = 0;
            _lastRxMs = millis();
            _authed = !hasKey();  // ถ้าไม่ได้ตั้งรหัสลับ อนุญาตทันที แต่ยังรองรับ hello ด้วย
            _stateDirty = true;
            Serial.printf("[Comp] แอปมือถือเชื่อมต่อจาก %s\n", _client.remoteIP().toString().c_str());
        }
    }

    if (!_client || !_client.connected()) {
        _authed = false;
        return;
    }

    if ((millis() - _lastRxMs) > kClientTimeoutMs) {
        Serial.println("[Comp] แอปมือถือขาดการติดต่อ (timeout)");
        _client.stop();
        _authed = false;
        return;
    }

    int safety = 0;
    while (_client.available() > 0 && safety++ < 256) {
        int ch = _client.read();
        if (ch < 0) break;
        if (ch == '\r') continue;
        if (ch == '\n') {
            _rxBuf[_rxLen] = '\0';
            handleLine(_rxBuf);
            _rxLen = 0;
        } else if (_rxLen < sizeof(_rxBuf) - 1) {
            _rxBuf[_rxLen++] = (char)ch;
        }
    }
}

void CompanionLink::describe(JsonObject out) const {
    out["connected"] = connected();
    out["ip"] = connected() ? const_cast<WiFiClient&>(_client).remoteIP().toString() : "";
    out["port"] = kPort;
    out["key_set"] = hasKey();
    out["tx"] = _txCount;
    out["rx"] = _rxCount;
}
