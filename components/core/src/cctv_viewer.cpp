#include "cctv_viewer.h"

#include "sd_guard.h"

#include <stdio.h>

#include "cJSON.h"
#include "esp_http_client.h"
#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "CctvViewer";
constexpr size_t kMaxJpegBytes = 256 * 1024;
}  // namespace

void CctvViewer::setFallbackUrl(const std::string& url, const std::string& name) {
    if (url.empty()) return;
    if (_cameras.empty()) {
        CameraFeed c;
        c.id = "cam1";
        c.name = name;
        c.snapshotUrl = url;
        _cameras.push_back(std::move(c));
    }
}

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

bool CctvViewer::fetchJpegBytes(const std::string& cameraId, std::vector<uint8_t>& outJpeg) {
    outJpeg.clear();
    for (auto& cam : _cameras) {
        if (!cameraId.empty() && cam.id != cameraId) continue;
        esp_http_client_config_t cfg = {};
        cfg.url = cam.snapshotUrl.c_str();
        cfg.timeout_ms = 4000;
        cfg.buffer_size = 4096;
        esp_http_client_handle_t client = esp_http_client_init(&cfg);
        if (!client) return false;

        if (esp_http_client_open(client, 0) != ESP_OK) {
            cam.online = false;
            esp_http_client_cleanup(client);
            return false;
        }
        const int64_t contentLen = esp_http_client_fetch_headers(client);
        if (contentLen > 0 && static_cast<size_t>(contentLen) <= kMaxJpegBytes) {
            outJpeg.reserve(static_cast<size_t>(contentLen));
        }

        uint8_t chunk[2048];
        while (outJpeg.size() < kMaxJpegBytes) {
            const int r = esp_http_client_read(client, reinterpret_cast<char*>(chunk), sizeof(chunk));
            if (r <= 0) break;
            const size_t avail = kMaxJpegBytes - outJpeg.size();
            const size_t take = static_cast<size_t>(r) < avail ? static_cast<size_t>(r) : avail;
            outJpeg.insert(outJpeg.end(), chunk, chunk + take);
        }
        esp_http_client_close(client);
        esp_http_client_cleanup(client);

        // ตรวจหัวไฟล์ JPEG (0xFF 0xD8)
        const bool ok = (outJpeg.size() >= 4 && outJpeg[0] == 0xFF && outJpeg[1] == 0xD8);
        cam.online = ok;
        ESP_LOGI(kTag, "Camera %s snapshot: %u bytes (valid=%d)", cam.id.c_str(), (unsigned)outJpeg.size(), ok ? 1 : 0);
        return ok;
    }
    return false;
}

bool CctvViewer::fetchFrameToPsram(const std::string& cameraId, uint16_t* dstRgb565, int dstW, int dstH) {
    (void)dstRgb565;
    (void)dstW;
    (void)dstH;
    std::vector<uint8_t> jpg;
    return fetchJpegBytes(cameraId, jpg);
}

}  // namespace javit
