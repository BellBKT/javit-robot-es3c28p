/**
 * @file gemini_live_client.h
 * @brief ตัวเชื่อมต่อ Gemini Live API ผ่าน WebSocket (ESP-IDF esp_websocket_client)
 *        สำหรับสตรีมเสียงพูด PCM และรับคำสั่ง Tool Calling บน ESP32-S31
 *
 * ความปลอดภัย: ห้ามฝัง API Key ลงในโค้ด ให้โหลดจาก NVS หรือ /sdcard/agent/secrets.json เท่านั้น
 */

#pragma once

#include <functional>
#include <stddef.h>
#include <stdint.h>
#include <string>

namespace javit {

class GeminiLiveClient {
public:
    bool connect(const std::string& apiKey, const std::string& model = "models/gemini-2.5-flash-native-audio-preview");
    void disconnect();
    bool isConnected() const { return _connected; }

    // ส่งเสียงไมโครโฟน PCM 16kHz 16-bit mono
    bool sendPcmAudio(const int16_t* samples, size_t sampleCount);
    // ส่งข้อความคำสั่งตรง (เช่น จากปุ่มบนหน้าจอ)
    bool sendUserText(const std::string& text);

    std::function<void(const std::string&)> onTranscript;
    std::function<void(const int16_t*, size_t)> onAudioReply;
    std::function<void(const std::string&, const std::string&)> onToolCall;

private:
    bool _connected = false;
    void* _wsHandle = nullptr;
};

}  // namespace javit
