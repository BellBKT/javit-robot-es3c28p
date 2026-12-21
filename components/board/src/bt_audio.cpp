#include "bt_audio.h"

#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "BtAudio";
}  // namespace

bool BtAudioManager::init() {
    ESP_LOGI(kTag, "Bluetooth Classic A2DP manager initialized (awaiting ESP-IDF v6.1+ BT stack bring-up)");
    return true;
}

bool BtAudioManager::startScan(uint8_t seconds) {
    ESP_LOGI(kTag, "Scanning Bluetooth speakers for %u s...", (unsigned)seconds);
    // TODO: เชื่อม esp_bt_gap_start_discovery() เมื่อรันบนบอร์ด ESP32-S31 จริง
    return true;
}

void BtAudioManager::stopScan() {
    // TODO: esp_bt_gap_cancel_discovery()
}

bool BtAudioManager::connectSpeaker(const std::string& mac) {
    ESP_LOGI(kTag, "Connecting A2DP Source to speaker %s", mac.c_str());
    // TODO: esp_a2d_source_connect(bda)
    for (auto& d : _devices) {
        d.connected = (d.mac == mac);
        if (d.connected) _connectedName = d.name;
    }
    _route = AudioOutputRoute::BluetoothSpeaker;
    return true;
}

bool BtAudioManager::disconnectSpeaker() {
    for (auto& d : _devices) d.connected = false;
    _connectedName.clear();
    _route = AudioOutputRoute::InternalSpeaker;
    return true;
}

bool BtAudioManager::setOutputRoute(AudioOutputRoute route) {
    if (route == AudioOutputRoute::BluetoothSpeaker && _connectedName.empty()) {
        return false;
    }
    _route = route;
    return true;
}

}  // namespace javit
