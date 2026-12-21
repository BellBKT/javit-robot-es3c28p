/**
 * @file bt_audio.h
 * @brief ระบบจัดการลำโพงบลูทูธ Classic Bluetooth (A2DP Source) พร้อม PCM Ring Buffer สำหรับ ESP32-S31
 */

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace javit {

enum class AudioOutputRoute : uint8_t {
    InternalSpeaker = 0,  // ลำโพงในตัวเครื่อง (ES8389 I2S)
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

    // ส่งเสียง PCM 16-bit ที่ผ่าน EQ 15 แบนด์แล้วเข้าบัฟเฟอร์ A2DP
    size_t pushPcm(const int16_t* samples, size_t sampleCount);
    size_t popPcm(int16_t* dst, size_t maxSamples);

    AudioOutputRoute outputRoute() const { return _route; }
    std::vector<BtDeviceInfo> devices() const { return _devices; }
    std::string connectedName() const { return _connectedName; }
    bool isBtStackActive() const { return _btStackActive; }

private:
    static constexpr size_t kRingCapacity = 8192;
    AudioOutputRoute _route = AudioOutputRoute::InternalSpeaker;
    std::vector<BtDeviceInfo> _devices;
    std::string _connectedName;
    bool _btStackActive = false;
    int16_t _ring[kRingCapacity] = {0};
    volatile size_t _head = 0;
    volatile size_t _tail = 0;
};

}  // namespace javit
