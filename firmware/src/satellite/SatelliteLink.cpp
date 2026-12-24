/**
 * @file SatelliteLink.cpp
 * @brief รับ-ส่งเสียงกับบอร์ดลูกผ่าน Wi-Fi UDP
 */
#include "SatelliteLink.h"

#include <Preferences.h>
#include "../util/PsramAlloc.h"

using namespace satproto;

SatelliteLink gSatellite;

namespace {
constexpr size_t   kMicRingSamples = 32000;  // 2 วินาที @ 16kHz (64 KB)
constexpr uint32_t kSatTimeoutMs   = 15000;  // เงียบเกิน 15 วิ ถือว่าหลุด
}  // namespace

void SatelliteLink::begin() {
    Preferences p;
    if (p.begin("sat", true)) {
        p.getString("key", _key, sizeof(_key));
        _mirrorLocal = p.getBool("both", false);
        p.end();
    }
    if (!_micBuf) {
        _micBuf = (int16_t*)psramMalloc(kMicRingSamples * sizeof(int16_t));
        if (_micBuf) _micCap = kMicRingSamples;
    }
}

void SatelliteLink::setKey(const char* key) {
    if (!key) key = "";
    strncpy(_key, key, sizeof(_key) - 1);
    _key[sizeof(_key) - 1] = '\0';
    Preferences p;
    if (p.begin("sat", false)) {
        p.putString("key", _key);
        p.end();
    }
    _linked = false;
}

void SatelliteLink::clearKey() {
    setKey("");
}

void SatelliteLink::setMirrorLocal(bool on) {
    _mirrorLocal = on;
    Preferences p;
    if (p.begin("sat", false)) {
        p.putBool("both", on);
        p.end();
    }
}

bool SatelliteLink::connected() const {
    return _linked && (millis() - _lastRxMs) <= kSatTimeoutMs;
}

void SatelliteLink::pushEvent(Event e) {
    const uint8_t next = (uint8_t)((_evHead + 1) & 7);
    if (next == _evTail) return;  // เต็ม
    _evQ[_evHead] = e;
    _evHead = next;
}

SatelliteLink::Event SatelliteLink::takeEvent() {
    if (_evHead == _evTail) return Event::None;
    Event e = _evQ[_evTail];
    _evTail = (uint8_t)((_evTail + 1) & 7);
    return e;
}

size_t SatelliteLink::micAvailable() const {
    return _micCount;
}

void SatelliteLink::clearMic() {
    _micHead = _micTail = _micCount = 0;
}

size_t SatelliteLink::readMic(int16_t* dst, size_t maxSamples) {
    if (!_micBuf || !maxSamples || !_micCount) return 0;
    size_t n = _micCount < maxSamples ? _micCount : maxSamples;
    size_t first = (_micCap - _micTail) < n ? (_micCap - _micTail) : n;
    memcpy(dst, _micBuf + _micTail, first * sizeof(int16_t));
    if (n > first) memcpy(dst + first, _micBuf, (n - first) * sizeof(int16_t));
    _micTail = (_micTail + n) % _micCap;
    _micCount -= n;
    return n;
}

bool SatelliteLink::sendRaw(const IPAddress& dst, MsgType type, const void* payload, uint16_t len) {
    if (!_started) return false;
    uint8_t pkt[kMaxPacket];
    const size_t total = buildPacket(pkt, type, _txSeq++, payload, len, _key);
    return _udp.beginPacket(dst, kSatPort) && _udp.write(pkt, total) == total && _udp.endPacket();
}

void SatelliteLink::sendCtrl(CtrlCode code) {
    if (!connected()) return;
    uint8_t c = (uint8_t)code;
    sendRaw(_satIp, MSG_CTRL, &c, 1);
}

void SatelliteLink::sendSpeaker(const int16_t* pcm, size_t samples) {
    if (!connected() || !pcm || !samples) return;
    size_t pos = 0;
    uint32_t burst = 0;
    while (pos < samples) {
        const size_t n = (samples - pos) > kSpkFrameSamples ? kSpkFrameSamples : (samples - pos);
        if (burst > 0) delayMicroseconds(450);  // เว้นจังหวะเล็กน้อยกัน Wi-Fi/UDP burst ตกหล่นในประโยคยาว
        if (sendRaw(_satIp, MSG_SPK, pcm + pos, (uint16_t)(n * sizeof(int16_t)))) {
            _spkTxPkts++;
        }
        pos += n;
        burst++;
    }
}

void SatelliteLink::poll(bool wifiUp) {
    if (!wifiUp) {
        if (_started) {
            _udp.stop();
            _started = false;
        }
        _linked = false;
        return;
    }
    if (!_started) {
        if (_udp.begin(kMainPort)) {
            _started = true;
            Serial.printf("[Sat] ฟัง UDP พอร์ต %u พร้อมรับบอร์ดลูก\n", (unsigned)kMainPort);
        }
        return;
    }

    if (_linked && (millis() - _lastRxMs) > kSatTimeoutMs) {
        Serial.println("[Sat] บอร์ดลูกขาดการติดต่อ");
        _linked = false;
    }

    uint8_t rxBuf[kMaxPacket];
    int safety = 0;
    while (safety++ < 32) {
        int pktLen = _udp.parsePacket();
        if (pktLen <= 0) break;
        IPAddress remoteIp = _udp.remoteIP();
        if (pktLen > (int)sizeof(rxBuf)) {
            _udp.clear();
            continue;
        }
        pktLen = _udp.read(rxBuf, pktLen);
        if (pktLen <= 0) continue;

        Header h;
        const uint8_t* payload = nullptr;
        if (!parsePacket(rxBuf, (size_t)pktLen, h, payload, _key)) continue;

        _lastRxMs = millis();

        switch ((MsgType)h.type) {
            case MSG_HELLO:
                if (!_linked || _satIp != remoteIp) {
                    _satIp = remoteIp;
                    _linked = true;
                    Serial.printf("[Sat] เชื่อมต่อบอร์ดลูกแล้ว: %s\n", _satIp.toString().c_str());
                }
                sendRaw(_satIp, MSG_HELLO_ACK, "javit-main", 10);
                break;

            case MSG_PING:
                _satIp = remoteIp;
                _linked = true;
                sendRaw(_satIp, MSG_PONG, nullptr, 0);
                break;

            case MSG_CTRL:
                if (h.len >= 1) {
                    _satIp = remoteIp;
                    _linked = true;
                    const CtrlCode c = (CtrlCode)payload[0];
                    if (c == CTRL_START) pushEvent(Event::Start);
                    else if (c == CTRL_STOP) pushEvent(Event::Stop);
                    else if (c == CTRL_INTERRUPT) pushEvent(Event::Interrupt);
                }
                break;

            case MSG_MIC:
                if (_micBuf && h.len >= 2) {
                    _satIp = remoteIp;
                    _linked = true;
                    const size_t n = h.len / sizeof(int16_t);
                    const int16_t* samples = (const int16_t*)payload;
                    size_t freeSp = _micCap - _micCount;
                    size_t take = n < freeSp ? n : freeSp;
                    if (take > 0) {
                        size_t first = (_micCap - _micHead) < take ? (_micCap - _micHead) : take;
                        memcpy(_micBuf + _micHead, samples, first * sizeof(int16_t));
                        if (take > first) memcpy(_micBuf, samples + first, (take - first) * sizeof(int16_t));
                        _micHead = (_micHead + take) % _micCap;
                        _micCount += take;
                    }
                    _micRxPkts++;
                }
                break;

            default:
                break;
        }
    }
}

void SatelliteLink::describe(JsonObject out) const {
    out["connected"] = connected();
    out["ip"] = _linked ? _satIp.toString() : "";
    out["key_set"] = hasKey();
    out["both_speakers"] = _mirrorLocal;
    out["mic_rx"] = _micRxPkts;
    out["spk_tx"] = _spkTxPkts;
}
