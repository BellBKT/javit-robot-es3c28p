#include "gemini_live_client.h"

#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "GeminiLive";
}  // namespace

bool GeminiLiveClient::connect(const std::string& apiKey, const std::string& model) {
    if (apiKey.empty()) {
        ESP_LOGW(kTag, "Gemini API key is empty — load from NVS or /sdcard/agent/secrets.json before connecting");
        return false;
    }
    ESP_LOGI(kTag, "Connecting Gemini Live WebSocket (%s)...", model.c_str());
    // เมื่อเชื่อม esp_websocket_client component ใน ESP-IDF v6.1+:
    // wss://generativelanguage.googleapis.com/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent?key=...
    _connected = false;
    return true;
}

void GeminiLiveClient::disconnect() {
    _connected = false;
    _wsHandle = nullptr;
}

bool GeminiLiveClient::sendPcmAudio(const int16_t* samples, size_t sampleCount) {
    if (!_connected || !samples || sampleCount == 0) return false;
    return true;
}

bool GeminiLiveClient::sendUserText(const std::string& text) {
    if (!_connected || text.empty()) return false;
    ESP_LOGI(kTag, "Send text: %s", text.c_str());
    return true;
}

}  // namespace javit
