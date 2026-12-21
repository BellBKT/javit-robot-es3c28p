#include "settings.h"

#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace javit {

namespace {
constexpr const char* kTag = "Settings";
constexpr const char* kNs = "javit_s31";
}  // namespace

bool SettingsStore::load(Settings& out) {
    nvs_handle_t h = 0;
    if (nvs_open(kNs, NVS_READONLY, &h) != ESP_OK) {
        ESP_LOGI(kTag, "Using default settings (NVS namespace not initialized yet)");
        return false;
    }
    uint8_t v = 0;
    if (nvs_get_u8(h, "layout", &v) == ESP_OK) out.homeLayout = v ? HomeLayout::FullFace : HomeLayout::SplitDashboard;
    if (nvs_get_u8(h, "theme", &v) == ESP_OK) out.faceTheme = v ? FaceTheme::Classic : FaceTheme::Robot;
    if (nvs_get_u8(h, "wakemode", &v) == ESP_OK) out.wakeMode = v;
    if (nvs_get_u8(h, "wakethr", &v) == ESP_OK) out.wakeThreshold = v;
    if (nvs_get_u8(h, "aivol", &v) == ESP_OK) out.aiVolume = v;
    if (nvs_get_u8(h, "bright", &v) == ESP_OK) out.brightness = v;
    if (nvs_get_u8(h, "consol", &v) == ESP_OK) out.consolidate = (v != 0);
    nvs_close(h);
    return true;
}

bool SettingsStore::save(const Settings& in) {
    nvs_handle_t h = 0;
    if (nvs_open(kNs, NVS_READWRITE, &h) != ESP_OK) return false;
    nvs_set_u8(h, "layout", static_cast<uint8_t>(in.homeLayout));
    nvs_set_u8(h, "theme", static_cast<uint8_t>(in.faceTheme));
    nvs_set_u8(h, "wakemode", in.wakeMode);
    nvs_set_u8(h, "wakethr", in.wakeThreshold);
    nvs_set_u8(h, "aivol", in.aiVolume);
    nvs_set_u8(h, "bright", in.brightness);
    nvs_set_u8(h, "consol", in.consolidate ? 1 : 0);
    const esp_err_t err = nvs_commit(h);
    nvs_close(h);
    return err == ESP_OK;
}

}  // namespace javit
