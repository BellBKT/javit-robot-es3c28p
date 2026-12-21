/**
 * @file bt_audio.h
 * @brief ระบบจัดการลำโพงบลูทูธ Classic Bluetooth (A2DP Source / A2DP Sink) สำหรับ ESP32-S31
 */

#pragma once

#include <stdint.h>
#include <string>
#include <vector>

namespace javit {

enum class AudioOutputRoute : uint8_t {
    InternalSpeaker = 0,  // ลำโพงในตัวเครื่อง (I2S)
    BluetoothSpeaker = 1, // ลำโพงบลูทูธภายนอก (A2DP Source)
};

struct BtDeviceInfo {
    std::string name;
    std::string mac;
    int8_t rssi = 0;
    bool paired = false;
    bool connected = false;
};

class BtAudioManager {
public:
    bool init();
    bool startScan(uint8_t seconds = 8);
    void stopScan();

    bool connectSpeaker(const std::string& mac);
    bool disconnectSpeaker();
    bool setOutputRoute(AudioOutputRoute route);

    AudioOutputRoute outputRoute() const { return _route; }
    std::vector<BtDeviceInfo> devices() const { return _devices; }
    std::string connectedName() const { return _connectedName; }

private:
    AudioOutputRoute _route = AudioOutputRoute::InternalSpeaker;
    std::vector<BtDeviceInfo> _devices;
    std::string _connectedName;
};

}  // namespace javit
