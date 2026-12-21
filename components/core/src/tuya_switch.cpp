#include "tuya_switch.h"

#include "sd_guard.h"

#include <stdio.h>

#include "cJSON.h"
#include "esp_http_client.h"
#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "TuyaSwitch";
}  // namespace

bool TuyaSwitchController::loadConfig(const std::string& path) {
    SdGuard guard;
    if (!guard.locked()) return false;

    FILE* f = fopen(path.c_str(), "r");
    if (!f) {
        ESP_LOGW(kTag, "Config %s not found — awaiting user Tuya device config", path.c_str());
        return false;
    }
    fseek(f, 0, SEEK_END);
    const long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > 65536) {
        fclose(f);
        return false;
    }

    std::string raw(static_cast<size_t>(sz), '\0');
    fread(raw.data(), 1, static_cast<size_t>(sz), f);
    fclose(f);

    cJSON* root = cJSON_Parse(raw.c_str());
    if (!root) return false;

    _switches.clear();
    cJSON* arr = cJSON_GetObjectItem(root, "devices");
    if (cJSON_IsArray(arr)) {
        cJSON* item = nullptr;
        cJSON_ArrayForEach(item, arr) {
            cJSON* jId = cJSON_GetObjectItem(item, "id");
            cJSON* jName = cJSON_GetObjectItem(item, "name");
            cJSON* jRoom = cJSON_GetObjectItem(item, "room");
            cJSON* jDp = cJSON_GetObjectItem(item, "dp");
            if (cJSON_IsString(jId) && cJSON_IsString(jName)) {
                SmartSwitch sw;
                sw.id = jId->valuestring;
                sw.name = jName->valuestring;
                sw.room = cJSON_IsString(jRoom) ? jRoom->valuestring : "ทั่วไป";
                sw.dpCode = cJSON_IsString(jDp) ? jDp->valuestring : "switch_1";
                _switches.push_back(std::move(sw));
            }
        }
    }
    cJSON_Delete(root);
    ESP_LOGI(kTag, "Loaded %u Tuya switches from %s", (unsigned)_switches.size(), path.c_str());
    return true;
}

bool TuyaSwitchController::toggle(const std::string& id) {
    for (auto& sw : _switches) {
        if (sw.id == id) return setPower(id, !sw.isOn);
    }
    return false;
}

bool TuyaSwitchController::setPower(const std::string& id, bool on) {
    for (auto& sw : _switches) {
        if (sw.id == id) {
            if (!dispatchCommand(sw, on)) return false;
            sw.isOn = on;
            return true;
        }
    }
    return false;
}

bool TuyaSwitchController::setAll(bool on) {
    bool allOk = true;
    for (auto& sw : _switches) {
        if (dispatchCommand(sw, on)) sw.isOn = on;
        else allOk = false;
    }
    return allOk;
}

bool TuyaSwitchController::setByVoiceName(const std::string& roomOrName, bool on) {
    bool matched = false;
    for (auto& sw : _switches) {
        if (sw.name.find(roomOrName) != std::string::npos || sw.room.find(roomOrName) != std::string::npos) {
            if (dispatchCommand(sw, on)) {
                sw.isOn = on;
                matched = true;
            }
        }
    }
    return matched;
}

bool TuyaSwitchController::dispatchCommand(const SmartSwitch& sw, bool targetOn) {
    ESP_LOGI(kTag, "Switch [%s] (%s) -> %s", sw.name.c_str(), sw.dpCode.c_str(), targetOn ? "ON" : "OFF");
    // TODO: ส่งคำสั่งจริงผ่าน esp_http_client (Tuya Cloud / Home Assistant) หรือ esp_zigbee_core
    return true;
}

}  // namespace javit
