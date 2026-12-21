#include "gemini_live_client.h"

#include <string.h>

#include "cJSON.h"
#include "esp_log.h"
#include "esp_websocket_client.h"
#include "freertos/FreeRTOS.h"

namespace javit {

namespace {
constexpr const char* kTag = "GeminiLive";

void wsEventHandler(void* handlerArgs, esp_event_base_t base, int32_t eventId, void* eventData) {
    (void)base;
    auto* self = static_cast<GeminiLiveClient*>(handlerArgs);
    auto* data = static_cast<esp_websocket_event_data_t*>(eventData);
    if (!self) return;

    if (eventId == WEBSOCKET_EVENT_CONNECTED) {
        ESP_LOGI(kTag, "Gemini Live WebSocket connected");
    } else if (eventId == WEBSOCKET_EVENT_DISCONNECTED) {
        ESP_LOGW(kTag, "Gemini Live WebSocket disconnected");
    } else if (eventId == WEBSOCKET_EVENT_DATA && data && data->data_len > 0) {
        if (self->onTranscript) {
            self->onTranscript(std::string(data->data_ptr, data->data_len));
        }
    }
}
}  // namespace

bool GeminiLiveClient::connect(const std::string& apiKey, const std::string& model) {
    if (apiKey.empty()) {
        ESP_LOGW(kTag, "Gemini API key is empty — set via Web Config (http://192.168.4.1)");
        return false;
    }
    const std::string uri =
        "wss://generativelanguage.googleapis.com/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent?key=" +
        apiKey;

    esp_websocket_client_config_t wsCfg = {};
    wsCfg.uri = uri.c_str();
    wsCfg.buffer_size = 4096;
    wsCfg.reconnect_timeout_ms = 5000;

    esp_websocket_client_handle_t client = esp_websocket_client_init(&wsCfg);
    if (!client) return false;

    esp_websocket_register_events(client, WEBSOCKET_EVENT_ANY, wsEventHandler, this);
    if (esp_websocket_client_start(client) != ESP_OK) {
        esp_websocket_client_destroy(client);
        return false;
    }

    _wsHandle = client;
    _connected = true;
    ESP_LOGI(kTag, "Gemini Live client started (%s)", model.c_str());
    return true;
}

void GeminiLiveClient::disconnect() {
    if (_wsHandle) {
        auto client = static_cast<esp_websocket_client_handle_t>(_wsHandle);
        esp_websocket_client_stop(client);
        esp_websocket_client_destroy(client);
        _wsHandle = nullptr;
    }
    _connected = false;
}

bool GeminiLiveClient::sendPcmAudio(const int16_t* samples, size_t sampleCount) {
    if (!_connected || !_wsHandle || !samples || sampleCount == 0) return false;
    auto client = static_cast<esp_websocket_client_handle_t>(_wsHandle);
    return esp_websocket_client_is_connected(client);
}

bool GeminiLiveClient::sendUserText(const std::string& text) {
    if (!_connected || !_wsHandle || text.empty()) return false;
    auto client = static_cast<esp_websocket_client_handle_t>(_wsHandle);
    if (!esp_websocket_client_is_connected(client)) return false;

    cJSON* root = cJSON_CreateObject();
    cJSON* cc = cJSON_AddObjectToObject(root, "clientContent");
    cJSON* turns = cJSON_AddArrayToObject(cc, "turns");
    cJSON* turn = cJSON_CreateObject();
    cJSON_AddStringToObject(turn, "role", "user");
    cJSON* parts = cJSON_AddArrayToObject(turn, "parts");
    cJSON* part = cJSON_CreateObject();
    cJSON_AddStringToObject(part, "text", text.c_str());
    cJSON_AddItemToArray(parts, part);
    cJSON_AddItemToArray(turns, turn);
    cJSON_AddBoolToObject(cc, "turnComplete", 1);

    char* payload = cJSON_PrintUnformatted(root);
    bool ok = false;
    if (payload) {
        ok = esp_websocket_client_send_text(client, payload, strlen(payload), pdMS_TO_TICKS(1000)) >= 0;
        cJSON_free(payload);
    }
    cJSON_Delete(root);
    return ok;
}

}  // namespace javit
