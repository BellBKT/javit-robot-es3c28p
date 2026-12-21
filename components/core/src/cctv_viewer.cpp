#include "cctv_viewer.h"

#include "sd_guard.h"

#include <stdio.h>

#include "cJSON.h"
#include "esp_http_client.h"
#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "CctvViewer";
}  // namespace

bool CctvViewer::loadConfig(const std::string& path) {
    SdGuard guard;
    if (!guard.locked()) return false;

    FILE* f = fopen(path.c_str(), "r");
    if (!f) {
        ESP_LOGW(kTag, "Camera config %s not found", path.c_str());
        return false;
    }
    fseek(f, 0, SEEK_END);
    const long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > 32768) {
        fclose(f);
        return false;
    }

    std::string raw(static_cast<size_t>(sz), '\0');
    fread(raw.data(), 1, static_cast<size_t>(sz), f);
    fclose(f);

    cJSON* root = cJSON_Parse(raw.c_str());
    if (!root) return false;

    _cameras.clear();
    cJSON* arr = cJSON_GetObjectItem(root, "cameras");
    if (cJSON_IsArray(arr)) {
        cJSON* item = nullptr;
        cJSON_ArrayForEach(item, arr) {
            cJSON* jId = cJSON_GetObjectItem(item, "id");
            cJSON* jName = cJSON_GetObjectItem(item, "name");
            cJSON* jUrl = cJSON_GetObjectItem(item, "url");
            if (cJSON_IsString(jId) && cJSON_IsString(jName) && cJSON_IsString(jUrl)) {
                CameraFeed c;
                c.id = jId->valuestring;
                c.name = jName->valuestring;
                c.snapshotUrl = jUrl->valuestring;
                _cameras.push_back(std::move(c));
            }
        }
    }
    cJSON_Delete(root);
    ESP_LOGI(kTag, "Loaded %u camera feeds", (unsigned)_cameras.size());
    return true;
}

bool CctvViewer::fetchFrameToPsram(const std::string& cameraId, uint16_t* dstRgb565, int dstW, int dstH) {
    (void)dstRgb565;
    (void)dstW;
    (void)dstH;
    for (const auto& cam : _cameras) {
        if (cam.id != cameraId) continue;
        esp_http_client_config_t cfg = {};
        cfg.url = cam.snapshotUrl.c_str();
        cfg.timeout_ms = 3000;
        esp_http_client_handle_t client = esp_http_client_init(&cfg);
        if (!client) return false;
        const esp_err_t err = esp_http_client_open(client, 0);
        if (err != ESP_OK) {
            esp_http_client_cleanup(client);
            return false;
        }
        const int64_t len = esp_http_client_fetch_headers(client);
        ESP_LOGD(kTag, "Camera %s snapshot headers len=%lld", cameraId.c_str(), (long long)len);
        // TODO: อ่านไบต์ JPEG ลงบัฟเฟอร์ PSRAM แล้วส่งเข้า Hardware JPEG Decoder + PPA scale ลง dstRgb565
        esp_http_client_close(client);
        esp_http_client_cleanup(client);
        return len > 0;
    }
    return false;
}

}  // namespace javit
