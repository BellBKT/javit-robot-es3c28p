#include "bt_audio.h"

#include "esp_log.h"
#include "sdkconfig.h"

#if defined(CONFIG_BT_ENABLED) && defined(CONFIG_BT_A2DP_ENABLE)
#include "esp_a2dp_api.h"
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_bt_api.h"
#endif

namespace javit {

namespace {
constexpr const char* kTag = "BtAudio";
BtAudioManager* sInstance = nullptr;

#if defined(CONFIG_BT_ENABLED) && defined(CONFIG_BT_A2DP_ENABLE)
int32_t a2dpDataCb(uint8_t* data, int32_t len) {
    if (!data || len <= 0 || !sInstance) return 0;
    const size_t wantSamples = static_cast<size_t>(len) / sizeof(int16_t);
    int16_t* dst = reinterpret_cast<int16_t*>(data);
    const size_t got = sInstance->popPcm(dst, wantSamples);
    for (size_t i = got; i < wantSamples; ++i) dst[i] = 0;
    return static_cast<int32_t>(wantSamples * sizeof(int16_t));
}
#endif
}  // namespace

bool BtAudioManager::init() {
    sInstance = this;
#if defined(CONFIG_BT_ENABLED) && defined(CONFIG_BT_A2DP_ENABLE)
    esp_bt_controller_config_t btCfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    if (esp_bt_controller_init(&btCfg) == ESP_OK &&
        esp_bt_controller_enable(ESP_BT_MODE_CLASSIC_BT) == ESP_OK &&
        esp_bluedroid_init() == ESP_OK &&
        esp_bluedroid_enable() == ESP_OK) {
        esp_a2d_source_register_data_callback(a2dpDataCb);
        esp_a2d_source_init();
        _btStackActive = true;
        ESP_LOGI(kTag, "Bluedroid Classic BT A2DP Source active");
        return true;
    }
#endif
    _btStackActive = false;
    ESP_LOGI(kTag, "BT A2DP manager ready (PCM ring active; enable CONFIG_BT_A2DP_ENABLE when S31 BT Classic is enabled)");
    return true;
}

bool BtAudioManager::startScan(uint8_t seconds) {
    ESP_LOGI(kTag, "Scanning Bluetooth speakers for %u s...", (unsigned)seconds);
#if defined(CONFIG_BT_ENABLED) && defined(CONFIG_BT_A2DP_ENABLE)
    if (_btStackActive) {
        esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY, seconds, 0);
    }
#endif
    return true;
}

void BtAudioManager::stopScan() {
#if defined(CONFIG_BT_ENABLED) && defined(CONFIG_BT_A2DP_ENABLE)
    if (_btStackActive) esp_bt_gap_cancel_discovery();
#endif
}

bool BtAudioManager::connectSpeaker(const std::string& mac) {
    ESP_LOGI(kTag, "Connecting A2DP Source to speaker %s", mac.c_str());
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
    _route = route;
    return true;
}

size_t BtAudioManager::pushPcm(const int16_t* samples, size_t sampleCount) {
    if (!samples) return 0;
    size_t written = 0;
    for (size_t i = 0; i < sampleCount; ++i) {
        const size_t next = (_head + 1) % kRingCapacity;
        if (next == _tail) break;  // buffer full
        _ring[_head] = samples[i];
        _head = next;
        ++written;
    }
    return written;
}

size_t BtAudioManager::popPcm(int16_t* dst, size_t maxSamples) {
    if (!dst) return 0;
    size_t read = 0;
    while (read < maxSamples && _tail != _head) {
        dst[read++] = _ring[_tail];
        _tail = (_tail + 1) % kRingCapacity;
    }
    return read;
}

}  // namespace javit
